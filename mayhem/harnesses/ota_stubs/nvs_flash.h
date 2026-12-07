#pragma once
// In-memory NVS for main/settings.cc, keyed by "<namespace>/<key>"; the harness clears it per input.
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include "esp_err.h"
using nvs_handle_t = uint32_t;
enum nvs_open_mode_t { NVS_READONLY, NVS_READWRITE };
inline std::map<std::string, std::string> host_nvs;
inline std::map<nvs_handle_t, std::string> host_nvs_ns;
inline std::string host_nvs_key(nvs_handle_t h, const char* k) { return host_nvs_ns[h] + "/" + k; }
inline esp_err_t nvs_open(const char* ns, nvs_open_mode_t, nvs_handle_t* h) {
    static nvs_handle_t next = 0;
    nvs_handle_t id = ++next ? next : ++next;
    host_nvs_ns[id] = ns; *h = id; return ESP_OK;
}
inline void nvs_close(nvs_handle_t h) { host_nvs_ns.erase(h); }
inline esp_err_t nvs_commit(nvs_handle_t) { return ESP_OK; }
inline esp_err_t nvs_get_str(nvs_handle_t h, const char* key, char* out, size_t* len) {
    auto it = host_nvs.find(host_nvs_key(h, key));
    if (it == host_nvs.end()) return ESP_ERR_NVS_NOT_FOUND;
    if (!out) { *len = it->second.size() + 1; return ESP_OK; }
    if (*len < it->second.size() + 1) return ESP_ERR_INVALID_ARG;
    std::memcpy(out, it->second.c_str(), it->second.size() + 1);
    *len = it->second.size() + 1; return ESP_OK;
}
inline esp_err_t nvs_set_str(nvs_handle_t h, const char* key, const char* v) { host_nvs[host_nvs_key(h, key)] = v; return ESP_OK; }
template <typename T> inline esp_err_t host_nvs_get_num(nvs_handle_t h, const char* key, T* out) {
    auto it = host_nvs.find(host_nvs_key(h, key));
    if (it == host_nvs.end()) return ESP_ERR_NVS_NOT_FOUND;
    *out = static_cast<T>(std::strtoll(it->second.c_str(), nullptr, 10)); return ESP_OK;
}
inline esp_err_t nvs_get_i32(nvs_handle_t h, const char* k, int32_t* o) { return host_nvs_get_num(h, k, o); }
inline esp_err_t nvs_get_u8(nvs_handle_t h, const char* k, uint8_t* o) { return host_nvs_get_num(h, k, o); }
inline esp_err_t nvs_set_i32(nvs_handle_t h, const char* k, int32_t v) { host_nvs[host_nvs_key(h, k)] = std::to_string(v); return ESP_OK; }
inline esp_err_t nvs_set_u8(nvs_handle_t h, const char* k, uint8_t v) { host_nvs[host_nvs_key(h, k)] = std::to_string(v); return ESP_OK; }
inline esp_err_t nvs_erase_key(nvs_handle_t h, const char* k) { host_nvs.erase(host_nvs_key(h, k)); return ESP_OK; }
inline esp_err_t nvs_erase_all(nvs_handle_t h) {
    std::string p = host_nvs_ns[h] + "/";
    for (auto it = host_nvs.begin(); it != host_nvs.end();) it = it->first.rfind(p, 0) == 0 ? host_nvs.erase(it) : std::next(it);
    return ESP_OK;
}
