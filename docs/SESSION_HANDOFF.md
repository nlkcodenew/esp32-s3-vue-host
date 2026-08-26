# Session Handoff — esp32-s3-vue-host

Tài liệu này cho một agent / session mới biết:
- Project này là gì, đã làm gì, đang ở đâu
- User đã quyết những gì
- Cần làm gì tiếp theo khi user cắm ESP32-S3

---

## 1. Project identity

| Field | Value |
|---|---|
| Name | esp32-s3-vue-host |
| Repo | https://github.com/nlkcodenew/esp32-s3-vue-host (public) |
| MCU | ESP32-S3-WROOM-1-N16R8 (16 MB OPI flash, 8 MB OPI PSRAM) |
| Purpose | Wi-Fi AP + HTTP host, infrastructure half cho experimental PS4 Vue-After-Free setup |
| Phase | **1 (static host only)** — build PASS, hardware validation **NOT DONE** |
| License | MIT (source) — no Vue exploit payload bundled |

## 2. Workspace location

Toàn bộ source ở `/home/mrlinh/hackps4/esp32-s3-vue-host/`. Workspace `/home/mrlinh/hackps4/` chứa 5 thư mục con:

```
/home/mrlinh/hackps4/
├── esp32-psfree/                ← C3 production (GitHub: nlkcodenew/jbps4)
│                                   KHÔNG ĐƯỢC ĐỤNG — explicit user constraint
├── esp32-s3-vue-host/           ← project này (GitHub: nlkcodenew/esp32-s3-vue-host)
├── psfree/                      ← upstream clone (tham chiếu)
├── _archive/esp32-psjb-2026-08-26/  ← archived failed experimental project
└── _research/                   ← Vue-After-Free + ESP8266 reference clones
```

Mỗi thư mục có `.git/` riêng (nếu là repo) — không có umbrella repo, không lẫn.

## 3. State tại thời điểm handoff (2026-08-26)

### 3.1 Phase 1 — software build (DONE)

| Item | Value | Evidence |
|---|---|---|
| PlatformIO build | SUCCESS | `.pio/build/esp32s3_n16r8v/` |
| RAM usage | 43 476 B / 327 680 B (13.3%) | PlatformIO output |
| Flash usage | 770 633 B / 3 145 728 B (24.5%) | PlatformIO output |
| LittleFS image | 10 354 688 B | `firmware/littlefs.bin` |
| Source LOC | 888 lines (10 file .h/.cpp) | `wc -l src/*` |
| Git status (local) | clean | `git status` |
| Git HEAD (local) | `0a11bd843f9dfb927cb7af06af06370722d4fc8b` | `git rev-parse HEAD` |
| Git HEAD (remote) | `0a11bd843f9dfb927cb7af06af06370722d4fc8b` | `gh api ... commits/main` |
| Prebuilt artifacts | 4 files in `firmware/` | sha256 in commit msg |

### 3.2 Phase 1 — hardware validation (NOT DONE)

| STEP | Status | Note |
|---|---|---|
| 1 — Device discovery | **BLOCKED** | User quên cắm ESP32-S3 trước khi đi làm |
| 2 — Flash | NOT STARTED | |
| 3 — Serial boot log | NOT STARTED | |
| 4 — PSRAM runtime | NOT STARTED | |
| 5 — Client + DHCP | NOT STARTED | |
| 6 — HTTP test | NOT STARTED | |
| 7 — Large-file streaming | NOT STARTED | |
| 8 — 10-min soak | NOT STARTED | |
| 9 — PS4 smoke | NOT STARTED | sẽ skip nếu không có PS4 |
| 10 — Final report | NOT STARTED | |

### 3.3 ESP32-C3 (production) — UNTOUCHED

| Item | Value |
|---|---|
| Repo | https://github.com/nlkcodenew/jbps4 (public, đã đổi từ private) |
| Local HEAD | `47faa3889c42560ca6ba54d4e31ea5d671a3bb6b` |
| Remote HEAD | `47faa3889c42560ca6ba54d4e31ea5d671a3bb6b` (MATCH) |
| Files changed | 0 (clean) |
| Original file mtimes | tất cả `2026-08-22 10:46–10:54` (từ trước session này) |

**ESP32-C3 production project was not modified or flashed.**

## 4. Decision log (đã quyết, KHÔNG thay đổi khi chưa hỏi user)

| # | Decision | Rationale |
|---|---|---|
| D1 | Project mới `esp32-s3-vue-host/` ở workspace `/home/mrlinh/hackps4/` | User yêu cầu tách biệt, không lẫn với C3 |
| D2 | Repo GitHub riêng `nlkcodenew/esp32-s3-vue-host` | Tránh conflict với `jbps4` (đã có C3 code khác SHA) |
| D3 | Visibility **public** cho cả 2 repo | User explicit "để nguyên cả hai là public" |
| D4 | `esp32-psjb/` archive sang `_archive/esp32-psjb-2026-08-26/` chứ KHÔNG delete | 91 MB preserved (8 PHASE reports + chain code) |
| D5 | Phase 1 không làm DNS / captive portal / exploit | User scope: "Static host first, exploit logic later" |
| D6 | Custom board JSON trong `boards/esp32s3_n16r8v.json` | PlatformIO không có sẵn variant N16R8V |
| D7 | AP IP `192.168.10.1` (không phải `10.1.1.1` như C3) | Tránh IP collision khi test 2 board cùng bàn |
| D8 | Use `me-no-dev/ESPAsyncWebServer ^3.6.0` (không phải `^1.3.0`) | 1.3.0 không có trên registry, 3.6.0 là bản ổn định |
| D9 | Streaming qua `req->beginResponse(File, path, mime)` | AsyncWebServer chunked transfer, không load whole file vào RAM |
| D10 | HTTP server chỉ dùng internal heap cho transient buffers; PSRAM chỉ cho logger | Không waste PSRAM |

## 5. Known issues / gotchas (đã fix, nhưng new agent cần biết)

| # | Issue | Fix |
|---|---|---|
| G1 | `LOG_I` undefined trong `logger.cpp` | Dùng macro `VAH_LOG_I` (logger.h define) thay vì `LOG_I` |
| G2 | `FSInfo` không tồn tại trong LittleFS mới | Dùng `LittleFS.totalBytes()` + `usedBytes()` trực tiếp |
| G3 | `kDiagHtmlPage` declare trùng `extern` + `inline constexpr` | Chỉ declare trong `diag_page.h` là `static constexpr`, include từ `diag.h` |
| G4 | `req->beginResponse(File, String)` ambiguous | Truyền đủ 3 args: `(File, path, String(mime))` |
| G5 | ArduinoJson không trong lib_deps, không cần | Xoá include khỏi `http_server.cpp` |
| G6 | Partitions.csv off-by-one (otadata tràn vào app0) | Standard layout: nvs 0x5000 → otadata 0xe000 → app0 0x10000 |
| G7 | `partition.bin` chỉ flash qua `esptool.py write_flash 0x8000`, PIO upload KHÔNG flash partition table | Document trong `docs/HARDWARE_VALIDATION.md` |

## 6. Build / flash commands (ready to copy-paste)

### Build
```bash
cd /home/mrlinh/hackps4/esp32-s3-vue-host
~/.platformio/penv/bin/pio run -e esp32s3_n16r8v                # app
~/.platformio/penv/bin/pio run -e esp32s3_n16r8v -t buildfs     # littlefs image
```

### Flash (one-shot, 4 binaries)
```bash
DEVICE=/dev/ttyACM0    # adjust after STEP 1 discovery
esptool.py --chip esp32-s3 --port $DEVICE --baud 921600 \
  --before default_reset --after hard_reset \
  write_flash 0x0000   firmware/bootloader.bin \
             0x8000   firmware/partitions.bin \
             0x10000  firmware/firmware.bin \
             0x610000 firmware/littlefs.bin
```

### Normal PlatformIO upload (alternative, writes app + LittleFS but NOT partition table)
```bash
~/.platformio/penv/bin/pio run -e esp32s3_n16r8v -t upload
```
**CHÚ Ý**: nếu dùng PIO upload, partition table KHÔNG được flash — chỉ an toàn khi partition layout KHÔNG đổi. Vì layout hiện tại chưa từng flash lên board trước đó, **bắt buộc dùng esptool one-shot**.

### Serial monitor
```bash
minicom -D /dev/ttyACM0 -b 115200
# hoặc: ~/.platformio/penv/bin/pio device monitor -p /dev/ttyACM0 -b 115200
```

### Client connection (host's wlp2s0)
```bash
nmcli device wifi connect vaf-host password vaf-host-900
# IP sẽ là 192.168.10.x (DHCP từ softAP)
curl -s http://192.168.10.1/diag | python3 -m json.tool
```

## 7. Next steps cho new session (sau khi user cắm ESP32-S3)

1. Mở file `docs/HARDWARE_VALIDATION.md`.
2. Chạy STEP 1 — device discovery (`lsusb`, `/dev/tty*`).
3. Nếu tìm thấy ESP32-S3 → tiếp STEP 2 (flash) → STEP 3-10.
4. Nếu KHÔNG tìm thấy → **dừng**, báo cáo user. KHÔNG fake validation.
5. Trước khi flash, **xác nhận C3 vẫn intact**:
   ```bash
   cd /home/mrlinh/hackps4/esp32-psfree
   git status --short    # phải empty
   git rev-parse HEAD    # phải = 47faa3889c42560ca6ba54d4e31ea5d671a3bb6b
   ```
6. Sau khi validation xong, fill result vào `docs/HARDWARE_VALIDATION.md` rồi commit lại vào `esp32-s3-vue-host`.

## 8. Phase 2 — explicit STOP

**KHÔNG tự động làm Phase 2.** Mọi đề xuất Phase 2 phải có user explicit approval trước. Khi user duyệt Phase 2:
- Update README.md + AGENTS.md + SESSION_HANDOFF.md với Phase 2 status
- Viết `docs/PHASE2_PLAN.md` với scope rõ ràng
- Tạo branch riêng (`phase2-...`) để tránh ảnh hưởng main branch nếu user muốn
