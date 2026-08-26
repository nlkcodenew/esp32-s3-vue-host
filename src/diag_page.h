// Embedded HTML for /diag.html — kept as a single const string to avoid
// pulling in a templating engine. Safe (escaped values are baked in at build).
#pragma once

namespace vah {

static constexpr const char *kDiagHtmlPage = R"HTML(<!doctype html>
<html lang=en">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>vaf-host diag</title>
<style>
  body{font-family:system-ui,sans-serif;background:#0e1116;color:#e6edf3;margin:0;padding:1.25rem}
  h1{margin:0 0 0.5rem;font-size:1.1rem;color:#7ee787}
  h2{font-size:0.9rem;margin:1rem 0 0.4rem;color:#79c0ff;border-bottom:1px solid #30363d;padding-bottom:0.2rem}
  table{border-collapse:collapse;width:100%;max-width:480px}
  td{padding:0.2rem 0.4rem;border-bottom:1px solid #21262d}
  td:first-child{color:#8b949e;width:55%}
  td:last-child{font-family:ui-monospace,SFMono-Regular,monospace;text-align:right}
  code{font-family:ui-monospace,SFMono-Regular,monospace;color:#ffa657}
  .pill{display:inline-block;padding:0.05rem 0.5rem;border-radius:1rem;font-size:0.75rem;background:#238636}
  .pill.off{background:#6e7681}
  .footer{margin-top:1.2rem;color:#6e7681;font-size:0.75rem}
</style>
<h1>ESP32-S3 Vue-After-Free Host — Diag</h1>
<p>Phase 1 (static host only). Endpoints: <code>/diag</code> (JSON), <code>/vue/</code> (asset root), <code>/</code> (placeholder).</p>
<h2>Build</h2>
<table><tr><td>firmware</td><td><span id="v">__V__</span></td></tr>
<tr><td>built</td><td><span id="ts">__TS__</span></td></tr></table>
<h2>Hardware</h2>
<table><tr><td>chip</td><td><span id="chip">__CHIP__</span></td></tr>
<tr><td>flash</td><td><span id="flash">__FLASH__</span></td></tr>
<tr><td>psram</td><td><span id="psram">__PSRAM__</span></td></tr>
<tr><td>free heap</td><td><span id="heap">__HEAP__</span></td></tr>
<tr><td>free psram</td><td><span id="fp">__FPS__</span></td></tr>
<tr><td>min free heap</td><td><span id="mfh">__MFH__</span></td></tr></table>
<h2>AP</h2>
<table><tr><td>up</td><td><span id="ap" class="pill">__AP__</span></td></tr>
<tr><td>ip</td><td><span id="ip">__IP__</span></td></tr>
<tr><td>stations</td><td><span id="st">__ST__</span></td></tr></table>
<h2>Storage</h2>
<table><tr><td>littlefs</td><td><span id="lf">__LF__</span></td></tr></table>
<h2>Server</h2>
<table><tr><td>requests</td><td><span id="rq">__RQ__</span></td></tr>
<tr><td>last path</td><td><span id="lp">__LP__</span></td></tr>
<tr><td>uptime</td><td><span id="up">__UP__</span></td></tr></table>
<div class="footer">refresh: <a href="/diag.html">reload</a> · raw json: <a href="/diag">/diag</a></div>
</html>
)HTML";

}  // namespace vah
