// Host stand-in for the esp-ml307 Udp socket. Sent datagrams are recorded for the harness.
#pragma once
#include <expected>
#include <functional>
#include <string>
struct UdpError { std::string ToString() const { return "host-fuzz"; } };
class Udp {
public:
    std::function<void(const std::string&)> on_message;
    std::string last_sent;
    void OnMessage(std::function<void(const std::string&)> cb) { on_message = std::move(cb); }
    std::expected<void, UdpError> Connect(const std::string&, int) { return {}; }
    int Send(const std::string& data) { last_sent = data; return (int)data.size(); }
};
