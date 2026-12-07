#pragma once
#include <functional>
#include <memory>
#include <string>
#include "web_socket.h"
class NetworkInterface {
public:
    // The harness sets this to observe the WebSocket the protocol creates.
    std::function<void(WebSocket*)> on_create;
    std::unique_ptr<WebSocket> CreateWebSocket(int) {
        auto ws = std::make_unique<WebSocket>();
        if (on_create) on_create(ws.get());
        return ws;
    }
};
class Board {
public:
    static Board& GetInstance() { static Board board; return board; }
    NetworkInterface* GetNetwork() { static NetworkInterface network; return &network; }
    std::string GetUuid() { return "00000000-0000-0000-0000-000000000000"; }
};
