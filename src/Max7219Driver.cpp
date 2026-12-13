#include "Max7219Driver.h"

// MAX7219 Registers
#define REG_NOOP        0x00
#define REG_DIGIT0      0x01
#define REG_DIGIT1      0x02
#define REG_DIGIT2      0x03
#define REG_DIGIT3      0x04
#define REG_DIGIT4      0x05
#define REG_DIGIT5      0x06
#define REG_DIGIT6      0x07
#define REG_DIGIT7      0x08
#define REG_DECODEMODE  0x09
#define REG_INTENSITY   0x0A
#define REG_SCANLIMIT   0x0B
#define REG_SHUTDOWN    0x0C
#define REG_DISPLAYTEST 0x0F

Max7219Driver::Max7219Driver(uint8_t dataPin, uint8_t clkPin, uint8_t csPin)
    : _dataPin(dataPin), _clkPin(clkPin), _csPin(csPin), 
      _brightness(MIKO_DEFAULT_BRIGHTNESS), _isPowered(true), _rotation(MIKO_DEFAULT_ROTATION), _flipH(false), _flipV(false) {
    memset(_rawBuffer, 0, sizeof(_rawBuffer));
    memset(_hardwareBuffer, 0, sizeof(_hardwareBuffer));
}

void Max7219Driver::begin() {
    pinMode(_csPin, OUTPUT);
    digitalWrite(_csPin, HIGH);

    // Initialize SPI
    SPI.begin(_clkPin, -1, _dataPin, _csPin);
    SPI.setBitOrder(MSBFIRST);
    SPI.setDataMode(SPI_MODE0);

    // Initial sequence
    sendCommand(REG_DISPLAYTEST, 0x00); // Normal operation (no test)
    sendCommand(REG_SCANLIMIT,   0x07); // Scan all 8 digits (rows 0-7)
    sendCommand(REG_DECODEMODE,  0x00); // No BCD decode (raw matrix bits)
    setBrightness(_brightness);
    setPower(true);
    clear();
}

void Max7219Driver::sendCommand(uint8_t reg, uint8_t data) {
    digitalWrite(_csPin, LOW);
    SPI.beginTransaction(SPISettings(10000000, MSBFIRST, SPI_MODE0));
    SPI.transfer(reg);
    SPI.transfer(data);
    SPI.endTransaction();
    digitalWrite(_csPin, HIGH);
}

void Max7219Driver::setBrightness(uint8_t brightness) {
    if (brightness > 15) brightness = 15;
    _brightness = brightness;
    sendCommand(REG_INTENSITY, _brightness);
}

void Max7219Driver::setPower(bool on) {
    _isPowered = on;
    sendCommand(REG_SHUTDOWN, on ? 0x01 : 0x00);
}

void Max7219Driver::clear() {
    memset(_rawBuffer, 0, sizeof(_rawBuffer));
    render();
}

void Max7219Driver::setOrientation(uint16_t rotationDeg, bool flipH, bool flipV) {
    _rotation = rotationDeg;
    _flipH = flipH;
    _flipV = flipV;
    render();
}

void Max7219Driver::setLed(uint8_t row, uint8_t col, bool state) {
    if (row >= 8 || col >= 8) return;
    if (state) {
        _rawBuffer[row] |= (1 << (7 - col));
    } else {
        _rawBuffer[row] &= ~(1 << (7 - col));
    }
}

void Max7219Driver::writeBuffer(const uint8_t* buffer) {
    if (!buffer) return;
    memcpy(_rawBuffer, buffer, 8);
    render();
}

void Max7219Driver::transformBuffer() {
    memset(_hardwareBuffer, 0, sizeof(_hardwareBuffer));

    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            // Check if pixel at (row r, col c) is set
            if (_rawBuffer[r] & (1 << (7 - c))) {
                int tr_r = r;
                int tr_c = c;

                // Handle Rotation (0, 90, 180, 270)
                switch (_rotation) {
                    case 90:
                        tr_r = c;
                        tr_c = 7 - r;
                        break;
                    case 180:
                        tr_r = 7 - r;
                        tr_c = 7 - c;
                        break;
                    case 270:
                        tr_r = 7 - c;
                        tr_c = r;
                        break;
                    default: // 0
                        break;
                }

                // Handle Flips
                if (_flipH) tr_c = 7 - tr_c;
                if (_flipV) tr_r = 7 - tr_r;

                if (tr_r >= 0 && tr_r < 8 && tr_c >= 0 && tr_c < 8) {
                    _hardwareBuffer[tr_r] |= (1 << (7 - tr_c));
                }
            }
        }
    }
}

void Max7219Driver::render() {
    transformBuffer();
    for (uint8_t row = 0; row < 8; row++) {
        // Registers 1..8 correspond to rows 0..7
        sendCommand(REG_DIGIT0 + row, _hardwareBuffer[row]);
    }
}
