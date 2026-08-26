# Phase 1 Hardware Validation — Procedure + Result

> File này vừa là procedure vừa là result log. New agent/session sẽ fill
> các ô trống dưới đây khi user cắm ESP32-S3 vào USB.

---

## Pre-flight: C3 integrity check (BẮT BUỘC trước khi flash S3)

Chạy 2 lệnh này trước khi bắt đầu. Output phải match đúng:

```bash
cd /home/mrlinh/hackps4/esp32-psfree
git status --short
# Expected: empty (no output)

git rev-parse HEAD
# Expected: 47faa3889c42560ca6ba54d4e31ea5d671a3bb6b
```

Nếu KHÔNG match → **DỪNG**, điều tra trước khi flash S3 (có thể session trước đã vô tình sửa C3).

---

## STEP 1 — Device discovery

### Commands
```bash
ls -la /dev/ttyACM* /dev/ttyUSB* /dev/tty.SLAB* 2>&1
lsusb | grep -iE "303a|espressif|cp210|ch34"
ls /sys/class/tty/ | grep -E "tty(ACM|USB|SLAB|AMA)"
dmesg | tail -100 | grep -iE "usb|cp210|ch34|esp32|espressif"
```

### Expected
- Một `/dev/ttyACM0` hoặc `/dev/ttyUSB0` xuất hiện
- `lsusb` thấy dòng với VID `0x303A` (Espressif native USB) HOẶC CP210x/CH340

### Result (điền khi chạy)
- **Device path**: `________________`
- **USB VID:PID**: `____:____`
- **Board/chip**: `________________`
- **Mô tả khác** (nếu có): `________________`

### Failure handling
Nếu **không** tìm thấy ESP32-S3 → **DỪNG**. Báo cáo user. KHÔNG fake.

---

## STEP 2 — Flash

### Pre-check
```bash
cd /home/mrlinh/hackps4/esp32-s3-vue-host
ls -la firmware/
# Expected: bootloader.bin (~14 KB), partitions.bin (~3 KB), firmware.bin (~753 KB), littlefs.bin (~10 MB)
```

### Method A — esptool one-shot (KHUYẾN NGHỊ, vì partition table CHƯA từng flash)
```bash
DEVICE=/dev/ttyACM0    # hoặc giá trị từ STEP 1
esptool.py --chip esp32-s3 --port $DEVICE --baud 921600 \
  --before default_reset --after hard_reset \
  write_flash 0x0000   firmware/bootloader.bin \
             0x8000   firmware/partitions.bin \
             0x10000  firmware/firmware.bin \
             0x610000 firmware/littlefs.bin
```

### Method B — PlatformIO upload (chỉ dùng nếu partition table đã đúng trên board)
```bash
~/.platformio/penv/bin/pio run -e esp32s3_n16r8v -t upload
```
**KHÔNG dùng Method B cho lần flash đầu** — PIO không flash `partitions.bin`.

### Method C — manual bootloader mode (nếu cả 2 trên fail)
1. Hold **BOOT** button (GPIO0)
2. Press & release **RESET** button
3. Release **BOOT** button → ESP32-S3 vào download mode
4. Chạy `esptool.py --chip esp32-s3 --port $DEVICE --baud 921600 erase_flash` (tuỳ chọn)
5. Chạy lại Method A

### Result
- **Method used**: `________`
- **Exit code**: `____`
- **esptool output** (last 10 lines):
  ```
  ____________________
  ```

### Failure handling
- Nếu "Failed to connect" → check device path, try lower baud (115200), try manual bootloader
- Nếu "Invalid magic byte" → board không phải ESP32-S3, DỪNG

---

## STEP 3 — Serial validation

### Open monitor
```bash
minicom -D /dev/ttyACM0 -b 115200
# hoặc
~/.platformio/penv/bin/pio device monitor -p /dev/ttyACM0 -b 115200
```

### Reset board
Nhấn RESET button (hoặc `esptool.py --chip esp32-s3 --port $DEVICE run`).

### Expected boot log
```
==============================================
 ESP32-S3 Vue-After-Free Host  v0.1.0-phase1
 built Aug 26 2026 ...
 chip: ESP32-S3 rev=... cores=2 flash=... KB psram=... KB
 free heap: ... KB  free psram: ... KB
==============================================
[      0.123][I][FS]   LittleFS mounted: total=10112 KB used=2 KB
[      0.456][I][WIFI] AP up: ssid=vaf-host ... ip=192.168.10.1 mac=AA:BB:...
[      0.567][I][HTTP] AsyncWebServer started on port 80
[      0.600][I][MAIN] Phase 1 ready. AP=vaf-host @ 192.168.10.1
```

### Checklist
- [ ] ESP32-S3 boots successfully (banner in < 1s)
- [ ] 16 MB flash detected (`flash=16384 KB` hoặc `flash=16777216 B`)
- [ ] 8 MB PSRAM detected (`psram=8192 KB` hoặc `psram=8388608 B`)
- [ ] Firmware version/banner displayed (`v0.1.0-phase1`)
- [ ] LittleFS mounted successfully (`[FS] LittleFS mounted: total=...`)
- [ ] Wi-Fi AP starts (`[WIFI] AP up`)
- [ ] AP IP = 192.168.10.1 (trong `[WIFI]` log)
- [ ] HTTP server starts (`[HTTP] AsyncWebServer started`)
- [ ] No panic
- [ ] No WDT reset
- [ ] No boot loop (chờ 30s, board vẫn ổn định)

### Result
- **Complete boot log**:
  ```
  ____________________
  ____________________
  ____________________
  ```
- **PASS/FAIL**: `_____`
- **Notes**: `________________`

---

## STEP 4 — PSRAM validation

```bash
# Từ host sau khi connect vào AP (xem STEP 5)
curl -s http://192.168.10.1/diag | python3 -m json.tool
```

### Expected (values từ `psramBytes`, `freePsram`, `freeHeap`)
- `psramBytes` ≈ **8388608** (8 MB)
- `freeHeap` ≥ **100000** (≥100 KB free internal)
- `freePsram` > **4000000** (≥4 MB free PSRAM, vì chỉ allocate 1 KB cho logger)

### Checklist
- [ ] `psramBytes ≈ 8388608`
- [ ] `freeHeap > 100000`
- [ ] `freePsram` > 4 MB
- [ ] KHÔNG có growth heap sau khi vài /diag request (heap stable)

### Result
```
psramBytes:    _______
freeHeap:      _______
freePsram:     _______
freeHeap after 10 /diag requests:  _______
```
- **PASS/FAIL**: `_____`

---

## STEP 5 — Client test (host = wlp2s0)

### Connect
```bash
nmcli device wifi connect vaf-host password vaf-host-900
# Hoặc:
nmcli device wifi rescan                          # nếu không thấy vaf-host
nmcli device wifi connect vaf-host password vaf-host-900
```

### Verify DHCP
```bash
ip -br addr show wlp2s0
# Expect: 192.168.10.X (X thường là 2-10)
ip route
# Expect: default via 192.168.10.1 dev wlp2s0
nmcli -f IP4.ADDRESS,IP4.GATEWAY,IP4.DNS connection show --active
```

### Verify ESP32 sees client
```bash
curl -s http://192.168.10.1/diag | python3 -c "import sys,json; d=json.load(sys.stdin); print('stations:', d['stations'])"
# Expect: stations >= 1
```

### Checklist
- [ ] Client connects to `vaf-host`
- [ ] Client gets IP `192.168.10.X`
- [ ] Gateway = `192.168.10.1`
- [ ] DNS (any value, since no DNS server)
- [ ] ESP32 station count ≥ 1

### Result
- **Client IP**: `____________`
- **Gateway**: `____________`
- **DNS**: `____________`
- **ESP32 stations**: `_____`
- **PASS/FAIL**: `_____`

---

## STEP 6 — HTTP test

Từ host đã connect ở STEP 5.

```bash
AP=http://192.168.10.1

# Existing endpoints
curl -s -o /dev/null -w "GET /             -> %{http_code}\n" $AP/
curl -s -o /dev/null -w "GET /diag         -> %{http_code}\n" $AP/diag
curl -s -o /dev/null -w "GET /diag.html    -> %{http_code}\n" $AP/diag.html
curl -s -o /dev/null -w "GET /vue/README.txt -> %{http_code}\n" $AP/vue/README.txt

# Missing path
curl -s -o /dev/null -w "GET /missing.png  -> %{http_code}\n" $AP/missing.png

# Parent-traversal rejection
curl -s -o /dev/null -w "GET /../../../etc/passwd -> %{http_code}\n" $AP/../../../etc/passwd

# Body content check
curl -s $AP/diag | python3 -m json.tool | head -20
curl -s $AP/vue/README.txt
```

### Expected codes
| Request | Expected |
|---|---|
| `GET /` | 200 |
| `GET /diag` | 200 |
| `GET /diag.html` | 200 |
| `GET /vue/README.txt` | 200 |
| `GET /missing.png` | 404 |
| `GET /../../../etc/passwd` | 400 |

### Verify request logs trên ESP32 serial monitor
Expected lines (one per successful request):
```
[I][HTTP] GET /diag -> /diag  size=XXX mime=application/json
[I][HTTP] GET /diag.html -> /diag.html  size=XXX mime=text/html
[I][HTTP] GET / -> /index.html  size=XXX mime=text/html
[I][HTTP] 404 /missing.png  (ua=...)
[I][HTTP] 404 dir /vue/
```

### Checklist
- [ ] All 4 existing endpoints return 200
- [ ] `/missing.png` returns 404
- [ ] Parent-traversal returns 400
- [ ] `/diag` JSON parses
- [ ] Serial log shows each request

### Result
- **HTTP codes**:
  ```
  ____________________
  ```
- **Serial log excerpt**:
  ```
  ____________________
  ```
- **PASS/FAIL**: `_____`

---

## STEP 7 — Large-file streaming test

### Step 7.1 — Tạo 2 MB test file trong LittleFS
```bash
cd /home/mrlinh/hackps4/esp32-s3-vue-host
dd if=/dev/urandom of=data/vue/test.bin bs=1M count=2
~/.platformio/penv/bin/pio run -e esp32s3_n16r8v -t buildfs
# Reflash littlefs (không cần reflash firmware)
esptool.py --chip esp32-s3 --port /dev/ttyACM0 --baud 921600 \
  --before default_reset --after hard_reset \
  write_flash 0x610000 firmware/littlefs.bin
```

### Step 7.2 — Measure trước
```bash
curl -s http://192.168.10.1/diag | python3 -c "
import sys,json; d=json.load(sys.stdin)
print(f\"freeHeap={d['freeHeap']}  freePsram={d['freePsram']}  uptime={d['uptimeMs']}\")"
```

### Step 7.3 — Download và verify chunked
```bash
curl -v http://192.168.10.1/vue/test.bin -o /tmp/got.bin 2>&1 | grep -iE "transfer-encoding|content-length|HTTP/"
# Expect: Transfer-Encoding: chunked, NO Content-Length

diff -q data/vue/test.bin /tmp/got.bin
# Expect: no output (identical)

ls -la /tmp/got.bin
# Expect: 2097152 bytes
```

### Step 7.4 — Measure sau (sau 5 lần download)
```bash
# Repeat 5 times
for i in 1 2 3 4 5; do curl -s http://192.168.10.1/vue/test.bin -o /tmp/got_$i.bin; done
curl -s http://192.168.10.1/diag | python3 -c "
import sys,json; d=json.load(sys.stdin)
print(f\"freeHeap={d['freeHeap']}  freePsram={d['freePsram']}  uptime={d['uptimeMs']}\")"
```

### Checklist
- [ ] Test file 2 MB tạo được trong LittleFS
- [ ] Reflash littlefs OK
- [ ] Download dùng `Transfer-Encoding: chunked`
- [ ] File download identical (sha256 khớp)
- [ ] `freeHeap` KHÔNG giảm > 50 KB qua 5 download
- [ ] `freePsram` KHÔNG giảm (vì AsyncWebServer dùng internal heap cho buffer)

### Step 7.5 — Cleanup
```bash
cd /home/mrlinh/hackps4/esp32-s3-vue-host
rm data/vue/test.bin
~/.platformio/penv/bin/pio run -e esp32s3_n16r8v -t buildfs
# Reflash littlefs
esptool.py --chip esp32-s3 --port /dev/ttyACM0 --baud 921600 \
  --before default_reset --after hard_reset \
  write_flash 0x610000 firmware/littlefs.bin
# Verify removal
curl -s -o /dev/null -w "GET /vue/test.bin -> %{http_code}\n" http://192.168.10.1/vue/test.bin
# Expect: 404
```

### Result
- **Chunked transfer**: `yes / no`
- **Before**: freeHeap=_____ freePsram=_____ uptime=_____
- **After 5 downloads**: freeHeap=_____ freePsram=_____ uptime=_____
- **Heap delta**: _____ bytes (must be ≤ 50000)
- **Cleanup 404**: `yes / no`
- **PASS/FAIL**: `_____`

---

## STEP 8 — 10-minute soak test

### Background curl loop
```bash
cat > /tmp/soak.sh <<'EOF'
#!/bin/bash
END=$(($(date +%s) + 600))   # 10 minutes
COUNT=0
ERR=0
while [ $(date +%s) -lt $END ]; do
    CODE=$(curl -s -o /dev/null -w "%{http_code}" --max-time 5 http://192.168.10.1/diag)
    if [ "$CODE" != "200" ]; then
        ERR=$((ERR+1))
        echo "$(date +%H:%M:%S) ERROR $CODE" >&2
    fi
    COUNT=$((COUNT+1))
    sleep 1
done
echo "total=$COUNT  errors=$ERR"
EOF
chmod +x /tmp/soak.sh
/tmp/soak.sh
```

### Periodic diag snapshots (mỗi 2 phút)
```bash
# Chạy song song với soak loop (terminal khác):
for i in 1 2 3 4 5; do
    sleep 120
    echo "=== snapshot $i at $(date +%H:%M:%S) ==="
    curl -s http://192.168.10.1/diag | python3 -c "
import sys,json; d=json.load(sys.stdin)
print(f\"freeHeap={d['freeHeap']}  freePsram={d['freePsram']}  uptime={d['uptimeMs']}  requests={d['requests']}\")"
done
```

### Watch serial monitor
Trong quá trình soak, monitor serial phải KHÔNG có:
- `[E]` (error)
- WDT reset
- Guru Meditation / panic
- Disconnect/reconnect events từ station

### Checklist
- [ ] Soak 10 phút chạy không lỗi
- [ ] HTTP error count = 0 (hoặc < 1% tổng request)
- [ ] `freeHeap` ổn định (variation < 10 KB)
- [ ] `freePsram` không đổi
- [ ] Serial monitor không có `[E]`, panic, WDT
- [ ] ESP32 vẫn reachable sau 10 phút

### Result
- **Total requests**: `_____`
- **HTTP errors**: `_____`
- **freeHeap samples**:
  ```
  t=0min    _____
  t=2min    _____
  t=4min    _____
  t=6min    _____
  t=8min    _____
  t=10min   _____
  ```
- **Serial monitor notes**:
  ```
  ____________________
  ```
- **PASS/FAIL**: `_____`

---

## STEP 9 — PS4 network smoke test (OPTIONAL, chỉ nếu có PS4)

> Nếu user không có PS4 sẵn, skip step này và note "PS4 unavailable".

### Procedure
1. PS4 Settings → Network → Set Up Internet Connection → Use Wi-Fi → Custom
2. SSID = `vaf-host`, Password = `vaf-host-900`
3. IP Address: Automatic
4. DNS Settings: **Manual**, Primary = `192.168.10.1`, Secondary = (leave blank)
5. MTU: Automatic, Hostname: Do Not Specify
6. Test Internet Connection

### Expected
- "IP Address: Success" (DHCP works)
- "Internet: Failed" (OK — Phase 1 chưa có DNS, không forward internet)
- PS4 được list trong ESP32 station count

### DO NOT
- Launch Vue exploit
- Modify PS4 storage
- Install packages
- DNS thật (Phase 2 work)

### Result
- **PS4 FW version**: `_____`
- **PS4 obtained IP**: `_____`
- **Test Internet**: Success / Failed (ghi cả hai)
- **ESP32 station count after PS4 connect**: `_____`
- **ESP32 station count after PS4 disconnect**: `_____`
- **PASS/FAIL**: `_____`

---

## STEP 10 — Final report

Sau khi fill hết các step, ghi summary vào `docs/HARDWARE_VALIDATION_REPORT.md` (tạo file mới) với format:

```markdown
# Phase 1 Hardware Validation Report

**Date**: ___________
**Operator**: ___________
**ESP32-S3 device**: (VID:PID từ STEP 1)
**Firmware commit**: 0a11bd843f9dfb927cb7af06af06370722d4fc8b

## 1. Hardware ID
[copy từ STEP 1]

## 2. Flash result
[copy từ STEP 2]

## 3. Boot log
[copy từ STEP 3]

## 4. PSRAM runtime
[copy từ STEP 4]

## 5. Wi-Fi/AP + DHCP
[copy từ STEP 5]

## 6. HTTP results
[copy từ STEP 6]

## 7. Large-file streaming
[copy từ STEP 7]

## 8. 10-min soak
[copy từ STEP 8]

## 9. PS4 smoke (if performed)
[copy từ STEP 9]

## 10. PASS/FAIL table
| Item | Status |
|---|---|
| ESP32-S3 boots | PASS/FAIL |
| 16 MB flash detected | PASS/FAIL |
| 8 MB PSRAM detected | PASS/FAIL |
| LittleFS mounted | PASS/FAIL |
| Wi-Fi AP starts | PASS/FAIL |
| DHCP works | PASS/FAIL |
| HTTP server | PASS/FAIL |
| /diag JSON | PASS/FAIL |
| /vue/* streaming | PASS/FAIL |
| Large-file streaming (2 MB) | PASS/FAIL |
| 10-min soak | PASS/FAIL |
| PS4 smoke (if applicable) | PASS/FAIL/N-A |

## 11. ESP32-C3 production project was not modified or flashed.
```

Commit report vào `esp32-s3-vue-host` (KHÔNG đụng C3):
```bash
cd /home/mrlinh/hackps4/esp32-s3-vue-host
git add docs/HARDWARE_VALIDATION_REPORT.md docs/HARDWARE_VALIDATION.md
git commit -m "Phase 1 hardware validation report

- All 10 STEP results filled
- C3 repo integrity verified before + after
- Pass/Fail table at bottom"
git push origin main
```

---

## Sau khi xong: post-flight C3 integrity check (BẮT BUỘC)

```bash
cd /home/mrlinh/hackps4/esp32-psfree
git status --short
# Expected: empty
git rev-parse HEAD
# Expected: 47faa3889c42560ca6ba54d4e31ea5d671a3bb6b
gh api repos/nlkcodenew/jbps4/commits/main --jq .sha
# Expected: 47faa3889c42560ca6ba54d4e31ea5d671a3bb6b
```

**ESP32-C3 production project was not modified or flashed.**
