#pragma once
// Host stand-in for Assets: a font bundle that accepts server glyph pushes
// (bundle "noto-sans-sc", 20 px, 4 bpp), as a device with a glyph-push font advertises.
#include <string>
struct TextFontCapability {
    bool glyph_push = false;
    std::string bundle, charset;
    int size = 0, bpp = 0;
};
class Assets {
public:
    static Assets& GetInstance() { static Assets a; return a; }
    TextFontCapability text_font_capability() const { return {true, "noto-sans-sc", "gb2312", 20, 4}; }
};
