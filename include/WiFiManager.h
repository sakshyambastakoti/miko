#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include "Config.h"

class WiFiManager {
public:
    WiFiManager();

    void begin(const DeviceConfig& config);
    void update(); // Handle DNS portal and non-blocking auto-reconnect

    bool isConnected() const;
    bool isApActive() const { return _apActive; }
    bool isUsingHotspot() const { return _apActive && !isConnected(); }
    void toggleAp();
    void enableAp(bool enable);

    String getIpAddress() const;
    String getApSsid() const { return _apSsid; }
    String scanNetworksJson();

    void updateCredentials(const char* ssid, const char* password);

private:
    bool _apActive;
    bool _dnsRunning;
    bool _mdnsStarted;
    bool _bgScanInProgress;
    DNSServer _dnsServer;

    String _apSsid;
    String _apPassword;
    String _staSsid;
    String _staPassword;
    String _defaultStaSsid;
    String _defaultStaPassword;
    bool _apAlwaysOn;

    unsigned long _lastReconnectAttempt;
    uint8_t _reconnectAttempts;

    void setupAP();
    void startMdns();
    bool connectStation(const String& ssid, const String& password);
    void connectBestAvailable();
};
