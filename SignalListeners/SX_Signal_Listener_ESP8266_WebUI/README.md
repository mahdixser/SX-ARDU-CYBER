# SX Signal Listener — ESP8266 WebUI Version
### Part of SX Ardu Cyber Project

---

## Overview

Headless IR and RF signal capture and replay. The ESP8266 creates a WiFi AP named `SX-Signal-Listener`. Connect from any device and control everything through a dark-themed web panel at `http://192.168.4.1`. Point any remote at the hardware, the signal is captured and listed in real time. Select any signal to view full details or replay it.

---

## Features

| Feature | Description |
|---|---|
| Live IR Capture | TSOP1838 receiver, all major protocols + raw fallback |
| Live RF Capture | 433 MHz receiver, all RCSwitch protocols |
| Signal Detail View | Protocol, hex value, decimal, binary, address, command, raw timings |
| Replay | IR: protocol-specific or raw; RF: 3× repeat with original timing |
| Per-Signal Delete | Remove individual signals |
| Clear All | Wipe all stored signals |
| Pause/Resume | Toggle capture without restarting |
| Toggle IR / RF | Enable/disable each receiver independently |
| Event Log | Timestamped log of all captures and replays |
| mDNS | Access via `http://sx-signal.local` |

---

## Hardware Requirements

| Component | Specification |
|---|---|
| MCU | ESP8266 NodeMCU v1 or v2 |
| IR Receiver | TSOP1838 or VS1838B |
| IR Transmitter | 940 nm IR LED + NPN transistor (2N2222 or BC547) + 100 Ω resistor |
| RF Receiver | 433 MHz superheterodyne module |
| RF Transmitter | 433 MHz transmitter module |
| Power | USB 5V |

---

## Pin Assignments

| Signal | GPIO | NodeMCU Label |
|---|---|---|
| IR Receiver OUT | GPIO14 | D5 |
| IR LED Transmitter | GPIO12 | D6 |
| RF Receiver DATA | GPIO13 | D7 |
| RF Transmitter DATA | GPIO15 | D8 |

Same wiring as the Display version — no OLED, no buttons required.

---

## Wiring

### IR Receiver (TSOP1838)

```
TSOP1838 Pin   NodeMCU
─────────────────────────
OUT    ──────── D5 (GPIO14)
GND    ──────── GND
VCC    ──────── 3.3V
+ 100 nF cap between VCC and GND
```

### IR LED Transmitter

```
3.3V ──── IR LED (+) ──── IR LED (-) ──── Collector (NPN)
D6 (GPIO12) ──[100Ω]──── Base (NPN)
                           Emitter ──── GND
```

### RF Receiver (433 MHz)

```
RF RX Module   NodeMCU
─────────────────────────
VCC    ──────── 3.3V or 5V (check module)
GND    ──────── GND
DATA   ──────── D7 (GPIO13)
ANT    ──────── 17.3 cm wire
```

### RF Transmitter (433 MHz)

```
RF TX Module   NodeMCU
─────────────────────────
VCC    ──────── VIN (5V from USB)
GND    ──────── GND
DATA   ──────── D8 (GPIO15)
ANT    ──────── 17.3 cm wire
```

GPIO15 (D8) has an internal pull-down — this is fine for RF TX operation.

---

## Software Requirements

### Arduino IDE Board Setup

Boards Manager URL:
```
http://arduino.esp8266.com/stable/package_esp8266com_index.json
```

Install `ESP8266 by ESP8266 Community` v2.7.4

### Required Libraries

| Library | Library Manager Search |
|---|---|
| IRremoteESP8266 | `IRremoteESP8266` |
| RCSwitch | `rc-switch` |

No display libraries needed.

### Board Settings

```
Board:        NodeMCU 1.0 (ESP-12E Module)
Upload Speed: 115200
CPU Frequency: 80 MHz
Flash Size:   4MB
```

---

## Default AP Credentials

```
SSID:     SX-Signal-Listener
Password: sxcyber123
IP:       192.168.4.1
mDNS:     http://sx-signal.local
```

---

## Flashing

1. Connect via USB
2. Open `.ino` in Arduino IDE
3. Set board and COM port
4. Upload

---

## Web Panel Usage

### Connect

Connect your phone/laptop to WiFi `SX-Signal-Listener` (password `sxcyber123`). Open `http://192.168.4.1`.

### Home Page `/`

Shows:
- Signal count, uptime, IR/RF status, capture status
- Quick action buttons
- Live event log (auto-updated on each request)

### Signals Page `/signals`

Lists all captured signals in reverse order (newest first). Each row shows:
- Signal number, type badge (IR/RF)
- Protocol or value
- Key details
- Timestamp
- Detail | Replay | Delete buttons

### Signal Detail `/signal?id=N`

Full information for one signal:
- **IR**: Protocol name, hex value, decimal value, address, command, bit count, raw timing array
- **RF**: Decimal value, hex value, binary value, bit count, pulse delay (µs), protocol number

Replay and Delete buttons on the detail page.

### Replay `/replay?id=N`

Sends the signal immediately. The page redirects back to the detail view after replay. No confirmation prompt — the redirect IS the confirmation.

The receiver is disabled during transmission, then re-enabled.

### Toggle Capture `/capture/toggle`

Pauses or resumes all signal capture without resetting anything.

### Toggle IR/RF `/ir/toggle` and `/rf/toggle`

Enables or disables each receiver independently.

### Delete `/delete?id=N`

Removes one signal and shifts the rest. Logged in the event log.

### Clear All `/clear`

Deletes all signals. Cannot be undone.

---

## Signal Storage

- Maximum 50 signals in RAM
- Circular buffer: when full, oldest signal is overwritten
- Signals lost on reboot

---

## Troubleshooting

| Problem | Solution |
|---|---|
| No signals appearing | Check wiring; verify capture is ACTIVE (green); try pausing and resuming |
| IR capture misses fast presses | Normal — TSOP has a blanking period between signals |
| RF shows duplicate captures | RF modules capture repeated frames from one press; delete duplicates manually |
| Replay has no effect | Verify TX wiring; IR LED orientation; RF antenna; point IR LED at device |
| Panel unreachable after clone | SSID change doesn't apply here — panel always at 192.168.4.1 |

---

*SX Ardu Cyber — SX Signal Listener*
