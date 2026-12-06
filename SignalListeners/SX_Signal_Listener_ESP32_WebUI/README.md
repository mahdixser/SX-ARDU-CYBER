# SX Signal Listener — ESP32 WebUI Version
### Part of SX Ardu Cyber Project

---

## Overview

The most capable version of SX Signal Listener. The ESP32 creates a WiFi AP and runs a full web panel at `http://192.168.4.1`. Stores up to **80 signals** in RAM. Captures IR and 433 MHz RF, displays full signal details including raw IR timings in mark/space format, and replays any stored signal on demand. Event log tracks every capture and replay with elapsed time.

---

## Improvements over ESP8266 WebUI

| Feature | ESP8266 WebUI | ESP32 WebUI |
|---|---|---|
| Max signals stored | 50 | 80 |
| Max IR raw values | 100 | 120 |
| Total capture counters | No | Yes (IR total + RF total) |
| AC protocol support | Partial | Full (Daikin, Fujitsu, Toshiba, Hitachi) |
| Raw timing display | Yes | Yes (with +/- mark/space labels) |
| Binary value display | No | Yes |
| CPU | 80 MHz | 240 MHz (faster web response) |

---

## Hardware Requirements

| Component | Specification |
|---|---|
| MCU | ESP32 DevKit v1 (30 or 38 pin) |
| IR Receiver | TSOP1838 or VS1838B (38 kHz) |
| IR Transmitter | IR LED + 2N2222 NPN + 100 Ω resistor |
| RF Receiver | 433 MHz superheterodyne module |
| RF Transmitter | 433 MHz transmitter module |
| Power | USB-C or micro-USB to PC/charger |

---

## Pin Assignments

| Signal | GPIO |
|---|---|
| IR Receiver OUT | GPIO15 |
| IR LED TX | GPIO4 |
| RF Receiver DATA | GPIO18 |
| RF Transmitter DATA | GPIO19 |

No OLED, no buttons. Just the ESP32 and the four signal modules.

---

## Wiring

### IR Receiver

```
TSOP1838       ESP32
──────────────────────
OUT   ──────── GPIO15
GND   ──────── GND
VCC   ──────── 3.3V
+ 100 nF decoupling cap at VCC/GND
```

### IR LED Transmitter

```
3.3V ──── IR LED(+) ──── IR LED(-) ──── Collector (2N2222)
GPIO4 ──[100Ω]──────────────────── Base (2N2222)
                                     Emitter ──── GND
```

### RF Receiver

```
RF RX          ESP32
──────────────────────
VCC   ──────── 3.3V
GND   ──────── GND
DATA  ──────── GPIO18
ANT   ──────── 17.3 cm wire
```

### RF Transmitter

```
RF TX          ESP32
──────────────────────
VCC   ──────── VIN (5V from USB)
GND   ──────── GND
DATA  ──────── GPIO19
ANT   ──────── 17.3 cm wire
```

---

## Software Requirements

### Arduino IDE

Boards Manager URL:
```
https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
```

Install `esp32 by Espressif Systems` v2.0.x

### Required Libraries

| Library | Library Manager Search |
|---|---|
| IRremoteESP8266 | `IRremoteESP8266` |
| RCSwitch | `rc-switch` |

### Board Settings

```
Board:             ESP32 Dev Module
Upload Speed:      921600
CPU Frequency:     240 MHz
Flash Size:        4MB
Partition Scheme:  Default 4MB with spiffs
```

---

## Default AP

```
SSID:     SX-Signal-Listener
Password: sxcyber123
IP:       192.168.4.1
mDNS:     http://sx-signal.local
```

---

## Flashing

1. Connect ESP32 via USB
2. Open `.ino` in Arduino IDE
3. Set board to `ESP32 Dev Module`
4. Select COM port
5. Upload (hold BOOT button if upload fails)
6. Connect to `SX-Signal-Listener` AP and open `http://192.168.4.1`

---

## Web Panel Guide

### Home `/`

Dashboard showing:
- Signal count (current / max)
- Total IR captured (all-time since boot)
- Total RF captured (all-time since boot)
- Uptime
- IR and RF listener status
- Capture status
- Action buttons
- Event log

### Signals `/signals`

Full table of all signals newest-first. Columns: number, type badge, protocol/value, decoded info, timestamp, action buttons (Detail, Replay ▶, Delete ✕).

### Signal Detail `/signal?id=N`

Complete information for one signal:

**IR signals show:**
- Protocol name (NEC, Samsung, Sony, etc.)
- Value in HEX, DEC, and BIN
- Address and Command bytes
- Bit count
- Raw timing array with mark (+) and space (-) labels in µs

**RF signals show:**
- Value in DEC, HEX, and BIN
- Bit count
- Pulse delay in µs
- RCSwitch protocol number

### Replay `/replay?id=N`

Triggers immediate retransmission. The page redirects back to signal detail afterward. For IR, uses protocol-specific send if protocol was decoded, raw timing fallback otherwise. For RF, sends 3× with original parameters.

### Quick Actions

| Action | URL | Effect |
|---|---|---|
| Toggle capture | `/capture/toggle` | Pause or resume all capture |
| Toggle IR | `/ir/toggle` | Enable/disable IR receiver |
| Toggle RF | `/rf/toggle` | Enable/disable RF receiver |
| Delete signal | `/delete?id=N` | Remove signal N |
| Clear all | `/clear` | Wipe all signals |

---

## Signal Storage

- Maximum 80 signals in RAM
- Circular buffer: when full, oldest signal removed automatically
- Not persistent — signals lost on reboot
- Signal count shown in nav and dashboard

---

## Supported IR Protocols (via IRremoteESP8266)

NEC, Samsung, Sony, RC5, RC6, Panasonic, LG, Sharp, Pioneer, Denon, Mitsubishi, Coolix, Whynter, Dish, Hitachi, Toshiba AC, Fujitsu AC, Daikin. For unrecognized protocols, raw timing data is stored and replayed.

## Supported RF Protocols (via RCSwitch)

RCSwitch protocols 1–12, covering the vast majority of 433 MHz remote controls including power sockets, gate openers, alarm fobs, and doorbells.

---

## Troubleshooting

| Problem | Solution |
|---|---|
| Panel not loading | Verify connected to SX-Signal-Listener AP; IP is 192.168.4.1 |
| IR capture empty | Check TSOP wiring on GPIO15; add 100 nF cap; point remote directly at TSOP |
| RF capture empty | Verify 17.3 cm antenna; use superheterodyne module; keep away from interference |
| Replay too weak (IR) | Check transistor orientation; verify LED polarity; point directly at device |
| Replay too weak (RF) | Power RF TX from VIN (5V); add antenna; transmit within 5–10 m |
| Duplicate RF entries | RF remotes repeat same frame multiple times per press — normal behavior |

---

*SX Ardu Cyber — SX Signal Listener*
