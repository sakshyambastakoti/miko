# PROJECT MIKO — Web Studio, API & User Manual

## 1. Quick Start Guide

### Step 1: Initial Power-On & Access Point Connection
1. Power on the MIKO keychain.
2. The onboard LED will flash, and the 8×8 display will show the boot smile face.
3. If no Wi-Fi credentials have been configured, MIKO automatically launches an Access Point:
   - **SSID:** `MIKO-Keychain-XXXX` (where `XXXX` is the unique device ID)
   - **Password:** Open (none) by default
   - **Default IP:** `http://192.168.4.1`
4. Connect your phone, tablet, or laptop to the `MIKO-Keychain-XXXX` Wi-Fi network.
5. Open your web browser and navigate to:
   ```
   http://192.168.4.1
   ```
   or (if your OS supports mDNS):
   ```
   http://miko.local
   ```

---

## 2. Physical Button Cheat Sheet

The onboard BOOT button (GPIO 0) provides autonomous physical control without needing a smartphone:

| Action | Timing | Feedback | Function |
| :--- | :--- | :--- | :--- |
| **Single Click** | Tap (< 350ms) | Status LED 1× short blink | • Wakes up display if asleep.<br>• Cycles to the **Next Animation** in the current mode. |
| **Double Click** | 2 quick taps | Status LED 2× quick blinks | Cycles through display modes:<br>**Library** &rarr; **Random** &rarr; **Scrolling Text** &rarr; **Screen Off** &rarr; **Library** |
| **Long Press** | Hold for > 1.8 seconds | Matrix flashes full 8×8 white | **Toggles Wi-Fi Access Point (SoftAP)** On or Off. |

---

## 3. MIKO Studio Web Portal Features

### Dashboard Tab
- **Virtual 8×8 Matrix Preview:** Mirrors the physical LED matrix state in real time.
- **Playback Controls:** `Prev`, `Play / Pause`, `Next`, and `Off`.
- **Brightness Slider:** Adjusts LED intensity from 0 (dim, battery-saving) to 15 (bright daylight).
- **Speed Multiplier Slider:** Adjusts animation playback speed from `0.25x` to `3.0x`.
- **Live Telemetry:** Real-time battery voltage, battery percentage gauge, Wi-Fi SSID, RSSI, IP address, uptime counter, and free heap RAM.

### Pixel Art Editor Tab
- **Interactive 8×8 Canvas:** Click or tap any pixel to toggle it on or off.
- **Real-Time LED Sync:** Every click instantly reflects on the physical keychain via WebSocket with zero perceptible lag.
- **Tools:**
  - `Clear`: Blanks the entire matrix.
  - `Fill`: Lights all 64 LEDs.
  - `Invert`: Inverts every pixel state.
  - `Shift Up / Down / Left / Right`: Scrolls the drawing by 1 pixel in any direction.
  - `Flip H / Flip V`: Mirrors the bitmap horizontally or vertically.
- **Copy C-Array Hex:** Generates formatted 8-byte C arrays (e.g. `{0x3C, 0x42, ...}`) ready for inclusion in code.

### Animation Studio Tab
- **Frame-by-Frame Timeline:** Visual filmstrip showing real-time 8×8 canvas thumbnails.
- **Multi-Frame Management:**
  - `+ New Frame`: Appends a blank frame.
  - `Duplicate`: Clones the selected frame.
  - `Delete`: Removes the active frame.
  - `Move Left / Right`: Reorders the timeline frames.
- **Frame Timing:** Set per-frame duration in milliseconds (20ms – 2000ms).
- **Project Export & Cloud Share:**
  - `Save & Play on Device`: Permanently stores animation to LittleFS on the ESP32.
  - `Export JSON`: Downloads `.json` project file for sharing or backups.

### Message Center Tab
- Enter custom text to scroll smoothly across the matrix.
- Configure scrolling step speed (25ms to 150ms per pixel shift).
- Select loop repetitions: `Infinite Loop`, `1 Time`, `3 Times`, `5 Times`.
- Quick preset buttons: *"Hello World"*, *"I <3 You"*, *"Miko Keychain"*, *"Battery Low"*, *"Hack The Planet"*.

### Animation Library Tab
- **Built-in Animations:** Browse 15 preloaded pixel art animations across Expressions, Patterns, Retro gaming, and Tech visualizers. One-click play on device.
- **Custom User Animations:** Browse animations stored on LittleFS with play and delete controls.

### Settings Tab
- **Wi-Fi Scanner:** Scans nearby 2.4 GHz networks and shows signal strength (dBm).
- **Station Credentials:** Enter home/office Wi-Fi SSID and Password.
- **Display Orientation:** Rotate 0°, 90°, 180°, or 270° and toggle Flip H/V to match any physical MAX7219 module variant.
- **Auto-Sleep Timer:** Set screen saver sleep timeout in seconds (0 = disabled).
- **Save & Restart:** Stores all settings to `/config.json` and restarts the ESP32.

### OTA Firmware Manager Tab
- Allows upgrading firmware wirelessly over Wi-Fi without opening the keychain case or connecting USB cables.
- Choose compiled `.bin` file, view upload progress percentage bar, and device reboots into the new firmware.

---

## 4. REST API Specification

All API endpoints return JSON and support Cross-Origin Resource Sharing (CORS).

### 1. Get Telemetry & Device Status
- **URL:** `GET /api/status`
- **Response Example:**
```json
{
  "version": "1.0.0",
  "deviceName": "MIKO",
  "mode": 0,
  "modeName": "Happy Miko",
  "animId": "happy_bot",
  "frame": 2,
  "totalFrames": 4,
  "isPaused": false,
  "brightness": 5,
  "speed": 1.0,
  "rotation": 0,
  "flipH": false,
  "flipV": false,
  "isPowered": true,
  "battery": {
    "voltage": 3.95,
    "percent": 75,
    "isLow": false
  },
  "network": {
    "connected": true,
    "ssid": "MyHomeWiFi",
    "ip": "192.168.1.150",
    "apIp": "192.168.4.1",
    "rssi": -55,
    "mac": "24:6F:28:XX:XX:XX"
  },
  "system": {
    "uptime": 1240,
    "uptimeStr": "00:20:40",
    "freeHeap": 248900,
    "minFreeHeap": 235120,
    "cpuFreq": 240,
    "fsTotal": 1245184,
    "fsUsed": 4096
  },
  "matrixBuffer": [60, 66, 165, 129, 129, 153, 66, 60]
}
```

### 2. Device Playback Control
- **URL:** `POST /api/control`
- **Request Parameters (any subset):**
```json
{
  "mode": 0,               // 0=Library, 1=Custom, 2=Text, 3=Random, 5=Off
  "animId": "beating_heart",// Built-in animation ID
  "customId": "my_anim",   // Custom animation ID
  "brightness": 10,        // 0 to 15
  "speed": 1.5,            // Multiplier (0.25 to 4.0)
  "pause": true,           // true / false
  "next": true,            // trigger next
  "prev": true,            // trigger prev
  "power": true            // turn matrix power on/off
}
```

### 3. Live 8×8 Matrix Drawing
- **URL:** `POST /api/display/live`
- **Request Body:**
```json
{
  "buffer": [0, 102, 255, 255, 255, 126, 60, 24]
}
```

### 4. Send Scrolling Message
- **URL:** `POST /api/message`
- **Request Body:**
```json
{
  "text": "HELLO WORLD",
  "speed": 60,
  "loops": 3
}
```

### 5. Custom Animation Management
- `GET /api/animations/builtin` — Returns array of built-in animations.
- `GET /api/animations/custom` — Returns array of saved user animations.
- `POST /api/animations/custom` — Save a custom animation to LittleFS:
```json
{
  "id": "wink_custom",
  "name": "Wink Custom",
  "frames": [
    { "duration": 300, "data": [60, 66, 165, 129, 129, 153, 66, 60] },
    { "duration": 150, "data": [60, 66, 149, 129, 129, 153, 66, 60] }
  ]
}
```
- `DELETE /api/animations/custom?id=<id>` — Deletes animation from LittleFS.

### 6. Wi-Fi Scanner & Configuration
- `GET /api/wifi/scan` — Scans networks and returns `[{"ssid":"...","rssi":-60,"secure":true}]`.
- `GET /api/config` — Returns device configuration.
- `POST /api/config` — Saves updated configuration to `/config.json`.
- `POST /api/restart` — Restarts the ESP32.

---

## 5. WebSocket Real-Time Protocol (Port 81)

Connect to `ws://<ip>:81/`.

### Client &rarr; Server Messages:
1. **Live Pixel Paint:**
   ```json
   { "cmd": "draw", "buffer": [0, 102, 255, 255, 255, 126, 60, 24] }
   ```
2. **Instant Brightness:**
   ```json
   { "cmd": "brightness", "value": 8 }
   ```
3. **Switch Animation:**
   ```json
   { "cmd": "set_anim", "id": "space_invader" }
   ```
4. **Request Telemetry:**
   ```json
   { "cmd": "get_status" }
   ```

### Server &rarr; Client Messages:
The server broadcasts the full status JSON (including current 8-byte matrix buffer) periodically (every 150ms when clients are connected) or immediately on state changes.

---

## 6. Over-The-Air (OTA) Firmware Update

To update firmware wirelessly without USB:
1. Compile the firmware in PlatformIO to generate `.pio/build/esp32dev/firmware.bin`.
2. Connect to MIKO Studio in your browser (`http://miko.local` or `http://192.168.4.1`).
3. Open the **OTA Update** tab.
4. Click **Choose File** and select `firmware.bin`.
5. Click **Upload & Install Firmware**.
6. Watch the progress bar reach 100%. MIKO will verify the binary and reboot into the new firmware automatically.

