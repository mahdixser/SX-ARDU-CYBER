# SX Signal Listener — ESP8266 Display Version
### Part of SX Ardu Cyber Project

---

## Overview

A standalone IR and 433 MHz RF signal capture and replay device. The device listens for signals from any remote control (TV, AC, fan, RF gate opener, RF socket, car alarm fob, etc.), stores them with timestamp in RAM, and lets you select and retransmit any recorded signal — all controlled through an OLED display and three push buttons.

---

## Supported Signal Types

| Type | Description | Protocols |
|---|---|---|
| **IR (Infrared)** | TV, AC, fan, projector, set-top box remotes | NEC, Samsung, Sony, RC5, RC6, Panasonic, LG, Sharp, Coolix, Dish, Whynter, RAW fallback |
| **RF 433 MHz** | Gate openers, RF power sockets, alarm fobs, doorbells | RCSwitch protocols 1–12 |

---

## Hardware Requirements

| Component | Specification |
|---|---|
| Microcontroller | ESP8266 NodeMCU v1 or v2 |
| Display | SSD1306 OLED 128×64 I2C |
| IR Receiver | TSOP1838 or VS1838B (38 kHz demodulator) |
| IR Transmitter | IR LED (940 nm) + 2N2222/BC547 NPN transistor + 100 Ω resistor |
| RF Receiver | Generic 433 MHz superheterodyne receiver module (DATA pin) |
| RF Transmitter | Generic 433 MHz transmitter module (DATA pin) |
| Buttons | 3× tactile push buttons |
| Resistors | 1× 10 kΩ (for GPIO16 SELECT button pull-up) |

---

## Pin Assignments

| Signal | GPIO | NodeMCU Label |
|---|---|---|
| OLED SDA | GPIO4 | D2 |
| OLED SCL | GPIO5 | D1 |
| IR Receiver OUT | GPIO14 | D5 |
| IR LED Transmitter | GPIO12 | D6 |
| RF Receiver DATA | GPIO13 | D7 |
| RF Transmitter DATA | GPIO15 | D8 |
| Button UP | GPIO0 | D3 |
| Button DOWN | GPIO2 | D4 |
| Button SELECT | GPIO16 | D0 |

---

## Wiring Diagrams

### OLED (SSD1306 I2C)

```
SSD1306        NodeMCU
─────────────────────────
VCC    ──────── 3.3V
GND    ──────── GND
SDA    ──────── D2 (GPIO4)
SCL    ──────── D1 (GPIO5)
```

---

### IR Receiver (TSOP1838 / VS1838B)

The TSOP1838 has 3 pins. When viewed from the front (dome side facing you), left-to-right is: OUT, GND, VCC.

```
TSOP1838
  OUT  ──────── D5 (GPIO14)
  GND  ──────── GND
  VCC  ──────── 3.3V

Add 100 nF ceramic capacitor between VCC and GND close to the TSOP.
```

---

### IR Transmitter (IR LED + Transistor)

Do not drive the IR LED directly from GPIO — it cannot supply enough current. Use a transistor driver:

```
D6 (GPIO12) ──[100Ω]── Base (2N2222 or BC547)
                        Collector ──── IR LED Cathode (-)
                        Emitter  ──── GND
IR LED Anode (+) ──── 3.3V or 5V

Circuit:
3.3V ──── IR LED (+) ──── IR LED (-) ──┐
                                        Collector
D6 ──[100Ω]──────────────────────── Base (NPN)
                                        Emitter ──── GND
```

Point the IR LED toward the target device. Use a heat-shrink tube or black tape tube to focus the beam.

---

### RF 433 MHz Receiver Module

Superheterodyne modules (the ones with a coil/crystal on board) are strongly preferred over the simple regenerative modules — they have far better range and sensitivity.

```
RF Receiver Module     NodeMCU
──────────────────────────────────
VCC          ──────── 3.3V or 5V (check module spec)
GND          ──────── GND
DATA (DOUT)  ──────── D7 (GPIO13)
(ANT)        ──────── 17 cm wire antenna soldered to ANT pad
```

Antenna: Solder a 17.3 cm straight wire to the ANT pad of the receiver module. This is the quarter-wave antenna for 433.92 MHz.

---

### RF 433 MHz Transmitter Module

```
RF Transmitter Module  NodeMCU
──────────────────────────────────
VCC          ──────── 5V (VIN on NodeMCU, from USB)
GND          ──────── GND
DATA (ATAD)  ──────── D8 (GPIO15)
(ANT)        ──────── 17 cm wire antenna
```

Important: GPIO15 (D8) has an internal 10 kΩ pull-down resistor and must be LOW at boot. This is fine — the transmitter only goes HIGH when actively sending. Do not add an external pull-up.

---

### Button UP and DOWN (GPIO0 and GPIO2)

GPIO0 (D3) and GPIO2 (D4) are boot-strapping pins. They must be HIGH at boot for normal operation. The NodeMCU board has pull-ups on these pins. Using them as buttons with `INPUT_PULLUP` is safe — just do not hold the button down when powering on or during upload.

```
GPIO0 (D3) ──────[BTN_UP]────── GND
GPIO2 (D4) ──────[BTN_DOWN]──── GND
```

---

### Button SELECT (GPIO16 / D0)

GPIO16 does not support `INPUT_PULLUP`. An external 10 kΩ pull-up resistor is required.

```
3.3V ──[10kΩ]──┬── GPIO16 (D0)
                └──[BTN_SELECT]──── GND
```

---

## Full ASCII Schematic

```
                    ┌──────────────────────────┐
                    │       NodeMCU v2         │
                    │                          │
   OLED SDA ───────│D2 (4)      3.3V──────────┤─── OLED VCC
   OLED SCL ───────│D1 (5)       GND──────────┤─── OLED GND
                    │                          │    TSOP GND
   IR RX OUT ──────│D5 (14)                   │    RF RX GND
   IR TX NPN ──────│D6 (12)                   │
   RF RX DATA ─────│D7 (13)                   │
   RF TX DATA ─────│D8 (15)                   │
                    │                          │
   BTN_UP ──────────│D3 (0) ←─── boot HIGH    │
   BTN_DOWN ────────│D4 (2) ←─── boot HIGH    │
   BTN_SELECT ──────│D0 (16)──[10k]──3.3V     │
                    │                          │
                    │   VIN ───────────────────┤─── RF TX VCC (5V)
                    └──────────────────────────┘
```

---

## Software Requirements

### Arduino IDE

1. File → Preferences → Additional Boards Manager URLs:
   ```
   http://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```
2. Tools → Boards Manager → install `ESP8266 by ESP8266 Community` v2.7.4

### Libraries (install via Library Manager)

| Library | Library Manager Name |
|---|---|
| Adafruit SSD1306 | `Adafruit SSD1306` |
| Adafruit GFX | `Adafruit GFX Library` |
| IRremoteESP8266 | `IRremoteESP8266` |
| RCSwitch | `rc-switch` |

### Board Settings

```
Board:           NodeMCU 1.0 (ESP-12E Module)
Upload Speed:    115200
CPU Frequency:   80 MHz
Flash Size:      4MB (FS:2MB OTA:~1019KB)
```

---

## Flashing

1. Connect NodeMCU via USB
2. Open the `.ino` file in Arduino IDE
3. Select correct COM port
4. Click Upload
5. If upload fails: hold the FLASH button during upload

---

## Usage

### Boot Splash
Device shows "SX Signal Listener" splash for 2 seconds, then enters the main menu.

### Main Menu

```
► Listen          — Enter listening mode
  Signal List     — Browse all captured signals
  [ON]  IR Listen — Toggle IR capture on/off
  [ON]  RF Listen — Toggle RF capture on/off
```

Top-right of the main menu shows the current captured signal count.

### Listen Mode

Device continuously monitors both IR and RF (whichever is enabled). When a signal arrives, it is automatically stored with a timestamp in `HH:MM:SS` format (elapsed since boot).

The screen shows:
- IR and RF status (ON/OFF)
- Total captured signals
- Current uptime
- Last captured signal type and timestamp

Press `SELECT` to return to main menu.

### Signal List

Shows all captured signals. Each row displays:
```
[N] [TYPE] [PROTOCOL or HEX VALUE] [TIMESTAMP]
Example: 3 IR NEC @00:04:12
         7 RF A1B2C @00:08:33
```

Navigate with UP/DOWN. Press SELECT to view signal details.

### Signal Detail

Shows full information about the selected signal:
- Type (IR / RF)
- Timestamp
- For IR: Protocol, decoded value (hex), bit count
- For RF: Decimal value, bit count, protocol number, pulse delay

Press SELECT to go to replay confirmation.
Press UP to go back to the list.

### Replay Confirmation

Shows the signal to be replayed. Press SELECT to transmit. Press UP to cancel.

The device disables the receivers during transmission to avoid self-capture, then re-enables them after.

For IR: If a known protocol was decoded, uses protocol-specific send. Falls back to raw timing replay if unknown.
For RF: Sends the value 3 times using the captured protocol and pulse length.

---

## Signal Storage

- Maximum: 30 signals in RAM
- When full: oldest signal is overwritten (circular buffer)
- Signals are lost on power cycle (no flash storage in this version)
- Each IR signal stores up to 100 raw timing values (200 bytes)

---

## Troubleshooting

| Problem | Solution |
|---|---|
| IR signals not captured | Check TSOP wiring; verify 100 nF cap on TSOP VCC; point remote at receiver |
| RF signals not captured | Verify antenna is soldered; use superheterodyne module; check VCC level |
| OLED blank | Check SDA/SCL wiring; verify I2C address (0x3C); power from 3.3V |
| Buttons not working | GPIO0/GPIO2: check not held at boot; GPIO16: verify 10 kΩ pull-up |
| Upload fails | Hold FLASH button on NodeMCU during upload |
| IR replay not working | Ensure transistor is wired correctly; check LED polarity; point at device |
| RF replay range short | Power RF TX from VIN (5V) not 3.3V; add antenna wire |

---

*SX Ardu Cyber — SX Signal Listener*
