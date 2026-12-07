// Fuzz the device side of the MQTT + UDP transport (main/protocols/mqtt_protocol.cc):
// the MQTT OnMessage handler (server hello -> ParseServerHello/DecodeHexString/PSA key
// import, goodbye, other JSON) and the UDP OnMessage handler (encrypted Opus datagrams,
// udp_probe PONGs), reached through the protocol's own Start() and OpenAudioChannel().
//
// Input:  byte 0 = flags, then records [tag][len lo][len hi][len bytes] (len clipped).
//   flags bit0 = 1: the server answers the hello with a fixed valid hello (bit1 adds
//                   features.udp_probe=true); bit0 = 0: the first record's bytes are the
//                   server's hello payload (fuzzed).
//   tag % 5 == 0: MQTT message payload -> mqtt OnMessage, then scheduled work is drained
//              1: UDP datagram -> udp OnMessage (exact-size copy)
//              2: PONG for the last PING the device sent, authenticated with the fixed
//                 hello's key the way the server would (only meaningful with bit0 set)
//              3: advance the fake clock by len*10 ms (no bytes consumed), then ProcessPending() (what the
//                 probe timer / socket-readiness event triggers on the device)
//              4: CloseAudioChannel(len & 1) and reopen with the fixed hello
// Everything runs on one thread: the stub Mqtt::Publish hands the device's hello to the
// harness, which replies synchronously before OpenAudioChannel waits on its event group.
//
// Per-input state: a fresh MqttProtocol (and with it Mqtt, Udp, timers, PSA keys) per input;
// the fake clock and the stub Application queue are reset. Kept on purpose: PSA crypto's
// global init (psa_crypto_init is idempotent; every key is destroyed with its protocol).
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>

#include <psa/crypto.h>

#include "application.h"
#include "board.h"
#include "mqtt_protocol.h"

static const char kKeyHex[] = "00112233445566778899aabbccddeeff";
static const char kNonceHex[] = "01000000a1b2c3d40000000000000000";

static std::string FixedHello(bool probe) {
    std::string h = "{\"type\":\"hello\",\"transport\":\"udp\",\"session_id\":\"s1\",";
    if (probe) h += "\"features\":{\"udp_probe\":true},";
    h += "\"audio_params\":{\"format\":\"opus\",\"sample_rate\":24000,\"channels\":1,\"frame_duration\":60},";
    h += "\"udp\":{\"server\":\"127.0.0.1\",\"port\":8884,\"key\":\"";
    h += kKeyHex;
    h += "\",\"nonce\":\"";
    h += kNonceHex;
    h += "\"}}";
    return h;
}

static Mqtt* g_mqtt;
static std::weak_ptr<Udp> g_udp;
static std::string g_pending_hello;

static void Deliver(const std::string& payload) {
    if (g_mqtt && g_mqtt->on_message) {
        auto cb = g_mqtt->on_message;
        cb("devices/p2p/host-fuzz", payload);
    }
}

static void Pong() {
    auto udp = g_udp.lock();
    if (!udp || !udp->on_message || udp->last_sent.size() != 32 ||
        static_cast<uint8_t>(udp->last_sent[0]) != 0x02)
        return;
    uint8_t key[16];
    for (int i = 0; i < 16; ++i) {
        unsigned v;
        sscanf(kKeyHex + 2 * i, "%2x", &v);
        key[i] = static_cast<uint8_t>(v);
    }
    std::string pong = udp->last_sent;
    pong[0] = 0x03;
    psa_key_attributes_t attr = PSA_KEY_ATTRIBUTES_INIT;
    psa_set_key_type(&attr, PSA_KEY_TYPE_HMAC);
    psa_set_key_bits(&attr, 128);
    psa_set_key_usage_flags(&attr, PSA_KEY_USAGE_SIGN_MESSAGE);
    const auto alg = PSA_ALG_TRUNCATED_MAC(PSA_ALG_HMAC(PSA_ALG_SHA_256), 16);
    psa_set_key_algorithm(&attr, alg);
    psa_key_id_t id = PSA_KEY_ID_NULL;
    if (psa_import_key(&attr, key, sizeof key, &id) != PSA_SUCCESS) return;
    size_t len = 0;
    psa_mac_compute(id, alg, reinterpret_cast<const uint8_t*>(pong.data()), 16,
                    reinterpret_cast<uint8_t*>(&pong[16]), 16, &len);
    psa_destroy_key(id);
    auto cb = udp->on_message;
    cb(pong);
}

extern "C" int LLVMFuzzerInitialize(int*, char***) {
    psa_crypto_init();
    auto* net = Board::GetInstance().GetNetwork();
    net->on_create_mqtt = [](Mqtt* m) {
        g_mqtt = m;
        m->on_publish = [](const std::string& text) {
            // Play the server: answer the device's hello request on the same topic.
            if (!g_pending_hello.empty() && text.find("\"type\":\"hello\"") != std::string::npos) {
                std::string hello = std::move(g_pending_hello);
                g_pending_hello.clear();
                Deliver(hello);
            }
        };
    };
    net->on_create_udp = [](const std::shared_ptr<Udp>& u) { g_udp = u; };
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    if (size < 1) return -1;
    const uint8_t flags = data[0];
    size_t pos = 1;
    host_now_us = 1000000;
    g_mqtt = nullptr;
    g_udp.reset();
    g_pending_hello.clear();
    auto& app = Application::GetInstance();
    app.Reset();

    size_t len = 0;
    auto next = [&](uint8_t& tag, std::string& body) -> bool {
        if (pos >= size) return false;
        tag = data[pos++];
        len = 0;
        if (pos < size) len = data[pos++];
        if (pos < size) len |= static_cast<size_t>(data[pos++]) << 8;
        size_t n = (tag % 5 == 3) ? 0 : (len < size - pos ? len : size - pos);
        body.assign(reinterpret_cast<const char*>(data + pos), n);
        pos += n;
        body.shrink_to_fit();
        return true;
    };

    {
        auto protocol = std::make_unique<MqttProtocol>();
        protocol->OnIncomingJson([](const cJSON* root) {
            volatile bool b = cJSON_IsObject(root);
            (void)b;
        });
        protocol->OnIncomingAudio([](std::unique_ptr<AudioStreamPacket> p) {
            volatile uint8_t s = 0;
            for (auto c : p->payload) s ^= c;
            (void)s;
        });
        protocol->OnNetworkError([](const std::string&) {});
        protocol->Start();

        uint8_t tag;
        std::string body;
        if (flags & 1) {
            g_pending_hello = FixedHello(flags & 2);
        } else {
            if (!next(tag, body)) return -1;
            g_pending_hello = body.empty() ? std::string(" ") : body;
        }
        protocol->OpenAudioChannel();
        g_pending_hello.clear();
        app.Drain();

        while (next(tag, body)) {
            switch (tag % 5) {
            case 0:
                Deliver(body);
                break;
            case 1: {
                auto udp = g_udp.lock();
                if (udp && udp->on_message) {
                    auto cb = udp->on_message;
                    udp.reset();
                    std::unique_ptr<std::string> copy(new std::string(body));
                    cb(*copy);
                }
                break;
            }
            case 2:
                Pong();
                break;
            case 3:
                host_now_us += static_cast<int64_t>(len) * 10000;
                protocol->ProcessPending();
                break;
            case 4:
                protocol->CloseAudioChannel(body.size() & 1);
                g_pending_hello = FixedHello(flags & 2);
                protocol->OpenAudioChannel();
                g_pending_hello.clear();
                break;
            }
            app.Drain();
        }
        (void)protocol->IsAudioChannelOpened();
    }
    app.Reset();
    g_mqtt = nullptr;
    g_pending_hello.clear();
    return 0;
}
