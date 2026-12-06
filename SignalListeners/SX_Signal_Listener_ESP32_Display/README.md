# SX Signal Listener — ESP32 Display Version
### Part of SX Ardu Cyber Project

---

## Overview

The ESP32 version of the standalone IR and RF signal capture/replay device. Identical user interface to the ESP8266 Display version, with the advantages of more GPIO pins, 240 MHz CPU, 520 KB RAM (stores up to 50 signals), and cleaner GPIO layout (no boot-strapping pin conflicts for buttons).

---

## Features

Same as ESP8266 Display version. Key differences:

| Aspect | ESP8266 | ESP32 |
|---|---|---|
| Max signals | 30 | 50 |
| Max raw IR values | 100 | 120 |
| Button GPIO conflicts | GPIO0, GPIO2, GPIO16 issues | None — GPIO25/26/27 are clean |
| SELECT button pull-up | External 10 kΩ required | Internal `INPUT_PULLUP` works |
| CPU | 80 MHz | 240 MHz |

---

## Hardware Requirements

| Component | Specification |
|---|---|
| MCU | ESP32 DevKit v1 (30-pin or 38-pin) |
| Display | SSD1306 OLED 128×64 I2C |
| IR Receiver | TSOP1838 or VS1838B |
| IR Transmitter | IR LED + 2N2222 NPN transistor + 100 Ω resistor |
| RF Receiver | 433 MHz superheterodyne module |
| RF Transmitter | 433 MHz transmitter module |
| Buttons | 3× tactile push buttons |

---

## Pin Assignments

| Signal | ESP32 GPIO | Notes |
|---|---|---|
| OLED SDA | GPIO21 | Hardware I2C |
| OLED SCL | GPIO22 | Hardware I2C |
| IR Receiver OUT | GPIO15 | Input-capable, interrupt-capable |
| IR LED TX | GPIO4 | PWM-capable for 38 kHz carrier |
| RF Receiver DATA | GPIO18 | Interrupt-capable |
| RF Transmitter DATA | GPIO19 | Output |
| Button UP | GPIO26 | INPUT_PULLUP |
| Button DOWN | GPIO27 | INPUT_PULLUP |
| Button SELECT | GPIO25 | INPUT_PULLUP |

---

## Wiring Diagrams

### OLED SSD1306

```
SSD1306        ESP32 DevKit
─────────────────────────────
VCC    ──────── 3.3V
GND    ──────── GND
SDA    ──────── GPIO21
SCL    ──────── GPIO22
```

### IR Receiver (TSOP1838)

```
TSOP1838       ESP32 DevKit
─────────────────────────────
OUT    ──────── GPIO15
GND    ──────── GND
VCC    ──────── 3.3V
+ 100 nF ceramic cap between VCC and GND at the TSOP
```

### IR LED Transmitter

```
3.3V ──── IR LED (+) ──── IR LED (-) ──── Collector (2N2222)
GPIO4 ──[100Ω]──────────────────────── Base (2N2222)
                                          Emitter ──── GND
```

### RF Receiver (433 MHz)

```
RF RX Module   ESP32 DevKit
─────────────────────────────
VCC    ──────── 3.3V
GND    ──────── GND
DATA   ──────── GPIO18
ANT    ──────── 17.3 cm wire
```

### RF Transmitter (433 MHz)

```
RF TX Module   ESP32 DevKit
─────────────────────────────
VCC    ──────── 5V (VIN or external 5V)
GND    ──────── GND
DATA   ──────── GPIO19
ANT    ──────── 17.3 cm wire
```

### Buttons

All three buttons on clean GPIOs — no external pull-up resistors needed:

```
GPIO26 ──[BTN_UP]──── GND
GPIO27 ──[BTN_DOWN]── GND
GPIO25 ──[BTN_SEL]─── GND
```

---

## Full ASCII Schematic

```
                    ┌─────────────────────────────┐
                    │        ESP32 DevKit         │
                    │                             │
   OLED SDA ───────│GPIO21         3.3V──────────┤─── OLED VCC
   OLED SCL ───────│GPIO22          GND──────────┤─── OLED GND
                    │                             │    TSOP GND
   TSOP OUT ────────│GPIO15                       │    RF RX GND
   IR TX NPN ───────│GPIO4                        │    BTN commons
   RF RX DATA ──────│GPIO18                       │
   RF TX DATA ──────│GPIO19                       │
                    │                             │
   BTN_UP ──────────│GPIO26                       │
   BTN_DOWN ─────────│GPIO27                       │
   BTN_SELECT ───────│GPIO25                       │
                    │                             │
                    │  VIN (5V) ──────────────────┤─── RF TX VCC
                    └─────────────────────────────┘
```

---

## Software Requirements

### Arduino IDE Board Setup

Boards Manager URL:
```
https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
```

Install `esp32 by Espressif Systems` v2.0.x

### Required Libraries

| Library | Library Manager Search |
|---|---|
| Adafruit SSD1306 | `Adafruit SSD1306` |
| Adafruit GFX | `Adafruit GFX Library` |
| IRremoteESP8266 | `IRremoteESP8266` (also works on ESP32) |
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

## Flashing

1. Connect ESP32 via USB
2. Open `.ino` in Arduino IDE
3. Set board: `ESP32 Dev Module`
4. Select COM port
5. Click Upload
6. Hold `BOOT` button during upload if it fails

---

## Usage

Same as ESP8266 Display version:

```
Main Menu:
► Listen Mode      — Start passive capture
  Signal List      — Browse captured signals
  IR: Toggle       — Enable/disable IR capture
  RF: Toggle       — Enable/disable RF capture

Navigation:
BTN_UP (GPIO26)     = Up / cancel
BTN_DOWN (GPIO27)   = Down
BTN_SELECT (GPIO25) = OK / enter / replay
```

Splash screen: "SX Signal Listener — ESP32 Edition" for 2 seconds on boot.

---

## Troubleshooting

| Problem | Solution |
|---|---|
| OLED blank | Check GPIO21/22; verify 3.3V power; I2C address 0x3C |
| Buttons unresponsive | GPIO26/27/25 are clean on ESP32 — verify wiring |
| IR not captured | Check GPIO15 wiring; TSOP needs 100 nF decoupling cap |
| RF not captured | Verify 17.3 cm antenna; use superheterodyne module |
| Upload fails | Hold BOOT button during upload |
| IRremoteESP8266 on ESP32 | This library explicitly supports ESP32 — ensure v2.8.x+ |

---

*SX Ardu Cyber — SX Signal Listener*
