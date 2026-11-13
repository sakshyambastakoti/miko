#pragma once

#include <Arduino.h>
#include "Config.h"

class PowerManager {
public:
    PowerManager(uint8_t adcPin = PIN_BATTERY_ADC);

    void begin();
    void update(); // Non-blocking periodic reading in loop

    float getVoltage();
    uint8_t getPercentage();
    bool isLowBattery();

    void setCalibration(float factor) { _calibFactor = factor; }
    void setDividerRatio(float ratio) { _dividerRatio = ratio; }
    void setAutoSleepTimeout(uint16_t seconds) { _autoSleepTimeoutSec = seconds; }

    void recordUserActivity();
    bool isSleepTimeoutReached();

private:
    uint8_t _adcPin;
    float _calibFactor;
    float _dividerRatio;
    float _filteredVoltage;
    uint8_t _batteryPercentage;
    unsigned long _lastReadTime;
    unsigned long _lastActivityTime;
    uint16_t _autoSleepTimeoutSec;

    float readRawVoltage();
};

