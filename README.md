# PROJECT MIKO — Smart Animated LED Keychain

<div align="center">

**A miniature, Wi-Fi-enabled programmable pixel companion built for ESP32 and MAX7219 8×8 LED Matrix.**

[![PlatformIO](https://img.shields.io/badge/PlatformIO-Compatible-orange?logo=platformio)](https://platformio.org/)
[![Framework](https://img.shields.io/badge/Framework-Arduino_ESP32-blue?logo=arduino)](https://github.com/espressif/arduino-esp32)
[![Firmware](https://img.shields.io/badge/Firmware-v1.0.0-green.svg)]()
[![Hardware](https://img.shields.io/badge/Hardware-ESP32%20%2B%20MAX7219-red)]()

</div>

---

## 🌟 Overview

**MIKO** transforms a conventional 8×8 LED matrix into an expressive miniature smart companion for your keychain or desk. Featuring a non-blocking graphics engine, responsive web interface (**MIKO Studio**), real-time WebSocket live-drawing canvas, multi-frame animation creator, scrolling text center, Wi-Fi provisioning, and safe Over-The-Air (OTA) firmware update capabilities.

### Key Features

- 🎮 **Preloaded Animation Engine:** 15 built-in pixel-art animations (blinking expressions, beating hearts, fire flame, alien invader, pacman, audio equalizer, digital rain, radar sweep, and more).
- 🎨 **MIKO Studio Web Portal:** Embedded single-page application served directly from flash; dark-mode cyberpunk UI that works offline without any internet connection.
- ⚡ **Real-Time Interactive Drawing:** 8×8 interactive grid synchronizes instantly to the physical keychain over WebSockets with zero perceptible delay.
- 🎬 **Frame-by-Frame Animation Studio:** Create multi-frame animations with custom delays, visual filmstrip thumbnails, LittleFS flash persistence, and JSON project export/import.
- 💬 **Scrolling Message Center:** Full ASCII 8×8 font engine with adjustable speed, direction, and repetition presets.
- 🔘 **Autonomous Button Interaction:** Debounced physical button controller supporting single clicks (next animation / wake), double clicks (mode cycling), and long presses (Wi-Fi AP toggle).
- 🔋 **Battery & Power Management:** Integrated ADC monitoring for single-cell Li-Po / Li-ion batteries (3.2V–4.2V), software sleep mode, and MAX7219 hardware shutdown.
- 📶 **Flexible Wireless Modes:** Station mode (connects to home Wi-Fi with mDNS `http://miko.local`) and SoftAP fallback mode (`MIKO-Keychain-XXXX`).
- 🔄 **Web-Based OTA Updates:** Flash new firmware wirelessly through the web portal without opening the enclosure.

---

## 🗂️ Project Directory Structure

```
miko/
├── platformio.ini              # PlatformIO build configuration & library dependencies
├── partitions.csv              # Flash partition table (Dual OTA + LittleFS)
├── HARDWARE.md                 # Complete wiring, pinout, BOM, power, and enclosure guide
├── API_AND_MANUAL.md           # Web portal walkthrough, REST API & WebSocket specifications
├── README.md                   # Project overview & build guide
├── include/
│   ├── Config.h                # Hardware pins, timings, thresholds, and config struct
│   ├── Max7219Driver.h         # High-speed SPI driver with rotation & flip support
│   ├── Font8x8.h               # Full 8x8 ASCII font bitmap table
│   ├── PixelRenderer.h         # Bitwise graphics primitives & text scroll renderer
│   ├── BuiltinAnimations.h     # 15 preloaded animation definitions & frames
│   ├── AnimationEngine.h       # Non-blocking playback engine and frame sequencer
│   ├── StorageManager.h        # LittleFS storage for config and custom user animations
│   ├── WiFiManager.h           # AP mode, Station mode, auto-reconnect, and mDNS
│   ├── WebAssets.h             # Embedded MIKO Studio SPA (HTML5, CSS3, ES6 JS)
│   ├── WebServerManager.h      # REST API, WebSockets (port 81), and OTA handler
│   ├── ButtonController.h      # Debounced button state machine
│   ├── PowerManager.h          # Battery ADC sampling & inactivity sleep timer
│   └── SystemDiagnostics.h     # Telemetry, uptime, heap, and diagnostic status
├── src/
│   ├── main.cpp                # Core application entry point, setup, and loop
│   ├── Max7219Driver.cpp       # MAX7219 SPI registers & coordinate transformation
│   ├── Font8x8.cpp             # Font glyph definitions
│   ├── PixelRenderer.cpp       # Rendering implementation
│   ├── BuiltinAnimations.cpp   # Built-in pixel art frame data
│   ├── AnimationEngine.cpp     # Frame timing, speed multiplier, and modes
│   ├── StorageManager.cpp      # LittleFS JSON serialization (ArduinoJson v7)
│   ├── WiFiManager.cpp         # Wireless networking logic
│   ├── WebServerManager.cpp    # HTTP routes and WebSocket event handlers
│   ├── ButtonController.cpp    # Click and hold timing logic
│   ├── PowerManager.cpp        # Battery voltage calculations
│   └── SystemDiagnostics.cpp   # Diagnostics & JSON telemetry formatter
└── data/
    ├── config.json             # Default configuration image
    └── animations.json         # Sample user-created animations
```

---

## 🔌 Hardware Connections

| MAX7219 Pin | ESP32 GPIO | Description |
| :--- | :--- | :--- |
| **VCC** | **VIN / 5V** (or 3.3V) | Matrix Power Supply |
| **GND** | **GND** | Common Ground |
| **DIN** | **GPIO 23** | SPI MOSI Data |
| **CLK** | **GPIO 18** | SPI Clock |
| **CS** | **GPIO 5** | SPI Chip Select |

| Extra Feature | ESP32 GPIO | Description |
| :--- | :--- | :--- |
| **BOOT Button** | **GPIO 0** | Inbuilt button (Active LOW) |
| **Battery ADC** | **GPIO 34** | Analog input via 100k/100k divider |
| **Status LED** | **GPIO 2** | Onboard Blue LED |

*For complete schematics, battery circuits, and 3D enclosure guidance, see [HARDWARE.md](file:///e:/Downloads/miko/HARDWARE.md).*

---

## 🚀 Building & Flashing

### Using PlatformIO CLI

1. **Build the firmware:**
   ```bash
   pio run
   ```

2. **Upload firmware to ESP32:**
   ```bash
   pio run -t upload
   ```

3. **Build and upload the LittleFS filesystem image (optional):**
   ```bash
   pio run -t buildfs
   pio run -t uploadfs
   ```

4. **Open the serial monitor (115200 baud):**
   ```bash
   pio device monitor -b 115200
   ```

### Using PlatformIO IDE in VS Code

1. Open the `miko` directory in Visual Studio Code with the **PlatformIO IDE** extension installed.
2. PlatformIO will automatically detect `platformio.ini` and configure the project.
3. Click the **Build** checkmark icon `✓` in the bottom status bar to compile.
4. Connect your ESP32 board via USB.
5. Click the **Upload** arrow icon `→` to flash the board.
6. Click the **Upload Filesystem Image** task under `Project Tasks > esp32dev > Platform > Upload Filesystem Image` if you wish to pre-populate custom animations.

---

## 📱 Accessing MIKO Studio

1. When first turned on, connect your device to the Wi-Fi network:
   - **SSID:** `MIKO-Keychain-XXXX`
   - **Password:** (None)
2. In your browser, open:
   ```
   http://192.168.4.1
   ```
   or (on local network):
   ```
   http://miko.local
   ```
3. Configure your home Wi-Fi in the **Settings** tab to access MIKO across your entire local network.

---

## 📖 Complete Documentation

- [Hardware Architecture & Connection Guide](file:///e:/Downloads/miko/HARDWARE.md)
- [API & User Manual (REST, WebSocket, OTA)](file:///e:/Downloads/miko/API_AND_MANUAL.md)

