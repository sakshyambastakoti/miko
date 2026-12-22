#include "WebServerManager.h"

namespace {
constexpr size_t MAX_JSON_BODY_BYTES = 16384;
}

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
      _ws("/ws"),
      _mutex(xSemaphoreCreateRecursiveMutex()),
      _lastBroadcastTime(0),
      _restartPending(false),
      _restartAtMs(0),
      _deepSleepPending(false),
      _deepSleepAtMs(0) {}

void WebServerManager::lock() {
    if (_mutex) xSemaphoreTakeRecursive(_mutex, portMAX_DELAY);
}

void WebServerManager::unlock() {
    if (_mutex) xSemaphoreGiveRecursive(_mutex);
}

void WebServerManager::begin() {
    DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");
    DefaultHeaders::Instance().addHeader("Access-Control-Allow-Methods", "GET, POST, DELETE, OPTIONS");
    DefaultHeaders::Instance().addHeader("Access-Control-Allow-Headers", "Content-Type");

    setupWebSocket();
    setupRoutes();
    _server.begin();
    Serial.println("[HTTP] Async MIKO Web Server started on port 80");
    Serial.println("[WS]   Async WebSocket Server mounted at /ws (port 80)");
}

String WebServerManager::buildStatusJson() {
    JsonDocument doc;
    lock();
    SystemDiagnostics::serializeStatusJson(doc, _engine, _power, _storage, _config);
    unlock();
    String res;
    serializeJson(doc, res);
    return res;
}

void WebServerManager::onJsonPost(const char* uri,
                                  std::function<void(AsyncWebServerRequest*, JsonDocument&)> handler) {
    _server.on(
        uri,
        HTTP_POST,
        [this, handler](AsyncWebServerRequest* request) {
            _power.recordUserActivity();
            char* raw = static_cast<char*>(request->_tempObject);
            if (!raw) {
                request->send(400, "application/json", "{\"error\":\"Missing body\"}");
                return;
            }
            JsonDocument doc;
            DeserializationError err = deserializeJson(doc, raw);
            free(raw);
            request->_tempObject = nullptr;
            if (err) {
                request->send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
                return;
            }
            handler(request, doc);
        },
        nullptr,
        [](AsyncWebServerRequest* request, uint8_t* data, size_t len, size_t index, size_t total) {
            if (total == 0 || total > MAX_JSON_BODY_BYTES) return;
            if (index == 0 && !request->_tempObject) {
                char* buf = static_cast<char*>(malloc(total + 1));
                if (!buf) return;
                buf[total] = '\0';
                request->_tempObject = buf;
            }
            char* buf = static_cast<char*>(request->_tempObject);
            if (buf && (index + len) <= total) {
                memcpy(buf + index, data, len);
            }
        });
}

void WebServerManager::setupRoutes() {
    // Serve gzipped MIKO Studio SPA with instant ETag revalidation
    _server.on("/", HTTP_GET, [this](AsyncWebServerRequest* request) {
        _power.recordUserActivity();
        String etag = String("\"") + MIKO_FW_VERSION + "-" + String(INDEX_HTML_GZ_LEN) + "\"";
        if (request->hasHeader("If-None-Match") && request->header("If-None-Match") == etag) {
            AsyncWebServerResponse* res = request->beginResponse(304);
            res->addHeader("ETag", etag);
            res->addHeader("Cache-Control", "no-cache");
            request->send(res);
            return;
        }
        AsyncWebServerResponse* res = request->beginResponse(200, "text/html", INDEX_HTML_GZ, INDEX_HTML_GZ_LEN);
        res->addHeader("Content-Encoding", "gzip");
        res->addHeader("ETag", etag);
        res->addHeader("Cache-Control", "no-cache");
        request->send(res);
    });

    // Inline SVG favicon so browsers never stall on 404 retries
    _server.on("/favicon.ico", HTTP_GET, [](AsyncWebServerRequest* request) {
        AsyncWebServerResponse* res = request->beginResponse(200, "image/svg+xml", FAVICON_SVG);
        res->addHeader("Cache-Control", "public, max-age=604800");
        request->send(res);
    });

    // Telemetry & Status
    _server.on("/api/status", HTTP_GET, [this](AsyncWebServerRequest* request) {
        _power.recordUserActivity();
        request->send(200, "application/json", buildStatusJson());
    });

    // Playback Control
    onJsonPost("/api/control", [this](AsyncWebServerRequest* request, JsonDocument& doc) {
        lock();
        if (doc["brightness"].is<int>()) {
            int b = doc["brightness"].as<int>();
            if (b < 0) b = 0;
            if (b > 15) b = 15;
            _config.brightness = (uint8_t)b;
            _engine.getDriver().setBrightness(_config.brightness);
        }
        if (doc["speed"].is<float>()) {
            _engine.setSpeedMultiplier(doc["speed"].as<float>());
            _config.speedMultiplier = _engine.getSpeedMultiplier();
        }
        if (doc["mode"].is<int>()) {
            DisplayMode m = (DisplayMode)doc["mode"].as<int>();
            if (m == MODE_TIMER) {
                uint32_t sec = doc["timerSec"] | 24;
                _engine.startTimer(sec);
            } else {
                _engine.setMode(m);
            }
        } else if (doc["timerSec"].is<int>()) {
            _engine.startTimer((uint32_t)doc["timerSec"].as<int>());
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
            _engine.setMode(p ? MODE_LIBRARY : MODE_OFF);
        }
        if (doc["deepSleep"].is<bool>() && doc["deepSleep"].as<bool>()) {
            _deepSleepPending = true;
            _deepSleepAtMs = millis() + 350;
        }
        unlock();

        request->send(200, "application/json", buildStatusJson());
        broadcastStatus();
    });

    // Live Frame Draw
    onJsonPost("/api/display/live", [this](AsyncWebServerRequest* request, JsonDocument& doc) {
        if (!doc["buffer"].is<JsonArray>()) {
            request->send(400, "application/json", "{\"error\":\"Invalid buffer\"}");
            return;
        }
        uint8_t buf[8];
        JsonArray arr = doc["buffer"].as<JsonArray>();
        for (int i = 0; i < 8; i++) {
            buf[i] = (i < arr.size()) ? arr[i].as<uint8_t>() : 0;
        }
        lock();
        _engine.setStaticFrame(buf);
        unlock();
        request->send(200, "application/json", "{\"status\":\"ok\"}");
    });

    // Scrolling Message
    onJsonPost("/api/message", [this](AsyncWebServerRequest* request, JsonDocument& doc) {
        String text = doc["text"] | "MIKO";
        uint16_t speed = doc["speed"] | 70;
        int16_t loops = doc["loops"] | -1;

        lock();
        _engine.playText(text, speed, loops);
        unlock();
        request->send(200, "application/json", "{\"status\":\"ok\"}");
        broadcastStatus();
    });

    // Built-in Animations List (optional ?includeHidden=1 includes deleted/hidden presets)
    _server.on("/api/animations/builtin", HTTP_GET, [this](AsyncWebServerRequest* request) {
        _power.recordUserActivity();
        bool includeHidden = request->hasParam("includeHidden") &&
                             request->getParam("includeHidden")->value() == "1";
        String res;
        res.reserve(10240);
        res += '[';
        bool first = true;
        for (size_t i = 0; i < BUILTIN_ANIMATION_COUNT; i++) {
            bool hidden = isBuiltinAnimationHidden(i);
            if (hidden && !includeHidden) continue;
            const AnimationDef* anim = getBuiltinAnimation(i);
            if (!anim) continue;
            if (!first) res += ',';
            first = false;
            char hdr[192];
            snprintf(hdr, sizeof(hdr),
                     "{\"id\":\"%s\",\"name\":\"%s\",\"category\":\"%s\",\"frames\":%u,\"hidden\":%s,\"p\":[",
                     anim->id, anim->name, anim->category, anim->frameCount,
                     hidden ? "true" : "false");
            res += hdr;
            for (uint8_t f = 0; f < anim->frameCount; f++) {
                if (f > 0) res += ',';
                char hexFrame[20];
                const uint8_t* d = anim->frames[f].data;
                snprintf(hexFrame, sizeof(hexFrame),
                         "\"%02X%02X%02X%02X%02X%02X%02X%02X\"",
                         d[0], d[1], d[2], d[3], d[4], d[5], d[6], d[7]);
                res += hexFrame;
            }
            res += "],\"d\":[";
            for (uint8_t f = 0; f < anim->frameCount; f++) {
                if (f > 0) res += ',';
                res += String(anim->frames[f].durationMs);
            }
            res += "]}";
        }
        res += ']';
        request->send(200, "application/json", res);
    });

    // Delete (Hide) Built-in Animation
    _server.on("/api/animations/builtin", HTTP_DELETE, [this](AsyncWebServerRequest* request) {
        _power.recordUserActivity();
        if (!request->hasParam("id")) {
            request->send(400, "application/json", "{\"error\":\"Missing id parameter\"}");
            return;
        }
        String id = request->getParam("id")->value();
        lock();
        bool ok = setBuiltinAnimationHidden(id.c_str(), true);
        if (ok) {
            _storage.saveHiddenAnimations();
            _engine.ensureActiveBuiltin();
        }
        unlock();
        if (ok) {
            broadcastStatus();
            request->send(200, "application/json", "{\"status\":\"deleted\"}");
        } else {
            request->send(400, "application/json", "{\"error\":\"Cannot delete animation\"}");
        }
    });

    // Restore Built-in Animation(s)
    onJsonPost("/api/animations/builtin/restore", [this](AsyncWebServerRequest* request, JsonDocument& doc) {
        lock();
        if (doc["id"].is<const char*>()) {
            setBuiltinAnimationHidden(doc["id"].as<const char*>(), false);
        } else {
            clearAllHiddenBuiltinAnimations();
        }
        bool ok = _storage.saveHiddenAnimations();
        unlock();
        request->send(ok ? 200 : 500, "application/json", ok ? "{\"status\":\"restored\"}" : "{\"error\":\"Restore failed\"}");
    });

    // Custom Animations List
    _server.on("/api/animations/custom", HTTP_GET, [this](AsyncWebServerRequest* request) {
        _power.recordUserActivity();
        lock();
        String json = _storage.getCustomAnimationsJson();
        unlock();
        request->send(200, "application/json", json);
    });

    // Save Custom Animation
    onJsonPost("/api/animations/custom", [this](AsyncWebServerRequest* request, JsonDocument& doc) {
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

        lock();
        bool ok = _storage.saveCustomAnimation(anim);
        unlock();
        request->send(ok ? 200 : 500, "application/json", ok ? "{\"status\":\"ok\"}" : "{\"error\":\"Save failed\"}");
    });

    // Delete Custom Animation
    _server.on("/api/animations/custom", HTTP_DELETE, [this](AsyncWebServerRequest* request) {
        _power.recordUserActivity();
        if (!request->hasParam("id")) {
            request->send(400, "application/json", "{\"error\":\"Missing id parameter\"}");
            return;
        }
        String id = request->getParam("id")->value();
        lock();
        bool ok = _storage.deleteCustomAnimation(id.c_str());
        unlock();
        request->send(ok ? 200 : 404, "application/json", ok ? "{\"status\":\"deleted\"}" : "{\"error\":\"Not found\"}");
    });

    // Non-blocking Wi-Fi Scan
    _server.on("/api/wifi/scan", HTTP_GET, [this](AsyncWebServerRequest* request) {
        _power.recordUserActivity();
        String json = _wifi.scanNetworksJson();
        int code = json.startsWith("{\"scanning\"") ? 202 : 200;
        request->send(code, "application/json", json);
    });

    // Configuration Read
    _server.on("/api/config", HTTP_GET, [this](AsyncWebServerRequest* request) {
        _power.recordUserActivity();
        JsonDocument doc;
        lock();
        doc["deviceName"] = _config.deviceName;
        doc["wifiSsid"] = _config.wifiSsid;
        doc["hasWifiPassword"] = (strlen(_config.wifiPassword) > 0);
        doc["defaultWifiSsid"] = _config.defaultWifiSsid;
        doc["hasDefaultWifiPassword"] = (strlen(_config.defaultWifiPassword) > 0);
        doc["apPassword"] = _config.apPassword;
        doc["apAlwaysOn"] = _config.apAlwaysOn;
        doc["brightness"] = _config.brightness;
        doc["rotation"] = _config.rotation;
        doc["flipH"] = _config.flipHorizontal;
        doc["flipV"] = _config.flipVertical;
        doc["speed"] = _config.speedMultiplier;
        doc["defaultMode"] = _config.defaultMode;
        doc["defaultAnimId"] = _config.defaultAnimId;
        doc["autoSleep"] = _config.autoSleepSec;
        doc["deepSleep"] = _config.deepSleepEnabled;
        doc["wifiAutoConnect"] = _config.wifiAutoConnect;
        unlock();

        String res;
        serializeJson(doc, res);
        request->send(200, "application/json", res);
    });

    // Configuration Save
    onJsonPost("/api/config", [this](AsyncWebServerRequest* request, JsonDocument& doc) {
        lock();
        if (doc["deviceName"].is<const char*>()) {
            strncpy(_config.deviceName, doc["deviceName"], sizeof(_config.deviceName) - 1);
            _config.deviceName[sizeof(_config.deviceName) - 1] = '\0';
        }
        if (doc["wifiSsid"].is<const char*>()) {
            strncpy(_config.wifiSsid, doc["wifiSsid"], sizeof(_config.wifiSsid) - 1);
            _config.wifiSsid[sizeof(_config.wifiSsid) - 1] = '\0';
            if (strlen(_config.wifiSsid) == 0) {
                _config.wifiPassword[0] = '\0';
            }
        }
        if (doc["wifiPassword"].is<const char*>()) {
            const char* wp = doc["wifiPassword"];
            if (strlen(wp) > 0) {
                strncpy(_config.wifiPassword, wp, sizeof(_config.wifiPassword) - 1);
                _config.wifiPassword[sizeof(_config.wifiPassword) - 1] = '\0';
            }
        }
        if (doc["defaultWifiSsid"].is<const char*>()) {
            strncpy(_config.defaultWifiSsid, doc["defaultWifiSsid"], sizeof(_config.defaultWifiSsid) - 1);
            _config.defaultWifiSsid[sizeof(_config.defaultWifiSsid) - 1] = '\0';
            if (strlen(_config.defaultWifiSsid) == 0) {
                _config.defaultWifiPassword[0] = '\0';
            }
        }
        if (doc["defaultWifiPassword"].is<const char*>()) {
            const char* dwp = doc["defaultWifiPassword"];
            if (strlen(dwp) > 0) {
                strncpy(_config.defaultWifiPassword, dwp, sizeof(_config.defaultWifiPassword) - 1);
                _config.defaultWifiPassword[sizeof(_config.defaultWifiPassword) - 1] = '\0';
            }
        }
        if (doc["apPassword"].is<const char*>()) {
            strncpy(_config.apPassword, doc["apPassword"], sizeof(_config.apPassword) - 1);
            _config.apPassword[sizeof(_config.apPassword) - 1] = '\0';
        }
        if (doc["apAlwaysOn"].is<bool>()) _config.apAlwaysOn = doc["apAlwaysOn"];
        if (doc["brightness"].is<int>()) {
            int b = doc["brightness"].as<int>();
            if (b < 0) b = 0;
            if (b > 15) b = 15;
            _config.brightness = (uint8_t)b;
            _engine.getDriver().setBrightness(_config.brightness);
        }
        if (doc["speed"].is<float>()) {
            _engine.setSpeedMultiplier(doc["speed"].as<float>());
            _config.speedMultiplier = _engine.getSpeedMultiplier();
        }
        if (doc["defaultMode"].is<int>()) {
            int dm = doc["defaultMode"].as<int>();
            if (dm >= MODE_LIBRARY && dm <= MODE_TIMER) {
                _config.defaultMode = (uint8_t)dm;
            }
        }
        if (doc["defaultAnimId"].is<const char*>()) {
            const char* da = doc["defaultAnimId"];
            if (findBuiltinAnimationById(da)) {
                strncpy(_config.defaultAnimId, da, sizeof(_config.defaultAnimId) - 1);
                _config.defaultAnimId[sizeof(_config.defaultAnimId) - 1] = '\0';
            }
        }
        if (doc["rotation"].is<int>()) {
            int rot = doc["rotation"].as<int>();
            if (rot == 0 || rot == 90 || rot == 180 || rot == 270) {
                _config.rotation = (uint16_t)rot;
            }
        }
        if (doc["flipH"].is<bool>()) _config.flipHorizontal = doc["flipH"];
        if (doc["flipV"].is<bool>()) _config.flipVertical = doc["flipV"];
        _engine.getDriver().setOrientation(_config.rotation, _config.flipHorizontal, _config.flipVertical);
        if (doc["autoSleep"].is<int>()) {
            int sleepSec = doc["autoSleep"].as<int>();
            if (sleepSec < 0) sleepSec = 0;
            if (sleepSec > 3600) sleepSec = 3600;
            _config.autoSleepSec = (uint16_t)sleepSec;
            _power.setAutoSleepTimeout(_config.autoSleepSec);
        }
        if (doc["deepSleep"].is<bool>()) _config.deepSleepEnabled = doc["deepSleep"];
        if (doc["wifiAutoConnect"].is<bool>()) _config.wifiAutoConnect = doc["wifiAutoConnect"];
        bool ok = _storage.saveConfig(_config);
        unlock();

        if (ok) broadcastStatus();
        request->send(ok ? 200 : 500, "application/json", ok ? "{\"status\":\"saved\"}" : "{\"error\":\"Save failed\"}");
    });

    // Deferred Reboot
    _server.on("/api/restart", HTTP_POST, [this](AsyncWebServerRequest* request) {
        request->send(200, "application/json", "{\"status\":\"restarting\"}");
        _restartPending = true;
        _restartAtMs = millis() + 350;
    });

    // Async OTA Firmware Update
    _server.on(
        "/update",
        HTTP_POST,
        [this](AsyncWebServerRequest* request) {
            _power.recordUserActivity();
            bool ok = !Update.hasError();
            AsyncWebServerResponse* res = request->beginResponse(ok ? 200 : 500, "text/plain", ok ? "OK" : "FAIL");
            res->addHeader("Connection", "close");
            request->send(res);
            if (ok) {
                _restartPending = true;
                _restartAtMs = millis() + 500;
            }
        },
        [this](AsyncWebServerRequest* request,
               const String& filename,
               size_t index,
               uint8_t* data,
               size_t len,
               bool final) {
            _power.recordUserActivity();
            if (index == 0) {
                Serial.printf("[OTA] Starting firmware update: %s\n", filename.c_str());
                if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
                    Update.printError(Serial);
                }
            }
            if (!Update.hasError() && len > 0) {
                if (Update.write(data, len) != len) {
                    Update.printError(Serial);
                }
            }
            if (final) {
                if (Update.end(true)) {
                    Serial.printf("[OTA] Update Success! Total: %u bytes\n", index + len);
                } else {
                    Update.printError(Serial);
                }
            }
        });

    // No captive-portal or OS connectivity-probe redirects:
    // MIKO Studio is served directly at http://miko.local and http://192.168.4.1
    _server.onNotFound([](AsyncWebServerRequest* request) {
        if (request->method() == HTTP_OPTIONS) {
            request->send(200);
        } else {
            request->send(404, "text/plain", "Not Found");
        }
    });
}

void WebServerManager::setupWebSocket() {
    _ws.onEvent([this](AsyncWebSocket* server,
                       AsyncWebSocketClient* client,
                       AwsEventType type,
                       void* arg,
                       uint8_t* data,
                       size_t len) {
        handleWebSocketEvent(server, client, type, arg, data, len);
    });
    _server.addHandler(&_ws);
}

void WebServerManager::handleWebSocketEvent(AsyncWebSocket* server,
                                            AsyncWebSocketClient* client,
                                            AwsEventType type,
                                            void* arg,
                                            uint8_t* data,
                                            size_t len) {
    if (type == WS_EVT_CONNECT) {
        _power.recordUserActivity();
        Serial.printf("[WS] Client #%u connected from %s\n", client->id(), client->remoteIP().toString().c_str());
    } else if (type == WS_EVT_DISCONNECT) {
        Serial.printf("[WS] Client #%u disconnected\n", client->id());
    } else if (type == WS_EVT_DATA) {
        AwsFrameInfo* info = static_cast<AwsFrameInfo*>(arg);
        if (!info->final || info->index != 0 || info->len != len || info->opcode != WS_TEXT) {
            return;
        }
        _power.recordUserActivity();

        JsonDocument doc;
        if (deserializeJson(doc, data, len)) return;
        const char* cmd = doc["cmd"] | "";

        if (strcmp(cmd, "get_status") == 0) {
            client->text(buildStatusJson());
        } else if (strcmp(cmd, "draw") == 0) {
            JsonArray arr = doc["buffer"].as<JsonArray>();
            uint8_t buf[8];
            for (int i = 0; i < 8; i++) {
                buf[i] = (i < arr.size()) ? arr[i].as<uint8_t>() : 0;
            }
            lock();
            _engine.setStaticFrame(buf);
            unlock();
        } else if (strcmp(cmd, "brightness") == 0) {
            int b = doc["value"] | MIKO_DEFAULT_BRIGHTNESS;
            if (b < 0) b = 0;
            if (b > 15) b = 15;
            lock();
            _config.brightness = (uint8_t)b;
            _engine.getDriver().setBrightness(_config.brightness);
            unlock();
        } else if (strcmp(cmd, "set_anim") == 0) {
            const char* id = doc["id"] | "";
            lock();
            _engine.playBuiltinById(id);
            unlock();
        }
    }
}

void WebServerManager::update() {
    _ws.cleanupClients();

    if (_restartPending && (long)(millis() - _restartAtMs) >= 0) {
        _restartPending = false;
        ESP.restart();
    }

    if (_ws.count() > 0 && _ws.availableForWriteAll()) {
        unsigned long now = millis();
        if (now - _lastBroadcastTime >= 150) {
            _lastBroadcastTime = now;
            broadcastStatus();
        }
    }
}

void WebServerManager::broadcastStatus() {
    if (_ws.count() == 0 || !_ws.availableForWriteAll()) return;
    _ws.textAll(buildStatusJson());
}

bool WebServerManager::consumeDeepSleepRequest() {
    if (_deepSleepPending && (long)(millis() - _deepSleepAtMs) >= 0) {
        _deepSleepPending = false;
        return true;
    }
    return false;
}
