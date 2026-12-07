// Fuzz OggDemuxer (main/audio/demuxer/ogg_demuxer.cc), which parses Ogg/Opus streams the
// device downloads (notify sounds over HTTP, asset audio). Process() is a streaming state
// machine, so the input is delivered in chunks whose sizes come from the first byte, the
// way an HTTP stream arrives, then Finish() is called. Every packet handed to OnPacket is
// read in full.
#include <cstddef>
#include <cstdint>

#include "ogg_demuxer.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    if (size < 1) return -1;
    const size_t chunk = (data[0] % 64) * 17 + 1;  // 1..1072 bytes per Process() call
    data++; size--;
    OggDemuxer demuxer;
    volatile uint32_t sink = 0;
    demuxer.OnPacket([&](const uint8_t* packet, int sample_rate, int frame_ms, size_t len) {
        uint32_t sum = static_cast<uint32_t>(sample_rate + frame_ms);
        for (size_t i = 0; i < len; ++i) sum += packet[i];
        sink = sink + sum;
    });
    // Like notify_player.cc / audio_service.cc: each chunk is handed over once.
    for (size_t offset = 0; offset < size; offset += chunk) {
        size_t n = size - offset < chunk ? size - offset : chunk;
        demuxer.Process(data + offset, n);
    }
    (void)demuxer.Finish();
    return 0;
}
