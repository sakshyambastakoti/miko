#include "ButtonController.h"

ButtonController::ButtonController(uint8_t pin)
    : _pin(pin),
      _lastRawState(HIGH),
      _debouncedState(HIGH),
      _lastDebounceTime(0),
      _pressStartTime(0),
      _lastReleaseTime(0),
      _clickCount(0),
      _hold2sReached(false),
      _hold4sTriggered(false),
      _waitForReleaseOnBoot(false) {}

void ButtonController::begin() {
    pinMode(_pin, INPUT_PULLUP);
    _lastRawState = digitalRead(_pin);
    _debouncedState = _lastRawState;
    // If booted/woken from deep sleep while button is still held LOW,
    // wait for clean release before accepting new clicks or holds.
    _waitForReleaseOnBoot = (_debouncedState == LOW);
}

void ButtonController::update() {
    int reading = digitalRead(_pin);
    unsigned long now = millis();

    // Check raw state change for debounce filter
    if (reading != _lastRawState) {
        _lastDebounceTime = now;
        _lastRawState = reading;
    }

    if ((now - _lastDebounceTime) > BTN_DEBOUNCE_MS) {
        if (reading != _debouncedState) {
            _debouncedState = reading;

            if (_waitForReleaseOnBoot) {
                if (_debouncedState == HIGH) {
                    _waitForReleaseOnBoot = false;
                }
                return;
            }

            if (_debouncedState == LOW) {
                // Button just pressed down
                _pressStartTime = now;
                _hold2sReached = false;
                _hold4sTriggered = false;
            } else {
                // Button just released
                if (_hold4sTriggered) {
                    // 4s hold already triggered while pressed; ignore release
                } else if (_hold2sReached) {
                    // Released between 2s and 4s -> trigger 2s hold action
                    _clickCount = 0;
                    if (_onHoldStageChange) {
                        _onHoldStageChange(0);
                    }
                    if (_onHold2s) {
                        _onHold2s();
                    }
                } else {
                    _clickCount++;
                    _lastReleaseTime = now;
                }
            }
        }
    }

    if (_waitForReleaseOnBoot) {
        return;
    }

    // Check ongoing hold thresholds while pressed down
    if (_debouncedState == LOW) {
        unsigned long heldMs = now - _pressStartTime;

        if (!_hold2sReached && heldMs >= BTN_HOLD_2S_MS) {
            _hold2sReached = true;
            _clickCount = 0; // Cancel any pending short click
            if (_onHoldStageChange) {
                _onHoldStageChange(1);
            }
        }

        if (!_hold4sTriggered && heldMs >= BTN_HOLD_4S_MS) {
            _hold4sTriggered = true;
            _clickCount = 0;
            if (_onHoldStageChange) {
                _onHoldStageChange(2);
            }
            if (_onHold4s) {
                _onHold4s();
            }
        }
    }

    // Check for Single / Double / Triple Click timeout after release
    if (_clickCount > 0 && (now - _lastReleaseTime) > BTN_DOUBLE_CLICK_MS) {
        if (_clickCount == 1) {
            if (_onSingleClick) {
                _onSingleClick();
            }
        } else if (_clickCount == 2) {
            if (_onDoubleClick) {
                _onDoubleClick();
            }
        } else if (_clickCount >= 3) {
            if (_onTripleClick) {
                _onTripleClick();
            } else if (_onDoubleClick) {
                _onDoubleClick();
            }
        }
        _clickCount = 0;
    }
}
