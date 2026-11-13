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
      _randomDurationMs(6000) {
    memset(_staticFrame, 0, sizeof(_staticFrame));
    memset(&_activeCustom, 0, sizeof(_activeCustom));
}

void AnimationEngine::begin() {
    _driver.begin();
    playBuiltin(0);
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
        }
    }
}

void AnimationEngine::playBuiltin(size_t index) {
    if (index >= BUILTIN_ANIMATION_COUNT) index = 0;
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
            playBuiltin(i);
            return true;
        }
    }
    return false;
}

void AnimationEngine::nextAnimation() {
    if (_currentMode == MODE_LIBRARY) {
        playBuiltin((_builtinIndex + 1) % BUILTIN_ANIMATION_COUNT);
    } else if (_currentMode == MODE_RANDOM) {
        size_t nextIdx = random(0, BUILTIN_ANIMATION_COUNT);
        playBuiltin(nextIdx);
        _currentMode = MODE_RANDOM;
    }
}

void AnimationEngine::prevAnimation() {
    if (_currentMode == MODE_LIBRARY) {
        size_t prevIdx = (_builtinIndex == 0) ? (BUILTIN_ANIMATION_COUNT - 1) : (_builtinIndex - 1);
        playBuiltin(prevIdx);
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
    }
    return "Off";
}

const char* AnimationEngine::getActiveAnimationId() const {
    if (_currentMode == MODE_LIBRARY && _activeBuiltin) {
        return _activeBuiltin->id;
    } else if (_currentMode == MODE_CUSTOM) {
        return _activeCustom.id;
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
        size_t nextIdx = random(0, BUILTIN_ANIMATION_COUNT);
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

