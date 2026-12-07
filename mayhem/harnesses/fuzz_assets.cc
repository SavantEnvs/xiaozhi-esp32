// Fuzz the downloaded assets.bin partition image (main/assets.cc), the way the device
// takes it in (application.cc): Assets::Download(url) streams the HTTP body into the
// "assets" partition and re-runs InitializePartition() (12-byte header, checksum, mmap'd
// asset table), then Assets::Apply() parses index.json from the image and loads the
// srmodels, text font (main/display/lvgl_display/lvgl_font.cc), emoji collection and
// skins it names. The fuzz input is the HTTP body (the whole assets.bin).
//
// The host stand-ins (mayhem/harnesses/assets_stubs) are upstream's own from
// scripts/tests/test_assets.py, with flash erase/write backed by an in-memory 64 KiB
// partition. Built with -funsigned-char like that test, to match the firmware's checksum.
// The checksum is NOT recomputed: an image whose checksum is wrong is rejected by the code.
//
// Per-input reset: the partition is erased (0xff), and the Assets singleton is destroyed and
// re-constructed in place, so its strategy, asset table, font/emoji/skin state and text-font
// capability start fresh. Assets' constructor is private; `private` is re-defined to `public`
// for that one include so the harness can re-run it (no layout change).
// Kept on purpose: the display/theme stand-ins, which hold no per-input state.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <new>
#include <string>

// Everything assets.h includes, first, so the redefinition below only reaches class Assets.
#include <cJSON.h>
#include <esp_partition.h>
#include <model_path.h>
#include <spi_flash_mmap.h>
#define private public
#include "assets.h"
#undef private
#include "board.h"
#include "lvgl_theme.h"

// Keep the actual Display/NoDisplay interfaces; replace their platform side effects
// (as scripts/tests/test_assets.py does).
Display::Display() = default;
Display::~Display() = default;
void Display::SetStatus(const char*) {}
void Display::ShowNotification(const char*, int) {}
void Display::ShowNotification(const std::string&, int) {}
bool Display::SetEmotion(const char*) { return false; }
void Display::SetChatMessage(const char*, const char*) {}
void Display::ClearChatMessages() {}
void Display::SetTheme(Theme*) {}
void Display::UpdateStatusBar(bool) {}
void Display::SetPowerSaveMode(bool) {}
void Display::SetPreviewImage(std::unique_ptr<LvglImage>) {}
void EmojiCollection::AddEmoji(const std::string&, LvglImage* image) { delete image; }
const LvglImage* EmojiCollection::GetEmojiImage(const char*) { return nullptr; }
EmojiCollection::~EmojiCollection() = default;
LvglRawImage::LvglRawImage(void* data, size_t size) {
    // Like the real constructor (lvgl_image.cc), only record the pointer and
    // size in a descriptor; reading the bytes is LVGL's job, not the parser's.
    (void)data;
    (void)size;
}
bool LvglRawImage::IsGif() const { return false; }
LvglCBinImage::LvglCBinImage(void*) {}
LvglCBinImage::~LvglCBinImage() = default;

class GuiDisplay : public Display {
public:
    bool SupportsGuiOperations() const override { return true; }
    bool SetTextFont(std::shared_ptr<LvglFont> font) override { return font->font() != nullptr; }
    void SetEmojiCollection(std::shared_ptr<EmojiCollection>) override {}
    Theme* GetTheme() override { return LvglThemeManager::GetInstance().GetTheme("dark"); }
    void SetTheme(Theme*) override {}
    void SetHideSubtitle(bool) override {}
protected:
    bool Lock(int) override { return true; }
    void Unlock() override {}
};

static GuiDisplay gui;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    partition_data.assign(65536, 0xff);
    lvgl_ready = true;
    gui_available = true;
    Board::GetInstance().display = &gui;
    http_body = data;
    http_body_size = size;
    http_body_pos = 0;

    Assets& assets = Assets::GetInstance();
    assets.~Assets();
    new (&assets) Assets();  // InitializePartition() on the erased partition: no assets

    if (assets.Download("http://assets.example/assets.bin", nullptr)) {
        assets.Apply(true);
    }
    return 0;
}
