#pragma once

#include <Arduino.h>
#include "Config.h"

class PowerManager {
public:
    PowerManager();

    void begin();
    void setAutoSleepTimeout(uint16_t seconds) { _autoSleepTimeoutSec = seconds; }
    uint16_t getAutoSleepTimeout() const { return _autoSleepTimeoutSec; }

    void recordUserActivity();
    bool isSleepTimeoutReached();
    uint32_t getSecondsUntilSleep() const;

private:
    unsigned long _lastActivityTime;
    uint16_t _autoSleepTimeoutSec;
};
