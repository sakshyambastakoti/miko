#pragma once

#include <Arduino.h>

// Firmware metadata
#define MIKO_FW_VERSION         "1.0.0"
#define MIKO_DEVICE_NAME        "MIKO"
#define MIKO_AP_SSID_PREFIX     "MIKO-Keychain-"
#define MIKO_MDNS_NAME          "miko"
#define MIKO_WEB_DOMAIN         "miko.local"
#define MIKO_CPU_FREQ_IDLE_MHZ  80   // Power-saving clock for offline animations
#define MIKO_CPU_FREQ_WIFI_MHZ  240  // Full clock for Wi-Fi, Hotspot, and Web Studio
#define MIKO_DEFAULT_BRIGHTNESS 5
#define MIKO_DEFAULT_ROTATION   90
#define MIKO_DEFAULT_ANIM_ID    "beating_heart"
#define MIKO_DEFAULT_SLEEP_SEC  120  // 2 min default idle timeout -> Deep Sleep

// Hardware Pin Assignments
#if defined(CONFIG_IDF_TARGET_ESP32S3)
// ESP32-S3 SuperMini (ESP32-S3FH4R2)
#define PIN_MAX7219_DIN         6   // SPI MOSI (edge header GPIO 6)
#define PIN_MAX7219_CLK         7   // SPI CLK  (edge header GPIO 7)
#define PIN_MAX7219_CS          5   // SPI CS   (edge header GPIO 5)
#define PIN_BUTTON              4   // External tactile button on GPIO 4 (Active LOW, internal pull-up)
#else
// Classic ESP32 DevKit
#define PIN_MAX7219_DIN         23  // VSPI MOSI
#define PIN_MAX7219_CLK         18  // VSPI CLK
#define PIN_MAX7219_CS          5   // VSPI CS
#define PIN_BUTTON              0   // Inbuilt BOOT button (Active LOW)
#endif

// MAX7219 Matrix Dimensions
#define MATRIX_WIDTH            8
#define MATRIX_HEIGHT           8
#define MATRIX_BUFFER_BYTES     8

// Button Timings (milliseconds)
#define BTN_DEBOUNCE_MS         50
#define BTN_DOUBLE_CLICK_MS     380
#define BTN_HOLD_2S_MS          2000
#define BTN_HOLD_4S_MS          4000

// Storage Paths
#define CONFIG_FILE_PATH        "/config.json"
#define ANIMATIONS_FILE_PATH    "/animations.json"
#define HIDDEN_ANIMS_FILE_PATH  "/hidden_anims.json"

// Display Modes
enum DisplayMode {
    MODE_LIBRARY = 0,    // Built-in animations
    MODE_CUSTOM = 1,     // User-created animations
    MODE_TEXT = 2,       // Scrolling text message
    MODE_RANDOM = 3,     // Randomly cycles through animations
    MODE_STATIC = 4,     // Single static 8x8 frame (e.g. live editor)
    MODE_OFF = 5,        // Display sleeping / power saving
    MODE_TIMER = 6,      // Sand hourglass countdown timer
    MODE_HOTSPOT = 7     // Dedicated Hotspot / AP broadcast beacon animation
};

// Device Configuration Struct
struct DeviceConfig {
    char deviceName[32];
    char wifiSsid[64];
    char wifiPassword[64];
    char defaultWifiSsid[64];
    char defaultWifiPassword[64];
    char apPassword[32];
    bool apAlwaysOn;
    uint8_t brightness;         // 0 to 15
    uint16_t rotation;          // 0, 90, 180, 270 degrees
    bool flipHorizontal;
    bool flipVertical;
    float speedMultiplier;      // 0.25 to 4.0
    uint8_t defaultMode;        // Default DisplayMode on boot
    char defaultAnimId[32];     // Predefined startup animation ID
    uint16_t autoSleepSec;      // 0 = disabled, otherwise seconds before sleep
    bool deepSleepEnabled;      // true = real ESP32 Deep Sleep, false = display off only
    bool wifiAutoConnect;       // true = try saved Wi-Fi on boot, false = button-only (saves power)
};
