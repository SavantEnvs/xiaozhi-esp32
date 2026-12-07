// Host stand-in for esp_timer: timers never fire on their own (single-threaded harness);
// time is a fake monotonic clock the harness controls (host_now_us), reset per input.
#pragma once
#include <cstdint>
#include "esp_err.h"
inline int64_t host_now_us = 0;
typedef void (*esp_timer_cb_t)(void*);
struct esp_timer_create_args_t {
    esp_timer_cb_t callback = nullptr;
    void* arg = nullptr;
    int dispatch_method = 0;
    const char* name = nullptr;
    bool skip_unhandled_events = false;
};
struct HostTimer { esp_timer_cb_t cb; void* arg; bool armed; int64_t due; };
typedef HostTimer* esp_timer_handle_t;
inline esp_err_t esp_timer_create(const esp_timer_create_args_t* a, esp_timer_handle_t* out) {
    *out = new HostTimer{a->callback, a->arg, false, 0};
    return ESP_OK;
}
inline esp_err_t esp_timer_start_once(esp_timer_handle_t t, uint64_t us) {
    if (!t) return ESP_FAIL;
    t->armed = true; t->due = host_now_us + (int64_t)us;
    return ESP_OK;
}
inline esp_err_t esp_timer_stop(esp_timer_handle_t t) { if (t) t->armed = false; return ESP_OK; }
inline esp_err_t esp_timer_delete(esp_timer_handle_t t) { delete t; return ESP_OK; }
inline int64_t esp_timer_get_time() { return host_now_us; }
