#include "WiFiManager.h"
#include <ArduinoJson.h>

WiFiManager::WiFiManager()
    : _apActive(false),
      _dnsRunning(false),
      _mdnsStarted(false),
      _bgScanInProgress(false),
      _apAlwaysOn(false),
      _lastReconnectAttempt(0),
      _reconnectAttempts(0) {}

void WiFiManager::begin(const DeviceConfig& config) {
    _staSsid = String(config.wifiSsid);
    _staPassword = String(config.wifiPassword);
    _defaultStaSsid = String(config.defaultWifiSsid);
    _defaultStaPassword = String(config.defaultWifiPassword);
    _apPassword = String(config.apPassword);
    _apAlwaysOn = config.apAlwaysOn;

    // Generate custom AP SSID with last 4 characters of MAC
    String mac = WiFi.macAddress();
    mac.replace(":", "");
    String suffix = mac.substring(mac.length() - 4);
    suffix.toUpperCase();
    _apSsid = String(MIKO_AP_SSID_PREFIX) + suffix;

    WiFi.persistent(false);
    WiFi.setSleep(false); // Low latency for WebSocket & Web server
    WiFi.setHostname(MIKO_MDNS_NAME);

    connectBestAvailable();
}

void WiFiManager::startMdns() {
    if (_mdnsStarted) return;
    if (MDNS.begin(MIKO_MDNS_NAME)) {
        _mdnsStarted = true;
        Serial.printf("[mDNS] Responder started: http://%s.local\n", MIKO_MDNS_NAME);
        MDNS.addService("http", "tcp", 80);
        MDNS.addService("ws", "tcp", 80);
    }
}

void WiFiManager::setupAP() {
    if (_apActive) return;

    // Keep STA enabled alongside AP so Wi-Fi scanning works from MIKO Studio
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAPConfig(IPAddress(192, 168, 4, 1),
                      IPAddress(192, 168, 4, 1),
                      IPAddress(255, 255, 255, 0));

    bool ok = false;
    if (_apPassword.length() >= 8) {
        ok = WiFi.softAP(_apSsid.c_str(), _apPassword.c_str());
    } else {
        ok = WiFi.softAP(_apSsid.c_str());
    }

    if (ok) {
        _apActive = true;
        _dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
        _dnsServer.start(53, "*", WiFi.softAPIP());
        _dnsRunning = true;
        startMdns();
        Serial.printf("[WiFi AP] Active! SSID: %s | URL: http://%s (IP: %s)\n",
                      _apSsid.c_str(), MIKO_WEB_DOMAIN, WiFi.softAPIP().toString().c_str());
    } else {
        Serial.println("[WiFi AP] Failed to start SoftAP");
    }
}

bool WiFiManager::connectStation(const String& ssid, const String& password) {
    if (ssid.length() == 0) return false;

    WiFi.begin(ssid.c_str(), password.c_str());

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - start < 8000)) {
        delay(200);
        Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("[WiFi] Connected to %s! IP: %s\n",
                      ssid.c_str(), WiFi.localIP().toString().c_str());
        startMdns();
        return true;
    }

    Serial.printf("[WiFi] Connection to %s failed.\n", ssid.c_str());
    WiFi.disconnect(false);
    return false;
}

void WiFiManager::connectBestAvailable() {
    bool hasPrimary = (_staSsid.length() > 0);
    bool hasDefault = (_defaultStaSsid.length() > 0);

    // If no Wi-Fi is configured at all, open local Wi-Fi Hotspot immediately
    if (!hasPrimary && !hasDefault) {
        Serial.println("[WiFi] No Wi-Fi configured. Opening local Wi-Fi Hotspot.");
        setupAP();
        return;
    }

    if (_apAlwaysOn) {
        setupAP();
    } else {
        WiFi.mode(WIFI_STA);
    }

    // Check which configured Wi-Fi networks are currently available
    Serial.println("[WiFi] Scanning for available Wi-Fi networks...");
    int n = WiFi.scanNetworks(false, false);
    bool primaryAvailable = false;
    bool defaultAvailable = false;

    for (int i = 0; i < n; ++i) {
        String foundSsid = WiFi.SSID(i);
        if (hasPrimary && foundSsid == _staSsid) {
            primaryAvailable = true;
        }
        if (hasDefault && foundSsid == _defaultStaSsid) {
            defaultAvailable = true;
        }
    }
    WiFi.scanDelete();

    bool connected = false;
    if (hasPrimary && primaryAvailable) {
        Serial.printf("[WiFi] Primary '%s' available. Connecting...\n", _staSsid.c_str());
        connected = connectStation(_staSsid, _staPassword);
    } else if (hasPrimary) {
        Serial.printf("[WiFi] Primary '%s' not available.\n", _staSsid.c_str());
    }

    if (!connected && hasDefault && defaultAvailable) {
        Serial.printf("[WiFi] Default Wi-Fi '%s' available. Connecting...\n", _defaultStaSsid.c_str());
        connected = connectStation(_defaultStaSsid, _defaultStaPassword);
    } else if (!connected && hasDefault) {
        Serial.printf("[WiFi] Default Wi-Fi '%s' not available.\n", _defaultStaSsid.c_str());
    }

    if (!connected) {
        Serial.println("[WiFi] No configured Wi-Fi available. Opening local Wi-Fi Hotspot.");
        setupAP();
    }
}

void WiFiManager::update() {
    if (_apActive && _dnsRunning) {
        _dnsServer.processNextRequest();
    }

    bool hasPrimary = (_staSsid.length() > 0);
    bool hasDefault = (_defaultStaSsid.length() > 0);
    if (!hasPrimary && !hasDefault) {
        return;
    }

    if (WiFi.status() == WL_CONNECTED) {
        if (!_mdnsStarted) startMdns();
        _bgScanInProgress = false;
        _reconnectAttempts = 0;
        return;
    }

    // Ensure local AP stays alive if configured Wi-Fi is disconnected
    if (!_apActive) {
        setupAP();
    }

    // Avoid background STA scans while a user is actively connected to SoftAP
    if (WiFi.softAPgetStationNum() > 0) {
        return;
    }

    if (_bgScanInProgress) {
        int n = WiFi.scanComplete();
        if (n >= 0) {
            bool primaryFound = false;
            bool defaultFound = false;
            for (int i = 0; i < n; ++i) {
                String foundSsid = WiFi.SSID(i);
                if (hasPrimary && foundSsid == _staSsid) primaryFound = true;
                if (hasDefault && foundSsid == _defaultStaSsid) defaultFound = true;
            }
            WiFi.scanDelete();
            _bgScanInProgress = false;

            if (primaryFound) {
                Serial.printf("[WiFi] Reconnecting to primary '%s'...\n", _staSsid.c_str());
                WiFi.begin(_staSsid.c_str(), _staPassword.c_str());
            } else if (defaultFound) {
                Serial.printf("[WiFi] Reconnecting to default '%s'...\n", _defaultStaSsid.c_str());
                WiFi.begin(_defaultStaSsid.c_str(), _defaultStaPassword.c_str());
            }
        } else if (n == WIFI_SCAN_FAILED) {
            _bgScanInProgress = false;
        }
        return;
    }

    unsigned long now = millis();
    if (now - _lastReconnectAttempt >= 30000) {
        _lastReconnectAttempt = now;
        _reconnectAttempts++;
        Serial.printf("[WiFi] Background availability check #%u...\n", _reconnectAttempts);
        if (WiFi.scanNetworks(true) == WIFI_SCAN_RUNNING) {
            _bgScanInProgress = true;
        }
    }
}

bool WiFiManager::isConnected() const {
    return WiFi.status() == WL_CONNECTED;
}

void WiFiManager::toggleAp() {
    enableAp(!_apActive);
}

void WiFiManager::enableAp(bool enable) {
    if (enable) {
        setupAP();
    } else {
        if (_dnsRunning) {
            _dnsServer.stop();
            _dnsRunning = false;
        }
        WiFi.softAPdisconnect(true);
        _apActive = false;
        Serial.println("[WiFi AP] SoftAP disabled");
    }
}

String WiFiManager::getIpAddress() const {
    if (WiFi.status() == WL_CONNECTED) {
        return WiFi.localIP().toString();
    }
    return WiFi.softAPIP().toString();
}

String WiFiManager::scanNetworksJson() {
    int n = WiFi.scanComplete();
    if (n == WIFI_SCAN_FAILED) {
        WiFi.scanNetworks(true);
        return "{\"scanning\":true}";
    }
    if (n == WIFI_SCAN_RUNNING) {
        return "{\"scanning\":true}";
    }

    _bgScanInProgress = false;

    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();

    for (int i = 0; i < n; ++i) {
        JsonObject obj = arr.add<JsonObject>();
        obj["ssid"] = WiFi.SSID(i);
        obj["rssi"] = WiFi.RSSI(i);
        obj["secure"] = (WiFi.encryptionType(i) != WIFI_AUTH_OPEN);
    }
    WiFi.scanDelete();

    String result;
    serializeJson(doc, result);
    return result;
}

void WiFiManager::updateCredentials(const char* ssid, const char* password) {
    _staSsid = String(ssid);
    _staPassword = String(password);
    connectBestAvailable();
}
