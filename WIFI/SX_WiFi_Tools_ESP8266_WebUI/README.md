# SX WiFi Tools — ESP8266 WebUI Version
### Part of SX Ardu Cyber Project

---

## Overview

A headless version — no OLED, no buttons required. The ESP8266 creates its own WiFi Access Point named `SX-WiFi-Tools`. Connect to that AP from any phone, tablet, or laptop and open the web panel at `http://192.168.4.1`. Full control via a dark-themed browser interface.

---

## Features

| Feature | Description |
|---|---|
| **Scan Networks** | Discovers and lists all nearby APs with SSID, BSSID, channel, RSSI, encryption |
| **Jammer: All** | Deauths all discovered APs simultaneously |
| **Deauth Target** | Locks onto one selected AP and hammers its clients with deauth frames |
| **Clone AP** | Broadcasts fake copies of a selected SSID |
| **Combined Mode** | Deauth + Clone simultaneously |
| **Live Status** | Real-time operation log with auto-refresh |
| **Stop All** | Single-click emergency stop for all operations |

---

## Hardware Requirements

| Component | Specification |
|---|---|
| Microcontroller | ESP8266 (NodeMCU v1/v2 or Wemos D1 Mini) |
| Power | USB 5V via USB cable |
| Buttons | None required |
| Display | None required |
| Enclosure | Optional — a small project box |

This version needs **only the bare ESP8266 board** and a USB cable. That's it.

---

## Wiring

No wiring required. Just plug the ESP8266 into USB power.

```
USB Power → NodeMCU USB Port
              (or Wemos D1 Mini micro-USB)
```

If running from battery:

```
3.7V LiPo → TP4056 charger module → NodeMCU VIN (5V) or 3.3V pin
```

---

## Software Requirements

### Arduino IDE Setup

1. File → Preferences → Additional Boards Manager URLs:
   ```
   http://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```
2. Tools → Board → Boards Manager → install `ESP8266 by ESP8266 Community` (v2.7.4)

### Required Libraries

No external libraries needed. All built into ESP8266 core:
- `ESP8266WiFi`
- `ESP8266WebServer`
- `ESP8266mDNS`

### Board Settings

```
Board:           NodeMCU 1.0 (ESP-12E Module)
Upload Speed:    115200
CPU Frequency:   80 MHz
Flash Size:      4MB (FS:2MB OTA:~1019KB)
```

---

## Default AP Credentials

After flashing, the device creates a WiFi AP:

```
SSID:     SX-WiFi-Tools
Password: sxcyber123
IP:       192.168.4.1
URL:      http://192.168.4.1
mDNS:     http://sx-wifi.local
```

You can change `AP_SSID`, `AP_PASS`, and `AP_CHANNEL` at the top of the sketch.

---

## Flashing Instructions

1. Connect ESP8266 via USB
2. Open `SX_WiFi_Tools_ESP8266_WebUI.ino` in Arduino IDE
3. Select board: `NodeMCU 1.0` or `Wemos D1 Mini`
4. Select correct COM port
5. Click Upload
6. Open Serial Monitor at 115200 baud to see IP address confirmation

---

## Usage Guide

### Step 1 — Connect to the AP

On your phone or laptop, connect to WiFi network `SX-WiFi-Tools` with password `sxcyber123`.

### Step 2 — Open the Web Panel

Navigate to `http://192.168.4.1` in your browser. The dark control panel loads.

### Step 3 — Scan Networks

Click **Scan** in the top navigation. The device will scan and return to the Networks page with a list of all discovered APs including SSID, BSSID, channel, RSSI signal strength bar, and encryption type.

### Step 4 — Select Target

On the Networks page, click **Select** next to the target AP. It will be highlighted with a ◀ marker. You will be redirected back automatically.

### Step 5 — Launch Attack

Go to **Attack** in the navigation:

| Attack | Action |
|---|---|
| Jammer All | Click START JAMMER ALL — no target needed |
| Deauth Target | Click START DEAUTH — requires selected target |
| Clone AP | Set clone count → click START CLONE |
| Combined | Set clone count → click START COMBINED |

### Step 6 — Monitor

Go to **Status** for a live log. The page auto-refreshes every 3 seconds.

### Step 7 — Stop

Click **⬛ STOP ALL** in the navigation bar at any time.

---

## Web Panel Pages

| URL | Description |
|---|---|
| `/` | Home — system status, quick actions, log |
| `/scan` | Triggers a network scan then redirects |
| `/networks` | Lists all discovered APs |
| `/select?id=N` | Sets target to network index N |
| `/attack` | Attack control panel |
| `/attack?mode=jammer` | Directly start jammer |
| `/attack?mode=deauth` | Directly start deauth on selected target |
| `/attack?mode=clone&count=5` | Directly start clone |
| `/attack?mode=combined&count=5` | Directly start combined mode |
| `/stop` | Stops all operations |
| `/status` | Live status page (auto-refreshes) |

---

## Troubleshooting

| Problem | Solution |
|---|---|
| Can't connect to SX-WiFi-Tools | Ensure board is powered and flashed; check Serial Monitor |
| Web panel doesn't load | Verify IP is 192.168.4.1; try clearing browser cache |
| Scan shows 0 networks | AP mode and STA mode share antenna; scan may need retry |
| Operations seem to stop | The web server client handling runs in main loop; heavy traffic may slow it |
| Upload fails | Hold FLASH/BOOT button on NodeMCU during upload |

---

## Architecture Notes

The device runs in `WIFI_AP` mode permanently to serve the web panel. During scan, it briefly switches to `WIFI_AP_STA` to discover networks, then returns to `WIFI_AP`. The deauth loop runs in `loop()` with a 100ms interval check. The web server handles client requests between deauth cycles. mDNS is enabled so `http://sx-wifi.local` works on most systems.

---

*SX Ardu Cyber — SX WiFi Tools*
