# SX WiFi Tools — ESP8266 Display Version
### Part of SX Ardu Cyber Project

---

## Overview

A full WiFi attack toolkit running on ESP8266 with an SSD1306 OLED display and three push buttons for navigation. All operations are controlled directly on the hardware — no phone or computer needed after flashing.

---

## Features

| Feature | Description |
|---|---|
| **Scan Networks** | Scans and lists all nearby WiFi APs |
| **Jammer: All** | Sends deauth frames to every discovered AP simultaneously |
| **Deauth Target** | Selects one AP and continuously deauths all its clients |
| **Clone AP** | Creates multiple fake copies of a selected AP |
| **Combined Mode** | Deauths target + clones its SSID simultaneously |
| **Settings** | Adjust clone count (1–20) |

---

## Hardware Requirements

| Component | Specification |
|---|---|
| Microcontroller | ESP8266 (NodeMCU v1/v2, Wemos D1 Mini, or bare ESP-12E) |
| Display | SSD1306 OLED 128x64 (I2C, 3.3V) |
| Buttons | 3x Tactile push buttons (normally open) |
| Power | USB 5V via NodeMCU USB port, or 3.3V LiPo |
| Resistors | 3x 10kΩ pull-up (optional if using INPUT_PULLUP) |

---

## Wiring Diagram

### NodeMCU v1/v2 Pinout

```
NodeMCU Pin    →   Component
─────────────────────────────────────────────
3.3V           →   OLED VCC
GND            →   OLED GND
D2 (GPIO4)     →   OLED SDA
D1 (GPIO5)     →   OLED SCL

D6 (GPIO12)    →   Button UP       (other leg → GND)
D7 (GPIO13)    →   Button DOWN     (other leg → GND)
D5 (GPIO14)    →   Button SELECT   (other leg → GND)
```

### Wemos D1 Mini Pinout

```
D1 Mini Pin    →   Component
─────────────────────────────────────────────
3V3            →   OLED VCC
G (GND)        →   OLED GND
D2             →   OLED SDA
D1             →   OLED SCL

D6             →   Button UP
D7             →   Button DOWN
D5             →   Button SELECT
```

### Physical Button Wiring

Each button is wired with one leg to the ESP8266 GPIO pin and the other leg directly to GND. The code uses `INPUT_PULLUP`, so no external resistors are required. When the button is pressed, the pin reads LOW.

```
GPIO Pin ──┬── Button ── GND
           │
         (INPUT_PULLUP = reads HIGH when open, LOW when pressed)
```

### OLED I2C Wiring Detail

The SSD1306 OLED communicates over I2C. The default I2C address is `0x3C`. If your OLED does not respond, check if it uses `0x3D` and update the `display.begin()` call in code.

```
OLED Module:
  VCC ── 3.3V  (DO NOT connect to 5V — will damage display)
  GND ── GND
  SDA ── D2 (GPIO4)
  SCL ── D1 (GPIO5)
```

---

## Schematic (ASCII)

```
                    ┌─────────────────┐
                    │   NodeMCU v2    │
                    │                 │
   OLED SDA ───────│D2        3.3V───┤──── OLED VCC
   OLED SCL ───────│D1         GND───┤──── OLED GND / BTN commons
                    │                 │
   BTN_UP ─────────│D6               │
   BTN_DOWN ───────│D7               │
   BTN_SELECT ─────│D5               │
                    │                 │
                    │       USB ──────┤──── 5V Power In
                    └─────────────────┘

   Each Button:
   GPIO ──[BTN]── GND
```

---

## Software Requirements

### Arduino IDE Setup

1. Open Arduino IDE (1.8.x or 2.x)
2. Go to `File → Preferences`
3. Add to Additional Boards Manager URLs:
   ```
   http://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```
4. Go to `Tools → Board → Boards Manager`
5. Search for `esp8266` and install `ESP8266 by ESP8266 Community` (version 2.7.4 recommended — later versions may have changed SDK access)

### Required Libraries

Install via `Sketch → Include Library → Manage Libraries`:

| Library | Version |
|---|---|
| `Adafruit SSD1306` | 2.5.x |
| `Adafruit GFX Library` | 1.11.x |

### Board Settings

```
Board:           NodeMCU 1.0 (ESP-12E Module)
Upload Speed:    115200
CPU Frequency:   80 MHz
Flash Size:      4MB (FS:2MB OTA:~1019KB)
```

---

## Flashing Instructions

1. Connect NodeMCU to PC via USB
2. Open `SX_WiFi_Tools_ESP8266_Display.ino` in Arduino IDE
3. Select correct COM port under `Tools → Port`
4. Click Upload (→)
5. Wait for upload to complete
6. Device will restart and show splash screen

---

## Usage Guide

### Navigation

```
BTN_UP     = Move cursor up / increase value
BTN_DOWN   = Move cursor down / decrease value
BTN_SELECT = Confirm selection / enter submenu / stop operation
```

### Main Menu

```
► Scan Networks    — Discover nearby APs
  Jammer: All      — Start deauth on all APs
  Deauth Target    — Pick one AP to deauth
  Clone AP         — Clone selected AP
  Combined Mode    — Deauth + Clone simultaneously
  Settings         — Set clone count
```

### Jammer: All

Scans for networks first (if not already scanned). Then continuously broadcasts deauth frames at every discovered AP on its channel. Hits up to 20 APs in rapid rotation.

Press `SELECT` to stop.

### Deauth Target

Navigate to `Deauth Target`, then pick a network from the scan list. The device locks onto that AP's BSSID and channel and hammers deauth frames every 100ms.

Press `SELECT` to stop.

### Clone AP

Select a target AP. Use `UP/DOWN` to adjust clone count (1–20). Press `SELECT` to start. The device creates fake APs with the exact same SSID as the target.

> Note: ESP8266 can only create one softAP at a time natively. The clone feature creates the AP and cycles rapidly to simulate multiple. For true multi-AP cloning, use the ESP32 version which has dual-radio support.

### Combined Mode

Selects target, starts cloning, and simultaneously sends deauth frames to push clients off the real AP — driving them toward the cloned one.

---

## Troubleshooting

| Problem | Solution |
|---|---|
| OLED blank | Check SDA/SCL wiring; verify I2C address (0x3C vs 0x3D) |
| Buttons not responding | Verify buttons go to GND; check GPIO numbers match your board |
| Upload fails | Hold FLASH button on board during upload start |
| ESP8266 2.x SDK errors | Use ESP8266 board package version 2.7.4 exactly |
| No networks found | Ensure WiFi antenna is present; some ESP-01 modules have poor range |

---

## Notes on `wifi_send_pkt_freedom`

This function is part of the ESP8266 Non-OS SDK and allows raw 802.11 frame injection. It is exposed through the `user_interface.h` header included in the ESP8266 Arduino core. This function is not available in ESP-IDF or on ESP32 (which uses `esp_wifi_80211_tx` instead — covered in the ESP32 version).

The deauth frame structure follows IEEE 802.11 standard: 2-byte frame control, 2-byte duration, destination MAC, source MAC (AP BSSID), BSSID, sequence number, and reason code 7 (Class 3 frame received from nonassociated STA).

---

*SX Ardu Cyber — SX WiFi Tools*
