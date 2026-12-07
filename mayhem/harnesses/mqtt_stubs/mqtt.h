// Host stand-in for the esp-ml307 Mqtt client. Publish() hands the text to the harness
// (on_publish), which plays the server: it can answer the hello synchronously.
#pragma once
#include <expected>
#include <functional>
#include <string>
struct MqttError { std::string ToString() const { return "host-fuzz"; } };
class Mqtt {
public:
    std::function<void(const std::string&, const std::string&)> on_message;
    std::function<void()> on_connected, on_disconnected;
    std::function<void(const std::string&)> on_publish;  // set by the harness
    bool connected = false;
    void SetKeepAlive(int) {}
    void OnConnected(std::function<void()> cb) { on_connected = std::move(cb); }
    void OnDisconnected(std::function<void()> cb) { on_disconnected = std::move(cb); }
    void OnMessage(std::function<void(const std::string&, const std::string&)> cb) { on_message = std::move(cb); }
    std::expected<void, MqttError> Connect(const std::string&, int, const std::string&,
                                           const std::string&, const std::string&) {
        connected = true;
        return {};
    }
    bool IsConnected() const { return connected; }
    bool Publish(const std::string&, const std::string& payload, int = 0) {
        auto cb = on_publish;  // the callback may replace on_publish
        if (cb) cb(payload);
        return true;
    }
};
