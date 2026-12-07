#pragma once
// Host stand-ins for Board / NetworkInterface / Http. The OTA server's HTTP response body is
// host_http_body (the fuzz input); every request opens and returns status 200.
#include <cstddef>
#include <cstring>
#include <memory>
#include <string>
#include "network_error.h"
inline std::string host_http_body;
class Http {
public:
    void SetTimeout(int) {}
    void SetHeader(const std::string&, const std::string&) {}
    void SetContent(std::string content) { content_ = std::move(content); }
    NetworkResult<> Open(const std::string&, const std::string&) { pos_ = 0; return {}; }
    NetworkResult<int> GetStatusCode() { return 200; }
    size_t GetBodyLength() { return host_http_body.size(); }
    NetworkResult<int> Read(char* buf, size_t len) {
        size_t n = std::min(len, host_http_body.size() - pos_);
        std::memcpy(buf, host_http_body.data() + pos_, n);
        pos_ += n;
        return static_cast<int>(n);
    }
    std::string ReadAll() { return host_http_body; }
    void Close() {}
private:
    std::string content_;
    size_t pos_ = 0;
};
class NetworkInterface {
public:
    std::unique_ptr<Http> CreateHttp(int) { return std::make_unique<Http>(); }
};
class Board {
public:
    static Board& GetInstance() { static Board board; return board; }
    NetworkInterface* GetNetwork() { static NetworkInterface network; return &network; }
    std::string GetUuid() { return "00000000-0000-0000-0000-000000000000"; }
    std::string GetSystemInfoJson() { return "{\"version\":2,\"board\":{\"type\":\"host-fuzz\"}}"; }
};
