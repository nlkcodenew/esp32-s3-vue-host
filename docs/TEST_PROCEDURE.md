# Phase 1 Test Procedure — esp32-s3-vue-host

This procedure validates the **infrastructure only**. No PS4 is required
for most checks; the PS4-specific items are marked `[PS4]`.

## Pre-requisites

- ESP32-S3-WROOM-1-N16R8 connected via USB
- A 2.4 GHz Wi-Fi client (laptop / phone) for `SSID vaf-host`
- Python 3 + esptool.py for flashing (`pip install esptool`)
- `curl` for HTTP checks
- Serial monitor (minicom, picocom, or PlatformIO monitor)

## 1. Build

```bash
cd esp32-s3-vue-host
~/.platformio/penv/bin/pio run -e esp32s3_n16r8v
~/.platformio/penv/bin/pio run -e esp32s3_n16r8v -t buildfs
```

Expected:
- `[SUCCESS] Took ~30 s`
- `.pio/build/esp32s3_n16r8v/firmware.bin`  (~750 KB)
- `.pio/build/esp32s3_n16r8v/bootloader.bin` (~14 KB)
- `.pio/build/esp32s3_n16r8v/partitions.bin` (~3 KB)
- `.pio/build/esp32s3_n16r8v/littlefs.bin`    (~10 MB image, mostly empty)

## 2. Flash (one-shot, all 4 images)

```bash
DEVICE=/dev/ttyACM0    # adjust if needed
BAUD=921600

esptool.py --chip esp32-s3 --port $DEVICE --baud $BAUD \
  --before default_reset --after hard_reset \
  write_flash 0x0000   firmware/bootloader.bin \
             0x8000   firmware/partitions.bin \
             0x10000  firmware/firmware.bin \
             0x610000 firmware/littlefs.bin
```

## 3. Serial boot verification

Open serial monitor (`minicom -D $DEVICE -b 115200`) and watch boot:

```
==============================================
 ESP32-S3 Vue-After-Free Host  v0.1.0-phase1
 built Aug 26 2026 ...
 chip: ESP32-S3 rev=...
 free heap: ... KB  free psram: ... KB
==============================================
[      0.123][I][FS]   LittleFS mounted: total=10112 KB used=2 KB
[      0.456][I][WIFI] AP up: ssid=vaf-host ... ip=192.168.10.1 mac=AA:BB:CC:DD:EE:FF
[      0.567][I][HTTP] AsyncWebServer started on port 80
[      0.600][I][MAIN] Phase 1 ready. AP=vaf-host @ 192.168.10.1
```

PASS criteria:
- Boot banner printed within 1 s of reset
- `[FS] LittleFS mounted` with non-zero total
- `[WIFI] AP up` with the configured SSID and IP
- `[HTTP] AsyncWebServer started`
- `[MAIN] Phase 1 ready`
- No `[E]` entries in the first second

## 4. Wi-Fi AP + DHCP

From a 2.4 GHz client:

```
1. Connect to SSID "vaf-host"  password "vaf-host-900"
2. Confirm the client gets an IP in 192.168.10.x (typically .2)
3. ping 192.168.10.1
```

Expected: ping < 5 ms. If not, check the serial log for `[WIFI]` errors.

## 5. HTTP endpoints

Replace `<AP>` with `192.168.10.1` (or `vaf-host` if mDNS works).

| Endpoint | Expected |
|---|---|
| `GET /` | 200, HTML landing with links |
| `GET /diag` | 200, JSON ~600 B with `version`, `apUp`, `stations`, etc. |
| `GET /diag.html` | 200, HTML view with values rendered |
| `GET /vue/` | 200, `data/vue/README.txt` content (or 404 — see note) |
| `GET /vue/README.txt` | 200, plain text content |
| `GET /missing.png` | 404 plain text |
| `GET /etc/passwd` | 200 (no parent-traversal check yet) **OR 400 if path contains `..`** |
| `GET /../../../etc/passwd` | 400 (rejected) |
| `GET /vue/assets/README.txt` | 200 |

Note: `/vue/` (directory listing) is **not** implemented in Phase 1;
serveStaticFile expects a file path. Use `/vue/README.txt` to confirm
the mount works.

### Streaming behavior

```bash
# Drop a large file and verify chunked transfer
dd if=/dev/urandom of=data/vue/test.bin bs=1M count=2
~/.platformio/penv/bin/pio run -e esp32s3_n16r8v -t buildfs
# (reflash littlefs.bin if needed)
curl -v http://192.168.10.1/vue/test.bin -o /tmp/got.bin
diff -q data/vue/test.bin /tmp/got.bin   # must say nothing
curl -vI http://192.168.10.1/vue/test.bin 2>&1 | grep -iE "transfer-encoding|content-length"
# Expect: Transfer-Encoding: chunked  (no Content-Length set, AsyncWebServer streams)
```

Memory check during streaming (serial monitor should show stable
free heap; no growth during the request):

```
[      ...][I][HTTP] GET /vue/test.bin -> /vue/test.bin  size=2097152 mime=application/octet-stream
```

## 6. /diag snapshot test

```bash
curl -s http://192.168.10.1/diag | python3 -m json.tool
```

Expected (sample values):

```json
{
  "version": "0.1.0-phase1",
  "built":   "Aug 26 2026 ...",
  "chipModel": "9",
  "flashBytes": 16777216,
  "psramBytes": 8388608,
  "freeHeap": 250000,
  "freePsram": 7000000,
  "minFreeHeap": 220000,
  "apUp": true,
  "apIp": "192.168.10.1",
  "stations": 1,
  "firstRssi": -55,
  "littlefsTotal": 10354688,
  "littlefsUsed": 2048,
  "requests": 7,
  "lastPath": "/diag",
  "uptimeMs": 12345
}
```

Validation:
- `apUp: true`
- `requests` increments on each call
- `lastPath` reflects the URL just served
- `freeHeap` does not drop below ~100 KB
- `littlefsTotal > 0`

## 7. `[PS4]` PS4 client smoke test (optional Phase 1 step)

If a PS4 running firmware 7.00–13.00 is available:

```
1. Settings → Network → Set Up Internet Connection → Use Wi-Fi → Custom
2. SSID = vaf-host   Password = vaf-host-900
3. IP Address Settings: Automatic
4. DHCP Host Name: Do not Specify
5. DNS Settings: Automatic (or Manual with 192.168.10.1)
6. MTU Settings: Automatic
7. Proxy Server: Do Not Use
8. Test Internet Connection
```

PASS criteria (PS4-side):
- PS4 obtains an IP in 192.168.10.x
- PS4 reports "IP Address: Success"
- PS4 reports "Internet: Failed" — **this is expected** since we do
  not forward internet traffic (and Phase 1 does not implement DNS
  blocking — Sony servers would simply time out / be unreachable).

**Do NOT proceed to launching Vue.** Vue-After-Free setup is documented
in the official repo and is Phase 2 work that requires explicit
approval per project scope.

## 8. Heap-stability soak test

```bash
# From connected client
while true; do curl -s -o /dev/null http://192.168.10.1/diag; sleep 1; done
```

Watch serial monitor:
- `freeHeap` in /diag should stabilize after the first ~10 requests
  (warmup cost from internal heap fragmentation)
- No monotonic decline over 10 minutes

## 9. Known limitations (Phase 1)

- No DNS server → PS4 will get no DNS resolution, only LAN-side.
  Vue launches on any network (per official README) so this is OK for
  Phase 1, but real usage would need a DNS responder.
- No `serveStaticFile` directory listing — `GET /vue/` returns 404.
- No captive portal probe responses (`/generate_204` etc.) — Vue does
  not require these per its docs; a real captive portal would.
- No request body support (POST/PUT) — Vue is GET-only.
- No HTTPS — Phase 1 is HTTP-only.

## 10. PASS / FAIL gate

Phase 1 is **complete** only when:

- [ ] Build succeeds (`pio run -e esp32s3_n16r8v`)
- [ ] All 4 build artifacts generated
- [ ] Flash succeeds on first try
- [ ] Serial boot log shows `[MAIN] Phase 1 ready` within 1 s
- [ ] AP visible as `vaf-host`
- [ ] DHCP gives the client a 192.168.10.x IP
- [ ] All HTTP endpoints in §5 return expected codes
- [ ] `/diag` JSON parses cleanly
- [ ] Streaming a 2 MB file over `/vue/` does not fragment internal RAM
- [ ] Heap stays > 100 KB during 10-min soak
- [ ] ESP32-C3 (jbps4) project untouched (separate sanity check)
