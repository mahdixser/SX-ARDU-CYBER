# SX WiFi Tools — ESP32 Display Version
### Part of SX Ardu Cyber Project

---

## Overview

The ESP32 version with SSD1306 OLED and three navigation buttons. Uses the native `esp_wifi_80211_tx()` API for raw 802.11 frame injection, which is the official ESP-IDF method on ESP32. Supports up to 30 networks in scan results (vs 20 on ESP8266) due to the larger RAM.

---

## Features

| Feature | Description |
|---|---|
| **Scan Networks** | Discovers up to 30 APs |
| **Jammer: All** | Deauths all discovered APs simultaneously |
| **Deauth Target** | Selects one AP and continuously deauths it |
| **Clone AP** | Creates a cloned AP with the target's SSID |
| **Combined Mode** | Deauth + Clone simultaneously |
| **Settings** | Adjust clone count |

---

## Hardware Requirements

| Component | Specification |
|---|---|
| Microcontroller | ESP32 (38-pin or 30-pin DevKit, any variant) |
| Display | SSD1306 OLED 128x64 (I2C, 3.3V) |
| Buttons | 3x Tactile push buttons |
| Power | USB 5V via DevKit USB or 3.7V LiPo via VIN |

---

## Wiring Diagram

### ESP32 DevKit v1 (38-pin) Pinout

```
ESP32 Pin       →   Component
─────────────────────────────────────────────
3.3V            →   OLED VCC
GND             →   OLED GND
GPIO21 (SDA)    →   OLED SDA
GPIO22 (SCL)    →   OLED SCL

GPIO26          →   Button UP       (other leg → GND)
GPIO27          →   Button DOWN     (other leg → GND)
GPIO25          →   Button SELECT   (other leg → GND)
```

### ESP32 30-pin DevKit Pinout

Same GPIO numbers apply — look for the GPIO labels silkscreened on the board. The 30-pin variant has the same GPIO21/22 for I2C and GPIO25/26/27 are available on the side rows.

### Physical Layout (ASCII)

```
                   ┌───────────────────────┐
                   │       ESP32 DevKit    │
                   │                       │
  OLED SDA ───────│GPIO21         3.3V────┤──── OLED VCC
  OLED SCL ───────│GPIO22          GND────┤──── OLED GND
                   │                       │     Button commons
  BTN SELECT ─────│GPIO25                 │
  BTN UP ──────────│GPIO26                 │
  BTN DOWN ────────│GPIO27                 │
                   │                       │
                   │        USB ───────────┤──── 5V In
                   └───────────────────────┘

  Button wiring (each):
  GPIO ──[BUTTON]── GND
  (INPUT_PULLUP: HIGH=open, LOW=pressed)
```

### OLED Notes

The SSD1306 on ESP32 uses hardware I2C on pins 21 (SDA) and 22 (SCL). These are the default I2C pins. Address is `0x3C`. Power from 3.3V only — the ESP32 is a 3.3V device.

---

## Software Requirements

### Arduino IDE Setup

1. File → Preferences → Additional Boards Manager URLs:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
2. Tools → Board → Boards Manager → install `esp32 by Espressif Systems` (v2.0.x)

### Required Libraries

Install via Library Manager:

| Library | Version |
|---|---|
| `Adafruit SSD1306` | 2.5.x |
| `Adafruit GFX Library` | 1.11.x |

### Board Settings

```
Board:             ESP32 Dev Module
Upload Speed:      921600
CPU Frequency:     240 MHz
Flash Frequency:   80 MHz
Flash Mode:        QIO
Flash Size:        4MB (32Mb)
Partition Scheme:  Default 4MB with spiffs
```

---

## Flashing Instructions

1. Connect ESP32 DevKit via USB
2. Open `SX_WiFi_Tools_ESP32_Display.ino` in Arduino IDE
3. Set board to `ESP32 Dev Module`
4. Select the correct COM port
5. Click Upload
6. If upload fails: hold the `BOOT` button on the ESP32 during upload start, release after `Connecting...` appears

---

## Usage Guide

### Navigation

```
BTN_UP     (GPIO26) = Move cursor up / increase value
BTN_DOWN   (GPIO27) = Move cursor down / decrease value
BTN_SELECT (GPIO25) = Confirm / enter / stop
```

### Main Menu

```
► Scan Networks    — Active scan of all channels
  Jammer: All      — Deauth every discovered AP
  Deauth Target    — Pick target → continuous deauth
  Clone AP         — Pick target → clone its SSID
  Combined Mode    — Pick target → clone + deauth
  Settings         — Clone count adjustment
```

### Key Difference from ESP8266 Version

The ESP32 uses `esp_wifi_80211_tx()` instead of `wifi_send_pkt_freedom()`. This is the proper ESP-IDF API and requires `WIFI_MODE_APSTA` mode to have access to the AP interface for raw frame injection. The code switches WiFi modes accordingly before each operation.

---

## Troubleshooting

| Problem | Solution |
|---|---|
| Splash screen shows but menu is blank | Check OLED wiring, verify SDA/SCL connections |
| Buttons don't respond | Confirm GPIOs match wiring; use `Serial.println(digitalRead(BTN_UP))` to debug |
| Upload fails | Hold BOOT button during upload; check USB cable supports data |
| `esp_wifi_80211_tx` returns error | Ensure mode is `WIFI_MODE_APSTA` before calling; check esp32 board package version |
| No networks in scan | Move to open area; some DevKit boards have poor built-in antenna |

---

## esp_wifi_80211_tx Notes

On ESP32, raw frame injection requires:
1. WiFi initialized in any mode
2. Calling `esp_wifi_80211_tx(WIFI_IF_AP, frame, len, false)` with the AP interface
3. Setting channel with `esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE)` before transmitting

The last parameter `false` means do not wait for ACK. This is the correct setting for attack frames.

---

*SX Ardu Cyber — SX WiFi Tools*
