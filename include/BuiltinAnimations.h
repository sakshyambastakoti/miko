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

const AnimationDef* getBuiltinAnimation(size_t index);
const AnimationDef* findBuiltinAnimationById(const char* id);

