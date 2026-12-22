#pragma once

#include <Arduino.h>
#include "Config.h"
#include "Max7219Driver.h"
#include "PixelRenderer.h"
#include "BuiltinAnimations.h"

#define MAX_CUSTOM_FRAMES 16

struct CustomAnimation {
    char id[32];
    char name[32];
    uint8_t frameCount;
    AnimationFrame frames[MAX_CUSTOM_FRAMES];
};

class AnimationEngine {
public:
    AnimationEngine(Max7219Driver& driver);

    void begin();
    void update(); // Non-blocking loop call

    // Mode controls
    void setMode(DisplayMode mode);
    DisplayMode getMode() const { return _currentMode; }

    // Built-in animation playback
    void playBuiltin(size_t index);
    bool playBuiltinById(const char* id);
    void nextAnimation();
    void prevAnimation();
    void ensureActiveBuiltin();
    size_t getBuiltinIndex() const { return _builtinIndex; }
    const char* getActiveAnimationName() const;
    const char* getActiveAnimationId() const;

    // Custom animation playback
    void playCustom(const CustomAnimation& anim);
    const CustomAnimation& getActiveCustom() const { return _activeCustom; }

    // Text scrolling
    void playText(const String& text, uint16_t stepMs = 70, int16_t loopCount = -1);
    const String& getText() const { return _scrollingText; }

    // Static frame display (e.g. live drawing from web editor)
    void setStaticFrame(const uint8_t* frame);
    const uint8_t* getStaticFrame() const { return _staticFrame; }

    // Sand hourglass countdown timer mode (12 grains x 2s = 24s default)
    void startTimer(uint32_t durationSec = 24);
    uint32_t getTimerRemainingSeconds() const;
    bool isTimerFinished() const;

    // Playback modifiers
    void setSpeedMultiplier(float speed);
    float getSpeedMultiplier() const { return _speedMultiplier; }
    void pause();
    void resume();
    void togglePause();
    bool isPaused() const { return _isPaused; }

    // Frame metrics
    uint8_t getCurrentFrameIndex() const { return _currentFrame; }
    uint8_t getTotalFrames() const;

    // Direct access to display driver
    Max7219Driver& getDriver() { return _driver; }

private:
    Max7219Driver& _driver;
    DisplayMode _currentMode;
    bool _isPaused;
    float _speedMultiplier;

    // Built-in state
    size_t _builtinIndex;
    const AnimationDef* _activeBuiltin;
    uint8_t _currentFrame;
    unsigned long _lastFrameTime;

    // Custom animation state
    CustomAnimation _activeCustom;

    // Scrolling text state
    String _scrollingText;
    int16_t _scrollOffset;
    uint16_t _scrollStepMs;
    int16_t _loopsRemaining;
    int16_t _totalTextPixelWidth;
    unsigned long _lastScrollTime;

    // Random mode state
    unsigned long _lastRandomSwitchTime;
    unsigned long _randomDurationMs;

    // Static frame buffer
    uint8_t _staticFrame[8];

    // Sand hourglass timer state
    unsigned long _timerStartMs;
    unsigned long _timerDurationMs;
    unsigned long _lastTimerTickMs;
    uint8_t _timerSandStep;
    bool _timerBlinkState;

    void updateBuiltin();
    void updateCustom();
    void updateText();
    void updateRandom();
    void updateTimer();
    void updateHotspot();
    void renderTimerFrame();
};

