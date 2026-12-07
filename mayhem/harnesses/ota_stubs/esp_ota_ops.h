#pragma once
// Host stand-ins: no flash. Every OTA write fails, so Upgrade() never "succeeds" off-device.
#include <cstddef>
#include <cstdint>
#include "esp_app_format.h"
#include "esp_err.h"
#include "esp_partition.h"
using esp_ota_handle_t = uint32_t;
enum esp_ota_img_states_t { ESP_OTA_IMG_NEW, ESP_OTA_IMG_PENDING_VERIFY, ESP_OTA_IMG_VALID };
#define OTA_WITH_SEQUENTIAL_WRITES 0xfffffffe
inline const esp_partition_t* esp_ota_get_running_partition() { static esp_partition_t p{0, 0, "factory"}; return &p; }
inline const esp_partition_t* esp_ota_get_next_update_partition(const esp_partition_t*) { return nullptr; }
inline esp_err_t esp_ota_get_state_partition(const esp_partition_t*, esp_ota_img_states_t*) { return ESP_FAIL; }
inline esp_err_t esp_ota_mark_app_valid_cancel_rollback() { return ESP_OK; }
inline esp_err_t esp_ota_begin(const esp_partition_t*, size_t, esp_ota_handle_t*) { return ESP_FAIL; }
inline esp_err_t esp_ota_write(esp_ota_handle_t, const void*, size_t) { return ESP_FAIL; }
inline esp_err_t esp_ota_end(esp_ota_handle_t) { return ESP_FAIL; }
inline esp_err_t esp_ota_abort(esp_ota_handle_t) { return ESP_OK; }
inline esp_err_t esp_ota_set_boot_partition(const esp_partition_t*) { return ESP_FAIL; }
inline int64_t esp_timer_get_time() { return 0; }
