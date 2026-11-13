#pragma once

#include <Arduino.h>

// Standard 8x8 Font definitions (ASCII 32 to 126)
// Each character is 8 bytes, representing rows 0-7 from top to bottom
// bit 7 is left, bit 0 is right.
extern const uint8_t FONT8x8[][8];

const uint8_t* getFontChar(char c);

