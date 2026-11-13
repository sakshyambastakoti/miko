#include "PixelRenderer.h"
#include <string.h>

void PixelRenderer::clear(uint8_t* buffer) {
    if (!buffer) return;
    memset(buffer, 0, 8);
}

void PixelRenderer::fill(uint8_t* buffer) {
    if (!buffer) return;
    memset(buffer, 0xFF, 8);
}

void PixelRenderer::invert(uint8_t* buffer) {
    if (!buffer) return;
    for (int i = 0; i < 8; i++) {
        buffer[i] = ~buffer[i];
    }
}

void PixelRenderer::setPixel(uint8_t* buffer, int8_t x, int8_t y, bool state) {
    if (!buffer || x < 0 || x > 7 || y < 0 || y > 7) return;
    if (state) {
        buffer[y] |= (1 << (7 - x));
    } else {
        buffer[y] &= ~(1 << (7 - x));
    }
}

bool PixelRenderer::getPixel(const uint8_t* buffer, int8_t x, int8_t y) {
    if (!buffer || x < 0 || x > 7 || y < 0 || y > 7) return false;
    return (buffer[y] & (1 << (7 - x))) != 0;
}

void PixelRenderer::shift(uint8_t* buffer, int8_t dx, int8_t dy) {
    if (!buffer) return;
    uint8_t temp[8];
    clear(temp);

    for (int y = 0; y < 8; y++) {
        int ny = y + dy;
        if (ny < 0 || ny > 7) continue;

        if (dx > 0) {
            temp[ny] = buffer[y] >> dx;
        } else if (dx < 0) {
            temp[ny] = buffer[y] << (-dx);
        } else {
            temp[ny] = buffer[y];
        }
    }
    memcpy(buffer, temp, 8);
}

void PixelRenderer::copy(uint8_t* dest, const uint8_t* src) {
    if (dest && src) {
        memcpy(dest, src, 8);
    }
}

void PixelRenderer::drawChar(uint8_t* buffer, char c, int16_t xOffset) {
    if (!buffer) return;
    const uint8_t* glyph = getFontChar(c);

    // Each row of glyph
    for (int y = 0; y < 8; y++) {
        uint8_t glyphRow = glyph[y];
        for (int col = 0; col < 8; col++) {
            int16_t targetX = xOffset + col;
            if (targetX >= 0 && targetX < 8) {
                if (glyphRow & (1 << (7 - col))) {
                    buffer[y] |= (1 << (7 - targetX));
                }
            }
        }
    }
}

int16_t PixelRenderer::renderScrollText(uint8_t* buffer, const String& text, int16_t scrollOffset) {
    clear(buffer);
    int16_t len = text.length();
    if (len == 0) return 0;

    int16_t totalPixelWidth = len * 8;

    for (int i = 0; i < len; i++) {
        int16_t charX = (i * 8) - scrollOffset;
        // Only draw if character is visible or partially visible in 0..7
        if (charX > -8 && charX < 8) {
            drawChar(buffer, text.charAt(i), charX);
        }
    }

    return totalPixelWidth;
}

