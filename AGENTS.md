# AGENTS.md — orientation cho bất kỳ agent nào vào repo này

> Đọc file này trước. Nếu cần full context, đọc tiếp `docs/SESSION_HANDOFF.md`.

## Project identity

- **Tên**: esp32-s3-vue-host
- **MCU target**: ESP32-S3-WROOM-1-N16R8 (16 MB OPI flash, 8 MB OPI PSRAM)
- **Mục đích**: standalone Wi-Fi AP + HTTP host làm "infrastructure half" cho
  experimental PS4 Vue-After-Free setup. **Phase 1 only — static host, no exploit.**
- **Repo**: https://github.com/nlkcodenew/esp32-s3-vue-host (public)
- **Visibility**: public (per user explicit decision, không đổi private)
- **Phase hiện tại**: 1 (infrastructure) — software build verified, hardware chưa validate

## Hard constraints (đỪNG vi phạm)

1. **KHÔNG đụng `esp32-psfree/` (C3, jbps4 production)** ở `/home/mrlinh/hackps4/`.
   Repo này là GitHub `nlkcodenew/jbps4`, đang production PS4 9.00 jailbreak.
   C3 phải giữ nguyên — không modify, không flash, không commit.
2. **KHÔNG làm Phase 2** mà chưa có explicit approval từ user:
   - No DNS server (block Sony / captive portal DNS)
   - No Vue-After-Free payload hosting
   - No PS4 firmware detection
   - No payload injection / auto-jailbreak
   - No Lapse / Poopsploit / GoldHEN delivery
3. **KHÔNG đẩy payload exploit lên `data/vue/`** — đó là Phase 2+.
4. **KHÔNG push lên bất kỳ repo nào khác** ngoài `nlkcodenew/esp32-s3-vue-host`.
5. **KHÔNG rebuild firmware** trừ khi user yêu cầu — bản build hiện tại đang trong `firmware/`.

## Key paths (relative to `/home/mrlinh/hackps4/esp32-s3-vue-host/`)

| Path | Mô tả |
|---|---|
| `platformio.ini` | env=esp32s3_n16r8v, espressif32@7.0.1, lib me-no-dev/ESPAsyncWebServer ^3.6.0 |
| `partitions.csv` | 16 MB layout: app0 3 MB + app1 3 MB + spiffs 9.875 MB + coredump 64 KB |
| `boards/esp32s3_n16r8v.json` | custom board JSON (DIO 80 MHz + OPI PSRAM) |
| `src/main.cpp` | entry point, banner, AP + HTTP bring-up |
| `src/config.h` | SSID `vaf-host`, password `vaf-host-900`, AP `192.168.10.1` |
| `src/wifi_ap.{h,cpp}` | singleton softAP + DHCP |
| `src/http_server.{h,cpp}` | AsyncWebServer + chunked streaming |
| `src/diag.{h,cpp}` + `src/diag_page.h` | /diag JSON + /diag.html |
| `src/logger.{h,cpp}` | leveled logger, PSRAM-aware buffer |
| `data/vue/` | Phase 1 placeholder (3 README), served as `/vue/*` |
| `firmware/` | prebuilt binaries cho one-shot flash |
| `docs/SESSION_HANDOFF.md` | full context cho new session |
| `docs/HARDWARE_VALIDATION.md` | STEP 1-10 procedure |

## Default network identity

| Setting | Value |
|---|---|
| AP SSID | `vaf-host` |
| AP password | `vaf-host-900` |
| AP IP | `192.168.10.1/24` |
| DHCP | automatic via softAP |
| HTTP port | 80 |

## Test endpoints (khi flash xong)

```
GET /                  → landing HTML
GET /diag              → JSON snapshot (~600 B)
GET /diag.html         → HTML view
GET /vue/README.txt    → placeholder content
GET /vue/assets/README.txt
GET /missing           → 404 plain text
```

## Nếu user quay lại với "đã cắm ESP32-S3"

Đọc `docs/HARDWARE_VALIDATION.md` và chạy STEP 1-10.
Nếu discovery tìm thấy ESP32-S3, tiếp tục; nếu không, dừng và báo cáo.

## Nếu user muốn Phase 2

**DỪNG.** Xin explicit scope trước khi làm bất kỳ thay đổi nào.
