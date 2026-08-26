#include "http_server.h"
#include "logger.h"
#include "config.h"
#include "diag_page.h"

namespace vah {

namespace {

// MIME resolver — minimal set; falls back to application/octet-stream.
const char *mimeFor(const String &path) {
    if (path.endsWith(".html")) return "text/html; charset=utf-8";
    if (path.endsWith(".htm"))  return "text/html; charset=utf-8";
    if (path.endsWith(".css"))  return "text/css; charset=utf-8";
    if (path.endsWith(".js"))   return "application/javascript";
    if (path.endsWith(".mjs"))  return "application/javascript";
    if (path.endsWith(".json")) return "application/json";
    if (path.endsWith(".txt"))  return "text/plain; charset=utf-8";
    if (path.endsWith(".cache"))return "text/cache-manifest";
    if (path.endsWith(".ttf"))  return "font/ttf";
    if (path.endsWith(".otf"))  return "font/otf";
    if (path.endsWith(".woff2"))return "font/woff2";
    if (path.endsWith(".png"))  return "image/png";
    if (path.endsWith(".jpg"))  return "image/jpeg";
    if (path.endsWith(".jpeg")) return "image/jpeg";
    if (path.endsWith(".gif"))  return "image/gif";
    if (path.endsWith(".svg"))  return "image/svg+xml";
    if (path.endsWith(".bin"))  return "application/octet-stream";
    if (path.endsWith(".elf"))  return "application/octet-stream";
    if (path.endsWith(".dat"))  return "application/octet-stream";
    if (path.endsWith(".mp4"))  return "video/mp4";
    if (path.endsWith(".m3u8")) return "application/x-mpegURL";
    return "application/octet-stream";
}

// Translate a public URL path into a LittleFS path.
//   /             -> /index.html
//   /vue/foo.js   -> /vue/foo.js    (served from data/vue/foo.js)
//   /diag         -> (handler)
//   /diag.html    -> (handler)
String toFsPath(const String &url) {
    String p = url;
    if (p == "/") p = "/index.html";
    return p;
}

// Send a JSON document with the given content-length and Content-Type.
// Writes in one shot, since diag JSON is small (<2 KB).
void sendJson(AsyncWebServerRequest *req, const String &body) {
    AsyncWebServerResponse *r = req->beginResponse(200, "application/json", body);
    r->addHeader("Cache-Control", "no-store");
    req->send(r);
}

}  // namespace

bool HttpServer::begin(uint16_t port) {
    if (started_) return true;

    // Server may be constructed with port in constructor; we expose begin() for symmetry.
    // AsyncWebServer was constructed with port 80; if mismatch, log a warning.
    if (port != 80) {
        VAH_LOG_W("HTTP", "begin() port=%u differs from constructor port=80 (singleton)", port);
    }

    // ---- Static file routes -------------------------------------------
    // /vue/* serves data/vue/* via streaming. We mount a "catch-all" handler
    // that also handles /. The handler resolves a FS path, checks
    // LittleFS.exists(), then streams the file.
    auto serveStatic = [](AsyncWebServerRequest *req) {
        const String &url = req->url();
        String fsPath = toFsPath(url);

        // Refuse parent-traversal hard
        if (fsPath.indexOf("..") >= 0) {
            VAH_LOG_W("HTTP", "reject path with '..': %s", url.c_str());
            req->send(400, "text/plain", "bad path");
            return;
        }

        // Stat
        File f = LittleFS.open(fsPath, "r");
        if (!f || !f.isDirectory() == false) {
            if (!f) {
                VAH_LOG_I("HTTP", "404 %s  (ua=%s)", url.c_str(),
                          req->header("User-Agent") ? req->header("User-Agent") : "-");
                req->send(404, "text/plain", "not found");
                return;
            }
            // It's a directory — try /index.html inside it
            if (f.isDirectory()) {
                f.close();
                fsPath += "/index.html";
                f = LittleFS.open(fsPath, "r");
                if (!f) {
                    VAH_LOG_I("HTTP", "404 dir %s", url.c_str());
                    req->send(404, "text/plain", "not found");
                    return;
                }
            }
        }

        size_t sz = f.size();
        const char *mt = mimeFor(fsPath);
        VAH_LOG_I("HTTP", "GET %s -> %s  size=%u mime=%s",
                  url.c_str(), fsPath.c_str(), (unsigned)sz, mt);

        // AsyncWebServer's File-backed send does chunked streaming.
        // The library does NOT load the whole file into SRAM.
        AsyncWebServerResponse *resp = req->beginResponse(f, fsPath, String(mt));
        if (resp) {
            // For /vue/* set a hint cache; for HTML set no-cache
            if (String(mt).startsWith("text/html")) {
                resp->addHeader("Cache-Control", "no-cache");
            }
            req->send(resp);
        } else {
            f.close();
            req->send(500, "text/plain", "send init failed");
        }

        Logger::instance().recordRequest(url.c_str());
    };

    server_.onNotFound(serveStatic);

    // ---- /diag (JSON) ----
    server_.on(kDiagJsonPath, HTTP_GET, [](AsyncWebServerRequest *req) {
        WifiStats w = vah::WifiAp::singleton().stats();
        DiagSnapshot s = buildDiagSnapshot(w);
        // Allocate response buffer in PSRAM if available to avoid heap pressure
        static const size_t kJsonCap = 2048;
        char *buf = (char*)malloc(kJsonCap);
        if (!buf) { req->send(500, "text/plain", "oom"); return; }
        size_t n = diagToJson(s, buf, kJsonCap);
        String body(n ? buf : "{}");
        free(buf);
        Logger::instance().recordRequest(req->url().c_str());
        sendJson(req, body);
    });

    // ---- /diag.html (HTML view) ----
    server_.on(kDiagHtmlPath, HTTP_GET, [](AsyncWebServerRequest *req) {
        WifiStats w = vah::WifiAp::singleton().stats();
        DiagSnapshot s = buildDiagSnapshot(w);

        // Build a small JSON, then substitute placeholders. We use the JSON
        // itself to avoid duplication of formatter logic.
        static const size_t kJsonCap = 2048;
        char *jbuf = (char*)malloc(kJsonCap);
        if (!jbuf) { req->send(500, "text/plain", "oom"); return; }
        size_t n = diagToJson(s, jbuf, kJsonCap);
        (void)n;

        // Parse values out of JSON for HTML substitution. Cheap because
        // we know the schema.
        auto grab = [&](const char *key, char *dst, size_t cap) -> bool {
            const char *p = strstr(jbuf, key);
            if (!p) return false;
            p = strchr(p, ':');
            if (!p) return false;
            ++p;
            while (*p == ' ' || *p == '"') ++p;
            size_t i = 0;
            while (*p && *p != '"' && *p != ',' && *p != '}' && i + 1 < cap) {
                dst[i++] = *p++;
            }
            dst[i] = '\0';
            return i > 0;
        };

        char v_ver[64], v_ts[64], v_chip[32], v_flash[16], v_psram[16];
        char v_heap[16], v_fp[16], v_mfh[16];
        char v_ap[8], v_ip[24], v_st[8];
        char v_lf[24], v_rq[16], v_lp[80], v_up[24];
        bool okv =
            grab("\"version\"",   v_ver,  sizeof(v_ver))  &&
            grab("\"built\"",     v_ts,   sizeof(v_ts))   &&
            grab("\"chipModel\"", v_chip, sizeof(v_chip)) &&
            grab("\"flashBytes\"",v_flash,sizeof(v_flash))&&
            grab("\"psramBytes\"",v_psram,sizeof(v_psram))&&
            grab("\"freeHeap\"",  v_heap, sizeof(v_heap)) &&
            grab("\"freePsram\"", v_fp,   sizeof(v_fp))   &&
            grab("\"minFreeHeap\"",v_mfh, sizeof(v_mfh)) &&
            grab("\"apUp\"",      v_ap,   sizeof(v_ap))   &&
            grab("\"apIp\"",      v_ip,   sizeof(v_ip))   &&
            grab("\"stations\"",  v_st,   sizeof(v_st))   &&
            grab("\"littlefsTotal\"", v_lf, sizeof(v_lf)) &&
            grab("\"requests\"",  v_rq,   sizeof(v_rq))   &&
            grab("\"lastPath\"",  v_lp,   sizeof(v_lp))   &&
            grab("\"uptimeMs\"",  v_up,   sizeof(v_up));
        if (!okv) {
            // Fallback: minimal placeholder
            strncpy(v_ver, VAH_VERSION, sizeof(v_ver));
            strncpy(v_ts,  VAH_BUILD_TS, sizeof(v_ts));
            snprintf(v_ip,  sizeof(v_ip),  "%u.%u.%u.%u", w.apIp[0], w.apIp[1], w.apIp[2], w.apIp[3]);
            snprintf(v_ap,  sizeof(v_ap),  "%s", w.up ? "up" : "off");
        }

        // String-replace placeholders in the HTML template
        String page = String(kDiagHtmlPage);
        page.replace("__V__",   v_ver);
        page.replace("__TS__",  v_ts);
        page.replace("__CHIP__",v_chip);
        page.replace("__FLASH__",v_flash);
        page.replace("__PSRAM__",v_psram);
        page.replace("__HEAP__",v_heap);
        page.replace("__FPS__", v_fp);
        page.replace("__MFH__", v_mfh);
        page.replace("__AP__",  v_ap);
        page.replace("__IP__",  v_ip);
        page.replace("__ST__",  v_st);
        page.replace("__LF__",  v_lf);
        page.replace("__RQ__",  v_rq);
        page.replace("__LP__",  v_lp);
        page.replace("__UP__",  v_up);

        free(jbuf);

        AsyncWebServerResponse *r = req->beginResponse(200, "text/html; charset=utf-8", page);
        r->addHeader("Cache-Control", "no-store");
        Logger::instance().recordRequest(req->url().c_str());
        req->send(r);
    });

    // ---- / (placeholder landing) -------------------------------------
    server_.on("/", HTTP_GET, [](AsyncWebServerRequest *req) {
        Logger::instance().recordRequest(req->url().c_str());
        const char *body =
            "<!doctype html><meta charset=utf-8><title>vaf-host</title>"
            "<style>body{font-family:system-ui;background:#0e1116;color:#e6edf3;"
            "display:flex;height:100vh;align-items:center;justify-content:center;"
            "margin:0}h1{font-weight:500;color:#7ee787}</style>"
            "<h1>vaf-host · Phase 1</h1>"
            "<p style=\"text-align:center\">"
            "<a href=/diag style=\"color:#79c0ff\">/diag</a> · "
            "<a href=/diag.html style=\"color:#79c0ff\">/diag.html</a> · "
            "<a href=/vue/ style=\"color:#79c0ff\">/vue/</a>"
            "</p>";
        req->send(200, "text/html; charset=utf-8", body);
    });

    // ---- Generic 404 ----------------------------------------------------
    server_.on("/404", HTTP_GET, [](AsyncWebServerRequest *req) {
        req->send(404, "text/plain", "not found");
    });

    server_.begin();
    started_ = true;
    VAH_LOG_I("HTTP", "AsyncWebServer started on port 80");
    return true;
}

void HttpServer::end() {
    if (started_) {
        server_.end();
        started_ = false;
        VAH_LOG_I("HTTP", "AsyncWebServer stopped");
    }
}

void HttpServer::refreshDiagPage(const WifiStats & /*wifi*/) {
    // Static page is re-rendered per-request, no caching needed.
}

}  // namespace vah
