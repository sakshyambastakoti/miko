#include "WiFiManager.h"
#include <ArduinoJson.h>

WiFiManager::WiFiManager()
    : _apActive(false),
      _apAlwaysOn(false),
      _lastReconnectAttempt(0),
      _reconnectAttempts(0) {}

void WiFiManager::begin(const DeviceConfig& config) {
    _staSsid = String(config.wifiSsid);
    _staPassword = String(config.wifiPassword);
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

    // If Station SSID is present, try connecting
    if (_staSsid.length() > 0) {
        Serial.printf("[WiFi] Attempting to connect to: %s\n", _staSsid.c_str());
        startStation();
    } else {
        Serial.println("[WiFi] No Station SSID configured. Starting AP Mode.");
        setupAP();
    }
}

void WiFiManager::setupAP() {
    WiFi.mode(WiFi.getMode() == WIFI_STA ? WIFI_AP_STA : WIFI_AP);
    bool ok = false;
    if (_apPassword.length() >= 8) {
        ok = WiFi.softAP(_apSsid.c_str(), _apPassword.c_str());
    } else {
        ok = WiFi.softAP(_apSsid.c_str());
    }

    if (ok) {
        _apActive = true;
        Serial.printf("[WiFi AP] Active! SSID: %s | IP: %s\n", 
                      _apSsid.c_str(), WiFi.softAPIP().toString().c_str());
    } else {
        Serial.println("[WiFi AP] Failed to start SoftAP");
    }
}

void WiFiManager::startStation() {
    if (_apAlwaysOn) {
        WiFi.mode(WIFI_AP_STA);
        setupAP();
    } else {
        WiFi.mode(WIFI_STA);
    }

    WiFi.begin(_staSsid.c_str(), _staPassword.c_str());

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - start < 8000)) {
        delay(200);
        Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("[WiFi] Connected! IP: %s\n", WiFi.localIP().toString().c_str());

        // Start mDNS
        if (MDNS.begin(MIKO_MDNS_NAME)) {
            Serial.printf("[mDNS] Responder started: http://%s.local\n", MIKO_MDNS_NAME);
            MDNS.addService("http", "tcp", 80);
            MDNS.addService("ws", "tcp", 80);
        }
    } else {
        Serial.println("[WiFi] Connection failed! Starting fallback AP...");
        setupAP();
    }
}

void WiFiManager::update() {
    // If STA is configured but disconnected, attempt non-blocking reconnect
    if (_staSsid.length() > 0 && WiFi.status() != WL_CONNECTED) {
        unsigned long now = millis();
        if (now - _lastReconnectAttempt >= 15000) { // Try every 15s
            _lastReconnectAttempt = now;
            _reconnectAttempts++;
            Serial.printf("[WiFi] Reconnect attempt #%u...\n", _reconnectAttempts);
            WiFi.reconnect();

            // Ensure AP stays alive if STA fails
            if (!_apActive) {
                setupAP();
            }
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
    startStation();
}

