// Fuzz TextGlyphPayload::Parse (main/protocols/text_glyph_payload.cc): server-pushed font
// glyphs (field range checks, bitmap size accounting, base64 decode via mbedTLS). The
// input is the server's JSON message, parsed with cJSON as the protocol layer does before
// application.cc hands the root to Parse(). The stub Assets advertises glyph push for
// bundle "noto-sans-sc", size 20, bpp 4 (the seeds use the same values).
#include <cstddef>
#include <cstdint>
#include <vector>

#include <cJSON.h>
#include "protocols/text_glyph_payload.h"

bool TextGlyphStorageUsesPsram() { return false; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    cJSON* root = cJSON_ParseWithLength(reinterpret_cast<const char*>(data), size);
    if (!root) return 0;
    std::vector<TextGlyph> glyphs;
    uint8_t bpp = 0;
    if (TextGlyphPayload::Parse(root, glyphs, bpp)) {
        volatile uint32_t sum = bpp;
        for (const auto& g : glyphs) {
            uint32_t s = g.codepoint + g.adv_w + g.box_w + g.box_h + g.ofs_x + g.ofs_y;
            for (uint8_t b : g.bitmap) s += b;
            sum = sum + s;
        }
    }
    cJSON_Delete(root);
    return 0;
}
