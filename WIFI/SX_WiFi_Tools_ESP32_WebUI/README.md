# SX WiFi Tools — ESP32 WebUI Version
### Part of SX Ardu Cyber Project

---

## Overview

The ESP32 headless version. No display, no buttons. The ESP32 creates a WiFi AP named `SX-WiFi-Tools`. Connect from any device and control everything through the dark-themed web panel at `http://192.168.4.1`. Identical feature set to the ESP8266 WebUI but with the ESP32's faster CPU, larger RAM (up to 30 networks in scan), and native `esp_wifi_80211_tx` API.

---

## Features

| Feature | Description |
|---|---|
| **Scan** | Up to 30 APs, with BSSID, channel, RSSI, WPA3 detection |
| **Jammer: All** | Deauths all scanned APs |
| **Deauth Target** | Continuous deauth of selected AP |
| **Clone AP** | Clones selected SSID as open AP |
| **Combined Mode** | Deauth + Clone simultaneously |
| **Live Status** | Log with auto-refresh |
| **Stop All** | Instant kill for all operations |

---

## Hardware Requirements

| Component | Specification |
|---|---|
| Microcontroller | ESP32 DevKit (any variant — 30 or 38 pin) |
| Power | USB-C or micro-USB depending on board |
| Other | Nothing else needed |

---

## Wiring

No wiring required. Just connect to USB.

```
USB → ESP32 DevKit
```

For battery operation:

```
3.7V LiPo (+) → TP4056 B+ → TP4056 OUT+ → ESP32 VIN
3.7V LiPo (-) → TP4056 B- → TP4056 OUT- → ESP32 GND
```

---

## Software Requirements

### Arduino IDE Setup

1. File → Preferences → Boards Manager URL:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
2. Tools → Board → Boards Manager → install `esp32 by Espressif Systems` v2.0.x

### Required Libraries

None — all built into ESP32 Arduino core:
- `WiFi`
- `WebServer`
- `ESPmDNS`
- `esp_wifi.h` (IDF component, automatically available)

### Board Settings

```
Board:             ESP32 Dev Module
Upload Speed:      921600
CPU Frequency:     240 MHz
Flash Frequency:   80 MHz
Flash Mode:        QIO
Flash Size:        4MB
Partition Scheme:  Default 4MB with spiffs
```

---

## Default AP Credentials

```
SSID:      SX-WiFi-Tools
Password:  sxcyber123
IP:        192.168.4.1
URL:       http://192.168.4.1
mDNS:      http://sx-wifi.local
```

Change `AP_SSID`, `AP_PASS`, `AP_CHANNEL` at the top of the sketch.

---

## Flashing Instructions

1. Connect ESP32 via USB
2. Open `SX_WiFi_Tools_ESP32_WebUI.ino` in Arduino IDE
3. Set board: `ESP32 Dev Module`
4. Set correct COM port
5. Click Upload
6. If upload fails: hold the `BOOT` button during `Connecting...` phase
7. Open Serial Monitor at 115200 baud to confirm startup and IP address

---

## Usage Guide

### Step 1 — Connect

Connect your phone or laptop to WiFi `SX-WiFi-Tools` / password `sxcyber123`.

### Step 2 — Open Panel

Navigate to `http://192.168.4.1` in a browser.

### Step 3 — Scan

Click **Scan** in the top nav. Waits ~3 seconds then shows all discovered networks. ESP32 returns more networks than ESP8266 due to better RF sensitivity.

### Step 4 — Select Target

On Networks page, click **Select** next to your target. Highlighted with ◀.

### Step 5 — Attack

Go to **Attack** panel:

| Mode | Required | Action |
|---|---|---|
| Jammer All | Nothing | START JAMMER |
| Deauth Target | Selected target | START DEAUTH |
| Clone AP | Selected target + count | START CLONE |
| Combined | Selected target + count | START COMBINED |

### Step 6 — Stop

**⬛ STOP ALL** in nav resets everything and restores the control AP.

---

## Differences vs ESP8266 WebUI

| Aspect | ESP8266 | ESP32 |
|---|---|---|
| Injection API | `wifi_send_pkt_freedom()` | `esp_wifi_80211_tx()` |
| Max scan results | 20 | 30 |
| CPU | 80/160 MHz single core | 240 MHz dual core |
| RAM | ~80KB | ~520KB |
| WPA3 detection | No | Yes |
| WebServer library | `ESP8266WebServer` | `WebServer` |
| mDNS library | `ESP8266mDNS` | `ESPmDNS` |

---

## Troubleshooting

| Problem | Solution |
|---|---|
| AP not visible | Check Serial Monitor for startup message; reflash if needed |
| Panel loads but scan returns 0 | Re-scan; `WIFI_MODE_APSTA` is used for scanning, then returns to AP |
| Upload errors | Try 115200 baud upload; hold BOOT button during connect |
| `esp_wifi_80211_tx` returns ESP_ERR | Ensure you are in APSTA or AP mode before attacking |
| Browser shows "site can't be reached" | IP is 192.168.4.1, not .0.1; ensure connected to SX-WiFi-Tools AP |

---

## Network Mode Notes

- During scan: `WIFI_MODE_APSTA` (temporary)
- During Jammer/Deauth/Combined: `WIFI_MODE_APSTA` — AP runs alongside attack
- During Clone: `WIFI_MODE_AP` — AP becomes the clone
- After Stop: `WIFI_MODE_AP` — control AP restored

The control panel remains accessible during Jammer and Deauth because the ESP32 runs both AP and STA simultaneously. During Clone mode, the softAP SSID changes to the cloned SSID — reconnect using the cloned SSID to reach the panel, or use the mDNS address `http://sx-wifi.local`.

---

*SX Ardu Cyber — SX WiFi Tools*
