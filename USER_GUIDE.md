# PROJECT MIKO — Complete User Guide

**MIKO** is a pocket-sized, Wi-Fi-enabled programmable **8×8 LED matrix keychain** powered by an **ESP32-S3 SuperMini** (with full backward compatibility for classic **ESP32 DevKit**) and a **MAX7219** dot matrix module. It runs an offline-first web portal (**MIKO Studio**) directly from flash memory, supports real-time WebSocket drawing, custom frame-by-frame animations, scrolling ASCII text, physical button controls, battery monitoring, and wireless Over-The-Air (OTA) firmware updates.

---

## Table of Contents

1. [What You Need (Hardware & BOM)](#1-what-you-need-hardware--bom)
2. [Circuit Wiring & Pinout (ESP32-S3 SuperMini)](#2-circuit-wiring--pinout-esp32-s3-supermini)
3. [Building & Flashing the Firmware](#3-building--flashing-the-firmware)
4. [First Boot & Connecting to MIKO Studio](#4-first-boot--connecting-to-miko-studio)
5. [Physical Button Controls](#5-physical-button-controls)
6. [Using MIKO Studio (Web Portal Walkthrough)](#6-using-miko-studio-web-portal-walkthrough)
7. [Built-In Animations Reference](#7-built-in-animations-reference)
8. [Battery, Power Management & Auto-Sleep](#8-battery-power-management--auto-sleep)
9. [Wireless OTA Firmware Updates](#9-wireless-ota-firmware-updates)
10. [Developer REST & WebSocket API Quick Reference](#10-developer-rest--websocket-api-quick-reference)
11. [Troubleshooting](#11-troubleshooting)

---

## 1. What You Need (Hardware & BOM)

| Component | Specification | Qty | Purpose |
| :--- | :--- | :---: | :--- |
| **Microcontroller** | **ESP32-S3 SuperMini** (`ESP32-S3FH4R2`, 4 MB Flash, 2 MB PSRAM) *(or ESP32-WROOM-32 DevKit)* | 1 | Main Wi-Fi/BLE MCU & web server |
| **LED Matrix** | **MAX7219 8×8 Dot LED Matrix Module** | 1 | 8×8 SPI-driven display |
| **Tactile Button** | Miniature momentary push button | 1 | Physical mode/animation control on `GPIO 4` |
| **Battery** | **3.7V Li-Po cell** (400–650 mAh, e.g. 602535 / 702030) | 1 | Portable power |
| **Charger Module** | **TP4056 USB-C Li-Po Charger** (with `DW01A` protection) | 1 | Safe USB-C battery charging & cutoff |
| **Schottky Diode** | **1N5819** or **SS14** | 1 | Prevents USB 5V back-feeding into the battery during flashing |
| **Resistors** | **100 kΩ ±1%** | 2 | 2:1 voltage divider to safely measure 3.2V–4.2V on 3.3V ADC |
| **Power Switch** | SPDT miniature slide switch | 1 | Master On/Off switch |
| **Capacitors** | **10 µF** + **100 nF** | 1 each | Power rail decoupling across MAX7219 `VCC` & `GND` |

---

## 2. Circuit Wiring & Pinout (ESP32-S3 SuperMini)

### Pin Mapping Table

| Peripheral Pin | ESP32-S3 SuperMini Pin | Classic ESP32 DevKit Pin | Function |
| :--- | :--- | :--- | :--- |
| **MAX7219 `VCC`** | Post-switch `VBAT` / `5V` | `VIN / 5V` | Display power (with 10 µF + 100 nF bypass caps) |
| **MAX7219 `GND`** | **`GND`** | `GND` | Common ground |
| **MAX7219 `DIN`** | **`GPIO 6`** | `GPIO 23` | SPI MOSI data line |
| **MAX7219 `CLK`** | **`GPIO 7`** | `GPIO 18` | SPI clock (10 MHz) |
| **MAX7219 `CS / LOAD`** | **`GPIO 5`** | `GPIO 5` | SPI chip select / latch |
| **Push Button** | **`GPIO 4`** ↔ **`GND`** | `GPIO 0` (BOOT) | Active LOW using internal pull-up (no resistor needed) |
| **Battery ADC** | **`GPIO 1`** (`ADC1_CH0`) | `GPIO 34` (`ADC1_CH6`) | Midpoint of 100 kΩ / 100 kΩ divider |
| **Status LED** | **`GPIO 48`** (Onboard WS2812 RGB) | `GPIO 2` (Blue LED) | Visual boot & button feedback |

### Wiring Schematic

```text
   [ TP4056 USB-C Charger ] ◄───► [ 3.7V Li-Po Battery ]
              │ OUT+
              ▼
      [ SPDT Power Switch ]
              │
              ├────[ 1N5819 / SS14 ]────► ESP32-S3 [5V] ──► Onboard 3.3V LDO
              │     (Anode -> Cathode)
              │
              ├─────────────────────────► MAX7219 [VCC]
              │                             ├── [10µF]  ──┐
              │                             └── [100nF] ──┴──► [GND]
              │
              └────[ R1: 100kΩ ]──┬────► ESP32-S3 [GPIO 1] (Battery ADC)
                                  │
                             [ R2: 100kΩ ]
                                  │
                                 GND

   Signal & Button Connections:
     ESP32-S3 [GPIO 6] ─────────────────► MAX7219 [DIN]
     ESP32-S3 [GPIO 7] ─────────────────► MAX7219 [CLK]
     ESP32-S3 [GPIO 5] ─────────────────► MAX7219 [CS]
     ESP32-S3 [GPIO 4] ───[ Button ]────► [GND]
     ESP32-S3 [GND]    ─────────────────► MAX7219 [GND] & TP4056 [OUT-]
```

> [!IMPORTANT]
> - Always charge your Li-Po battery through the **TP4056 USB-C port**, not the ESP32-S3 SuperMini USB-C port.
> - Before flashing over the ESP32-S3 SuperMini USB-C port, verify your **1N5819/SS14** diode is installed (or turn the battery power switch OFF) so USB 5V cannot back-feed the Li-Po.
> - If your SuperMini variant puts the WS2812 LED on `GPIO 21` instead of `GPIO 48` (e.g., Waveshare S3-Zero clones) or uses a plain single-color LED, adjust `PIN_STATUS_LED` and `STATUS_LED_IS_NEOPIXEL` in [include/Config.h](file:///e:/Downloads/miko/include/Config.h).

---

## 3. Building & Flashing the Firmware

### Prerequisites
- **PlatformIO** (CLI `pio` or VS Code with the **PlatformIO IDE** extension)
- USB-C data cable

### Option A: PlatformIO CLI

1. **Build the ESP32-S3 SuperMini firmware** (`esp32-s3-supermini` is the default environment in [platformio.ini](file:///e:/Downloads/miko/platformio.ini)):
   ```powershell
   pio run -e esp32-s3-supermini
   ```
   *(If using a classic ESP32 DevKit instead, pass `-e esp32dev`.)*

2. **Connect the board via USB-C and upload firmware:**
   ```powershell
   pio run -e esp32-s3-supermini -t upload
   ```
   > **Manual Download Mode (if auto-reset fails):** Hold the onboard **`BOOT`** button → tap **`RST`** → release **`BOOT`**, then run the upload command again.

3. **Upload the LittleFS filesystem image** (pre-populates `/config.json` and sample `/animations.json` from `data/`):
   ```powershell
   pio run -e esp32-s3-supermini -t uploadfs
   ```
   *(If skipped, MIKO automatically creates `/config.json` with factory defaults on first boot.)*

4. **Monitor serial logs (115200 baud):**
   ```powershell
   pio device monitor -b 115200
   ```

### Option B: VS Code PlatformIO IDE
1. Open the `miko` folder in VS Code.
2. Select the **`esp32-s3-supermini`** environment in the bottom PlatformIO toolbar.
3. Click **Build** (`✓`), then **Upload** (`→`), and optionally **Upload Filesystem Image** under *Project Tasks → esp32-s3-supermini → Platform*.

---

## 4. First Boot & Connecting to MIKO Studio

1. **Power on MIKO.**
   - The onboard RGB status LED flashes cyan briefly during boot.
   - The 8×8 matrix displays a smiley boot splash, then starts playing the default animation (`Beating Heart` / Library mode).
2. **Connect to MIKO's Wi-Fi Hotspot (SoftAP):**
   - On first boot (when no home Wi-Fi SSID is saved), MIKO starts its own Wi-Fi Access Point:
     - **SSID:** `MIKO-Keychain-XXXX` (last 4 hex digits of the ESP32 MAC address)
     - **Password:** None (open network by default)
3. **Open MIKO Studio in any browser:**
   - Go to **`http://192.168.4.1`**
4. *(Optional)* **Connect MIKO to your home/office Wi-Fi:**
   - Open the **Settings** tab in MIKO Studio.
   - Click **Scan Nearby Wi-Fi**, select your 2.4 GHz network, enter the password, and click **Save Configuration & Restart**.
   - Once connected, access MIKO on your local network via **`http://miko.local`** (mDNS) or the IP shown in the serial monitor / router.
   - If the saved Wi-Fi network is unreachable, MIKO automatically falls back to its SoftAP hotspot and retries Wi-Fi every 15 seconds.

---

## 5. Physical Button Controls

The tactile button on **`GPIO 4`** (or `GPIO 0` on `esp32dev`) lets you control MIKO without a phone:

| Action | Gesture | Visual Feedback | Behavior |
| :--- | :--- | :--- | :--- |
| **Single Click** | 1 short tap (`< 380 ms`) | Status LED flashes cyan | • If screen is sleeping (`MODE_OFF`), **wakes display**.<br>• If in **Sand Timer**, restarts the 24s hourglass.<br>• Otherwise, advances to the **Next Animation**. |
| **Double Click** | 2 quick taps | Status LED flashes purple | Cycles display mode:<br>**Library** → **Random** → **Scrolling Text** → **Off** → **Library** |
| **Triple Click** | 3 quick taps | Status LED flashes amber | Starts **Sand Time Clock (Hourglass) Timer Mode** (24s total: drops 1 sand LED every 2 seconds, one by one). |
| **Long Press** | Hold `≥ 1.8 s` | Animated **Wi-Fi Signal** symbol (AP ON) / `X` flash (AP OFF) | **Toggles SoftAP Wi-Fi Portal** On or Off; when opened, displays the pulsing Wi-Fi symbol on the 8×8 matrix. |

---

## 6. Using MIKO Studio (Web Portal Walkthrough)

MIKO Studio works completely offline over your local connection and uses 7 tabs:

### 1. Dashboard
- **Live Matrix Preview:** Mirrors the physical 8×8 LEDs in real time over WebSockets (refreshed every 150 ms).
- **Playback Controls:** `◀ Prev`, `❚❚ Pause / Resume`, `Next ▶`, and `⏻ Off`.
- **Display Controls:**
  - **Matrix Brightness:** `0` (dimmest, best battery life) to `15` (max brightness).
  - **Playback Speed:** `0.25x` to `3.0x` multiplier.
  - Quick switches for **Library Mode** and **Random Mode**.
- **Device Telemetry:** Device name, battery voltage & percentage, Wi-Fi SSID, IP address, uptime (`HH:MM:SS`), and free heap RAM.

### 2. Pixel Editor
- Click or tap any pixel in the 8×8 grid to toggle it on/off—changes appear immediately on the physical keychain via WebSocket.
- **Tools:** `Clear`, `Fill`, `Invert`, `↑ Up`, `↓ Down`, `← Left`, `→ Right`, `Flip H`, `Flip V`.
- **Instant Send to Device:** Re-pushes the current canvas to `MODE_STATIC`.
- **Copy C-Array Hex:** Outputs an 8-byte hex array (e.g. `{0x3C, 0x42, ...}`) for embedding directly into firmware code.

### 3. Animation Studio
- Create multi-frame animations (up to **16 frames** per animation).
- **Timeline Controls:** `+ New Frame`, `Duplicate`, `Delete`, `← Move Left`, `Move Right →`.
- **Per-Frame Timing:** Set frame duration from `20 ms` to `2000 ms`.
- **Save & Play on Device:** Saves the animation permanently to LittleFS (`/animations.json`) and starts playing it immediately.
- **Export JSON:** Downloads the animation as a `.json` file for backup or sharing.

### 4. Message Center
- Enter up to **80 characters** of custom ASCII text to scroll smoothly across the 8×8 matrix.
- **Scroll Step Speed:** `25 ms` (fast) to `150 ms` (slow) per pixel column shift.
- **Loop Count:** `Infinite Loop`, `Play Once`, `Play 3 Times`, or `Play 5 Times`.
- **One-Click Presets:** `Hello World`, `I <3 You`, `Miko Keychain`, `Battery Low`, `Hack The Planet`.

### 5. Library
- **Built-in Animations:** Browse all 15 built-in animations with category badges and frame counts; click any card to play it immediately.
- **User Saved Animations:** Play or delete custom animations saved from Animation Studio.

### 6. Settings
- **Device & Display Settings:**
  - **Device Name:** Custom identifier reported in status telemetry.
  - **Display Hardware Rotation:** `0°`, `90°`, `180°`, or `270°` plus **Flip Horizontal** / **Flip Vertical** so you can match any physical MAX7219 PCB mounting orientation without rewiring.
  - **Auto-Sleep / Screen Saver:** Inactivity timeout in seconds (`0` = disabled, up to `3600` seconds).
- **Wi-Fi Configuration:**
  - Scan nearby 2.4 GHz networks, enter Wi-Fi SSID & password, optionally set a SoftAP password (min 8 characters; leave blank for an open hotspot), and toggle **Keep AP Active Even When Connected to Wi-Fi**.
  - Click **Save Configuration & Restart** to write `/config.json` and reboot.

### 7. OTA Update
- Wirelessly upload a new compiled `firmware.bin` directly from your browser (see Section 9).

---

## 7. Built-In Animations Reference

| ID | Name | Category | Frames |
| :--- | :--- | :--- | :---: |
| `beating_heart` | Beating Heart | Patterns | 4 |
| `happy_bot` | Happy Miko | Expressions | 4 |
| `wink_bot` | Wink | Expressions | 3 |
| `heart_eyes` | Heart Eyes | Expressions | 3 |
| `cool_shades` | Cool Shades | Expressions | 3 |
| `surprised_bot` | Surprised | Expressions | 3 |
| `sleepy_bot` | Sleepy Zzz | Expressions | 3 |
| `fire_flame` | Fire Flame | Patterns | 4 |
| `space_invader` | Space Invader | Retro | 2 |
| `pacman` | Pac-Man | Retro | 3 |
| `ghost` | Ghost | Retro | 2 |
| `skull` | Skull | Patterns | 3 |
| `music_eq` | Equalizer | Tech | 4 |
| `loading_radar` | Radar Spinner | Tech | 8 |
| `matrix_rain` | Digital Rain | Tech | 4 |

---

## 8. Battery, Power Management & Auto-Sleep

- **Voltage Monitoring:** MIKO samples `GPIO 1` (`ADC1_CH0`) every 2 seconds using `analogReadMilliVolts()` (16-sample average + exponential moving average filter) across the 2:1 `100 kΩ / 100 kΩ` resistor divider.
- **Percentage Mapping:** `3.20V` = `0%` (low-battery warning below `3.35V`), `4.20V` = `100%`.
- **Fine Calibration:** If your multimeter reading differs slightly from the reported voltage due to resistor tolerances, adjust `batteryCalib` in `/config.json` (default `1.0`).
- **Auto-Sleep:** When `Auto-Sleep` is enabled in **Settings**, MIKO shuts down the MAX7219 matrix (`MODE_OFF`, `< 150 µA` display draw) after the configured idle period. Any button press, HTTP request, or WebSocket activity resets the idle timer; a single button click wakes the display back up.
- **Wi-Fi Power Tip:** Hold the button for `> 1.8 s` to turn off the SoftAP hotspot when running offline on battery to extend runtime.

---

## 9. Wireless OTA Firmware Updates

1. Compile your updated firmware in PlatformIO (`pio run -e esp32-s3-supermini`).
2. Locate the compiled binary at:
   ```text
   .pio/build/esp32-s3-supermini/firmware.bin
   ```
3. Open MIKO Studio (`http://192.168.4.1` or `http://miko.local`) and go to the **OTA Update** tab.
4. Choose `firmware.bin` and click **Upload & Install Firmware**.
5. Wait for the progress bar to reach `100%`; MIKO writes to the inactive OTA flash slot (`app0` / `app1` defined in [partitions.csv](file:///e:/Downloads/miko/partitions.csv)) and reboots automatically.

---

## 10. Developer REST & WebSocket API Quick Reference

### HTTP REST Endpoints (Port `80`)

| Method & Path | Description |
| :--- | :--- |
| `GET /api/status` | Full telemetry JSON (mode, active animation, battery, Wi-Fi, uptime, heap, LittleFS, `matrixBuffer`) |
| `POST /api/control` | Control playback (`mode`, `animId`, `customId`, `brightness`, `speed`, `pause`, `next`, `prev`, `power`) |
| `POST /api/display/live` | Render an immediate 8-byte `buffer` array (`MODE_STATIC`) |
| `POST /api/message` | Scroll text (`text`, `speed`, `loops`) |
| `GET /api/animations/builtin` | List all 15 built-in animations |
| `GET /api/animations/custom` | List saved custom animations |
| `POST /api/animations/custom` | Save/update a custom animation (`id`, `name`, `frames[]`) |
| `DELETE /api/animations/custom?id=<id>` | Delete a saved custom animation |
| `GET /api/wifi/scan` | Scan nearby 2.4 GHz Wi-Fi networks |
| `GET /api/config` / `POST /api/config` | Read or save `/config.json` |
| `POST /api/restart` | Reboot the microcontroller |
| `POST /update` | Multipart OTA `.bin` firmware upload |

### WebSocket Commands (Port `81`, `ws://<device-ip>:81/`)

- **Live draw:** `{"cmd":"draw","buffer":[0,102,255,255,255,126,60,24]}`
- **Set brightness:** `{"cmd":"brightness","value":8}`
- **Play built-in animation:** `{"cmd":"set_anim","id":"space_invader"}`
- **Request status:** `{"cmd":"get_status"}`

*(Full JSON payloads and examples are documented in [API_AND_MANUAL.md](file:///e:/Downloads/miko/API_AND_MANUAL.md).)*

---

## 11. Troubleshooting

| Symptom | Likely Cause & Fix |
| :--- | :--- |
| **Display stays blank or shows garbage** | Check `DIN -> GPIO 6`, `CLK -> GPIO 7`, `CS -> GPIO 5`, `VCC`, and shared `GND`. If pixels are sideways or mirrored, adjust **Rotation / Flip H / Flip V** in **Settings**. |
| **Display flickers or resets ESP32 when bright** | Ensure the **10 µF + 100 nF** capacitors are wired across MAX7219 `VCC` and `GND` close to the matrix, and lower brightness (`0–8`) on weak USB ports or small Li-Po cells. |
| **Upload fails / COM port not found on S3** | Hold **`BOOT`**, tap **`RST`**, release **`BOOT`**, then run `pio run -e esp32-s3-supermini -t upload`. Use a data-capable USB-C cable (not charge-only). |
| **Serial Monitor prints nothing** | Verify `monitor_speed = 115200` and that `-D ARDUINO_USB_MODE=1` is present in [platformio.ini](file:///e:/Downloads/miko/platformio.ini). |
| **Button doesn't respond** | Confirm the tactile switch connects **`GPIO 4`** to **`GND`** (Active LOW). |
| **Battery percentage reads `0%` or `100%` constantly** | Verify both `100 kΩ` resistors are connected (`Battery+ -> R1 -> GPIO 1 -> R2 -> GND`) and `GND` is shared with the battery negative terminal. |
| **`http://miko.local` doesn't open** | Some Android/Windows networks block mDNS; use the numeric IP address shown in the Serial Monitor or router DHCP table, or connect directly to `MIKO-Keychain-XXXX` at `http://192.168.4.1`. |
