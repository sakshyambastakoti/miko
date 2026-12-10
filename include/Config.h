#pragma once

#include <Arduino.h>

// Firmware metadata
#define MIKO_FW_VERSION         "1.0.0"
#define MIKO_DEVICE_NAME        "MIKO"
#define MIKO_AP_SSID_PREFIX     "MIKO-Keychain-"
#define MIKO_MDNS_NAME          "miko"

// Hardware Pin Assignments
#if defined(CONFIG_IDF_TARGET_ESP32S3)
// ESP32-S3 SuperMini (ESP32-S3FH4R2)
#define PIN_MAX7219_DIN         6   // SPI MOSI (edge header GPIO 6)
#define PIN_MAX7219_CLK         7   // SPI CLK  (edge header GPIO 7)
#define PIN_MAX7219_CS          5   // SPI CS   (edge header GPIO 5)
#define PIN_BUTTON              4   // External tactile button on GPIO 4 (Active LOW, internal pull-up)
#define PIN_BATTERY_ADC         1   // ADC1_CH0 (Safe analog input while Wi-Fi is active)
#define PIN_STATUS_LED          48  // Onboard WS2812 RGB LED (GPIO 48 on standard S3 SuperMini)
#define STATUS_LED_IS_NEOPIXEL  1   // Set to 0 if your board has a standard single-color LED
#else
// Classic ESP32 DevKit
#define PIN_MAX7219_DIN         23  // VSPI MOSI
#define PIN_MAX7219_CLK         18  // VSPI CLK
#define PIN_MAX7219_CS          5   // VSPI CS
#define PIN_BUTTON              0   // Inbuilt BOOT button (Active LOW)
#define PIN_BATTERY_ADC         34  // ADC1_CH6 (Analog input only)
#define PIN_STATUS_LED          2   // Onboard Blue LED
#define STATUS_LED_IS_NEOPIXEL  0
#endif

// MAX7219 Matrix Dimensions
#define MATRIX_WIDTH            8
#define MATRIX_HEIGHT           8
#define MATRIX_BUFFER_BYTES     8

// Button Timings (milliseconds)
#define BTN_DEBOUNCE_MS         50
#define BTN_DOUBLE_CLICK_MS     380
#define BTN_LONG_PRESS_MS       1800

// Battery Monitoring Defaults
#define BATTERY_VOLTAGE_MAX     4.20f  // 100% full Li-ion/Li-Po
#define BATTERY_VOLTAGE_MIN     3.20f  // 0% cutoff threshold
#define BATTERY_DIVIDER_RATIO   2.00f  // Two equal 100k resistors divider
#define ADC_REF_VOLTAGE         3.30f  // ESP32 ADC reference voltage
#define ADC_RESOLUTION          4095.0f

// Storage Paths
#define CONFIG_FILE_PATH        "/config.json"
#define ANIMATIONS_FILE_PATH    "/animations.json"

// Display Modes
enum DisplayMode {
    MODE_LIBRARY = 0,    // Built-in animations
    MODE_CUSTOM = 1,     // User-created animations
    MODE_TEXT = 2,       // Scrolling text message
    MODE_RANDOM = 3,     // Randomly cycles through animations
    MODE_STATIC = 4,     // Single static 8x8 frame (e.g. live editor)
    MODE_OFF = 5,        // Display sleeping / power saving
    MODE_TIMER = 6       // Sand hourglass countdown timer
};

// Device Configuration Struct
struct DeviceConfig {
    char deviceName[32];
    char wifiSsid[64];
    char wifiPassword[64];
    char apPassword[32];
    bool apAlwaysOn;
    uint8_t brightness;         // 0 to 15
    uint16_t rotation;          // 0, 90, 180, 270 degrees
    bool flipHorizontal;
    bool flipVertical;
    float speedMultiplier;      // 0.25 to 4.0
    uint8_t defaultMode;        // Default DisplayMode on boot
    uint16_t autoSleepSec;      // 0 = disabled, otherwise seconds before sleep
    float batteryCalibFactor;   // Fine tuning calibration factor
};
