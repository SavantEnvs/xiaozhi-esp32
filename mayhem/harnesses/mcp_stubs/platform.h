// Host stand-ins for the ESP-IDF application/settings layer, so the MCP server
// (main/mcp_server.cc, main/mcp_tools.cc, press_to_talk_mcp_tool.cc) compiles off-device.
// Lifted from upstream's scripts/tests/test_mcp_server.py, with every abort() replaced by
// a benign result so a fuzzed tool call never trips a harness-made crash.
#pragma once
#define _APPLICATION_H_
#define SETTINGS_H
#define BOARD_NAME "host-fuzz"
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <utility>
#include <vector>
class Application {
public:
    std::vector<std::function<void()>> pending;
    std::string last_message;
    static Application& GetInstance() {
        static Application app;
        return app;
    }
    void Schedule(std::function<void()> fn) { pending.push_back(std::move(fn)); }
    void Drain() {
        while (!pending.empty()) {
            auto tasks = std::move(pending);
            pending.clear();
            for (auto& task : tasks) task();
        }
    }
    void SendMcpMessage(const std::string& payload) { last_message = payload; }
    void Reboot() {}
    bool UpgradeFirmware(const std::string&) { return false; }
};
class Settings {
public:
    Settings(const std::string&, bool = false) {}
    int GetInt(const std::string&, int fallback) { return fallback; }
    bool GetBool(const std::string&, bool fallback) { return fallback; }
    std::string GetString(const std::string&, const std::string& fallback) { return fallback; }
    void SetInt(const std::string&, int) {}
    void SetBool(const std::string&, bool) {}
    void SetString(const std::string&, const std::string&) {}
    void EraseKey(const std::string&) {}
};
inline void vTaskDelay(int) {}
#define pdMS_TO_TICKS(value) (value)
