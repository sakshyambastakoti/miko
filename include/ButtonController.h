#pragma once

#include <Arduino.h>
#include <functional>
#include "Config.h"

enum ButtonEvent {
    BTN_NONE = 0,
    BTN_SINGLE_CLICK,
    BTN_DOUBLE_CLICK,
    BTN_TRIPLE_CLICK,
    BTN_HOLD_2S,
    BTN_HOLD_4S
};

class ButtonController {
public:
    ButtonController(uint8_t pin = PIN_BUTTON);

    void begin();
    void update(); // Call in loop()

    void onSingleClick(std::function<void()> cb)           { _onSingleClick = cb; }
    void onDoubleClick(std::function<void()> cb)           { _onDoubleClick = cb; }
    void onTripleClick(std::function<void()> cb)           { _onTripleClick = cb; }
    void onHold2s(std::function<void()> cb)                { _onHold2s = cb; }
    void onHold4s(std::function<void()> cb)                { _onHold4s = cb; }
    void onHoldStageChange(std::function<void(uint8_t)> cb){ _onHoldStageChange = cb; }

    bool isPressed() const { return _lastRawState == LOW; }

private:
    uint8_t _pin;
    std::function<void()> _onSingleClick;
    std::function<void()> _onDoubleClick;
    std::function<void()> _onTripleClick;
    std::function<void()> _onHold2s;
    std::function<void()> _onHold4s;
    std::function<void(uint8_t)> _onHoldStageChange;

    int _lastRawState;
    int _debouncedState;
    unsigned long _lastDebounceTime;
    unsigned long _pressStartTime;
    unsigned long _lastReleaseTime;
    uint8_t _clickCount;
    bool _hold2sReached;
    bool _hold4sTriggered;
    bool _waitForReleaseOnBoot;
};
