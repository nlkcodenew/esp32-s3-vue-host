// Diagnostics snapshot builder — pure data, no HTTP awareness.
#pragma once

#include <Arduino.h>
#include "wifi_ap.h"

namespace vah {

struct DiagSnapshot {
    // Identity
    const char *version;
    const char *buildTs;

    // Hardware
    uint32_t    chipModel;       // esp_chip_model_t (uint32_t cast)
    uint32_t    flashSizeBytes;
    uint32_t    psramSizeBytes;
    uint32_t    freeHeapBytes;
    uint32_t    freePsramBytes;
    uint32_t    minFreeHeapBytes;

    // AP
    bool        apUp;
    uint8_t     apIp[4];
    uint8_t     stationCount;
    int32_t     rssiOfFirstStation;

    // Filesystem
    uint32_t    littlefsTotalBytes;
    uint32_t    littlefsUsedBytes;

    // Server
    uint32_t    requestCount;
    const char *lastPath;

    // Uptime
    uint32_t    uptimeMs;
};

// Build a snapshot. Caller owns storage and may serialize it.
DiagSnapshot buildDiagSnapshot(const WifiStats &wifi);

// Render the snapshot as a compact JSON object into `out` (max outSize).
// Always NUL-terminates. Returns length written (excluding NUL).
size_t diagToJson(const DiagSnapshot &s, char *out, size_t outSize);

// Tiny HTML view — embedded as a string (see diag_page.h)

}  // namespace vah
#include "diag_page.h"
