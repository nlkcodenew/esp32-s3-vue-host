# Phase 1 Architecture — esp32-s3-vue-host

## 1. Goal

Provide a **standalone Wi-Fi AP + HTTP host** on an ESP32-S3-WROOM-1-N16R8 that
a PS4 can connect to in order to satisfy the network-requirement of
**PS Vue** (Vue-After-Free). The S3 host does **not** execute or modify the
exploit; it only provides the network and HTTP infrastructure.

This is **Phase 1 only**: static host + diagnostics. No DNS blocking,
no firmware detection, no payload injection, no exploit logic.

## 2. Hardware target

| Item | Spec |
|---|---|
| MCU | ESP32-S3-WROOM-1-N16R8 (Xtensa LX7 dual-core, 240 MHz) |
| Flash | 16 MB (OPI, 80 MHz DIO) |
| PSRAM | 8 MB (OPI) |
| Internal SRAM | 320 KB usable (Arduino cache) |
| USB | Native USB (CDC disabled; not used in Phase 1) |
| Wi-Fi | 2.4 GHz 802.11 b/g/n |

Custom board JSON lives in `boards/esp32s3_n16r8v.json` — PlatformIO does
not ship an N16R8V variant. Flash mode is DIO + 80 MHz (matches the
proven configuration from the previous `_archive/esp32-psjb-2026-08-26/`
project's Phase 2.5 recovery notes).

## 3. Flash partition layout (16 MB total)

```
0x000000  bootloader          (built by espressif32)
0x008000  partitions table    (3072 B)
0x009000  nvs                 ( 20 KB)
0x00e000  otadata             (  8 KB)
0x010000  app0                (3 MB = firmware)
0x310000  app1                (3 MB = OTA mirror)
0x610000  spiffs              (9.875 MB = LittleFS)
0xff0000  coredump            ( 64 KB)
0x1000000 END
```

Source: `partitions.csv`. No gaps, contiguous from 0x009000 to 0x1000000.

## 4. RAM / PSRAM usage

Measured by PlatformIO at build time:

| Resource | Used | Total | % |
|---|---:|---:|---:|
| Internal SRAM | 43 476 B | 327 680 B | 13.3 % |
| Flash (app0) | 770 633 B | 3 145 728 B | 24.5 % |

PSRAM is **detected** (8 MB) but only **allocated on demand**:
- Logger allocates its 1 KB staging buffer from PSRAM via `ps_malloc`
  on first `begin()`. If `ps_malloc` fails (it should not on N16R8),
  falls back to internal heap.
- HTTP streaming buffers are **not** pre-allocated; AsyncWebServer uses
  internal heap for transient request buffers and streams file chunks
  from LittleFS directly without loading whole files into RAM.

## 5. Wi-Fi AP

| Setting | Value |
|---|---|
| SSID | `vaf-host` |
| Password | `vaf-host-900` (WPA2-PSK, ≥8 chars) |
| IP | `192.168.10.1` |
| Gateway | `192.168.10.1` |
| Subnet | `255.255.255.0` |
| Channel | 6 (non-overlapping 2.4 GHz) |
| Max stations | 4 (PS4 + a few test clients) |
| Hidden | false |
| DHCP | Automatic via `softAP()` |
| Hostname | `vaf-host` |

The IP `192.168.10.1` is intentionally distinct from the C3 production
host (`jbps4` / `10.1.1.1`) so the two networks can coexist on the same
desk without IP collision.

**Phase 1 does NOT** implement DNS blocking, DNS redirection, or
captive-portal detection for Sony services. Those are explicit
Phase 2 territory per project scope.

## 6. HTTP server

AsyncWebServer (me-no-dev v3.6.0) on port 80. Behavior:

- **`/`** — minimal landing HTML with links to /diag, /diag.html, /vue/
- **`/diag`** — JSON snapshot (compact, ~600 B). Used by host monitors.
- **`/diag.html`** — human-readable HTML view with placeholder substitution.
- **`/vue/*`** — static file serving from LittleFS `data/vue/*` via
  `req->beginResponse(File, path, mime)` — chunked transfer-encoding,
  whole file never loaded into RAM.
- **`onNotFound`** — serves any file under LittleFS root (e.g. `/foo.txt`
  → `data/foo.txt`) with MIME detection from extension. If the resolved
  FS path is a directory, appends `/index.html`. If file not found,
  returns 404. **Rejects paths containing `..`** with HTTP 400.

### MIME types supported (initial set)

`.html .htm .css .js .mjs .json .txt .cache .ttf .otf .woff2 .png .jpg .jpeg .gif .svg .bin .elf .dat .mp4 .m3u8`

Anything else → `application/octet-stream`.

### Logging format

Every HTTP request produces a one-liner:

```
[      123.456][I][HTTP] GET /diag.html -> /diag.html  size=2634 mime=text/html
[      124.001][I][HTTP] 404 /missing.png  (ua=Mozilla/5.0)
[        0.123][E][WIFI] softAP create failed ...
```

Tags used: `MAIN`, `WIFI`, `HTTP`, `FS`, `LOG`. The logger **never**
logs Wi-Fi passwords or session cookies in plain text (only the
configured SSID/password at boot time, which is a known constant baked
into the firmware image — same risk as the C3 project).

### Counters tracked

- `requestCount` (uint32_t, monotonic)
- `lastPath` (last successfully served URL)

Both surfaced via `/diag` JSON.

## 7. Storage (LittleFS)

`data/` is mounted at boot (`LittleFS.begin(true)`, format-on-fail).
Phase 1 contains only placeholder README.txt files under `vue/`,
`vue/assets/`, `vue/payloads/`, `vue/diagnostics/`. Image size
(`littlefs.bin`) is ~10 MB; useful content < 2 KB.

No caching of large Vue assets has been copied in. The directory
structure is in place for Phase 2 to drop files without re-partitioning.

## 8. Source tree

```
src/
├── main.cpp         (104 lines)  — entry, banner, AP+HTTP bring-up
├── config.h         (48  lines)  — compile-time config (SSID, IPs, ports, ...)
├── logger.h         (49  lines)  — leveled logger interface, macros
├── logger.cpp       (79  lines)  — logger impl, PSRAM-aware buffer
├── wifi_ap.h        (49  lines)  — singleton WifiAp class
├── wifi_ap.cpp      (49  lines)  — softAP + DHCP + stats
├── http_server.h    (28  lines)  — HttpServer wrapper
├── http_server.cpp  (267 lines)  — routes, streaming, MIME, /diag, /diag.html
├── diag.h           (50  lines)  — DiagSnapshot + JSON serializer decl
├── diag.cpp         (115 lines)  — snapshot builder, hand-rolled JSON
└── diag_page.h      (51  lines)  — embedded HTML template
```

Total: 889 lines of C++ (excluding blank lines / comments).

## 9. Module dependency

```
        ┌────────────┐
        │  main.cpp  │
        └─────┬──────┘
              │
   ┌──────────┼──────────┬──────────────┐
   ▼          ▼          ▼              ▼
 config.h   logger     wifi_ap     http_server
              ▲          ▲              │
              └──────────┴──────────────┤
                                        ▼
                                       diag
                                        │
                                        ▼
                                    diag_page
```

No module depends on another for control flow — each is independently
constructible and testable. Singletons (`Logger`, `WifiAp`) are
deliberately scoped to single-thread async context; the Arduino `loop()`
never touches them.

## 10. Vue-After-Free integration (Phase 2+, NOT IMPLEMENTED)

Per the official Vuemony/vue-after-free README:

> "Internet is not required, so you can use any network like home WiFi,
> a hotspot from your mobile phone, a network from a microcontroller
> like ESP32"

Phase 2 may need:

- **DNS server** that responds with AP IP for any Sony-domain query
  (`playstation.net`, `sony.com`, etc.) — **NOT** in Phase 1.
- **Captive-portal probe responder** so PS4 thinks it has internet
  (`/generate_204`, `/hotspot-detect.html`, `/connecttest.txt`) — not
  required for Vue to launch (Vue just needs DHCP success).
- **Asset hosting** of Vue-After-Free download0 bundle — Phase 1 has
  `/vue/` placeholder ready. Actual Vue payload is delivered to PS4
  via FTP/USB per the official setup, not via this AP.

None of the above is implemented in Phase 1.

## 11. Independence from the ESP32-C3 (jbps4) project

This S3 project is **fully independent**:

| Aspect | C3 (jbps4) | S3 (vaf-host) |
|---|---|---|
| MCU | ESP32-C3 | ESP32-S3 |
| Board | esp32-c3-devkitm-1 | esp32s3_n16r8v (local JSON) |
| Flash | 4 MB | 16 MB |
| PSRAM | none | 8 MB |
| AP IP | 10.1.1.1 | 192.168.10.1 |
| AP SSID | jbps4 | vaf-host |
| HTTP server lib | me-no-dev/ESPAsyncWebServer ^1.2.4 | me-no-dev/ESPAsyncWebServer ^3.6.0 |
| Code shared | NO — written from scratch |

The C3 project at `/home/mrlinh/hackps4/esp32-psfree/` (and its GitHub
mirror `nlkcodenew/jbps4`) was not modified during this work.

## 12. Files NOT created

Per Phase 1 scope, these are **deliberately absent**:

- No DNS server (deferred to Phase 2 with explicit approval)
- No Vue-After-Free payload files in `data/`
- No PS4 firmware detection
- No OTA update endpoint
- No filesystem browser UI
- No authentication / admin pages
- No remote management
