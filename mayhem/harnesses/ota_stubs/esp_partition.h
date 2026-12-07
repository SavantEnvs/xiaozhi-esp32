#pragma once
#include <cstdint>
struct esp_partition_t { uint32_t address; uint32_t size; char label[17]; };
