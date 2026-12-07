#pragma once
#include <string>
// Host stand-in for NVS-backed settings: websocket/version comes from host_ws_version.
inline int host_ws_version = 1;
class Settings {
public:
    Settings(const std::string&, bool = false) {}
    std::string GetString(const std::string& key, const std::string& fallback = "") {
        if (key == "url") return "wss://host-fuzz.invalid/xiaozhi/v1/";
        if (key == "token") return "test-token";
        return fallback;
    }
    int GetInt(const std::string& key, int fallback = 0) { return key == "version" ? host_ws_version : fallback; }
};
