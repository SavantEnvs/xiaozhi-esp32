// Fuzz WebsocketProtocol's handling of server frames (main/protocols/websocket_protocol.cc):
// the OnData callback OpenAudioChannel() installs, which parses text frames as JSON
// (server hello -> ParseServerHello, everything else -> on_incoming_json_) and binary
// frames as audio in protocol version 1/2/3 framing (BinaryProtocol2/3 headers).
//
// Input: byte 0 selects the protocol version the device is configured with (settings
// "websocket/version": 1, 2 or 3). The rest is a sequence of frames
//   [flags:1 (bit0 = binary)] [len:2, little-endian] [len bytes]
// delivered in order as soon as the device sends its client hello, exactly as a server
// would answer. Each frame is passed in its own exact-size heap buffer, so a read past the
// frame is a real out-of-bounds read. Ping frames go through OnPing + the app queue.
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

#include "application.h"
#include "board.h"
#include "settings.h"
#include "websocket_protocol.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    if (size < 1) return -1;
    host_ws_version = data[0] % 3 + 1;
    const uint8_t* p = data + 1;
    const uint8_t* end = data + size;

    WebsocketProtocol protocol;
    volatile size_t sink = 0;
    protocol.OnIncomingAudio([&](std::unique_ptr<AudioStreamPacket> packet) {
        size_t sum = packet->timestamp + packet->sample_rate;
        for (uint8_t b : packet->payload) sum += b;
        sink = sink + sum;
    });
    protocol.OnIncomingJson([&](const cJSON* root) {
        char* text = cJSON_PrintUnformatted(root);
        if (text) { sink = sink + strlen(text); cJSON_free(text); }
    });

    auto deliver = [&](WebSocket* ws) {
        while (end - p >= 3) {
            const uint8_t flags = p[0];
            size_t len = p[1] | (p[2] << 8);
            p += 3;
            if (len > static_cast<size_t>(end - p)) len = end - p;
            std::unique_ptr<char[]> frame(new char[len ? len : 1]);
            if (len) std::memcpy(frame.get(), p, len);
            p += len;
            if (flags & 2) {
                if (ws->on_ping) ws->on_ping(frame.get(), len);
            } else if (ws->on_data) {
                ws->on_data(frame.get(), len, flags & 1);
            }
        }
    };
    Board::GetInstance().GetNetwork()->on_create = [&](WebSocket* ws) {
        ws->on_text_sent = [&, ws](const std::string&) {
            ws->on_text_sent = nullptr;  // answer the client hello only
            deliver(ws);
        };
    };
    protocol.OpenAudioChannel();
    Application::GetInstance().Drain();
    protocol.CloseAudioChannel();
    Board::GetInstance().GetNetwork()->on_create = nullptr;
    return 0;
}
