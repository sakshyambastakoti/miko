#include "WiFiManager.h"
#include <ArduinoJson.h>

WiFiManager::WiFiManager()
    : _apActive(false),
      _dnsRunning(false),
      _mdnsStarted(false),
      _bgScanInProgress(false),
      _staAutoReconnect(false),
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

    // Initialize Wi-Fi / LWIP stack once before WebServer binds
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false); // Low latency for WebSocket & Web server
    WiFi.setHostname(MIKO_MDNS_NAME);

    // Generate custom AP SSID with last 4 characters of MAC
    String mac = WiFi.macAddress();
    mac.replace(":", "");
    String suffix = mac.substring(mac.length() - 4);
    suffix.toUpperCase();
    _apSsid = String(MIKO_AP_SSID_PREFIX) + suffix;

    // Auto-connect saved Wi-Fi on boot only if explicitly enabled;
    // otherwise start instantly in offline 80 MHz power-save animation mode.
    if (config.wifiAutoConnect) {
        connectSavedWifi();
    } else {
        Serial.println("[WiFi] Keychain battery mode: Wi-Fi off at boot (Hold 2s = Saved Wi-Fi, 4s = Hotspot).");
        turnOffWifiIfIdle();
    }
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

void WiFiManager::stopMdns() {
    if (_mdnsStarted) {
        MDNS.end();
        _mdnsStarted = false;
    }
}

void WiFiManager::applyCpuClock(uint32_t mhz) {
    if (getCpuFrequencyMhz() != mhz) {
        if (setCpuFrequencyMhz(mhz)) {
            Serial.printf("[Power] CPU clock switched -> %u MHz\n", mhz);
        } else {
            Serial.printf("[Power] Failed to switch CPU clock to %u MHz\n", mhz);
        }
    }
}

void WiFiManager::turnOffWifiIfIdle() {
    if (_apActive || WiFi.status() == WL_CONNECTED) return;
    stopMdns();
    WiFi.disconnect(false);
    WiFi.mode(WIFI_OFF);
    applyCpuClock(MIKO_CPU_FREQ_IDLE_MHZ);
    Serial.println("[WiFi] Radio off (offline animation mode @ 80 MHz).");
}

void WiFiManager::setupAP() {
    if (_apActive) return;

    // Boost CPU clock for Wi-Fi / Hotspot / Web Studio responsiveness
    applyCpuClock(MIKO_CPU_FREQ_WIFI_MHZ);

    // Keep STA enabled alongside AP so Wi-Fi scanning works from MIKO Studio
    WiFi.mode(WIFI_AP_STA);
    WiFi.setSleep(false);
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
        // Resolve only miko.local (no wildcard captive-portal hijack or OS redirects)
        _dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
        _dnsServer.start(53, MIKO_WEB_DOMAIN, WiFi.softAPIP());
        _dnsRunning = true;
        startMdns();
        Serial.printf("[WiFi AP] Active! SSID: %s | URL: http://%s (IP: %s)\n",
                      _apSsid.c_str(), MIKO_WEB_DOMAIN, WiFi.softAPIP().toString().c_str());
    } else {
        Serial.println("[WiFi AP] Failed to start SoftAP");
        turnOffWifiIfIdle();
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

bool WiFiManager::connectSavedWifi() {
    bool hasPrimary = (_staSsid.length() > 0);
    bool hasDefault = (_defaultStaSsid.length() > 0);

    // Ensure local Hotspot is closed when attempting/switching to saved Wi-Fi
    if (_apActive) {
        if (_dnsRunning) {
            _dnsServer.stop();
            _dnsRunning = false;
        }
        WiFi.softAPdisconnect(true);
        _apActive = false;
    }

    if (!hasPrimary && !hasDefault) {
        Serial.println("[WiFi] No saved Wi-Fi configured. Staying in normal animation mode.");
        _staAutoReconnect = false;
        turnOffWifiIfIdle();
        return false;
    }

    // Boost CPU clock to 240 MHz for Wi-Fi scan and connection
    applyCpuClock(MIKO_CPU_FREQ_WIFI_MHZ);

    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.setHostname(MIKO_MDNS_NAME);

    Serial.println("[WiFi] Scanning for saved Wi-Fi networks...");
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

    if (connected) {
        _staAutoReconnect = true;
        _reconnectAttempts = 0;
        if (_apAlwaysOn) {
            setupAP();
        }
        return true;
    }

    // Never auto-open hotspot on failure: stay in normal animation mode
    _staAutoReconnect = false;
    turnOffWifiIfIdle();
    return false;
}

void WiFiManager::update() {
    if (_apActive && _dnsRunning) {
        _dnsServer.processNextRequest();
    }

    if (!_staAutoReconnect) {
        return;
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

    // Avoid background STA scans while a user is actively connected to SoftAP
    if (_apActive && WiFi.softAPgetStationNum() > 0) {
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

void WiFiManager::disconnectWifi() {
    _staAutoReconnect = false;
    _bgScanInProgress = false;
    if (_apActive) {
        if (_dnsRunning) {
            _dnsServer.stop();
            _dnsRunning = false;
        }
        WiFi.softAPdisconnect(true);
        _apActive = false;
    }
    stopMdns();
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    applyCpuClock(MIKO_CPU_FREQ_IDLE_MHZ);
    Serial.println("[WiFi] Disconnected -> offline animation mode @ 80 MHz.");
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
        turnOffWifiIfIdle();
    }
}

String WiFiManager::getIpAddress() const {
    if (WiFi.status() == WL_CONNECTED) {
        return WiFi.localIP().toString();
    }
    if (_apActive) {
        return WiFi.softAPIP().toString();
    }
    return "0.0.0.0";
}

String WiFiManager::scanNetworksJson() {
    applyCpuClock(MIKO_CPU_FREQ_WIFI_MHZ);
    if (WiFi.getMode() == WIFI_OFF) {
        WiFi.mode(WIFI_STA);
    }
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
    connectSavedWifi();
}
