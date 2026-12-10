#include "StorageManager.h"

StorageManager::StorageManager() : _fsMounted(false), _cachedTotalBytes(0), _cachedUsedBytes(0) {}

bool StorageManager::begin() {
    if (_fsMounted) return true;
    _fsMounted = LittleFS.begin(true);
    if (!_fsMounted) {
        Serial.println("[FS] Error mounting LittleFS");
        return false;
    }
    refreshStats();
    Serial.println("[FS] LittleFS mounted successfully");
    return true;
}

void StorageManager::refreshStats() {
    if (!_fsMounted) return;
    _cachedTotalBytes = LittleFS.totalBytes();
    _cachedUsedBytes = LittleFS.usedBytes();
}

void StorageManager::resetConfigToDefaults(DeviceConfig& config) {
    strncpy(config.deviceName, MIKO_DEVICE_NAME, sizeof(config.deviceName));
    config.wifiSsid[0] = '\0';
    config.wifiPassword[0] = '\0';
    config.apPassword[0] = '\0';
    config.apAlwaysOn = false;
    config.brightness = 5;
    config.rotation = 0;
    config.flipHorizontal = false;
    config.flipVertical = false;
    config.speedMultiplier = 1.0f;
    config.defaultMode = MODE_LIBRARY;
    config.autoSleepSec = 0;
    config.batteryCalibFactor = 1.0f;
}

bool StorageManager::loadConfig(DeviceConfig& config) {
    resetConfigToDefaults(config);
    if (!_fsMounted && !begin()) return false;

    if (!LittleFS.exists(CONFIG_FILE_PATH)) {
        Serial.println("[Config] Config file not found, creating with defaults");
        saveConfig(config);
        return true;
    }

    File file = LittleFS.open(CONFIG_FILE_PATH, "r");
    if (!file) {
        Serial.println("[Config] Failed to open config file for reading");
        return false;
    }

    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, file);
    file.close();

    if (error) {
        Serial.printf("[Config] JSON deserialize error: %s\n", error.c_str());
        return false;
    }

    if (doc["deviceName"].is<const char*>()) {
        strncpy(config.deviceName, doc["deviceName"], sizeof(config.deviceName) - 1);
    }
    if (doc["wifiSsid"].is<const char*>()) {
        strncpy(config.wifiSsid, doc["wifiSsid"], sizeof(config.wifiSsid) - 1);
    }
    if (doc["wifiPassword"].is<const char*>()) {
        strncpy(config.wifiPassword, doc["wifiPassword"], sizeof(config.wifiPassword) - 1);
    }
    if (doc["apPassword"].is<const char*>()) {
        strncpy(config.apPassword, doc["apPassword"], sizeof(config.apPassword) - 1);
    }
    config.apAlwaysOn = doc["apAlwaysOn"] | false;
    config.brightness = doc["brightness"] | 5;
    config.rotation = doc["rotation"] | 0;
    config.flipHorizontal = doc["flipH"] | false;
    config.flipVertical = doc["flipV"] | false;
    config.speedMultiplier = doc["speed"] | 1.0f;
    config.defaultMode = doc["defaultMode"] | (uint8_t)MODE_LIBRARY;
    config.autoSleepSec = doc["autoSleep"] | 0;
    config.batteryCalibFactor = doc["batteryCalib"] | 1.0f;

    Serial.println("[Config] Loaded successfully");
    return true;
}

bool StorageManager::saveConfig(const DeviceConfig& config) {
    if (!_fsMounted && !begin()) return false;

    File file = LittleFS.open(CONFIG_FILE_PATH, "w");
    if (!file) {
        Serial.println("[Config] Failed to open config file for writing");
        return false;
    }

    JsonDocument doc;
    doc["deviceName"] = config.deviceName;
    doc["wifiSsid"] = config.wifiSsid;
    doc["wifiPassword"] = config.wifiPassword;
    doc["apPassword"] = config.apPassword;
    doc["apAlwaysOn"] = config.apAlwaysOn;
    doc["brightness"] = config.brightness;
    doc["rotation"] = config.rotation;
    doc["flipH"] = config.flipHorizontal;
    doc["flipV"] = config.flipVertical;
    doc["speed"] = config.speedMultiplier;
    doc["defaultMode"] = config.defaultMode;
    doc["autoSleep"] = config.autoSleepSec;
    doc["batteryCalib"] = config.batteryCalibFactor;

    if (serializeJson(doc, file) == 0) {
        Serial.println("[Config] Failed to write JSON to file");
        file.close();
        return false;
    }

    file.close();
    refreshStats();
    Serial.println("[Config] Saved successfully");
    return true;
}

bool StorageManager::loadCustomAnimations(std::vector<CustomAnimation>& list) {
    list.clear();
    if (!_fsMounted && !begin()) return false;

    if (!LittleFS.exists(ANIMATIONS_FILE_PATH)) {
        return true; // Empty list is valid
    }

    File file = LittleFS.open(ANIMATIONS_FILE_PATH, "r");
    if (!file) return false;

    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, file);
    file.close();

    if (error || !doc.is<JsonArray>()) {
        return false;
    }

    JsonArray arr = doc.as<JsonArray>();
    for (JsonObject obj : arr) {
        CustomAnimation anim;
        memset(&anim, 0, sizeof(anim));

        const char* id = obj["id"] | "";
        const char* name = obj["name"] | "Custom";
        strncpy(anim.id, id, sizeof(anim.id) - 1);
        strncpy(anim.name, name, sizeof(anim.name) - 1);

        JsonArray framesArr = obj["frames"];
        anim.frameCount = 0;

        for (JsonObject fObj : framesArr) {
            if (anim.frameCount >= MAX_CUSTOM_FRAMES) break;

            AnimationFrame& frame = anim.frames[anim.frameCount];
            frame.durationMs = fObj["duration"] | 200;

            JsonArray dataArr = fObj["data"];
            int rowIdx = 0;
            for (uint8_t byteVal : dataArr) {
                if (rowIdx < 8) {
                    frame.data[rowIdx++] = byteVal;
                }
            }
            anim.frameCount++;
        }

        if (anim.frameCount > 0) {
            list.push_back(anim);
        }
    }

    return true;
}

bool StorageManager::saveCustomAnimation(const CustomAnimation& anim) {
    std::vector<CustomAnimation> list;
    loadCustomAnimations(list);

    // Update existing or append
    bool updated = false;
    for (size_t i = 0; i < list.size(); i++) {
        if (strcmp(list[i].id, anim.id) == 0) {
            list[i] = anim;
            updated = true;
            break;
        }
    }
    if (!updated) {
        list.push_back(anim);
    }

    // Serialize back to file
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();

    for (const auto& a : list) {
        JsonObject obj = arr.add<JsonObject>();
        obj["id"] = a.id;
        obj["name"] = a.name;
        JsonArray framesArr = obj["frames"].to<JsonArray>();

        for (uint8_t f = 0; f < a.frameCount; f++) {
            JsonObject fObj = framesArr.add<JsonObject>();
            fObj["duration"] = a.frames[f].durationMs;
            JsonArray dataArr = fObj["data"].to<JsonArray>();
            for (int r = 0; r < 8; r++) {
                dataArr.add(a.frames[f].data[r]);
            }
        }
    }

    File file = LittleFS.open(ANIMATIONS_FILE_PATH, "w");
    if (!file) return false;

    serializeJson(doc, file);
    file.close();
    refreshStats();
    return true;
}

bool StorageManager::deleteCustomAnimation(const char* id) {
    std::vector<CustomAnimation> list;
    loadCustomAnimations(list);

    bool found = false;
    for (auto it = list.begin(); it != list.end(); ++it) {
        if (strcmp(it->id, id) == 0) {
            list.erase(it);
            found = true;
            break;
        }
    }

    if (!found) return false;

    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    for (const auto& a : list) {
        JsonObject obj = arr.add<JsonObject>();
        obj["id"] = a.id;
        obj["name"] = a.name;
        JsonArray framesArr = obj["frames"].to<JsonArray>();
        for (uint8_t f = 0; f < a.frameCount; f++) {
            JsonObject fObj = framesArr.add<JsonObject>();
            fObj["duration"] = a.frames[f].durationMs;
            JsonArray dataArr = fObj["data"].to<JsonArray>();
            for (int r = 0; r < 8; r++) {
                dataArr.add(a.frames[f].data[r]);
            }
        }
    }

    File file = LittleFS.open(ANIMATIONS_FILE_PATH, "w");
    if (!file) return false;

    serializeJson(doc, file);
    file.close();
    refreshStats();
    return true;
}

bool StorageManager::getCustomAnimationById(const char* id, CustomAnimation& outAnim) {
    std::vector<CustomAnimation> list;
    if (!loadCustomAnimations(list)) return false;

    for (const auto& a : list) {
        if (strcmp(a.id, id) == 0) {
            outAnim = a;
            return true;
        }
    }
    return false;
}

String StorageManager::getCustomAnimationsJson() {
    if (!LittleFS.exists(ANIMATIONS_FILE_PATH)) {
        return "[]";
    }
    File file = LittleFS.open(ANIMATIONS_FILE_PATH, "r");
    if (!file) return "[]";
    String content = file.readString();
    file.close();
    return content.length() > 0 ? content : "[]";
}

size_t StorageManager::getTotalBytes() {
    return _cachedTotalBytes;
}

size_t StorageManager::getUsedBytes() {
    return _cachedUsedBytes;
}

void StorageManager::formatFS() {
    LittleFS.format();
    refreshStats();
}

