#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include "Config.h"

class WiFiManager {
public:
    WiFiManager();

    void begin(const DeviceConfig& config);
    void update(); // Handle auto-reconnect in loop

    bool isConnected() const;
    bool isApActive() const { return _apActive; }
    void toggleAp();
    void enableAp(bool enable);

    String getIpAddress() const;
    String getApSsid() const { return _apSsid; }
    String scanNetworksJson();

    void updateCredentials(const char* ssid, const char* password);

private:
    bool _apActive;
    String _apSsid;
    String _apPassword;
    String _staSsid;
    String _staPassword;
    bool _apAlwaysOn;

    unsigned long _lastReconnectAttempt;
    uint8_t _reconnectAttempts;

    void setupAP();
    void startStation();
};

