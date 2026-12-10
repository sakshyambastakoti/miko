#include "PowerManager.h"

PowerManager::PowerManager(uint8_t adcPin)
    : _adcPin(adcPin),
      _calibFactor(1.0f),
      _dividerRatio(BATTERY_DIVIDER_RATIO),
      _filteredVoltage(4.0f),
      _batteryPercentage(100),
      _lastReadTime(0),
      _lastActivityTime(0),
      _autoSleepTimeoutSec(0) {}

void PowerManager::begin() {
    pinMode(_adcPin, INPUT);
    analogReadResolution(12);
    // Initial reading
    _filteredVoltage = readRawVoltage();
    _lastActivityTime = millis();
}

float PowerManager::readRawVoltage() {
    uint32_t sumMv = 0;
    const int samples = 16;
    for (int i = 0; i < samples; i++) {
        // Uses factory eFuse ADC calibration (accurate across both ESP32 and ESP32-S3)
        sumMv += analogReadMilliVolts(_adcPin);
        delayMicroseconds(50);
    }
    float pinVoltage = ((float)sumMv / samples) / 1000.0f * _calibFactor;
    return pinVoltage * _dividerRatio;
}

void PowerManager::update() {
    unsigned long now = millis();
    // Update battery reading every 2 seconds
    if (now - _lastReadTime >= 2000) {
        _lastReadTime = now;
        float current = readRawVoltage();
        // Exponential moving average filter
        _filteredVoltage = (_filteredVoltage * 0.8f) + (current * 0.2f);

        // Calculate battery percentage (3.2V to 4.2V)
        if (_filteredVoltage >= BATTERY_VOLTAGE_MAX) {
            _batteryPercentage = 100;
        } else if (_filteredVoltage <= BATTERY_VOLTAGE_MIN) {
            _batteryPercentage = 0;
        } else {
            _batteryPercentage = (uint8_t)(((_filteredVoltage - BATTERY_VOLTAGE_MIN) / 
                                            (BATTERY_VOLTAGE_MAX - BATTERY_VOLTAGE_MIN)) * 100.0f);
        }
    }
}

float PowerManager::getVoltage() {
    return _filteredVoltage;
}

uint8_t PowerManager::getPercentage() {
    return _batteryPercentage;
}

bool PowerManager::isLowBattery() {
    return _filteredVoltage < 3.35f;
}

void PowerManager::recordUserActivity() {
    _lastActivityTime = millis();
}

bool PowerManager::isSleepTimeoutReached() {
    if (_autoSleepTimeoutSec == 0) return false;
    return ((millis() - _lastActivityTime) >= ((unsigned long)_autoSleepTimeoutSec * 1000UL));
}

