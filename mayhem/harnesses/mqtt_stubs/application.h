// Host stand-in for Application: scheduled work is queued and run by the harness (Drain).
#pragma once
#include <functional>
#include <utility>
#include <vector>
#define OPUS_FRAME_DURATION_MS 60
enum DeviceState { kDeviceStateUnknown, kDeviceStateIdle };
class Application {
public:
    std::vector<std::function<void()>> pending;
    int protocol_pending = 0;
    static Application& GetInstance() { static Application app; return app; }
    DeviceState GetDeviceState() const { return kDeviceStateIdle; }
    void Schedule(std::function<void()> fn) { pending.push_back(std::move(fn)); }
    void NotifyProtocolPending() { ++protocol_pending; }
    void Drain() {
        while (!pending.empty()) {
            auto tasks = std::move(pending);
            pending.clear();
            for (auto& t : tasks) t();
        }
    }
    void Reset() { pending.clear(); protocol_pending = 0; }
};
