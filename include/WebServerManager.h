#pragma once

#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include <Update.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <functional>
#include "Config.h"
#include "AnimationEngine.h"
#include "PowerManager.h"
#include "StorageManager.h"
#include "WiFiManager.h"
#include "SystemDiagnostics.h"
#include "WebAssets.h"

class WebServerManager {
public:
    WebServerManager(AnimationEngine& engine,
                     PowerManager& power,
                     StorageManager& storage,
                     WiFiManager& wifi,
                     DeviceConfig& config);

    void begin();
    void update(); // Periodic WebSocket broadcast, cleanup, and deferred restart

    void broadcastStatus();
    void lock();
    void unlock();
    bool hasClients() { return _ws.count() > 0; }
    bool consumeDeepSleepRequest();

private:
    AnimationEngine& _engine;
    PowerManager& _power;
    StorageManager& _storage;
    WiFiManager& _wifi;
    DeviceConfig& _config;

    AsyncWebServer _server;
    AsyncWebSocket _ws;
    SemaphoreHandle_t _mutex;
    unsigned long _lastBroadcastTime;
    bool _restartPending;
    unsigned long _restartAtMs;
    bool _deepSleepPending;
    unsigned long _deepSleepAtMs;

    void setupRoutes();
    void setupWebSocket();
    void onJsonPost(const char* uri, std::function<void(AsyncWebServerRequest*, JsonDocument&)> handler);
    void handleWebSocketEvent(AsyncWebSocket* server,
                              AsyncWebSocketClient* client,
                              AwsEventType type,
                              void* arg,
                              uint8_t* data,
                              size_t len);
    String buildStatusJson();
};
