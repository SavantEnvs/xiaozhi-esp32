#pragma once
#include "host_state.h"
using lv_color_t = int;
struct lv_img_dsc_t {};
struct lv_font_fmt_txt_dsc_t { uint8_t bpp = 4; };
struct lv_font_t { const lv_font_t* fallback = nullptr; void* dsc = nullptr; };
inline bool lv_is_initialized() { return lvgl_ready; }
inline void lv_init() { lvgl_ready = true; }
