#pragma once
using esp_err_t = int;
constexpr esp_err_t ESP_OK = 0, ESP_FAIL = -1, ESP_ERR_INVALID_ARG = 0x102, ESP_ERR_TIMEOUT = 0x107,
                    ESP_ERR_NVS_NOT_FOUND = 0x1102, ESP_ERR_OTA_VALIDATE_FAILED = 0x1503;
inline const char* esp_err_to_name(esp_err_t) { return "host-fuzz"; }
#include <cstdlib>
// As on device: a failed ESP_ERROR_CHECK aborts.
#define ESP_ERROR_CHECK(x) do { if ((x) != ESP_OK) std::abort(); } while (0)
