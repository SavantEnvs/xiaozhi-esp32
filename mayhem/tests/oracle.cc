// Functional known-answer tests for the parsers the fuzz targets exercise, built with
// normal flags by build.sh and run by mayhem/test.sh. Each check prints "PASS <name>" or
// "FAIL <name>"; the last line is "SUMMARY <passed> <failed>". Cases follow upstream's
// host tests in scripts/tests/ (test_mcp_server.py, test_ogg_demuxer.py,
// test_gif_open.py, test_web_search_format.py).
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "board.h"
#include "gifdec.h"
#include "mcp_server.h"
#include "mcp_tools.h"
#include "ogg_demuxer.h"
#include "press_to_talk_mcp_tool.h"
#include "web_search_format.h"

static int passed, failed;
static void Check(bool ok, const char* name, const std::string& detail = "") {
    if (ok) { ++passed; std::printf("PASS %s\n", name); }
    else { ++failed; std::printf("FAIL %s %s\n", name, detail.c_str()); }
}

// ---- lv_fs / allocator for gifdec, over a file on disk ----
extern "C" {
void* lv_malloc(size_t n) { return std::malloc(n); }
void* lv_realloc(void* p, size_t n) { return std::realloc(p, n); }
void lv_free(void* p) { std::free(p); }
int lv_fs_open(lv_fs_file_t* fd, const char* name, int) { fd->file = std::fopen(name, "rb"); return fd->file ? 0 : -1; }
int lv_fs_close(lv_fs_file_t* fd) { return std::fclose(fd->file); }
int lv_fs_read(lv_fs_file_t* fd, void* dst, uint32_t n, uint32_t* r) {
    size_t got = std::fread(dst, 1, n, fd->file); if (r) *r = got; return got == n ? 0 : -1; }
int lv_fs_seek(lv_fs_file_t* fd, uint32_t pos, int mode) { return std::fseek(fd->file, pos, mode); }
int lv_fs_tell(lv_fs_file_t* fd, uint32_t* pos) { *pos = std::ftell(fd->file); return 0; }
}

static std::string Mcp(const std::string& request) {
    std::string out;
    McpServer::GetInstance().ParseMessage(request, [&](const std::string& p) { out += p; });
    Application::GetInstance().Drain();
    return out;
}
static bool Has(const std::string& s, const char* needle) { return s.find(needle) != std::string::npos; }

static void TestMcp() {
    auto& server = McpServer::GetInstance();
    static PressToTalkMcpTool ptt;
    ptt.Initialize();
    server.AddCommonTools();
    auto list = Mcp(R"({"jsonrpc":"2.0","id":1,"method":"tools/list","params":{}})");
    Check(Has(list, "\"self.get_device_status\"") && Has(list, "\"self.audio_speaker.set_volume\"") &&
          Has(list, "\"id\":1"), "mcp_tools_list", list);
    auto vol = Mcp(R"({"jsonrpc":"2.0","id":2,"method":"tools/call","params":{"name":"self.audio_speaker.set_volume","arguments":{"volume":37}}})");
    Check(Board::GetInstance().GetAudioCodec()->volume == 37 && Has(vol, "\"isError\":false") &&
          Has(vol, "\"id\":2"), "mcp_set_volume", vol);
    auto range = Mcp(R"({"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"self.audio_speaker.set_volume","arguments":{"volume":101}}})");
    Check(Board::GetInstance().GetAudioCodec()->volume == 37 && Has(range, "\"error\""), "mcp_volume_out_of_range", range);
    auto ptt_err = Mcp(R"({"jsonrpc":"2.0","id":4,"method":"tools/call","params":{"name":"self.set_press_to_talk","arguments":{"mode":"bogus"}}})");
    Check(Has(ptt_err, "-32603") && Has(ptt_err, "Invalid mode: bogus"), "mcp_press_to_talk_error", ptt_err);
    auto bad = Mcp(R"({"jsonrpc":"1.0","id":5,"method":"tools/list"})");
    Check(Has(bad, "-32600"), "mcp_invalid_request", bad);
}

static uint32_t Crc(const std::vector<uint8_t>& bytes) {
    uint32_t crc = 0;
    for (uint8_t b : bytes) {
        crc ^= static_cast<uint32_t>(b) << 24;
        for (int i = 0; i < 8; ++i) crc = (crc & 0x80000000U) ? (crc << 1) ^ 0x04c11db7U : crc << 1;
    }
    return crc;
}
static std::vector<uint8_t> Page(const std::vector<uint8_t>& laces, const std::vector<uint8_t>& body,
                                 uint8_t flags, uint32_t seq) {
    std::vector<uint8_t> page(27, 0);
    std::memcpy(page.data(), "OggS", 4);
    page[5] = flags; page[14] = 1; page[18] = seq & 0xff; page[26] = laces.size();
    page.insert(page.end(), laces.begin(), laces.end());
    page.insert(page.end(), body.begin(), body.end());
    uint32_t crc = Crc(page);
    for (int i = 0; i < 4; ++i) page[22 + i] = (crc >> (8 * i)) & 0xff;
    return page;
}
static void TestOgg() {
    std::vector<uint8_t> head(19, 0);
    std::memcpy(head.data(), "OpusHead", 8);
    head[8] = 1; head[9] = 1; head[12] = 0x80; head[13] = 0xbb;  // mono, 48000 Hz
    std::vector<uint8_t> tags(16, 0);
    std::memcpy(tags.data(), "OpusTags", 8);
    std::vector<uint8_t> pkt1{0xF8, 1, 2, 3, 4, 5, 6, 7, 8, 9};  // CELT 20 ms frame
    std::vector<uint8_t> pkt2(300, 0x55); pkt2[0] = 0xF8;         // spans two lacing values
    auto s = Page({19}, head, 2, 0);
    auto t = Page({16}, tags, 0, 1);
    std::vector<uint8_t> body = pkt1; body.insert(body.end(), pkt2.begin(), pkt2.end());
    auto a = Page({10, 255, 45}, body, 4, 2);
    s.insert(s.end(), t.begin(), t.end()); s.insert(s.end(), a.begin(), a.end());
    std::vector<size_t> sizes; int rate = 0, dur = 0;
    OggDemuxer d;
    d.OnPacket([&](const uint8_t* p, int r, int ms, size_t len) { sizes.push_back(len); rate = r; dur = ms; (void)p; });
    for (size_t i = 0; i < s.size(); i += 7) d.Process(s.data() + i, std::min<size_t>(7, s.size() - i));
    Check(sizes.size() == 2 && sizes[0] == 10 && sizes[1] == 300 && rate == 48000 && dur == 20 && d.Finish(),
          "ogg_packets", "n=" + std::to_string(sizes.size()) + " rate=" + std::to_string(rate) + " dur=" + std::to_string(dur));
    OggDemuxer bad;
    std::vector<uint8_t> junk(64, 'x');
    bad.Process(junk.data(), junk.size());
    Check(!bad.Finish(), "ogg_rejects_junk");
}

static void TestGif() {
    static const unsigned char image[] = {
        'G','I','F','8','9','a', 1,0,1,0,0x80,0,0,
        0,0,0,255,255,255, ',',0,0,0,0,1,0,1,0,0, 2,2,0x4c,1,0,';'};
    const char* path = "oracle-test.gif";
    FILE* f = std::fopen(path, "wb"); std::fwrite(image, 1, sizeof(image), f); std::fclose(f);
    gd_GIF* gif = gd_open_gif_file(path);
    bool ok = gif && gif->width == 1 && gif->height == 1;
    unsigned char px[4] = {0};
    if (gif) { ok = ok && gd_get_frame(gif) == 1; gd_render_frame(gif, px); ok = ok && gd_get_frame(gif) == 0; gd_close_gif(gif); }
    Check(ok && px[0] == 255 && px[1] == 255 && px[2] == 255, "gif_decode_1x1");
    f = std::fopen(path, "wb"); std::fwrite("BIF89a", 1, 6, f); std::fclose(f);
    Check(gd_open_gif_file(path) == nullptr, "gif_rejects_bad_signature");
    std::remove(path);
}

struct OracleError { std::string ToString() const { return "e"; } };
struct OracleHttp {
    std::string body; size_t off = 0;
    std::expected<int, OracleError> Read(char* buf, size_t n) {
        size_t k = std::min(n, body.size() - off); std::memcpy(buf, body.data() + off, k); off += k; return (int)k; }
};
static void TestWebSearch() {
    auto r = FormatWebSearchResults(R"({"answer":"A","results":[{"title":"T","url":"https://u/","content":"C"}]})", "q");
    Check(r && *r == "Answer: A\n\n1. T\n   URL: https://u/\n   C\n", "web_tavily_format", r ? *r : "");
    auto fc = FormatFirecrawlSearchResults(R"({"data":{"web":[]}})", "cats");
    Check(fc && *fc == "No results found for: cats", "web_firecrawl_empty", fc ? *fc : "");
    OracleHttp http{R"({"k":"abcdefgh","n":1})"};
    auto clipped = ReadJsonClipped(http, 1024, 3);
    Check(clipped && *clipped == R"({"k":"abc","n":1})", "web_read_json_clipped", clipped ? *clipped : "");
    Check(TruncateUtf8("a\xe4\xb8\xad", 2) == "a", "web_truncate_utf8");
}

int main() {
    TestMcp();
    TestOgg();
    TestGif();
    TestWebSearch();
    std::printf("SUMMARY %d %d\n", passed, failed);
    return failed ? 1 : 0;
}
