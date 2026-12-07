// Known-answer tests for TextGlyphPayload::Parse (stub Assets: noto-sans-sc / 20 / 4 bpp).
#include <cstdio>
#include <string>
#include <vector>
#include <cJSON.h>
#include "protocols/text_glyph_payload.h"

bool TextGlyphStorageUsesPsram() { return false; }
static int passed, failed;
static void Check(bool ok, const char* name) {
    if (ok) { ++passed; std::printf("PASS %s\n", name); } else { ++failed; std::printf("FAIL %s\n", name); }
}
static bool Parse(const char* json, std::vector<TextGlyph>& glyphs, uint8_t& bpp) {
    cJSON* root = cJSON_Parse(json);
    bool ok = TextGlyphPayload::Parse(root, glyphs, bpp);
    cJSON_Delete(root);
    return ok;
}
int main() {
    std::vector<TextGlyph> g; uint8_t bpp = 0;
    bool ok = Parse(R"({"glyph_push":{"v":1,"bundle":"noto-sans-sc","size":20,"bpp":4,"glyphs":[)"
                    R"({"codepoint":20013,"adv_w":48,"box_w":3,"box_h":2,"ofs_x":1,"ofs_y":-2,"bitmap":"EjRW"}]}})", g, bpp);
    Check(ok && bpp == 4 && g.size() == 1 && g[0].codepoint == 20013 && g[0].adv_w == 48 && g[0].box_w == 3 &&
          g[0].ofs_y == -2 && g[0].bitmap.size() == 3 && g[0].bitmap[0] == 0x12 && g[0].bitmap[2] == 0x56, "glyph_decode");
    g.clear();
    Check(!Parse(R"({"glyph_push":{"v":1,"bundle":"other","size":20,"bpp":4,"glyphs":[]}})", g, bpp), "glyph_wrong_bundle");
    Check(!Parse(R"({"glyph_push":{"v":1,"bundle":"noto-sans-sc","size":20,"bpp":4,"glyphs":[)"
                 R"({"codepoint":65,"adv_w":48,"box_w":3,"box_h":2,"ofs_x":0,"ofs_y":0,"bitmap":"EjQ="}]}})", g, bpp), "glyph_short_bitmap");
    Check(Parse(R"({"type":"tts"})", g, bpp) && g.empty(), "glyph_absent_is_ok");
    std::printf("SUMMARY %d %d\n", passed, failed);
    return failed ? 1 : 0;
}
