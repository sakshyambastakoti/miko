#include "SystemDiagnostics.h"

uint32_t SystemDiagnostics::getUptimeSeconds() {
    return (uint32_t)(millis() / 1000UL);
}

String SystemDiagnostics::getUptimeFormatted() {
    uint32_t sec = getUptimeSeconds();
    uint32_t hrs = sec / 3600;
    uint32_t mins = (sec % 3600) / 60;
    uint32_t s = sec % 60;

    char buf[32];
    snprintf(buf, sizeof(buf), "%02u:%02u:%02u", hrs, mins, s);
    return String(buf);
}

uint32_t SystemDiagnostics::getFreeHeap() {
    return ESP.getFreeHeap();
}

uint32_t SystemDiagnostics::getMinFreeHeap() {
    return ESP.getMinFreeHeap();
}

uint32_t SystemDiagnostics::getCpuFreqMHz() {
    return ESP.getCpuFreqMHz();
}

uint32_t SystemDiagnostics::getFlashChipSize() {
    return ESP.getFlashChipSize();
}

int32_t SystemDiagnostics::getWifiRssi() {
    if (WiFi.status() == WL_CONNECTED) {
        return WiFi.RSSI();
    }
    return 0;
}

String SystemDiagnostics::getMacAddress() {
    return WiFi.macAddress();
}

void SystemDiagnostics::serializeStatusJson(JsonDocument& doc, 
                                            AnimationEngine& engine, 
                                            PowerManager& power, 
                                            StorageManager& storage,
                                            const DeviceConfig& config) {
    doc["version"] = MIKO_FW_VERSION;
    doc["deviceName"] = config.deviceName;
    doc["mode"] = (int)engine.getMode();
    doc["modeName"] = engine.getActiveAnimationName();
    doc["animId"] = engine.getActiveAnimationId();
    doc["frame"] = engine.getCurrentFrameIndex();
    doc["totalFrames"] = engine.getTotalFrames();
    doc["isPaused"] = engine.isPaused();
    doc["brightness"] = engine.getDriver().getBrightness();
    doc["speed"] = engine.getSpeedMultiplier();
    doc["rotation"] = config.rotation;
    doc["flipH"] = config.flipHorizontal;
    doc["flipV"] = config.flipVertical;
    doc["isPowered"] = engine.getDriver().isPowered();
    doc["defaultAnimId"] = config.defaultAnimId;
    if (engine.getMode() == MODE_TIMER) {
        doc["timerRemaining"] = engine.getTimerRemainingSeconds();
    }

    // Power & Sleep Telemetry
    JsonObject pwr = doc["power"].to<JsonObject>();
    pwr["autoSleepSec"] = config.autoSleepSec;
    pwr["deepSleep"] = config.deepSleepEnabled;
    pwr["sleepRemaining"] = power.getSecondsUntilSleep();
    pwr["wifiAutoConnect"] = config.wifiAutoConnect;

    // Network
    JsonObject net = doc["network"].to<JsonObject>();
    bool staConnected = (WiFi.status() == WL_CONNECTED);
    wifi_mode_t wmode = WiFi.getMode();
    bool apActive = (wmode == WIFI_AP || wmode == WIFI_AP_STA);
    net["connected"] = staConnected;
    net["apActive"] = apActive;
    net["usingHotspot"] = apActive && !staConnected;
    net["host"] = MIKO_WEB_DOMAIN;
    net["mdns"] = String(MIKO_MDNS_NAME) + ".local";
    net["ssid"] = staConnected ? WiFi.SSID() : "";
    net["ip"] = staConnected ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
    net["apIp"] = WiFi.softAPIP().toString();
    net["rssi"] = getWifiRssi();
    net["mac"] = getMacAddress();

    // System
    JsonObject sys = doc["system"].to<JsonObject>();
    sys["uptime"] = getUptimeSeconds();
    sys["uptimeStr"] = getUptimeFormatted();
    sys["freeHeap"] = getFreeHeap();
    sys["minFreeHeap"] = getMinFreeHeap();
    sys["cpuFreq"] = getCpuFreqMHz();
    sys["fsTotal"] = storage.getTotalBytes();
    sys["fsUsed"] = storage.getUsedBytes();

    // Current 8x8 buffer
    JsonArray bufArr = doc["matrixBuffer"].to<JsonArray>();
    const uint8_t* raw = engine.getDriver().getRawBuffer();
    for (int i = 0; i < 8; i++) {
        bufArr.add(raw[i]);
    }
}
