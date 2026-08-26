// ESP32-S3 Vue-After-Free Experimental Host — Phase 1 configuration
#pragma once

#include <Arduino.h>

namespace vah {

// ---- Build identity (compile-time) ----------------------------------------
#ifndef VAH_VERSION
#define VAH_VERSION      "0.1.0-phase1"
#endif

#ifndef VAH_BUILD_TS
#define VAH_BUILD_TS     __DATE__ " " __TIME__
#endif

// ---- Wi-Fi AP ------------------------------------------------------------
// Default AP config — distinct from C3 (jbps4 / 10.1.1.1). Documented.
constexpr const char *kDefaultAP   = "vaf-host";
constexpr const char *kDefaultPassword = "vaf-host-900";   // >=8 chars for WPA2
constexpr uint8_t      kDefaultAP_IP[4]    = {192, 168, 10, 1};
constexpr uint8_t      kDefaultAP_GW[4]    = {192, 168, 10, 1};
constexpr uint8_t      kDefaultAP_MASK[4]  = {255, 255, 255, 0};
constexpr uint8_t      kMaxStations        = 4;   // PS4 + a few test clients
constexpr uint8_t       kWifiChannel        = 6;   // non-overlapping 2.4 GHz
constexpr bool          kWifiHidden         = false;
constexpr uint16_t      kWifiMaxConn        = kMaxStations;

// ---- HTTP server ---------------------------------------------------------
constexpr uint16_t      kHttpPort           = 80;
constexpr const char   *kVueRootPrefix      = "/vue/";   // serves data/vue/
constexpr const char   *kDiagJsonPath       = "/diag";
constexpr const char   *kDiagHtmlPath       = "/diag.html";
constexpr const char   *kIndexPath          = "/";

// ---- Logging -------------------------------------------------------------
// Compile-time default level. Override at build with -DVAH_LOG_DEFAULT_LEVEL=N.
//   0=NONE 1=ERROR 2=WARN 3=INFO 4=DEBUG 5=VERBOSE
#ifndef VAH_LOG_DEFAULT_LEVEL
#define VAH_LOG_DEFAULT_LEVEL 3
#endif

constexpr size_t       kLogBufferSize      = 1024;     // staging buffer (B)

// ---- Streaming thresholds (for future large Vue assets) -----------------
constexpr size_t       kStreamChunkBytes   = 16 * 1024; // 16 KB chunk target

}  // namespace vah
