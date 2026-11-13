#pragma once

#include <Arduino.h>
#include <SPI.h>
#include "Config.h"

class Max7219Driver {
public:
    Max7219Driver(uint8_t dataPin = PIN_MAX7219_DIN, 
                  uint8_t clkPin = PIN_MAX7219_CLK, 
                  uint8_t csPin = PIN_MAX7219_CS);

    void begin();
    void setBrightness(uint8_t brightness); // 0 to 15
    uint8_t getBrightness() const { return _brightness; }
    void setPower(bool on);
    bool isPowered() const { return _isPowered; }
    void clear();

    void setOrientation(uint16_t rotationDeg, bool flipH, bool flipV);

    // Set individual LED in the 8x8 matrix (0-7, 0-7)
    void setLed(uint8_t row, uint8_t col, bool state);

    // Write a raw 8-byte buffer (row 0 to 7)
    void writeBuffer(const uint8_t* buffer);

    // Render the internal transformed buffer to the physical MAX7219 hardware
    void render();

    // Get current raw buffer
    const uint8_t* getRawBuffer() const { return _rawBuffer; }

private:
    uint8_t _dataPin;
    uint8_t _clkPin;
    uint8_t _csPin;
    uint8_t _brightness;
    bool _isPowered;
    uint16_t _rotation; // 0, 90, 180, 270
    bool _flipH;
    bool _flipV;

    uint8_t _rawBuffer[8];       // User logic coordinate buffer
    uint8_t _hardwareBuffer[8];  // Transformed for physical orientation

    void sendCommand(uint8_t reg, uint8_t data);
    void transformBuffer();
};
