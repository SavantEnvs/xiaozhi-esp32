#pragma once
// Force-included into main/ota.cc. CONFIG_OTA_URL is the sdkconfig default; settimeofday() is
// redirected so a fuzzed "server_time" never changes the host clock (process-global state).
#include <sys/time.h>
#define CONFIG_OTA_URL "https://api.tenclass.net/xiaozhi/ota/"
inline struct timeval host_last_settimeofday;
inline int host_settimeofday(const struct timeval* tv, const void*) { host_last_settimeofday = *tv; return 0; }
#define settimeofday host_settimeofday
