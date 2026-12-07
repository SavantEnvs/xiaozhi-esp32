#pragma once
#include <string>
struct TextFontCapability {
    bool glyph_push = false;
    std::string bundle, charset;
    int size = 0, bpp = 0;
};
class Assets {
public:
    static Assets& GetInstance() { static Assets a; return a; }
    TextFontCapability text_font_capability() const { return {}; }
};
