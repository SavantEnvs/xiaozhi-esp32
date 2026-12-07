#pragma once
#include "lvgl.h"
// cbin_font is the LVGL font component (not in this repo); creation is stubbed.
inline lv_font_t* cbin_font_create(uint8_t*) {
    static lv_font_fmt_txt_dsc_t descriptor;
    return new lv_font_t{nullptr, &descriptor};
}
inline void cbin_font_delete(lv_font_t* font) { delete font; }
