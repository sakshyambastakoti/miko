#include "WebServerManager.h"

WebServerManager::WebServerManager(AnimationEngine& engine, 
                                   PowerManager& power, 
                                   StorageManager& storage, 
                                   WiFiManager& wifi, 
                                   DeviceConfig& config)
    : _engine(engine),
      _power(power),
      _storage(storage),
      _wifi(wifi),
      _config(config),
      _server(80),
      _ws(81),
      _lastBroadcastTime(0) {}

void WebServerManager::begin() {
    setupRoutes();
    setupWebSocket();
    _server.begin();
    _ws.begin();
    Serial.println("[HTTP] MIKO Web Server started on port 80");
    Serial.println("[WS] MIKO WebSocket Server started on port 81");
}

void WebServerManager::setupRoutes() {
    // Enable CORS
    _server.enableCORS(true);

    // Serve MIKO Studio SPA
    _server.on("/", HTTP_GET, [this]() {
        _power.recordUserActivity();
        _server.send_P(200, "text/html", INDEX_HTML);
    });

    // Telemetry & Status
    _server.on("/api/status", HTTP_GET, [this]() {
        _power.recordUserActivity();
        JsonDocument doc;
        SystemDiagnostics::serializeStatusJson(doc, _engine, _power, _storage, _config);
        String res;
        serializeJson(doc, res);
        _server.send(200, "application/json", res);
    });

    // Control Endpoint
    _server.on("/api/control", HTTP_POST, [this]() {
        _power.recordUserActivity();
        if (!_server.hasArg("plain")) {
            _server.send(400, "application/json", "{\"error\":\"Missing body\"}");
            return;
        }

        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, _server.arg("plain"));
        if (err) {
            _server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
            return;
        }

        if (doc["brightness"].is<int>()) {
            _engine.getDriver().setBrightness((uint8_t)doc["brightness"].as<int>());
        }
        if (doc["speed"].is<float>()) {
            _engine.setSpeedMultiplier(doc["speed"].as<float>());
        }
        if (doc["mode"].is<int>()) {
            _engine.setMode((DisplayMode)doc["mode"].as<int>());
        }
        if (doc["animId"].is<const char*>()) {
            _engine.playBuiltinById(doc["animId"].as<const char*>());
        }
        if (doc["customId"].is<const char*>()) {
            CustomAnimation anim;
            if (_storage.getCustomAnimationById(doc["customId"].as<const char*>(), anim)) {
                _engine.playCustom(anim);
            }
        }
        if (doc["next"].is<bool>() && doc["next"].as<bool>()) {
            _engine.nextAnimation();
        }
        if (doc["prev"].is<bool>() && doc["prev"].as<bool>()) {
            _engine.prevAnimation();
        }
        if (doc["pause"].is<bool>()) {
            if (doc["pause"].as<bool>()) _engine.pause();
            else _engine.resume();
        }
        if (doc["power"].is<bool>()) {
            bool p = doc["power"].as<bool>();
            if (!p) _engine.setMode(MODE_OFF);
            else _engine.setMode(MODE_LIBRARY);
        }

        JsonDocument resDoc;
        SystemDiagnostics::serializeStatusJson(resDoc, _engine, _power, _storage, _config);
        String res;
        serializeJson(resDoc, res);
        _server.send(200, "application/json", res);
        broadcastStatus();
    });

    // Live Frame Draw
    _server.on("/api/display/live", HTTP_POST, [this]() {
        _power.recordUserActivity();
        if (!_server.hasArg("plain")) {
            _server.send(400, "application/json", "{\"error\":\"Missing body\"}");
            return;
        }

        JsonDocument doc;
        if (deserializeJson(doc, _server.arg("plain")) || !doc["buffer"].is<JsonArray>()) {
            _server.send(400, "application/json", "{\"error\":\"Invalid buffer\"}");
            return;
        }

        uint8_t buf[8];
        JsonArray arr = doc["buffer"].as<JsonArray>();
        for (int i = 0; i < 8; i++) {
            buf[i] = (i < arr.size()) ? arr[i].as<uint8_t>() : 0;
        }
        _engine.setStaticFrame(buf);
        _server.send(200, "application/json", "{\"status\":\"ok\"}");
    });

    // Scrolling Message
    _server.on("/api/message", HTTP_POST, [this]() {
        _power.recordUserActivity();
        if (!_server.hasArg("plain")) {
            _server.send(400, "application/json", "{\"error\":\"Missing body\"}");
            return;
        }

        JsonDocument doc;
        if (deserializeJson(doc, _server.arg("plain"))) {
            _server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
            return;
        }

        String text = doc["text"] | "MIKO";
        uint16_t speed = doc["speed"] | 70;
        int16_t loops = doc["loops"] | -1;

        _engine.playText(text, speed, loops);
        _server.send(200, "application/json", "{\"status\":\"ok\"}");
        broadcastStatus();
    });

    // Built-in Animations List
    _server.on("/api/animations/builtin", HTTP_GET, [this]() {
        _power.recordUserActivity();
        JsonDocument doc;
        JsonArray arr = doc.to<JsonArray>();

        for (size_t i = 0; i < BUILTIN_ANIMATION_COUNT; i++) {
            const AnimationDef* anim = getBuiltinAnimation(i);
            JsonObject obj = arr.add<JsonObject>();
            obj["id"] = anim->id;
            obj["name"] = anim->name;
            obj["category"] = anim->category;
            obj["frames"] = anim->frameCount;
        }

        String res;
        serializeJson(doc, res);
        _server.send(200, "application/json", res);
    });

    // Custom Animations List
    _server.on("/api/animations/custom", HTTP_GET, [this]() {
        _power.recordUserActivity();
        String json = _storage.getCustomAnimationsJson();
        _server.send(200, "application/json", json);
    });

    // Save Custom Animation
    _server.on("/api/animations/custom", HTTP_POST, [this]() {
        _power.recordUserActivity();
        if (!_server.hasArg("plain")) {
            _server.send(400, "application/json", "{\"error\":\"Missing body\"}");
            return;
        }

        JsonDocument doc;
        if (deserializeJson(doc, _server.arg("plain"))) {
            _server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
            return;
        }

        CustomAnimation anim;
        memset(&anim, 0, sizeof(anim));
        strncpy(anim.id, doc["id"] | "custom", sizeof(anim.id) - 1);
        strncpy(anim.name, doc["name"] | "Custom", sizeof(anim.name) - 1);

        JsonArray framesArr = doc["frames"];
        anim.frameCount = 0;
        for (JsonObject fObj : framesArr) {
            if (anim.frameCount >= MAX_CUSTOM_FRAMES) break;
            anim.frames[anim.frameCount].durationMs = fObj["duration"] | 200;
            JsonArray d = fObj["data"];
            for (int r = 0; r < 8; r++) {
                anim.frames[anim.frameCount].data[r] = (r < d.size()) ? d[r].as<uint8_t>() : 0;
            }
            anim.frameCount++;
        }

        bool ok = _storage.saveCustomAnimation(anim);
        _server.send(ok ? 200 : 500, "application/json", ok ? "{\"status\":\"ok\"}" : "{\"error\":\"Save failed\"}");
    });

    // Delete Custom Animation
    _server.on("/api/animations/custom", HTTP_DELETE, [this]() {
        _power.recordUserActivity();
        if (!_server.hasArg("id")) {
            _server.send(400, "application/json", "{\"error\":\"Missing id parameter\"}");
            return;
        }
        String id = _server.arg("id");
        bool ok = _storage.deleteCustomAnimation(id.c_str());
        _server.send(ok ? 200 : 404, "application/json", ok ? "{\"status\":\"deleted\"}" : "{\"error\":\"Not found\"}");
    });

    // Scan Wi-Fi
    _server.on("/api/wifi/scan", HTTP_GET, [this]() {
        _power.recordUserActivity();
        String json = _wifi.scanNetworksJson();
        _server.send(200, "application/json", json);
    });

    // Configuration Read
    _server.on("/api/config", HTTP_GET, [this]() {
        _power.recordUserActivity();
        JsonDocument doc;
        doc["deviceName"] = _config.deviceName;
        doc["wifiSsid"] = _config.wifiSsid;
        doc["apPassword"] = _config.apPassword;
        doc["apAlwaysOn"] = _config.apAlwaysOn;
        doc["brightness"] = _config.brightness;
        doc["rotation"] = _config.rotation;
        doc["flipH"] = _config.flipHorizontal;
        doc["flipV"] = _config.flipVertical;
        doc["speed"] = _config.speedMultiplier;
        doc["defaultMode"] = _config.defaultMode;
        doc["autoSleep"] = _config.autoSleepSec;
        doc["batteryCalib"] = _config.batteryCalibFactor;

        String res;
        serializeJson(doc, res);
        _server.send(200, "application/json", res);
    });

    // Configuration Save
    _server.on("/api/config", HTTP_POST, [this]() {
        _power.recordUserActivity();
        if (!_server.hasArg("plain")) {
            _server.send(400, "application/json", "{\"error\":\"Missing body\"}");
            return;
        }

        JsonDocument doc;
        if (deserializeJson(doc, _server.arg("plain"))) {
            _server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
            return;
        }

        if (doc["deviceName"].is<const char*>()) {
            strncpy(_config.deviceName, doc["deviceName"], sizeof(_config.deviceName) - 1);
        }
        if (doc["wifiSsid"].is<const char*>()) {
            strncpy(_config.wifiSsid, doc["wifiSsid"], sizeof(_config.wifiSsid) - 1);
        }
        if (doc["wifiPassword"].is<const char*>()) {
            const char* wp = doc["wifiPassword"];
            if (strlen(wp) > 0) {
                strncpy(_config.wifiPassword, wp, sizeof(_config.wifiPassword) - 1);
            }
        }
        if (doc["apPassword"].is<const char*>()) {
            strncpy(_config.apPassword, doc["apPassword"], sizeof(_config.apPassword) - 1);
        }
        if (doc["apAlwaysOn"].is<bool>()) _config.apAlwaysOn = doc["apAlwaysOn"];
        if (doc["rotation"].is<int>()) {
            _config.rotation = doc["rotation"];
            _engine.getDriver().setOrientation(_config.rotation, _config.flipHorizontal, _config.flipVertical);
        }
        if (doc["flipH"].is<bool>()) {
            _config.flipHorizontal = doc["flipH"];
            _engine.getDriver().setOrientation(_config.rotation, _config.flipHorizontal, _config.flipVertical);
        }
        if (doc["flipV"].is<bool>()) {
            _config.flipVertical = doc["flipV"];
            _engine.getDriver().setOrientation(_config.rotation, _config.flipHorizontal, _config.flipVertical);
        }
        if (doc["autoSleep"].is<int>()) {
            _config.autoSleepSec = doc["autoSleep"];
            _power.setAutoSleepTimeout(_config.autoSleepSec);
        }

        bool ok = _storage.saveConfig(_config);
        _server.send(ok ? 200 : 500, "application/json", ok ? "{\"status\":\"saved\"}" : "{\"error\":\"Save failed\"}");
    });

    // Reboot ESP32
    _server.on("/api/restart", HTTP_POST, [this]() {
        _server.send(200, "application/json", "{\"status\":\"restarting\"}");
        delay(300);
        ESP.restart();
    });

    // OTA Firmware Update Endpoint
    _server.on("/update", HTTP_POST, [this]() {
        _power.recordUserActivity();
        _server.sendHeader("Connection", "close");
        _server.send(200, "text/plain", (Update.hasError()) ? "FAIL" : "OK");
        delay(500);
        ESP.restart();
    }, [this]() {
        HTTPUpload& upload = _server.upload();
        if (upload.status == UPLOAD_FILE_START) {
            _power.recordUserActivity();
            Serial.printf("[OTA] Starting firmware update: %s\n", upload.filename.c_str());
            if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
                Update.printError(Serial);
            }
        } else if (upload.status == UPLOAD_FILE_WRITE) {
            _power.recordUserActivity();
            if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
                Update.printError(Serial);
            }
        } else if (upload.status == UPLOAD_FILE_END) {
            if (Update.end(true)) {
                Serial.printf("[OTA] Update Success! Size: %u bytes\n", upload.totalSize);
            } else {
                Update.printError(Serial);
            }
        }
    });

    _server.onNotFound([this]() {
        _server.send(404, "text/plain", "Not Found");
    });
}

void WebServerManager::setupWebSocket() {
    _ws.onEvent([this](uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
        handleWebSocketEvent(num, type, payload, length);
    });
}

void WebServerManager::handleWebSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
    switch (type) {
        case WStype_CONNECTED: {
            _power.recordUserActivity();
            IPAddress ip = _ws.remoteIP(num);
            Serial.printf("[WS] Client #%u connected from %s\n", num, ip.toString().c_str());
            break;
        }
        case WStype_DISCONNECTED:
            Serial.printf("[WS] Client #%u disconnected\n", num);
            break;
        case WStype_TEXT: {
            _power.recordUserActivity();
            JsonDocument doc;
            DeserializationError err = deserializeJson(doc, payload, length);
            if (err) return;

            const char* cmd = doc["cmd"] | "";

            if (strcmp(cmd, "get_status") == 0) {
                JsonDocument resDoc;
                SystemDiagnostics::serializeStatusJson(resDoc, _engine, _power, _storage, _config);
                String res;
                serializeJson(resDoc, res);
                _ws.sendTXT(num, res);
            } else if (strcmp(cmd, "draw") == 0) {
                JsonArray arr = doc["buffer"].as<JsonArray>();
                uint8_t buf[8];
                for (int i = 0; i < 8; i++) {
                    buf[i] = (i < arr.size()) ? arr[i].as<uint8_t>() : 0;
                }
                _engine.setStaticFrame(buf);
            } else if (strcmp(cmd, "brightness") == 0) {
                uint8_t b = doc["value"] | 5;
                _engine.getDriver().setBrightness(b);
            } else if (strcmp(cmd, "set_anim") == 0) {
                const char* id = doc["id"] | "";
                _engine.playBuiltinById(id);
            }
            break;
        }
        default:
            break;
    }
}

void WebServerManager::update() {
    _server.handleClient();
    _ws.loop();

    // Broadcast frame/status to active WebSocket clients every 150ms if clients exist
    if (_ws.connectedClients() > 0) {
        unsigned long now = millis();
        if (now - _lastBroadcastTime >= 150) {
            _lastBroadcastTime = now;
            broadcastStatus();
        }
    }
}

void WebServerManager::broadcastStatus() {
    if (_ws.connectedClients() == 0) return;
    JsonDocument doc;
    SystemDiagnostics::serializeStatusJson(doc, _engine, _power, _storage, _config);
    String res;
    serializeJson(doc, res);
    _ws.broadcastTXT(res);
}

