#pragma once
#include <algorithm>
#include "display.h"
// Http serves the fuzz input as the downloaded assets.bin body.
struct HttpError { std::string ToString() const { return "host http error"; } };
template <typename T> struct HttpResult {
    T value;
    explicit operator bool() const { return true; }
    T operator*() const { return value; }
    HttpError error() const { return {}; }
};
struct Http {
    HttpResult<int> Open(const char*, const std::string&) { return {0}; }
    HttpResult<int> GetStatusCode() { return {200}; }
    size_t GetBodyLength() { return http_body_size; }
    HttpResult<int> Read(void* out, size_t n) {
        size_t take = std::min(n, http_body_size - http_body_pos);
        if (take) std::memcpy(out, http_body + http_body_pos, take);
        http_body_pos += take;
        return {static_cast<int>(take)};
    }
};
struct Network { std::unique_ptr<Http> CreateHttp(int) { return std::make_unique<Http>(); } };
class Board {
public:
    Display* display = nullptr;
    static Board& GetInstance() { static Board board; return board; }
    Display* GetDisplay() { return display; }
    Network* GetNetwork() { static Network network; return &network; }
};
