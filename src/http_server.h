// Async HTTP server. Static-file serving from LittleFS, with chunked
// streaming for large files (no whole-file SRAM load).
#pragma once

#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include <LittleFS.h>
#include "wifi_ap.h"
#include "diag.h"

namespace vah {

class HttpServer {
public:
    bool begin(uint16_t port);
    void end();

    // Re-render the /diag HTML page with fresh values. Call on demand.
    void refreshDiagPage(const WifiStats &wifi);

    AsyncWebServer& raw() { return server_; }

private:
    AsyncWebServer server_{80};
    bool           started_ = false;
};

}  // namespace vah
