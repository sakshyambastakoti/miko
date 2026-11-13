#pragma once

#include <Arduino.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <Update.h>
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
    void update(); // Non-blocking server and websocket handle in loop

    void broadcastStatus();

private:
    AnimationEngine& _engine;
    PowerManager& _power;
    StorageManager& _storage;
    WiFiManager& _wifi;
    DeviceConfig& _config;

    WebServer _server;
    WebSocketsServer _ws;
    unsigned long _lastBroadcastTime;

    void setupRoutes();
    void setupWebSocket();
    void handleWebSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length);
};

