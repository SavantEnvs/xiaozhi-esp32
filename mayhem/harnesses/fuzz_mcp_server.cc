// Fuzz the device's MCP JSON-RPC endpoint: McpServer::ParseMessage(std::string), the
// entry point the device feeds every server-sent MCP payload into (application.cc).
// The input is split on '\n' into up to 8 messages, parsed in order, so a session
// (initialize, tools/list, tools/call ...) can be built. Tool calls run on the stubbed
// Application queue, which is drained after each message.
//
// State kept across inputs on purpose: the McpServer singleton and its registered tool
// set (registered once, read-only afterwards). Everything an input can change is reset
// before each input: the in-memory NVS, the press-to-talk mode (the tool object is
// re-constructed in place, so the registered callback's `this` stays valid), the stub
// codec volume, the stub camera's explain URL/token, and the stub Application queue and
// last sent message.
#include <cstddef>
#include <new>
#include <cstdint>
#include <string>

#include "board.h"
#include "mcp_server.h"
#include "mcp_tools.h"
#include "nvs.h"
#include "press_to_talk_mcp_tool.h"

static PressToTalkMcpTool* press_to_talk;

extern "C" int LLVMFuzzerInitialize(int*, char***) {
    auto& server = McpServer::GetInstance();
    press_to_talk = new PressToTalkMcpTool();
    press_to_talk->Initialize();
    server.AddCommonTools();
    server.AddUserOnlyTools();
    server.AddTool("fuzz.echo", "Echo typed arguments",
        PropertyList({Property("text", kPropertyTypeString),
                      Property("count", kPropertyTypeInteger, 1, 0, 100),
                      Property("flag", kPropertyTypeBoolean, false)}),
        [](const PropertyList& args) -> ToolResult {
            return args["text"].value<std::string>() + std::to_string(args["count"].value<int>());
        });
    server.AddTool("fuzz.image", "Return image", PropertyList(),
        [](const PropertyList&) -> ToolResult { return new ImageContent("image/jpeg", "abc"); });
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    host_nvs.clear();
    press_to_talk->~PressToTalkMcpTool();
    new (press_to_talk) PressToTalkMcpTool();  // press_to_talk_enabled_ = false, as Initialize() reads from the empty NVS
    Board::GetInstance().GetAudioCodec()->volume = 50;
    Board::GetInstance().GetCamera()->url.clear();
    Board::GetInstance().GetCamera()->token.clear();
    Application::GetInstance().pending.clear();
    Application::GetInstance().last_message.clear();
    auto& server = McpServer::GetInstance();
    McpServer::ResponseSender sender = [](const std::string& payload) {
        volatile size_t n = payload.size();
        (void)n;
    };
    std::string input(reinterpret_cast<const char*>(data), size);
    size_t start = 0;
    for (int i = 0; i < 8 && start <= input.size(); ++i) {
        size_t end = input.find('\n', start);
        if (end == std::string::npos) end = input.size();
        server.ParseMessage(input.substr(start, end - start), (i & 1) ? nullptr : sender);
        Application::GetInstance().Drain();
        start = end + 1;
    }
    return 0;
}
