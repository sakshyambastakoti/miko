#include "AnimationEngine.h"

AnimationEngine::AnimationEngine(Max7219Driver& driver)
    : _driver(driver),
      _currentMode(MODE_LIBRARY),
      _isPaused(false),
      _speedMultiplier(1.0f),
      _builtinIndex(0),
      _activeBuiltin(nullptr),
      _currentFrame(0),
      _lastFrameTime(0),
      _scrollingText("MIKO"),
      _scrollOffset(0),
      _scrollStepMs(70),
      _loopsRemaining(-1),
      _totalTextPixelWidth(0),
      _lastScrollTime(0),
      _lastRandomSwitchTime(0),
      _randomDurationMs(6000),
      _timerStartMs(0),
      _timerDurationMs(24000),
      _lastTimerTickMs(0),
      _timerSandStep(0),
      _timerBlinkState(false) {
    memset(_staticFrame, 0, sizeof(_staticFrame));
    memset(&_activeCustom, 0, sizeof(_activeCustom));
}

void AnimationEngine::begin() {
    _driver.begin();
    playBuiltin(getFirstActiveBuiltinIndex());
}

void AnimationEngine::setMode(DisplayMode mode) {
    if (_currentMode == mode) return;

    _currentMode = mode;
    _currentFrame = 0;
    _lastFrameTime = millis();
    _scrollOffset = -8; // Start text just off-screen to the right

    if (_currentMode == MODE_OFF) {
        _driver.setPower(false);
    } else {
        if (!_driver.isPowered()) {
            _driver.setPower(true);
        }
        if (_currentMode == MODE_STATIC) {
            _driver.writeBuffer(_staticFrame);
        } else if (_currentMode == MODE_LIBRARY && _activeBuiltin) {
            _driver.writeBuffer(_activeBuiltin->frames[0].data);
        } else if (_currentMode == MODE_CUSTOM && _activeCustom.frameCount > 0) {
            _driver.writeBuffer(_activeCustom.frames[0].data);
        } else if (_currentMode == MODE_TIMER) {
            if (_timerStartMs == 0) {
                _timerStartMs = millis();
            }
            _lastTimerTickMs = millis();
            renderTimerFrame();
        } else if (_currentMode == MODE_HOTSPOT) {
            if (HOTSPOT_ANIMATION.frameCount > 0) {
                _driver.writeBuffer(HOTSPOT_ANIMATION.frames[0].data);
            }
        }
    }
}

void AnimationEngine::playBuiltin(size_t index) {
    if (index >= BUILTIN_ANIMATION_COUNT || isBuiltinAnimationHidden(index)) {
        index = getFirstActiveBuiltinIndex();
    }
    _builtinIndex = index;
    _activeBuiltin = getBuiltinAnimation(index);
    _currentFrame = 0;
    _lastFrameTime = millis();
    setMode(MODE_LIBRARY);
    if (_activeBuiltin && _activeBuiltin->frameCount > 0) {
        _driver.writeBuffer(_activeBuiltin->frames[0].data);
    }
}

bool AnimationEngine::playBuiltinById(const char* id) {
    const AnimationDef* def = findBuiltinAnimationById(id);
    if (!def) return false;

    for (size_t i = 0; i < BUILTIN_ANIMATION_COUNT; i++) {
        if (&BUILTIN_ANIMATIONS[i] == def) {
            if (isBuiltinAnimationHidden(i)) return false;
            playBuiltin(i);
            return true;
        }
    }
    return false;
}

void AnimationEngine::ensureActiveBuiltin() {
    if (_currentMode == MODE_LIBRARY && isBuiltinAnimationHidden(_builtinIndex)) {
        playBuiltin(getFirstActiveBuiltinIndex());
    }
}

void AnimationEngine::nextAnimation() {
    if (_currentMode == MODE_LIBRARY) {
        for (size_t step = 1; step <= BUILTIN_ANIMATION_COUNT; step++) {
            size_t idx = (_builtinIndex + step) % BUILTIN_ANIMATION_COUNT;
            if (!isBuiltinAnimationHidden(idx)) {
                playBuiltin(idx);
                return;
            }
        }
    } else if (_currentMode == MODE_RANDOM) {
        size_t activeCount = getActiveBuiltinAnimationCount();
        if (activeCount == 0) return;
        size_t pick = random(0, activeCount);
        size_t seen = 0;
        for (size_t i = 0; i < BUILTIN_ANIMATION_COUNT; i++) {
            if (!isBuiltinAnimationHidden(i)) {
                if (seen == pick) {
                    playBuiltin(i);
                    _currentMode = MODE_RANDOM;
                    return;
                }
                seen++;
            }
        }
    }
}

void AnimationEngine::prevAnimation() {
    if (_currentMode == MODE_LIBRARY) {
        for (size_t step = 1; step <= BUILTIN_ANIMATION_COUNT; step++) {
            size_t idx = (_builtinIndex + BUILTIN_ANIMATION_COUNT - (step % BUILTIN_ANIMATION_COUNT)) % BUILTIN_ANIMATION_COUNT;
            if (!isBuiltinAnimationHidden(idx)) {
                playBuiltin(idx);
                return;
            }
        }
    }
}

const char* AnimationEngine::getActiveAnimationName() const {
    if (_currentMode == MODE_LIBRARY && _activeBuiltin) {
        return _activeBuiltin->name;
    } else if (_currentMode == MODE_CUSTOM) {
        return _activeCustom.name;
    } else if (_currentMode == MODE_TEXT) {
        return "Scrolling Text";
    } else if (_currentMode == MODE_RANDOM) {
        return "Random Mode";
    } else if (_currentMode == MODE_STATIC) {
        return "Static Frame";
    } else if (_currentMode == MODE_TIMER) {
        return "Sand Timer";
    } else if (_currentMode == MODE_HOTSPOT) {
        return HOTSPOT_ANIMATION.name;
    }
    return "Off";
}

const char* AnimationEngine::getActiveAnimationId() const {
    if (_currentMode == MODE_LIBRARY && _activeBuiltin) {
        return _activeBuiltin->id;
    } else if (_currentMode == MODE_CUSTOM) {
        return _activeCustom.id;
    } else if (_currentMode == MODE_HOTSPOT) {
        return HOTSPOT_ANIMATION.id;
    }
    return "";
}

void AnimationEngine::playCustom(const CustomAnimation& anim) {
    _activeCustom = anim;
    _currentFrame = 0;
    _lastFrameTime = millis();
    setMode(MODE_CUSTOM);
    if (_activeCustom.frameCount > 0) {
        _driver.writeBuffer(_activeCustom.frames[0].data);
    }
}

void AnimationEngine::playText(const String& text, uint16_t stepMs, int16_t loopCount) {
    _scrollingText = text;
    _scrollStepMs = (stepMs < 20) ? 20 : stepMs;
    _loopsRemaining = loopCount;
    _scrollOffset = -8; // Begin off right edge
    _totalTextPixelWidth = _scrollingText.length() * 8;
    _lastScrollTime = millis();
    setMode(MODE_TEXT);
}

void AnimationEngine::setStaticFrame(const uint8_t* frame) {
    if (!frame) return;
    memcpy(_staticFrame, frame, 8);
    setMode(MODE_STATIC);
    _driver.writeBuffer(_staticFrame);
}

void AnimationEngine::startTimer(uint32_t durationSec) {
    if (durationSec < 5) durationSec = 5;
    _timerDurationMs = (unsigned long)durationSec * 1000UL;
    _timerStartMs = millis();
    _lastTimerTickMs = _timerStartMs;
    _timerSandStep = 0;
    _timerBlinkState = false;
    _currentMode = MODE_TIMER;
    if (!_driver.isPowered()) {
        _driver.setPower(true);
    }
    renderTimerFrame();
}

uint32_t AnimationEngine::getTimerRemainingSeconds() const {
    if (_timerStartMs == 0) return _timerDurationMs / 1000UL;
    unsigned long elapsed = millis() - _timerStartMs;
    if (elapsed >= _timerDurationMs) return 0;
    return (_timerDurationMs - elapsed + 999UL) / 1000UL;
}

bool AnimationEngine::isTimerFinished() const {
    return (_timerStartMs > 0) && ((millis() - _timerStartMs) >= _timerDurationMs);
}

void AnimationEngine::setSpeedMultiplier(float speed) {
    if (speed < 0.2f) speed = 0.2f;
    if (speed > 5.0f) speed = 5.0f;
    _speedMultiplier = speed;
}

void AnimationEngine::pause() { _isPaused = true; }
void AnimationEngine::resume() { _isPaused = false; }
void AnimationEngine::togglePause() { _isPaused = !_isPaused; }

uint8_t AnimationEngine::getTotalFrames() const {
    if (_currentMode == MODE_LIBRARY && _activeBuiltin) {
        return _activeBuiltin->frameCount;
    } else if (_currentMode == MODE_CUSTOM) {
        return _activeCustom.frameCount;
    } else if (_currentMode == MODE_TIMER) {
        return 12;
    } else if (_currentMode == MODE_HOTSPOT) {
        return HOTSPOT_ANIMATION.frameCount;
    }
    return 1;
}

void AnimationEngine::update() {
    if (_currentMode == MODE_OFF || _isPaused) return;

    switch (_currentMode) {
        case MODE_LIBRARY:
            updateBuiltin();
            break;
        case MODE_CUSTOM:
            updateCustom();
            break;
        case MODE_TEXT:
            updateText();
            break;
        case MODE_RANDOM:
            updateRandom();
            break;
        case MODE_TIMER:
            updateTimer();
            break;
        case MODE_HOTSPOT:
            updateHotspot();
            break;
        case MODE_STATIC:
        case MODE_OFF:
        default:
            break;
    }
}

void AnimationEngine::updateBuiltin() {
    if (!_activeBuiltin || _activeBuiltin->frameCount == 0) return;

    unsigned long now = millis();
    uint16_t duration = (uint16_t)(_activeBuiltin->frames[_currentFrame].durationMs / _speedMultiplier);
    if (duration < 10) duration = 10;

    if (now - _lastFrameTime >= duration) {
        _lastFrameTime = now;
        _currentFrame = (_currentFrame + 1) % _activeBuiltin->frameCount;
        _driver.writeBuffer(_activeBuiltin->frames[_currentFrame].data);
    }
}

void AnimationEngine::updateCustom() {
    if (_activeCustom.frameCount == 0) return;

    unsigned long now = millis();
    uint16_t duration = (uint16_t)(_activeCustom.frames[_currentFrame].durationMs / _speedMultiplier);
    if (duration < 10) duration = 10;

    if (now - _lastFrameTime >= duration) {
        _lastFrameTime = now;
        _currentFrame = (_currentFrame + 1) % _activeCustom.frameCount;
        _driver.writeBuffer(_activeCustom.frames[_currentFrame].data);
    }
}

void AnimationEngine::updateText() {
    unsigned long now = millis();
    uint16_t stepDelay = (uint16_t)(_scrollStepMs / _speedMultiplier);
    if (stepDelay < 15) stepDelay = 15;

    if (now - _lastScrollTime >= stepDelay) {
        _lastScrollTime = now;

        uint8_t frameBuffer[8];
        PixelRenderer::renderScrollText(frameBuffer, _scrollingText, _scrollOffset);
        _driver.writeBuffer(frameBuffer);

        _scrollOffset++;

        // When text has scrolled completely out of view
        if (_scrollOffset > _totalTextPixelWidth) {
            _scrollOffset = -8; // Reset to offscreen right
            if (_loopsRemaining > 0) {
                _loopsRemaining--;
                if (_loopsRemaining == 0) {
                    // Loop ended, revert to library mode
                    setMode(MODE_LIBRARY);
                }
            }
        }
    }
}

void AnimationEngine::updateRandom() {
    unsigned long now = millis();

    // Check if it is time to switch to another random animation
    if (now - _lastRandomSwitchTime >= _randomDurationMs) {
        _lastRandomSwitchTime = now;
        _randomDurationMs = random(4000, 9000); // 4-9 seconds
        size_t activeCount = getActiveBuiltinAnimationCount();
        size_t nextIdx = getFirstActiveBuiltinIndex();
        if (activeCount > 0) {
            size_t pick = random(0, activeCount);
            size_t seen = 0;
            for (size_t i = 0; i < BUILTIN_ANIMATION_COUNT; i++) {
                if (!isBuiltinAnimationHidden(i)) {
                    if (seen == pick) {
                        nextIdx = i;
                        break;
                    }
                    seen++;
                }
            }
        }
        _builtinIndex = nextIdx;
        _activeBuiltin = getBuiltinAnimation(nextIdx);
        _currentFrame = 0;
        if (_activeBuiltin && _activeBuiltin->frameCount > 0) {
            _driver.writeBuffer(_activeBuiltin->frames[0].data);
        }
    }

    // Play current animation frames
    updateBuiltin();
}

void AnimationEngine::updateHotspot() {
    if (HOTSPOT_ANIMATION.frameCount == 0) return;

    unsigned long now = millis();
    uint16_t duration = HOTSPOT_ANIMATION.frames[_currentFrame].durationMs;
    if (duration < 20) duration = 20;

    if (now - _lastFrameTime >= duration) {
        _lastFrameTime = now;
        _currentFrame = (_currentFrame + 1) % HOTSPOT_ANIMATION.frameCount;
        _driver.writeBuffer(HOTSPOT_ANIMATION.frames[_currentFrame].data);
    }
}

void AnimationEngine::updateTimer() {
    unsigned long now = millis();
    uint16_t tickMs = isTimerFinished() ? 420 : 60;

    if (now - _lastTimerTickMs >= tickMs) {
        _lastTimerTickMs = now;
        if (isTimerFinished()) {
            _timerBlinkState = !_timerBlinkState;
        }
        renderTimerFrame();
    }
}

void AnimationEngine::renderTimerFrame() {
    // Hourglass outer frame (8x8)
    uint8_t buf[8] = {
        0xFF, // ########
        0x81, // #......#
        0x42, // .#....#.
        0x24, // ..#..#..
        0x24, // ..#..#..
        0x42, // .#....#.
        0x81, // #......#
        0xFF  // ########
    };

    // 12 upper sand coordinates: index 11..0 drains from top center V-funnel down to neck
    static const uint8_t topSlots[12][2] = {
        {3,3}, {3,4},
        {2,2}, {2,5}, {2,3}, {2,4},
        {1,1}, {1,6}, {1,2}, {1,5}, {1,3}, {1,4}
    };
    // 12 lower sand coordinates: index 0..11 piles up from bottom center outward
    static const uint8_t botSlots[12][2] = {
        {6,3}, {6,4}, {6,2}, {6,5}, {6,1}, {6,6},
        {5,3}, {5,4}, {5,2}, {5,5},
        {4,3}, {4,4}
    };

    unsigned long elapsed = (_timerStartMs > 0) ? (millis() - _timerStartMs) : 0;
    if (elapsed > _timerDurationMs) elapsed = _timerDurationMs;

    uint8_t topCount = 0;
    uint8_t botCount = 0;
    bool hasFallingGrain = false;
    uint8_t fallRow = 3;
    uint8_t fallCol = 3;

    if (elapsed >= _timerDurationMs) {
        topCount = 0;
        botCount = 12;
        _currentFrame = 11;
    } else {
        unsigned long grainPeriodMs = _timerDurationMs / 12UL;
        if (grainPeriodMs < 200UL) grainPeriodMs = 200UL;

        uint8_t grainIdx = (uint8_t)(elapsed / grainPeriodMs);
        if (grainIdx >= 12) grainIdx = 11;
        unsigned long inGrainMs = elapsed % grainPeriodMs;

        // Drop one light smoothly during the final 450ms of each 2s interval
        unsigned long dropWindowMs = (grainPeriodMs >= 900UL) ? 450UL : (grainPeriodMs / 2UL);
        unsigned long restWindowMs = grainPeriodMs - dropWindowMs;

        if (inGrainMs < restWindowMs) {
            topCount = 12 - grainIdx;
            botCount = grainIdx;
        } else {
            // Grain detached from top chamber and is falling one-by-one toward bottom pile
            topCount = 12 - (grainIdx + 1);
            botCount = grainIdx;
            hasFallingGrain = true;

            uint8_t targetRow = botSlots[grainIdx][0];
            uint8_t steps = (targetRow > 3) ? (targetRow - 3) : 1;
            unsigned long dropElapsed = inGrainMs - restWindowMs;
            uint8_t step = (uint8_t)((dropElapsed * steps) / dropWindowMs);
            if (step >= steps) step = steps - 1;

            fallRow = 3 + step;
            fallCol = (grainIdx & 1) ? 4 : 3;
        }
        _currentFrame = grainIdx;
    }

    // Draw remaining sand in upper chamber
    for (uint8_t i = 0; i < topCount; i++) {
        PixelRenderer::setPixel(buf, topSlots[i][1], topSlots[i][0], true);
    }

    // Draw accumulated sand in lower chamber (blink gently when finished)
    if (!isTimerFinished() || _timerBlinkState) {
        for (uint8_t i = 0; i < botCount; i++) {
            PixelRenderer::setPixel(buf, botSlots[i][1], botSlots[i][0], true);
        }
    }

    // Draw the single falling sand grain
    if (hasFallingGrain) {
        PixelRenderer::setPixel(buf, fallCol, fallRow, true);
    }

    _driver.writeBuffer(buf);
}

