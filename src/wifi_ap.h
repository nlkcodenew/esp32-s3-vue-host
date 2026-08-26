// Wi-Fi AP bring-up. SoftAP provides DHCP by default. Singleton pattern.
#pragma once

#include <Arduino.h>
#include <WiFi.h>

namespace vah {

struct WifiConfig {
    const char *ssid;
    const char *password;
    IPAddress   ip;
    IPAddress   gw;
    IPAddress   mask;
    uint8_t     channel;
    bool        hidden;
    uint8_t     maxConn;
};

struct WifiStats {
    bool        up;
    IPAddress   apIp;
    uint8_t     stationCount;
    uint8_t     macAddr[6];
    int32_t     rssiOfFirstStation;
};

class WifiAp {
public:
    static WifiAp& singleton() {
        static WifiAp inst;
        return inst;
    }

    bool begin(const WifiConfig &cfg);
    void end();

    WifiStats stats() const;
    const WifiConfig& config() const { return cfg_; }

private:
    WifiAp() = default;
    WifiConfig cfg_{};
    WifiStats   stats_{};
};

// Convenience alias used by other modules

}  // namespace vah
