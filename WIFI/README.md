# SX Ardu Cyber — SX WiFi Tools
## Master Project README

---

## Project Overview

**SX WiFi Tools** is a hardware WiFi attack toolkit built for ESP8266 and ESP32 microcontrollers, part of the **SX Ardu Cyber** project. Four complete builds are provided, covering every hardware configuration.

---

## Project Structure

```
SX_Ardu_Cyber/
│
├── SX_WiFi_Tools_ESP8266_Display/
│   ├── SX_WiFi_Tools_ESP8266_Display.ino    ← Main sketch
│   └── README.md                             ← Full wiring + usage guide
│
├── SX_WiFi_Tools_ESP8266_WebUI/
│   ├── SX_WiFi_Tools_ESP8266_WebUI.ino      ← Main sketch
│   └── README.md                             ← Full guide
│
├── SX_WiFi_Tools_ESP32_Display/
│   ├── SX_WiFi_Tools_ESP32_Display.ino      ← Main sketch
│   └── README.md                             ← Full wiring + usage guide
│
├── SX_WiFi_Tools_ESP32_WebUI/
│   ├── SX_WiFi_Tools_ESP32_WebUI.ino        ← Main sketch
│   └── README.md                             ← Full guide
│
└── README.md                                 ← This file
```

---

## Choose Your Build

| Build | Hardware Needed | Interface | Use When |
|---|---|---|---|
| ESP8266 Display | NodeMCU + SSD1306 + 3 buttons | OLED + buttons | Standalone handheld device |
| ESP8266 WebUI | NodeMCU only | Browser | Minimal hardware, any device |
| ESP32 Display | ESP32 + SSD1306 + 3 buttons | OLED + buttons | Handheld with more power |
| ESP32 WebUI | ESP32 only | Browser | Minimal hardware, more range |

---

## Feature Comparison

| Feature | ESP8266 Display | ESP8266 WebUI | ESP32 Display | ESP32 WebUI |
|---|---|---|---|---|
| Jammer All | ✓ | ✓ | ✓ | ✓ |
| Deauth Target | ✓ | ✓ | ✓ | ✓ |
| Clone AP | ✓ | ✓ | ✓ | ✓ |
| Combined Mode | ✓ | ✓ | ✓ | ✓ |
| Max scan results | 20 | 20 | 30 | 30 |
| WPA3 detection | — | — | ✓ | ✓ |
| Web control panel | — | ✓ | — | ✓ |
| OLED menu | ✓ | — | ✓ | — |
| No-phone operation | ✓ | — | ✓ | — |

---

## Attack Modes Explained

### 1 — Jammer: All
Sends IEEE 802.11 deauthentication frames to every discovered AP simultaneously, rotating through all channels. Clients on every nearby network are kicked continuously.

Frame: `0xC0` (deauth), reason code `0x07` (Class 3 frame from nonassociated station).

### 2 — Deauth Target
Locks onto a single selected AP by BSSID and channel. Sends bidirectional deauth frames (AP→broadcast and broadcast→AP) at ~10 frames per 100ms. All clients on that network are continuously disconnected.

### 3 — Clone AP
Creates one or more fake access points with the exact SSID (and optionally channel) of the target AP. The clone broadcasts as open (no password) to attract clients that have been deauthed from the real AP.

### 4 — Combined Mode
Runs Deauth Target and Clone AP simultaneously. The target AP's clients are kicked and a clone of the SSID is active — clients may auto-join the clone.

---

## Required Libraries Summary

### For ESP8266 builds:
- ESP8266 board package v2.7.4 (from `http://arduino.esp8266.com/stable/package_esp8266com_index.json`)
- **Display version:** Adafruit SSD1306, Adafruit GFX Library
- **WebUI version:** No external libraries needed

### For ESP32 builds:
- ESP32 board package v2.0.x (from `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`)
- **Display version:** Adafruit SSD1306, Adafruit GFX Library
- **WebUI version:** No external libraries needed

---

## Hardware Shopping List

### Minimal (WebUI only):
- NodeMCU v2 or Wemos D1 Mini (ESP8266) — or ESP32 DevKit

### Full handheld build:
- ESP8266 NodeMCU or ESP32 DevKit
- SSD1306 OLED 128x64 I2C (0.96" module)
- 3x Tactile push buttons (6x6mm)
- Breadboard + jumper wires
- Optional: LiPo battery + TP4056 charger module + 3D printed case

---

## Technical Reference

### Deauth Frame Structure (IEEE 802.11)

```
Byte  0-1:  Frame Control = 0xC0 0x00  (Management, Deauth)
Byte  2-3:  Duration       = 0x00 0x00
Byte  4-9:  Destination MAC (broadcast: FF:FF:FF:FF:FF:FF)
Byte 10-15: Source MAC (AP BSSID)
Byte 16-21: BSSID (AP BSSID)
Byte 22-23: Sequence Number
Byte 24-25: Reason Code = 0x07 0x00 (Class 3 frame)
```

### Raw Injection APIs

| Platform | Function | Interface |
|---|---|---|
| ESP8266 | `wifi_send_pkt_freedom(frame, len, 0)` | Direct SDK |
| ESP32 | `esp_wifi_80211_tx(WIFI_IF_AP, frame, len, false)` | ESP-IDF |

### Channel Setting

| Platform | Function |
|---|---|
| ESP8266 | `wifi_set_channel(ch)` |
| ESP32 | `esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE)` |

---

## WebUI Default Access

| Setting | Value |
|---|---|
| SSID | `SX-WiFi-Tools` |
| Password | `sxcyber123` |
| IP | `192.168.4.1` |
| mDNS | `http://sx-wifi.local` |

---

## Safety Notes

- Keep antenna clear when operating
- Deauth operations generate significant RF traffic — use in short bursts to avoid overheating
- LiPo batteries: use protected cells with TP4056 charging module
- 3.3V devices — do not apply 5V directly to ESP GPIO pins or OLED VCC

---

*SX Ardu Cyber — WiFi Tools Module*
*All code © SX Ardu Cyber Project*
