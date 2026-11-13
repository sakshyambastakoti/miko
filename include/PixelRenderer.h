#pragma once

#include <Arduino.h>
#include "Font8x8.h"

class PixelRenderer {
public:
    static void clear(uint8_t* buffer);
    static void fill(uint8_t* buffer);
    static void invert(uint8_t* buffer);

    static void setPixel(uint8_t* buffer, int8_t x, int8_t y, bool state);
    static bool getPixel(const uint8_t* buffer, int8_t x, int8_t y);

    // Shifts content: dx (-1 = left, +1 = right), dy (-1 = up, +1 = down)
    static void shift(uint8_t* buffer, int8_t dx, int8_t dy);

    // Copy src buffer into dest
    static void copy(uint8_t* dest, const uint8_t* src);

    // Draw single character at an x-offset into 8x8 buffer
    static void drawChar(uint8_t* buffer, char c, int16_t xOffset);

    // Render scrolling string at given pixel scroll offset
    // Returns total pixel length of string (str.length() * 8)
    static int16_t renderScrollText(uint8_t* buffer, const String& text, int16_t scrollOffset);
};

