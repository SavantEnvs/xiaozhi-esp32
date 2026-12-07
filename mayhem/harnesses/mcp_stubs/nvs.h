#pragma once
#include <map>
#include <string>
#include <cstring>
#include "esp_err.h"
using nvs_handle_t = unsigned;
constexpr int NVS_READONLY = 0, NVS_READWRITE = 1;
// In-memory NVS; the harness clears it before every input.
inline std::map<std::string, std::string> host_nvs;
inline int nvs_open(const char*, int, nvs_handle_t* nvs) { *nvs = 1; return ESP_OK; }
inline int nvs_get_str(nvs_handle_t, const char* key, char* buffer, size_t* size) {
    auto it = host_nvs.find(key);
    if (it == host_nvs.end()) return ESP_ERR_NVS_NOT_FOUND;
    if (!buffer) { *size = it->second.size() + 1; return ESP_OK; }
    if (it->second.size() >= *size) return ESP_ERR_INVALID_ARG;
    std::memcpy(buffer, it->second.c_str(), it->second.size() + 1);
    *size = it->second.size() + 1;
    return ESP_OK;
}
inline void nvs_close(nvs_handle_t) {}
inline int nvs_set_str(nvs_handle_t, const char* key, const char* value) { host_nvs[key] = value; return ESP_OK; }
inline int nvs_erase_key(nvs_handle_t, const char* key) { host_nvs.erase(key); return ESP_OK; }
inline int nvs_commit(nvs_handle_t) { return ESP_OK; }
