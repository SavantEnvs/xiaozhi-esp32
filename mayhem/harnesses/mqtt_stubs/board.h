// Host stand-in for Board/NetworkInterface: creates the stub Mqtt/Udp and lets the harness
// observe each one the protocol creates.
#pragma once
#include <functional>
#include <memory>
#include <string>
#include "mqtt.h"
#include "udp.h"
class NetworkInterface {
public:
    std::function<void(Mqtt*)> on_create_mqtt;
    std::function<void(const std::shared_ptr<Udp>&)> on_create_udp;
    std::unique_ptr<Mqtt> CreateMqtt(int) {
        auto m = std::make_unique<Mqtt>();
        if (on_create_mqtt) on_create_mqtt(m.get());
        return m;
    }
    std::shared_ptr<Udp> CreateUdp(int) {
        auto u = std::make_shared<Udp>();
        if (on_create_udp) on_create_udp(u);
        return u;
    }
};
class Board {
public:
    static Board& GetInstance() { static Board board; return board; }
    NetworkInterface* GetNetwork() { static NetworkInterface network; return &network; }
    std::string GetBoardType() { return "ml307"; }  // not "wifi": no DNS lookup on host
};
