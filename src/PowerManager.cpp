#include "PowerManager.h"

PowerManager::PowerManager()
    : _lastActivityTime(0),
      _autoSleepTimeoutSec(0) {}

void PowerManager::begin() {
    _lastActivityTime = millis();
}

void PowerManager::recordUserActivity() {
    _lastActivityTime = millis();
}

bool PowerManager::isSleepTimeoutReached() {
    if (_autoSleepTimeoutSec == 0) return false;
    return ((millis() - _lastActivityTime) >= ((unsigned long)_autoSleepTimeoutSec * 1000UL));
}

uint32_t PowerManager::getSecondsUntilSleep() const {
    if (_autoSleepTimeoutSec == 0) return 0;
    unsigned long timeoutMs = (unsigned long)_autoSleepTimeoutSec * 1000UL;
    unsigned long elapsed = millis() - _lastActivityTime;
    if (elapsed >= timeoutMs) return 0;
    return (uint32_t)((timeoutMs - elapsed + 999UL) / 1000UL);
}
