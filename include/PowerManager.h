#pragma once

#include <Arduino.h>
#include "Config.h"

class PowerManager {
public:
    PowerManager();

    void begin();
    void setAutoSleepTimeout(uint16_t seconds) { _autoSleepTimeoutSec = seconds; }

    void recordUserActivity();
    bool isSleepTimeoutReached();

private:
    unsigned long _lastActivityTime;
    uint16_t _autoSleepTimeoutSec;
};
