#include "diag.h"
#include "logger.h"
#include "config.h"
#include <esp_chip_info.h>
#include <esp_system.h>
#include <esp_heap_caps.h>
#include <LittleFS.h>

namespace vah {

static uint32_t minFreeSeen() {
    static uint32_t min = UINT32_MAX;
    uint32_t cur = ESP.getFreeHeap();
    if (cur < min) min = cur;
    return min;
}

DiagSnapshot buildDiagSnapshot(const WifiStats &wifi) {
    DiagSnapshot s{};
    s.version     = VAH_VERSION;
    s.buildTs     = VAH_BUILD_TS;
    s.chipModel   = (uint32_t)ESP.getChipModel();
    s.flashSizeBytes  = (uint32_t)ESP.getFlashChipSize();
    s.psramSizeBytes  = (uint32_t)ESP.getPsramSize();
    s.freeHeapBytes   = (uint32_t)ESP.getFreeHeap();
    s.freePsramBytes  = (uint32_t)heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    s.minFreeHeapBytes = minFreeSeen();

    s.apUp = wifi.up;
    for (int i = 0; i < 4; ++i) s.apIp[i] = wifi.apIp[i];
    s.stationCount      = wifi.stationCount;
    s.rssiOfFirstStation = wifi.rssiOfFirstStation;

    if (LittleFS.begin(false)) {
        uint32_t lfs_total = LittleFS.totalBytes(); uint32_t lfs_used = LittleFS.usedBytes();
        if (lfs_total > 0) {
            s.littlefsTotalBytes = lfs_total;
            s.littlefsUsedBytes  = lfs_used;
        }
    }

    Logger &lg = Logger::instance();
    s.requestCount = lg.requestCount();
    s.lastPath     = lg.lastPath();
    s.uptimeMs     = millis();
    return s;
}

// ---- JSON serializer ----------------------------------------------------
// Intentionally avoids ArduinoJson to keep binary size small and to remove
// a dependency. Sufficient for our flat schema.
static size_t appendKV(char *out, size_t off, size_t cap, PGM_P key, const char *val) {
    if (off >= cap) return off;
    int n = snprintf(out + off, cap - off, "\"%s\":\"%s\",", key, val ? val : "");
    return (n < 0) ? off : (off + (size_t)n);
}
static size_t appendKVn(char *out, size_t off, size_t cap, PGM_P key, int64_t val) {
    if (off >= cap) return off;
    int n = snprintf(out + off, cap - off, "\"%s\":%lld,", key, (long long)val);
    return (n < 0) ? off : (off + (size_t)n);
}
static size_t appendKVbool(char *out, size_t off, size_t cap, PGM_P key, bool val) {
    if (off >= cap) return off;
    int n = snprintf(out + off, cap - off, "\"%s\":%s,", key, val ? "true" : "false");
    return (n < 0) ? off : (off + (size_t)n);
}

size_t diagToJson(const DiagSnapshot &s, char *out, size_t outSize) {
    if (!out || outSize == 0) return 0;
    size_t off = 0;

    if (off < outSize) out[off++] = '{';

    char buf[24];

    // identity
    off = appendKV (out, off, outSize, PSTR("version"), s.version);
    off = appendKV (out, off, outSize, PSTR("built"),   s.buildTs);

    // hardware
    snprintf(buf, sizeof(buf), "%lu", (unsigned long)s.chipModel);
    off = appendKV (out, off, outSize, PSTR("chipModel"), buf);
    snprintf(buf, sizeof(buf), "%lu", (unsigned long)s.flashSizeBytes);
    off = appendKVn(out, off, outSize, PSTR("flashBytes"), (int64_t)s.flashSizeBytes);
    off = appendKVn(out, off, outSize, PSTR("psramBytes"), (int64_t)s.psramSizeBytes);
    off = appendKVn(out, off, outSize, PSTR("freeHeap"),   (int64_t)s.freeHeapBytes);
    off = appendKVn(out, off, outSize, PSTR("freePsram"),  (int64_t)s.freePsramBytes);
    off = appendKVn(out, off, outSize, PSTR("minFreeHeap"),(int64_t)s.minFreeHeapBytes);

    // ap
    off = appendKVbool(out, off, outSize, PSTR("apUp"), s.apUp);
    snprintf(buf, sizeof(buf), "%u.%u.%u.%u",
             s.apIp[0], s.apIp[1], s.apIp[2], s.apIp[3]);
    off = appendKV (out, off, outSize, PSTR("apIp"), buf);
    snprintf(buf, sizeof(buf), "%u", (unsigned)s.stationCount);
    off = appendKVn(out, off, outSize, PSTR("stations"), (int64_t)s.stationCount);
    off = appendKVn(out, off, outSize, PSTR("firstRssi"),(int64_t)s.rssiOfFirstStation);

    // fs
    off = appendKVn(out, off, outSize, PSTR("littlefsTotal"), (int64_t)s.littlefsTotalBytes);
    off = appendKVn(out, off, outSize, PSTR("littlefsUsed"),  (int64_t)s.littlefsUsedBytes);

    // server
    off = appendKVn(out, off, outSize, PSTR("requests"),  (int64_t)s.requestCount);
    off = appendKV (out, off, outSize, PSTR("lastPath"), s.lastPath);
    off = appendKVn(out, off, outSize, PSTR("uptimeMs"),  (int64_t)s.uptimeMs);

    // Strip trailing comma if any
    if (off > 1 && out[off - 1] == ',') --off;
    if (off < outSize) out[off++] = '}';
    if (off < outSize) out[off]   = '\0';
    return off;
}

}  // namespace vah
