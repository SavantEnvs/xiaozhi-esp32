// Fuzz the device's OTA / activation check: Ota::CheckVersion() (main/ota.cc), which POSTs the
// device info to the OTA server and parses the JSON response: activation code/challenge, the mqtt
// and websocket sections (written to Settings/NVS through the real main/settings.cc), server_time
// and the firmware version/url (ParseVersion, IsNewVersionAvailable). The fuzz input is the HTTP
// response body (stub Http, status 200). If the response carries an activation challenge,
// Activate() runs too, as Application does.
//
// Per input: a fresh Ota object; the in-memory NVS is cleared. Nothing else is mutable:
// settimeofday() is redirected into a host variable (ota_stubs/host_ota.h), and Board/Http are
// stateless stubs apart from the response body, which is set per input.
#include <cstddef>
#include <cstdint>
#include <string>

#include "board.h"
#include "nvs_flash.h"
#include "ota.h"
#include "system_info.h"

std::string SystemInfo::GetMacAddress() { return "00:00:00:00:00:00"; }
std::string SystemInfo::GetUserAgent() { return "host-fuzz/2.0.5"; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    host_nvs.clear();
    host_http_body.assign(reinterpret_cast<const char*>(data), size);

    Ota ota;
    if (!ota.CheckVersion()) return 0;
    volatile size_t sink = ota.GetFirmwareVersion().size() + ota.GetFirmwareUrl().size() +
                           ota.GetActivationMessage().size() + ota.GetActivationCode().size() +
                           ota.HasNewVersion() + ota.HasMqttConfig() + ota.HasWebsocketConfig() +
                           ota.HasServerTime() + ota.HasActivationCode();
    (void)sink;
    if (ota.HasActivationChallenge()) (void)ota.Activate();
    return 0;
}
