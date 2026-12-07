#pragma once
#include <functional>
#include <utility>
#include <vector>
#define OPUS_FRAME_DURATION_MS 60
class Application {
public:
    std::vector<std::function<void()>> pending;
    static Application& GetInstance() { static Application app; return app; }
    void Schedule(std::function<void()> fn) { pending.push_back(std::move(fn)); }
    void Drain() {
        while (!pending.empty()) {
            auto tasks = std::move(pending);
            pending.clear();
            for (auto& t : tasks) t();
        }
    }
};
