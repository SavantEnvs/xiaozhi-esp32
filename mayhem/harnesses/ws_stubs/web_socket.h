// Host stand-in for the esp-ml307 WebSocket transport used by WebsocketProtocol.
// The fuzz harness drives the callbacks the protocol installs (OnData etc.).
#pragma once
#include <cstddef>
#include <expected>
#include <functional>
#include <string>
struct WebSocketError { std::string ToString() const { return "host-fuzz"; } };
class WebSocket {
public:
    std::function<void(const char*, size_t, bool)> on_data;
    std::function<void(const char*, size_t)> on_ping;
    std::function<void()> on_disconnected;
    std::function<void(const std::string&)> on_text_sent;  // set by the harness
    bool connected = false;
    void SetHeader(const char*, const char*) {}
    void OnData(std::function<void(const char*, size_t, bool)> cb) { on_data = std::move(cb); }
    void OnPing(std::function<void(const char*, size_t)> cb) { on_ping = std::move(cb); }
    void OnDisconnected(std::function<void()> cb) { on_disconnected = std::move(cb); }
    std::expected<void, WebSocketError> Connect(const char*) { connected = true; return {}; }
    bool IsConnected() const { return connected; }
    bool Send(const std::string& text) {
        auto cb = on_text_sent;  // the callback may clear on_text_sent
        if (cb) cb(text);
        return true;
    }
    bool Send(const void*, size_t, bool) { return true; }
    bool SendPong(const char*, size_t) { return true; }
};
