// Host stand-in for NVS-backed settings: a fixed MQTT configuration.
#pragma once
#include <string>
class Settings {
public:
    Settings(const std::string&, bool = false) {}
    std::string GetString(const std::string& key, const std::string& fallback = "") {
        if (key == "endpoint") return "mqtt.host-fuzz.invalid:8883";
        if (key == "client_id") return "host-fuzz-client";
        if (key == "username") return "user";
        if (key == "password") return "pass";
        if (key == "publish_topic") return "device-server";
        return fallback;
    }
    int GetInt(const std::string&, int fallback = 0) { return fallback; }
};
