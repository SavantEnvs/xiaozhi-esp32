#pragma once
#include <cstdint>
#include <cstdlib>
#define MALLOC_CAP_INTERNAL (1 << 11)
#define MALLOC_CAP_8BIT (1 << 2)
#define MALLOC_CAP_SPIRAM (1 << 10)
inline void* heap_caps_malloc(size_t n, uint32_t) { return std::malloc(n); }
inline void heap_caps_free(void* p) { std::free(p); }
