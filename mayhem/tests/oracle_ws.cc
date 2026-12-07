// Known-answer tests for WebsocketProtocol's server-frame handling (same stubs as the
// websocket-protocol fuzz target). Prints PASS/FAIL lines like oracle.cc.
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "application.h"
#include "board.h"
#include "settings.h"
#include "websocket_protocol.h"

static int passed, failed;
static void Check(bool ok, const char* name, const std::string& detail = "") {
    if (ok) { ++passed; std::printf("PASS %s\n", name); }
    else { ++failed; std::printf("FAIL %s %s\n", name, detail.c_str()); }
}

struct Frame { std::string bytes; bool binary; };
struct Run {
    bool opened = false;
    std::vector<std::vector<uint8_t>> audio;
    std::vector<uint32_t> timestamps;
    std::vector<std::string> json;
    std::string hello_sent;
    int rate = 0, frame = 0;
    std::string session;
};
static Run Session(int version, const std::vector<Frame>& frames) {
    Run r;
    host_ws_version = version;
    WebsocketProtocol protocol;
    protocol.OnIncomingAudio([&](std::unique_ptr<AudioStreamPacket> p) {
        r.audio.push_back(p->payload); r.timestamps.push_back(p->timestamp); });
    protocol.OnIncomingJson([&](const cJSON* root) {
        char* t = cJSON_PrintUnformatted(root); r.json.push_back(t); cJSON_free(t); });
    Board::GetInstance().GetNetwork()->on_create = [&](WebSocket* ws) {
        ws->on_text_sent = [&, ws](const std::string& text) {
            ws->on_text_sent = nullptr;
            r.hello_sent = text;
            for (auto& f : frames) {
                std::vector<char> buf(f.bytes.begin(), f.bytes.end());
                ws->on_data(buf.data(), buf.size(), f.binary);
            }
        };
    };
    r.opened = protocol.OpenAudioChannel();
    r.rate = protocol.server_sample_rate();
    r.frame = protocol.server_frame_duration();
    r.session = protocol.session_id();
    protocol.CloseAudioChannel();
    Board::GetInstance().GetNetwork()->on_create = nullptr;
    return r;
}

int main() {
    const std::string hello =
        R"({"type":"hello","transport":"websocket","session_id":"s-1","audio_params":{"sample_rate":16000,"frame_duration":20}})";
    auto r = Session(1, {{hello, false}, {R"({"type":"tts","state":"start"})", false}, {std::string("\xf8\x01\x02", 3), true}});
    Check(r.opened && r.session == "s-1" && r.rate == 16000 && r.frame == 20, "ws_server_hello",
          r.session + " " + std::to_string(r.rate));
    Check(r.hello_sent.find("\"transport\":\"websocket\"") != std::string::npos &&
          r.hello_sent.find("\"version\":1") != std::string::npos, "ws_client_hello", r.hello_sent);
    Check(r.json.size() == 1 && r.json[0] == R"({"type":"tts","state":"start"})", "ws_incoming_json");
    Check(r.audio.size() == 1 && r.audio[0] == std::vector<uint8_t>{0xf8, 1, 2}, "ws_v1_audio");

    auto bad = Session(1, {{R"({"type":"hello","transport":42})", false}});
    Check(!bad.opened && bad.session.empty(), "ws_hello_non_string_transport");
    auto udp = Session(1, {{R"({"type":"hello","transport":"udp","session_id":"x"})", false}});
    Check(!udp.opened && udp.session.empty(), "ws_hello_wrong_transport");

    std::string bp2("\x00\x02\x00\x00\x00\x00\x00\x00\x00\x00\x04\xd2\x00\x00\x00\x02\xaa\xbb", 18);
    auto v2 = Session(2, {{hello, false}, {bp2, true}});
    Check(v2.audio.size() == 1 && v2.timestamps[0] == 1234 && v2.audio[0] == std::vector<uint8_t>{0xaa, 0xbb}, "ws_v2_audio");
    std::string bp3("\x00\x00\x00\x03\x01\x02\x03", 7);
    auto v3 = Session(3, {{hello, false}, {bp3, true}});
    Check(v3.audio.size() == 1 && v3.audio[0] == std::vector<uint8_t>{1, 2, 3}, "ws_v3_audio");

    std::printf("SUMMARY %d %d\n", passed, failed);
    return failed ? 1 : 0;
}
