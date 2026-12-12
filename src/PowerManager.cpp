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
