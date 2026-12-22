#pragma once

#include <Arduino.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <vector>
#include "Config.h"
#include "AnimationEngine.h"

class StorageManager {
public:
    StorageManager();

    bool begin();

    // Configuration
    bool loadConfig(DeviceConfig& config);
    bool saveConfig(const DeviceConfig& config);
    void resetConfigToDefaults(DeviceConfig& config);

    // Custom Animations
    bool loadCustomAnimations(std::vector<CustomAnimation>& list);
    bool saveCustomAnimation(const CustomAnimation& anim);
    bool deleteCustomAnimation(const char* id);
    bool getCustomAnimationById(const char* id, CustomAnimation& outAnim);
    String getCustomAnimationsJson();

    // Hidden Built-in Animations
    bool loadHiddenAnimations();
    bool saveHiddenAnimations();

    // Storage diagnostics
    size_t getTotalBytes();
    size_t getUsedBytes();
    void formatFS();

private:
    bool _fsMounted;
    size_t _cachedTotalBytes;
    size_t _cachedUsedBytes;
    void refreshStats();
};

