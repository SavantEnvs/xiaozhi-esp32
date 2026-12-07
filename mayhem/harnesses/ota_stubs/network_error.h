#pragma once
// Host stand-in for the esp-ml307 component's network_error.h (not vendored in the repo).
#include <expected>
#include <string>
struct NetworkError {
    int code = 0;
    static NetworkError InvalidArgument() { return {1}; }
    static NetworkError ProtocolError() { return {2}; }
    static NetworkError HttpFailed(int status) { return {status}; }
    std::string ToString() const { return "host-fuzz network error " + std::to_string(code); }
};
template <typename T = void> using NetworkResult = std::expected<T, NetworkError>;
