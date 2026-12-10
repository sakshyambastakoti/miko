#include "ButtonController.h"

ButtonController::ButtonController(uint8_t pin)
    : _pin(pin),
      _lastRawState(HIGH),
      _debouncedState(HIGH),
      _lastDebounceTime(0),
      _pressStartTime(0),
      _lastReleaseTime(0),
      _clickCount(0),
      _longPressTriggered(false) {}

void ButtonController::begin() {
    pinMode(_pin, INPUT_PULLUP);
    _lastRawState = digitalRead(_pin);
    _debouncedState = _lastRawState;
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

            if (_debouncedState == LOW) {
                // Button just pressed down
                _pressStartTime = now;
                _longPressTriggered = false;
            } else {
                // Button just released
                if (!_longPressTriggered) {
                    _clickCount++;
                    _lastReleaseTime = now;
                }
            }
        }
    }

    // Check for ongoing Long Press while held down
    if (_debouncedState == LOW && !_longPressTriggered) {
        if ((now - _pressStartTime) >= BTN_LONG_PRESS_MS) {
            _longPressTriggered = true;
            _clickCount = 0; // Cancel any pending click
            if (_onLongPress) {
                _onLongPress();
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

