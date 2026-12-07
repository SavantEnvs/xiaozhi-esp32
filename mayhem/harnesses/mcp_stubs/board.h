#pragma once
#include <cstdint>
#include <cstdlib>
#include <expected>
#include <memory>
#include <string>
struct AudioCodec { int volume = 50; void SetOutputVolume(int v) { volume = v; } int output_volume() const { return volume; } };
struct Backlight { void SetBrightness(uint8_t, bool) {} uint8_t brightness() const { return 50; } };
#include "camera.h"
struct NetworkError { std::string ToString() const { return "host-fuzz: no network"; } };
template <typename T> using NetworkResult = std::expected<T, NetworkError>;
// No network off-device: every request fails to open.
class Http {
public:
    void SetTimeout(int) {}
    void SetHeader(const std::string&, const std::string&) {}
    void SetContent(std::string) {}
    NetworkResult<void> Open(const std::string&, const std::string&) { return std::unexpected(NetworkError{}); }
    NetworkResult<int> Read(char*, size_t) { return 0; }
    NetworkResult<int> GetStatusCode() { return 503; }
    size_t GetBodyLength() { return 0; }
    void Close() {}
};
class NetworkInterface {
public:
    std::unique_ptr<Http> CreateHttp(int) { return std::make_unique<Http>(); }
};
struct HostCamera : Camera {
    std::string url, token;
    void SetExplainUrl(const std::string& u, const std::string& t) override { url = u; token = t; }
    bool Capture() override { return true; }
    bool SetHMirror(bool) override { return true; }
    bool SetVFlip(bool) override { return true; }
    std::expected<std::string, std::string> Explain(const std::string& q) override { return Explain(q, url, token); }
    std::expected<std::string, std::string> Explain(const std::string& q, const std::string& u,
                                                    const std::string& t) override {
        if (u.empty()) return std::unexpected("no explain url");
        return u + "|" + t + "|" + q;
    }
};
class Board {
public:
    static Board& GetInstance() { static Board board; return board; }
    std::string GetDeviceStatusJson() { return "{\"audio_speaker\":{\"volume\":50}}"; }
    std::string GetSystemInfoJson() { return "{\"board\":\"host-fuzz\"}"; }
    AudioCodec* GetAudioCodec() { static AudioCodec codec; return &codec; }
    Backlight* GetBacklight() { return nullptr; }
    NetworkInterface* GetNetwork() { static NetworkInterface network; return &network; }
    HostCamera* GetCamera() { static HostCamera camera; return &camera; }
};
