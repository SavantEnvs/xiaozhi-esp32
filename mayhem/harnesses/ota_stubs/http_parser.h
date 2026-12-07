#pragma once
// Minimal stand-in for ESP-IDF's components/http_parser (not available off-device). Only used by
// Ota::IsValidUrl on the configured OTA URL (sdkconfig default / NVS), never on fuzz input.
#include <cstddef>
#include <cstdint>
#include <cstring>
enum http_parser_url_fields { UF_SCHEMA = 0, UF_HOST = 1, UF_PORT = 2, UF_PATH = 3, UF_QUERY = 4, UF_FRAGMENT = 5, UF_USERINFO = 6, UF_MAX = 7 };
struct http_parser_url {
    uint16_t field_set;
    uint16_t port;
    struct { uint16_t off; uint16_t len; } field_data[UF_MAX];
};
inline int http_parser_parse_url(const char* buf, size_t len, int, http_parser_url* u) {
    *u = {};
    const char* sep = static_cast<const char*>(memmem(buf, len, "://", 3));
    if (!sep || sep == buf) return 1;
    u->field_set |= 1 << UF_SCHEMA;
    u->field_data[UF_SCHEMA] = {0, static_cast<uint16_t>(sep - buf)};
    size_t h = (sep - buf) + 3, e = h;
    while (e < len && buf[e] != '/' && buf[e] != ':' && buf[e] != '?' && buf[e] != '#') ++e;
    if (e == h) return 1;
    u->field_set |= 1 << UF_HOST;
    u->field_data[UF_HOST] = {static_cast<uint16_t>(h), static_cast<uint16_t>(e - h)};
    if (e < len && buf[e] == ':') {
        size_t p = ++e; unsigned port = 0;
        while (e < len && buf[e] >= '0' && buf[e] <= '9') port = port * 10 + (buf[e++] - '0');
        if (e == p || port > 65535) return 1;
        u->field_set |= 1 << UF_PORT; u->port = static_cast<uint16_t>(port);
    }
    return 0;
}
