// Host stand-ins for main/assets.cc, lifted from upstream's scripts/tests/test_assets.py
// (aborts/asserts on unexpected input replaced by harmless results, flash write/erase backed
// by partition_data so Assets::Download can run).
#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
inline std::vector<uint8_t> partition_data;
inline bool lvgl_ready = true, gui_available = true;
inline const uint8_t* http_body = nullptr;
inline size_t http_body_size = 0, http_body_pos = 0;
