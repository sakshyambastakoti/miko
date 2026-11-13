# PROJECT MIKO — Hardware Architecture & Connection Documentation

## 1. Hardware Overview

MIKO is an ultra-compact smart keychain built with an **ESP32 DevKit** processing and wireless unit, coupled to an **8×8 MAX7219 Dot LED Matrix Display Module**. The device is powered by a miniature rechargeable single-cell Lithium-Polymer (LiPo) battery with integrated charging and voltage regulation.

---

## 2. Complete Bill of Materials (BOM)

| Component | Specification / Part Number | Quantity | Description / Purpose |
| :--- | :--- | :--- | :--- |
| **Microcontroller** | ESP32-WROOM-32 (30-pin or 38-pin DevKit) | 1 | 240 MHz dual-core MCU, Wi-Fi 802.11 b/g/n, Bluetooth, Flash memory |
| **LED Matrix Display** | MAX7219 8×8 Red/Green Dot Matrix Module | 1 | SPI-driven matrix display with integrated shift registers |
| **Rechargeable Battery** | 3.7V Li-Po Cell (400mAh – 650mAh, e.g. 602535 / 702030) | 1 | High energy density compact power source |
| **Battery Charger** | TP4056 USB-C Li-ion Charging Module with Protection | 1 | 5V USB-C charge input, overcharge & overdischarge protection |
| **Voltage Regulator (LDO)**| ME6211 / AP2112K-3.3 (or onboard DevKit LDO) | 1 | Ultra-low dropout 3.3V 600mA regulator with low quiescent current |
| **Input Button** | Inbuilt ESP32 BOOT Button (GPIO 0) / Micro Tactile Switch | 1 | User mode switching and animation cycling |
| **Status LED** | Onboard Blue LED (GPIO 2) | 1 | Visual activity and mode change feedback |
| **Voltage Divider Resistors** | 100kΩ ±1% 0805 SMD or Through-hole | 2 | 2:1 division to monitor 3.2V–4.2V battery on 3.3V ADC |
| **Power Switch** | SPDT Miniature Slide Switch | 1 | Master power On/Off toggle |
| **Capacitors** | 10µF Tantalum/Ceramic + 100nF Decoupling | 2 | Power rail stabilization near MAX7219 VCC |

---

## 3. Pinout & Interconnection Diagram

### ESP32 to MAX7219 Matrix Connection

| MAX7219 Pin | ESP32 GPIO Pin | Alternate Hardware SPI | Function |
| :--- | :--- | :--- | :--- |
| **VCC** | **VIN / 5V** (or regulated 3.3V - 5.0V) | VBUS / 5V | Matrix logic & LED anode supply |
| **GND** | **GND** | GND | Common ground |
| **DIN (Data In)**| **GPIO 23** | VSPI MOSI | Serial data stream input |
| **CS / LOAD** | **GPIO 5** | VSPI SS | Chip select / data latch |
| **CLK (Clock)** | **GPIO 18** | VSPI SCK | Serial clock input (up to 10 MHz) |

> [!NOTE]
> Most MAX7219 breakout modules operate reliably directly from the ESP32's 3.3V logic signals on DIN, CS, and CLK without requiring external level-shifting buffers. If running MAX7219 on 5V VCC, ensure signal lines meet logic high thresholds (MAX7219 threshold is 2.4V minimum).

### Battery Voltage Monitoring Divider

Connect the battery directly across the 100kΩ / 100kΩ voltage divider to safely measure voltage on the ESP32 analog pin:

```
    [ BATTERY + (3.2V - 4.2V) ]
               │
              [R1: 100kΩ]
               │
               ├───────────────────> ESP32 GPIO 34 (ADC1_CH6)
               │
              [R2: 100kΩ]
               │
              === GND
```

- When Battery = 4.20V (100% full): Voltage at GPIO 34 = 2.10V (Well within 3.3V ADC limit)
- When Battery = 3.20V (0% cutoff): Voltage at GPIO 34 = 1.60V
- Divider Ratio defined in `Config.h`: `2.00f`

### User Interaction & Buttons

| Control | ESP32 GPIO | Logic State | Default Behavior |
| :--- | :--- | :--- | :--- |
| **BOOT Button** | **GPIO 0** | Active LOW (Internal Pull-Up) | Single click: Next anim<br>Double click: Cycle mode<br>Hold (>1.8s): Toggle SoftAP |
| **Status LED** | **GPIO 2** | Active HIGH | Flash on button click / boot |

---

## 4. Power Architecture & Battery Management

```
[ USB-C 5V Input ]
       │
       ▼
[ TP4056 Charger ] ────> [ Single Cell Li-Po 3.7V ]
       │                                │
       ▼                                ▼
[ Power Switch ] ───────────────────────┘
       │
       ├─────────────────────────────────> [ MAX7219 VCC via bypass cap ]
       ▼
[ 3.3V Low-Dropout Regulator (LDO) ]
       │
       ▼
[ ESP32 3.3V Rail ]
```

### Power Consumption & Battery Life Estimates

1. **Active Mode (Display On + Wi-Fi Connected):**
   - ESP32 Average: ~80–120 mA
   - MAX7219 (Intensity 5, ~20 LEDs lit average): ~15–25 mA
   - Total Consumption: ~95–145 mA
   - Estimated runtime on 500mAh cell: **3.5 to 5 hours continuous**.

2. **Autonomous Offline Mode (Display On, Wi-Fi AP Sleeping):**
   - ESP32 Modem Sleep: ~25–35 mA
   - MAX7219 Display: ~15–25 mA
   - Estimated runtime on 500mAh cell: **10 to 12 hours**.

3. **Screen Saver / Sleep Mode:**
   - Display shutdown (`REG_SHUTDOWN = 0x00`): < 150 µA for MAX7219
   - ESP32 light sleep / power save: < 3 mA
   - Standby life: **150+ hours**.

---

## 5. Keychain Enclosure & 3D Printing Recommendations

- **Dimensions:** Target casing profile is approximately 45mm × 45mm × 18mm.
- **Material:** PETG or Matte PLA (heat resistant, pocket-friendly durability).
- **Display Face:** Smoke translucent acrylic diffuser plate (1.5mm thickness) placed directly over the 8×8 matrix LEDs to provide a high-contrast cybernetic look with deep black backgrounds.
- **Hole Openings:**
  - Front: 32mm × 32mm display window.
  - Side: USB-C port cutout for charging.
  - Bottom: Tactile push button cutout.
  - Top corner: 4mm reinforced eyelet for keychain ring / carabiner clip.

