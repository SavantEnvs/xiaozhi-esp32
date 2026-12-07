#pragma once
#include "host_state.h"
using esp_err_t = int;
using esp_partition_mmap_handle_t = uint32_t;
constexpr int ESP_OK = 0, ESP_FAIL = -1, ESP_PARTITION_TYPE_ANY = 0;
constexpr int ESP_PARTITION_SUBTYPE_ANY = 0, ESP_PARTITION_MMAP_DATA = 0;
struct esp_partition_t { uint32_t size = 65536; };
inline const char* esp_err_to_name(int) { return "host error"; }
inline const esp_partition_t* esp_partition_find_first(int, int, const char*) {
    static esp_partition_t partition;
    return &partition;
}
inline bool host_partition_range(size_t offset, size_t size) {
    return offset <= partition_data.size() && size <= partition_data.size() - offset;
}
inline int esp_partition_read(const esp_partition_t*, size_t offset, void* data, size_t size) {
    if (!host_partition_range(offset, size)) return ESP_FAIL;
    std::memcpy(data, partition_data.data() + offset, size);
    return ESP_OK;
}
inline int esp_partition_mmap(const esp_partition_t*, size_t offset, size_t size, int,
                              const void** data, esp_partition_mmap_handle_t* handle) {
    if (!host_partition_range(offset, size)) return ESP_FAIL;
    *data = partition_data.data() + offset;
    *handle = 1;
    return ESP_OK;
}
inline void esp_partition_munmap(esp_partition_mmap_handle_t) {}
inline size_t esp_partition_get_main_flash_sector_size() { return 4096; }
inline int esp_partition_erase_range(const esp_partition_t*, size_t offset, size_t size) {
    if (!host_partition_range(offset, size)) return ESP_FAIL;
    std::memset(partition_data.data() + offset, 0xff, size);
    return ESP_OK;
}
inline int esp_partition_write(const esp_partition_t*, size_t offset, const void* data, size_t size) {
    if (!host_partition_range(offset, size)) return ESP_FAIL;
    std::memcpy(partition_data.data() + offset, data, size);
    return ESP_OK;
}
