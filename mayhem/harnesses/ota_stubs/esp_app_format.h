#pragma once
#include <cstdint>
struct esp_app_desc_t { uint32_t magic_word; uint32_t secure_version; uint32_t reserv1[2];
    char version[32]; char project_name[32]; char time[16]; char date[16]; char idf_ver[32];
    uint8_t app_elf_sha256[32]; uint32_t reserv2[20]; };
struct esp_image_header_t { uint8_t bytes[24]; };
struct esp_image_segment_header_t { uint32_t load_addr; uint32_t data_len; };
// Firmware version the OTA response is compared against.
inline const esp_app_desc_t* esp_app_get_description() {
    static esp_app_desc_t desc = {0xABCD5432, 0, {}, "2.0.5", "xiaozhi", "", "", "", {}, {}};
    return &desc;
}
