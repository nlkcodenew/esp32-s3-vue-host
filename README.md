# esp32-s3-vue-host

ESP32-S3 standalone Wi-Fi AP + HTTP host intended as the **infrastructure
half** of an experimental PS4 Vue-After-Free setup. Phase 1 only.

> **This project does NOT jailbreak anything by itself.**
> It provides the Wi-Fi network + HTTP server that a PS4 can connect to
> when running the PlayStation Vue app. The actual Vue-After-Free exploit
> files (the `download0` bundle from the upstream `Vuemony/vue-after-free`
> repo) are placed on the PS4 via FTP/USB and not delivered by this host.

## Independent from ESP32-C3 (jbps4)

| | ESP32-C3 (production) | ESP32-S3 (experimental) |
|---|---|---|
| Project | `/home/mrlinh/hackps4/esp32-psfree/` | `/home/mrlinh/hackps4/esp32-s3-vue-host/` |
| Repo | github.com/nlkcodenew/jbps4 | not yet pushed |
| Phase | 4.5 — proven working | 1 — infrastructure only |
| Status | production jailbreak | experimental host |

The C3 firmware is untouched by this project. They share no source
files (only the same AsyncWebServer library family, at different versions).

## Target hardware

ESP32-S3-WROOM-1-N16R8 — 16 MB OPI flash, 8 MB OPI PSRAM, 240 MHz.
Custom board JSON in `boards/esp32s3_n16r8v.json`.

## Project layout

```
esp32-s3-vue-host/
├── platformio.ini            env=esp32s3_n16r8v, espressif32@7.0.1
├── partitions.csv            16 MB layout (see docs/ARCHITECTURE.md)
├── boards/
│   └── esp32s3_n16r8v.json   custom board (DIO + 80 MHz + OPI PSRAM)
├── src/
│   ├── main.cpp              entry, banner, AP+HTTP bring-up
│   ├── config.h              compile-time config
│   ├── logger.{h,cpp}        leveled logger, PSRAM-aware buffer
│   ├── wifi_ap.{h,cpp}       singleton softAP + DHCP
│   ├── http_server.{h,cpp}   AsyncWebServer with streaming
│   ├── diag.{h,cpp}          /diag JSON snapshot
│   └── diag_page.h           /diag.html HTML template
├── data/
│   └── vue/                  placeholder asset root (3 README files)
├── docs/
│   ├── ARCHITECTURE.md       full Phase 1 architecture
│   └── TEST_PROCEDURE.md     Phase 1 acceptance test
├── firmware/                 prebuilt binaries (mirrors C3 project pattern)
│   ├── bootloader.bin        14 KB
│   ├── partitions.bin         3 KB
│   ├── firmware.bin         753 KB
│   └── littlefs.bin         ~10 MB image
└── README.md
```

## Build

```bash
~/.platformio/penv/bin/pio run -e esp32s3_n16r8v                # app
~/.platformio/penv/bin/pio run -e esp32s3_n16r8v -t buildfs     # littlefs image
```

Expected output:
- RAM: 13.3% (~43 KB / 320 KB)
- Flash: 24.5% (~770 KB / 3 MB)
- `firmware/firmware.bin` ready to flash

## Flash (one-shot)

```bash
DEVICE=/dev/ttyACM0
esptool.py --chip esp32-s3 --port $DEVICE --baud 921600 \
  --before default_reset --after hard_reset \
  write_flash 0x0000   firmware/bootloader.bin \
             0x8000   firmware/partitions.bin \
             0x10000  firmware/firmware.bin \
             0x610000 firmware/littlefs.bin
```

## Default network & endpoints

| Setting | Value |
|---|---|
| AP SSID | `vaf-host` |
| AP password | `vaf-host-900` |
| AP IP | `192.168.10.1` |
| DHCP | automatic |
| HTTP port | 80 |

| Endpoint | Purpose |
|---|---|
| `GET /` | landing page with links |
| `GET /diag` | JSON diagnostic snapshot |
| `GET /diag.html` | HTML diagnostic view |
| `GET /vue/*` | static files from LittleFS `data/vue/` |
| anything else | served from LittleFS root or 404 |

## Phase 1 — done when…

See `docs/TEST_PROCEDURE.md` for the full acceptance gate.

## Phase 2 — NOT implemented (explicit stop)

Per project scope, the following are **out of bounds** for Phase 1 and
require separate approval:

- Vue-After-Free exploit payload hosting (`/vue/download0.dat`)
- DNS server blocking Sony domains
- Captive-portal probe responder (`/generate_204`, `/hotspot-detect.html`)
- PS4 firmware detection
- Auto-jailbreak orchestration
- Lapse / Poopsploit / GoldHEN delivery
- np-fake-signin or any "online save" manipulation

## Disposition of esp32-psjb

The previous experimental project (`esp32-psjb`, "JB all PS4") was
archived to `/home/mrlinh/hackps4/_archive/esp32-psjb-2026-08-26/`
(91 MB preserved including 8 PHASE reports and chain code) instead of
being deleted. The new S3 project is a fresh, separate code tree.

## License

Source in `src/` is original work for this project; MIT-licensed.
`data/vue/` contains only README placeholders; no exploit code is
bundled. The Vue-After-Free payload itself belongs to the upstream
[Vuemony/vue-after-free](https://github.com/Vuemony/vue-after-free)
project and is **not** redistributed here.
