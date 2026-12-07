#pragma once
#include <cstdlib>
#define MALLOC_CAP_INTERNAL 0
inline void* heap_caps_malloc(size_t n, int) { return std::malloc(n); }
inline void heap_caps_free(void* p) { std::free(p); }
