// Fuzz the web-search response path of the MCP search tools (main/web_search_format.h):
// the HTTP body is streamed through ReadJsonClipped (string clipping on UTF-8 / escape /
// surrogate boundaries), then parsed and formatted by FormatWebSearchResults (Tavily) or
// FormatFirecrawlSearchResults. Byte 0 picks the formatter and the HTTP read chunk size,
// byte 1 the per-string clip budget; the rest is the response body.
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <expected>
#include <string>

#include "cJSON.h"
#include "web_search_format.h"

namespace {
struct FuzzError { std::string ToString() const { return "read error"; } };
struct FuzzHttp {
    const uint8_t* data;
    size_t size;
    size_t chunk;
    size_t offset = 0;
    std::expected<int, FuzzError> Read(char* buffer, size_t buffer_size) {
        size_t n = size - offset;
        if (n > chunk) n = chunk;
        if (n > buffer_size) n = buffer_size;
        std::memcpy(buffer, data + offset, n);
        offset += n;
        return static_cast<int>(n);
    }
};
}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    if (size < 2) return -1;
    const bool firecrawl = data[0] & 1;
    const size_t chunk = ((data[0] >> 1) % 64) * 16 + 1;
    const size_t clip = data[1] == 0 ? kMaxWebSearchStringBytes : data[1];
    FuzzHttp http{data + 2, size - 2, chunk};
    auto body = ReadJsonClipped(http, kMaxWebSearchResponseBytes, clip);
    if (!body) return 0;
    auto out = firecrawl ? FormatFirecrawlSearchResults(*body, "query")
                         : FormatWebSearchResults(*body, "query");
    volatile size_t n = out ? out->size() : out.error().size();
    (void)n;
    return 0;
}
