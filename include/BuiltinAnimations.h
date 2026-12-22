#pragma once

#include <Arduino.h>

struct AnimationFrame {
    uint8_t data[8];
    uint16_t durationMs;
};

struct AnimationDef {
    const char* id;
    const char* name;
    const char* category;
    uint8_t frameCount;
    const AnimationFrame* frames;
};

// Global library of preloaded animations
extern const AnimationDef BUILTIN_ANIMATIONS[];
extern const size_t BUILTIN_ANIMATION_COUNT;

// Dedicated system animation shown in Hotspot / SoftAP mode (not in library)
extern const AnimationDef HOTSPOT_ANIMATION;

const AnimationDef* getBuiltinAnimation(size_t index);
const AnimationDef* findBuiltinAnimationById(const char* id);
int getBuiltinAnimationIndexById(const char* id);

// Hidden / deleted built-in animation management (persisted in LittleFS)
bool isBuiltinAnimationHidden(size_t index);
bool isBuiltinAnimationHiddenById(const char* id);
bool setBuiltinAnimationHidden(const char* id, bool hidden);
void clearAllHiddenBuiltinAnimations();
size_t getActiveBuiltinAnimationCount();
size_t getFirstActiveBuiltinIndex();

