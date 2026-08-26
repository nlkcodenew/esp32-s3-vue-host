// ESP32-S3 Vue-After-Free Experimental Host — Phase 1 (static host only)
//
// Provides Wi-Fi AP + HTTP server + /diag. NO exploit logic.
// Independent from ESP32-C3 (jbps4) project.
//
// Phase 1 does NOT:
//   - perform DNS blocking of Sony servers
//   - execute the Vue-After-Free exploit
//   - detect PS4 firmware
//   - serve actual exploit payloads
//   - assume Vue-After-Free protocol details not confirmed

#include <Arduino.h>
#include <LittleFS.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <esp_chip_info.h>

#include "config.h"
#include "logger.h"
#include "wifi_ap.h"
#include "http_server.h"
#include "diag.h"

using namespace vah;

static HttpServer g_http;

static void printBootBanner() {
    esp_chip_info_t ci{};
    esp_chip_info(&ci);
    Serial.println();
    Serial.println("==============================================");
    Serial.printf(" ESP32-S3 Vue-After-Free Host  v%s\n", VAH_VERSION);
    Serial.printf(" built %s\n", VAH_BUILD_TS);
    Serial.printf(" chip: %s rev=%d cores=%d flash=%lu KB psram=%lu KB\n",
                  ci.model == CHIP_ESP32S3 ? "ESP32-S3" : "?",
                  ci.revision, ci.cores,
                  (unsigned long)ESP.getFlashChipSize() / 1024,
                  (unsigned long)ESP.getPsramSize() / 1024);
    Serial.printf(" free heap: %lu KB  free psram: %lu KB\n",
                  (unsigned long)ESP.getFreeHeap() / 1024,
                  (unsigned long)heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024);
    Serial.println("==============================================");
    Serial.flush();
}

static bool mountLittleFs() {
    if (!LittleFS.begin(true)) {   // true = format on fail
        VAH_LOG_E("FS", "LittleFS mount failed (and format-on-fail did not recover)");
        return false;
    }
    uint32_t lfs_total = LittleFS.totalBytes(); uint32_t lfs_used = LittleFS.usedBytes();
    if (lfs_total > 0) {
        VAH_LOG_I("FS", "LittleFS mounted: total=%lu KB used=%lu KB",
                  (unsigned long)lfs_total / 1024,
                  (unsigned long)lfs_used / 1024);
    } else {
        VAH_LOG_I("FS", "LittleFS mounted (info unavailable)");
    }
    return true;
}

void setup() {
    Serial.begin(115200);
    delay(200);
    printBootBanner();

    Logger::instance().begin();

    // ---- 1. Bring up LittleFS (data/vue/* host) -----------------------
    if (!mountLittleFs()) {
        VAH_LOG_E("MAIN", "LittleFS unavailable — continuing without storage");
    }

    // ---- 2. Bring up AP + DHCP (DHCP is automatic via softAP) --------
    WifiConfig wcfg{};
    wcfg.ssid     = kDefaultAP;
    wcfg.password = kDefaultPassword;
    wcfg.ip       = IPAddress(kDefaultAP_IP[0], kDefaultAP_IP[1], kDefaultAP_IP[2], kDefaultAP_IP[3]);
    wcfg.gw       = IPAddress(kDefaultAP_GW[0], kDefaultAP_GW[1], kDefaultAP_GW[2], kDefaultAP_GW[3]);
    wcfg.mask     = IPAddress(kDefaultAP_MASK[0], kDefaultAP_MASK[1], kDefaultAP_MASK[2], kDefaultAP_MASK[3]);
    wcfg.channel  = kWifiChannel;
    wcfg.hidden   = kWifiHidden;
    wcfg.maxConn  = kWifiMaxConn;

    if (!WifiAp::singleton().begin(wcfg)) {
        VAH_LOG_E("MAIN", "AP bring-up failed; halting HTTP");
    }

    // ---- 3. Bring up HTTP server --------------------------------------
    if (!g_http.begin(kHttpPort)) {
        VAH_LOG_E("MAIN", "HTTP server failed to start");
    }

    VAH_LOG_I("MAIN", "Phase 1 ready. AP=%s @ %s",
              wcfg.ssid, wcfg.ip.toString().c_str());
}

void loop() {
    // Nothing to do — AsyncWebServer handles requests on its own task.
    // WifiAp stats are refreshed on demand by /diag.
    delay(1000);
}
