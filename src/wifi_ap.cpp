#include "wifi_ap.h"
#include "logger.h"

namespace vah {

bool WifiAp::begin(const WifiConfig &cfg) {
    cfg_ = cfg;

    WiFi.mode(WIFI_AP);
    WiFi.softAPConfig(cfg.ip, cfg.gw, cfg.mask);

    bool ok = WiFi.softAP(cfg.ssid, cfg.password, cfg.channel, cfg.hidden, cfg.maxConn);
    if (!ok) {
        VAH_LOG_E("WIFI", "softAP create failed (ssid=%s chan=%u max=%u)",
                  cfg.ssid, cfg.channel, cfg.maxConn);
        return false;
    }

    WiFi.softAPsetHostname("vaf-host");

    // Capture AP MAC for diagnostics
    WiFi.softAPmacAddress(stats_.macAddr);

    stats_.up          = true;
    stats_.apIp        = WiFi.softAPIP();
    stats_.stationCount = WiFi.softAPgetStationNum();

    VAH_LOG_I("WIFI", "AP up: ssid=%s pw=%s chan=%u max=%u ip=%s mac=%02X:%02X:%02X:%02X:%02X:%02X",
              cfg.ssid, cfg.password,
              cfg.channel, cfg.maxConn,
              stats_.apIp.toString().c_str(),
              stats_.macAddr[0], stats_.macAddr[1], stats_.macAddr[2],
              stats_.macAddr[3], stats_.macAddr[4], stats_.macAddr[5]);
    return true;
}

void WifiAp::end() {
    WiFi.softAPdisconnect(true);
    stats_.up = false;
    VAH_LOG_I("WIFI", "AP stopped");
}

WifiStats WifiAp::stats() const {
    WifiStats s = stats_;
    s.stationCount = WiFi.softAPgetStationNum();
    return s;
}

}  // namespace vah
