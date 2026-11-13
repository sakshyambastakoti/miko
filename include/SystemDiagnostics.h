#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include "Config.h"
#include "StorageManager.h"
#include "PowerManager.h"
#include "AnimationEngine.h"

class SystemDiagnostics {
public:
    static String getUptimeFormatted();
    static uint32_t getUptimeSeconds();
    static uint32_t getFreeHeap();
    static uint32_t getMinFreeHeap();
    static uint32_t getCpuFreqMHz();
    static uint32_t getFlashChipSize();
    static int32_t getWifiRssi();
    static String getMacAddress();

    static void serializeStatusJson(JsonDocument& doc, 
                                    AnimationEngine& engine, 
                                    PowerManager& power, 
                                    StorageManager& storage,
                                    const DeviceConfig& config);
};

