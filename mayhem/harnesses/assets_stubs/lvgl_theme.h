#pragma once
#include "display.h"
#include "lvgl_font.h"
class LvglTheme : public Theme {
public:
    using Theme::Theme;
    static lv_color_t ParseColor(const std::string& s) { return (int)s.size(); }
    void set_emoji_collection(std::shared_ptr<EmojiCollection>) {}
    void set_text_color(lv_color_t) {}
    void set_background_color(lv_color_t) {}
    void set_chat_background_color(lv_color_t) {}
    void set_background_image(std::shared_ptr<LvglImage>) {}
};
class LvglThemeManager {
public:
    static LvglThemeManager& GetInstance() { static LvglThemeManager manager; return manager; }
    LvglTheme* GetTheme(const std::string& name) {
        if (!gui_available) return nullptr;
        static LvglTheme light("light"), dark("dark");
        return name == "dark" ? &dark : &light;
    }
};
