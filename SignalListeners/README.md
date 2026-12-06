# SX Signal Listener — Master README
### Part of SX Ardu Cyber Project

---

## Overview

SX Signal Listener is the signal capture and replay module of the SX Ardu Cyber project. It passively monitors the air for IR and 433 MHz RF remote control signals, stores each captured signal with a timestamp, and allows replaying any stored signal on demand.

---

## Builds

| Build | MCU | Interface | Max Signals |
|---|---|---|---|
| `SX_Signal_Listener_ESP8266_Display` | NodeMCU v2 | SSD1306 OLED + 3 buttons | 30 |
| `SX_Signal_Listener_ESP8266_WebUI` | NodeMCU v2 | Browser web panel | 50 |
| `SX_Signal_Listener_ESP32_Display` | ESP32 DevKit | SSD1306 OLED + 3 buttons | 50 |
| `SX_Signal_Listener_ESP32_WebUI` | ESP32 DevKit | Browser web panel | 80 |

---

## Captured Signal Information

### IR (Infrared)
- Protocol (NEC, Samsung, Sony, RC5, RC6, Panasonic, LG, Sharp, Pioneer, Denon, Mitsubishi, Daikin, etc.)
- Value in HEX, DEC, BIN
- Address byte
- Command byte
- Bit count
- Full raw timing array (mark/space µs values)

### RF 433 MHz
- Value in DEC, HEX, BIN
- Bit count
- Pulse delay (µs)
- RCSwitch protocol number (1–12)

---

## Common Hardware

### TSOP1838 IR Receiver Pinout (dome facing you, left to right)
```
Pin 1: OUT (signal)
Pin 2: GND
Pin 3: VCC (3.3V)
```

### 433 MHz Antenna
Cut a 17.3 cm straight wire and solder to the ANT pad of the module. For a coiled antenna, wind 3.5 turns of 0.5 mm wire on a 3 mm drill bit.

### IR LED Transmitter Circuit
Always use a transistor to drive the IR LED — GPIO pins cannot provide enough current. The transistor acts as a switch: GPIO HIGH → transistor ON → LED fires.

```
VCC ─── IR LED (+) ─── IR LED (-) ─── Collector
GPIO ──[100Ω]───────────────────── Base   (NPN: 2N2222 / BC547)
                                    Emitter ─── GND
```

---

## Required Libraries (all builds)

| Library | Manager Search | Notes |
|---|---|---|
| IRremoteESP8266 | `IRremoteESP8266` | Works on both ESP8266 and ESP32 |
| RCSwitch | `rc-switch` | Works on both ESP8266 and ESP32 |
| Adafruit SSD1306 | `Adafruit SSD1306` | Display versions only |
| Adafruit GFX | `Adafruit GFX Library` | Display versions only |

---

## WebUI Default AP

```
SSID:     SX-Signal-Listener
Password: sxcyber123
IP:       192.168.4.1
mDNS:     http://sx-signal.local
```

---

## Pin Summary Table

### ESP8266 (both Display and WebUI)

| Signal | GPIO | NodeMCU Label |
|---|---|---|
| IR Receiver | GPIO14 | D5 |
| IR Transmitter | GPIO12 | D6 |
| RF Receiver | GPIO13 | D7 |
| RF Transmitter | GPIO15 | D8 |
| OLED SDA (Display) | GPIO4 | D2 |
| OLED SCL (Display) | GPIO5 | D1 |
| Button UP (Display) | GPIO0 | D3 |
| Button DOWN (Display) | GPIO2 | D4 |
| Button SELECT (Display) | GPIO16 | D0 |

### ESP32 (both Display and WebUI)

| Signal | GPIO |
|---|---|
| IR Receiver | GPIO15 |
| IR Transmitter | GPIO4 |
| RF Receiver | GPIO18 |
| RF Transmitter | GPIO19 |
| OLED SDA (Display) | GPIO21 |
| OLED SCL (Display) | GPIO22 |
| Button UP (Display) | GPIO26 |
| Button DOWN (Display) | GPIO27 |
| Button SELECT (Display) | GPIO25 |

---

## Replay Behavior

**IR replay:**
- If a recognized protocol was decoded: uses `irsend.send(protocol, value, bits)` — exact protocol-compliant retransmission
- If protocol is UNKNOWN or RAW: uses `irsend.sendRaw(timings, len, 38)` — replays exact timing at 38 kHz carrier

**RF replay:**
- Sends the value 3 times using `rfSwitch.send(value, bits)`
- Uses original captured pulse delay and protocol number
- Falls back to protocol 1 / 350 µs pulse if not captured

---

## Signal Storage Notes

All signals are stored in RAM. They are **lost when the device is powered off or reset**. This is intentional for simplicity — no flash filesystem dependency.

The buffer is circular: when full, the oldest signal is overwritten automatically. The Display versions show a count of stored signals; the WebUI versions show stored/max.

---

*SX Ardu Cyber — SX Signal Listener*
