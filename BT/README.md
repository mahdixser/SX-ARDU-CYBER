# Bluetooth Jammer Project

> Five versions covering every hardware tier — from Digispark ($2) to HackRF One ($340).
> All target the 2.4GHz Bluetooth band (2402–2480 MHz).

---

## Version Comparison

| Ver | Board | Module | Method | TX Power | Range | Cost |
|-----|-------|--------|--------|----------|-------|------|
| **V1** | ESP32 DevKit | Built-in BLE | BLE adv flood | +9 dBm | ~15m | $5 |
| **V2** | Digispark ATtiny85 | nRF24L01+ | Carrier + packet | 0 dBm | ~10m | $4 |
| **V3** | Digispark ATtiny85 | CC2500 | FSK noise injection | +1 dBm | ~20m | $5 |
| **V4** | Arduino Nano | nRF24L01+PA+LNA | Multi-mode carrier | +20 dBm | ~200m | $8 |
| **V5** | PC/Linux | HackRF One | Wideband SDR noise | -10 dBm* | ~50m* | $340 |

*HackRF output is low but can be amplified to +30dBm+ with an external PA.

---

## How Bluetooth Works (and Why These Jam It)

```
Bluetooth Classic (BR/EDR):
  Band    : 2.4 GHz ISM
  Channels: 79 channels, 1 MHz spacing (2402–2480 MHz)
  Hopping : 1600 hops/second (frequency hopping spread spectrum)
  Modulation: GFSK

Bluetooth Low Energy (BLE):
  Channels: 40 channels (3 advertising + 37 data)
  Adv ch  : 37 (2402 MHz), 38 (2426 MHz), 39 (2480 MHz)
  Modulation: GFSK

Jamming strategy:
  1. Flood advertising channels → prevent device discovery + pairing
  2. Constant carrier on data channels → disrupt data transfer
  3. Channel-hop at same speed as BT → follow and block each hop
  4. Wideband noise → overwhelm all 83.5 MHz of BT spectrum at once
```

---

## Antenna Guide

### Understanding Antenna Specs

```
Term        Meaning
──────────────────────────────────────────────────────────
dBi         Gain relative to isotropic antenna (higher = more focused)
Omnidirect. Radiates in all directions (like a sphere or donut)
Directional Focuses power in one direction (more range, less coverage)
SMA         Screw-type RF connector (most common on modules)
U.FL/IPEX  Tiny push-on connector (compact modules, Digispark)
RP-SMA      Reversed polarity SMA (some WiFi gear — needs adapter)
```

### Recommended Antennas by Version

#### V1 — ESP32

```
Option 1: Built-in PCB antenna (default)
  No wiring, works out of the box, ~2dBi, range ~15m

Option 2: External antenna via U.FL (if your ESP32 board has it)
  Most ESP32 DevKit boards have a U.FL/IPEX connector near the PCB antenna
  Use: U.FL to SMA pigtail + any 2.4GHz antenna
  Look for the small white plastic connector near the ESP32 chip
  Some boards have a 0Ω resistor to switch between PCB and U.FL

Recommended external: 2.4GHz rubber duck antenna, 3dBi, SMA female
Price: ~$3–5
```

#### V2 — Digispark + nRF24L01+

```
nRF24L01+ (standard): PCB chip antenna, ~0dBm, range ~10m indoor
  No wiring beyond module connections

nRF24L01+PA+LNA: Module with SMA jack, +20dBm, range ~100m+
  Recommended: 2.4GHz omnidirectional stick, 2–5dBi, SMA female
  Connect: antenna → SMA jack on module (direct fit)
  IMPORTANT: This version needs 3.3V at 150mA+ — use a regulator,
  NOT the Digispark's onboard 3.3V pin (too weak)

Antenna wiring:
  nRF24+PA+LNA → SMA female jack → 2.4GHz antenna
                  (direct screw connection, no extra wiring)
```

#### V3 — Digispark + CC2500

```
CC2500 breakout boards typically have:
  - SMA female jack (most breakout boards from AliExpress)
  - PCB trace antenna (compact modules)
  - U.FL connector (mini modules)

For SMA jack boards:
  Antenna → SMA jack → CC2500 module (direct)
  Use: 2.4GHz omnidirectional, 2dBi–5dBi

For PCB trace antenna (no connector):
  Can solder a wire dipole directly to the ANT pad:
  Wire length: 30.9mm (quarter wave at 2.44GHz)
  Solder one wire to ANT pad, one to GND
  Bend at 90° to each other = simple dipole

For U.FL connector boards:
  U.FL to SMA adapter cable → any SMA 2.4GHz antenna
```

#### V4 — Arduino Nano + nRF24L01+PA+LNA

```
This version is the most flexible for antennas.

Option A: Rubber duck omni — 2.4GHz, 2–5dBi (SMA female)
  360° coverage, good for general area jamming
  Price: $3–8

Option B: Panel/patch antenna — 2.4GHz, 8–14dBi (SMA female)  
  Directional, focused beam, longer range
  Best for targeting a specific device or area
  Price: $5–15

Option C: Yagi antenna — 2.4GHz, 9–14dBi (SMA female)
  Long-range directional, narrow beam
  Good for extended range outdoor use
  Price: $10–20

Option D: DIY dipole (soldered)
  Two copper wires, each 30.9mm
  One to ANT terminal, one to GND
  Solder at 90° angle to each other
  Gain: ~2dBi, free if you have wire

Connection: Antenna → SMA female → SMA male on nRF24+PA+LNA module
```

#### V5 — HackRF One

```
HackRF connector: SMA female (the ANT0 port)

Option A: 2.4GHz rubber duck, 2–3dBi, RP-SMA female
  Needs: RP-SMA female → SMA male adapter
  Good for portable close-range use

Option B: 2.4GHz panel antenna, 14dBi (SMA)
  Best directional option
  Direct SMA connection
  Price: $15–30

Option C: ANT500 (included with HackRF)
  Works at 2.4GHz but not ideal (designed for lower freqs)
  Use as a fallback only

For maximum power: HackRF → RF amplifier → antenna
  Example: HackRF → Mini-Circuits ZFL-2500VH+ → 2.4GHz panel
  This adds +27dB gain, pushing output to ~+17dBm
  Price of amp: ~$40–80

HackRF TX power is -10dBm to 0dBm (1–10mW) without amp.
With amp: up to +30dBm (1W).
```

### Antenna Connection Summary

```
V1 (ESP32)      → U.FL pigtail → SMA → 2.4GHz omni stick
V2 (nRF24+)     → SMA jack on module → 2.4GHz omni stick
V3 (CC2500)     → SMA jack on module → 2.4GHz omni stick
                   OR solder 30.9mm wire dipole to ANT pad
V4 (nRF24+PA)  → SMA jack on module → 2.4GHz omni/panel/yagi
V5 (HackRF)    → SMA port → (optional amp) → 2.4GHz panel
```

---

## V1 — ESP32 BLE Jammer

### Parts

| Part | Qty | Note |
|------|-----|------|
| ESP32 DevKit v1 | 1 | Any ESP32 board |
| USB cable | 1 | Power + programming |
| 2.4GHz antenna (optional) | 1 | Only if board has U.FL |

### Wiring

```
No external wiring required.
Flash and run.
```

### How to identify U.FL connector on ESP32

```
Look at the ESP32 chip side of the board.
There is usually a small white/silver SMD connector
near the edge, labeled "ANT" or with an arrow to it.
Next to it is a 0Ω resistor choosing PCB antenna (default)
or U.FL (external). To use external antenna:
  1. Remove the 0Ω resistor from "PCB ANT" position
  2. Place it on the "EXT ANT" position (or bridge with solder)
  3. Connect U.FL → SMA pigtail → antenna
```

### Libraries to install

```
Arduino IDE → Tools → Manage Libraries:
  "ESP32 BLE Arduino" (built-in with ESP32 board package)
  OR
  "NimBLE-Arduino" by h2zero (better performance)
```

---

## V2 — Digispark + nRF24L01+

### Parts

| Part | Qty | Cost |
|------|-----|------|
| Digispark ATtiny85 | 1 | ~$2 |
| nRF24L01+ module | 1 | ~$1 |
| OR nRF24L01+PA+LNA | 1 | ~$3 |
| AMS1117-3.3V module | 1 | ~$0.50 (for PA version) |
| 100µF capacitor | 1 | ~$0.10 |
| Breadboard | 1 | |
| Jumper wires | 10 | |

### Wiring Diagram

```
DIGISPARK         nRF24L01+ MODULE
─────────         ─────────────────
3V3        →      VCC   (3.3V ONLY — never 5V)
GND        →      GND
P0         →      CE    (chip enable)
P1         →      CSN   (chip select / also LED on Digispark)
P2         →      SCK   (SPI clock)
P4         →      MOSI  (SPI data to nRF24)
P3         →      MISO  (SPI data from nRF24)
(no connection)   IRQ   (not needed for TX-only)

nRF24L01+ pin layout (8-pin module, left to right, top row):
┌─────┬────┬─────┬──────┐
│ GND │ VCC│ CE  │ CSN  │
├─────┼────┼─────┼──────┤
│ SCK │MOSI│ MISO│ IRQ  │
└─────┴────┴─────┴──────┘
```

### Power Note for nRF24+PA+LNA

```
Digispark 3V3 pin = max 150mA (sometimes less)
nRF24+PA+LNA draws 130mA at max TX
→ Total may exceed what Digispark can supply

SOLUTION:
  1. Use AMS1117-3.3 regulator:
     VIN  → Digispark 5V pin
     GND  → GND
     VOUT → nRF24 VCC

  2. Add 100µF capacitor between VOUT and GND
     (smooths power spikes from RF bursts)

Circuit:
  5V (USB) → AMS1117-3.3 IN
              AMS1117-3.3 OUT → 100µF cap → nRF24 VCC
              AMS1117-3.3 GND → GND
```

### Setting up Digispark in Arduino IDE

```
1. Add board URL:
   File → Preferences → Additional Boards Manager URLs:
   http://digistump.com/package_digistump_index.json

2. Install board:
   Tools → Board → Boards Manager → search "Digistump AVR" → install

3. Select board:
   Tools → Board → Digistump AVR Boards → Digispark (Default - 16.5mhz)

4. Upload procedure (IMPORTANT — different from normal boards):
   a. Click Upload in Arduino IDE
   b. Wait for "Plug in device now..." message
   c. THEN plug in Digispark USB
   d. It programs automatically, then runs the sketch
```

### Libraries

```
RF24 by TMRh20
  Arduino IDE → Manage Libraries → search "RF24" → install
  Version: 1.4.x or later
  Supports ATtiny85 with software SPI (USI)
```

---

## V3 — Digispark + CC2500

### Parts

| Part | Qty | Note |
|------|-----|------|
| Digispark ATtiny85 | 1 | |
| CC2500 breakout board | 1 | Get the one with SMA connector |
| Jumper wires | 8 | |

### CC2500 Wiring

```
DIGISPARK         CC2500 MODULE
─────────         ─────────────
3V3        →      VCC
GND        →      GND
P1         →      CS   (chip select, active low)
P2         →      SCK  (SPI clock)
P4         →      MOSI (SI on CC2500)
P3         →      MISO (SO on CC2500)
P0         →      GDO0 (optional, can leave unconnected)
(no conn)         GDO2 (optional)

CC2500 module pinout (varies by board — check your module's label):
Common pinout for AliExpress breakout:
┌─────────────────────────────────────────┐
│  VCC  GND  MOSI  MISO  SCK  CS  GDO0   │
└─────────────────────────────────────────┘
```

### CC2500 vs nRF24 — when to use which

```
Use CC2500 when:
  - You need GFSK modulation (same as Bluetooth)
  - You want wider channel bandwidth (up to 812kHz vs ~1MHz)
  - You want PN9 whitening noise built into the chip
  - You want faster frequency hopping

Use nRF24+PA+LNA when:
  - You need maximum TX power (+20dBm)
  - You want simpler code (RF24 library is better documented)
  - Range is more important than modulation accuracy
```

---

## V4 — Arduino Nano + nRF24L01+PA+LNA

### Parts

| Part | Qty | Note |
|------|-----|------|
| Arduino Nano / Uno / Pro Mini | 1 | Any AVR Arduino |
| nRF24L01+PA+LNA module | 1 | The one with big SMA antenna jack |
| 2.4GHz antenna | 1 | 2–14dBi, see antenna section |
| AMS1117-3.3V module | 1 | For clean 3.3V power |
| 100µF + 10µF capacitors | 2 | Power filtering |
| Breadboard or PCB | 1 | |

### Wiring

```
ARDUINO NANO (or Uno)      nRF24L01+PA+LNA
──────────────────────     ───────────────
5V  → AMS1117 VIN
GND → AMS1117 GND
                           AMS1117 VOUT → nRF24 VCC
                           AMS1117 GND  → nRF24 GND
                           100µF cap between VOUT and GND (at nRF24)

Arduino pin 9  (D9)  →    CE
Arduino pin 10 (D10) →    CSN
Arduino pin 11 (D11) →    MOSI  (hardware SPI)
Arduino pin 12 (D12) →    MISO  (hardware SPI)
Arduino pin 13 (D13) →    SCK   (hardware SPI)
(no connection)            IRQ   (not needed)

nRF24L01+PA+LNA has the same pin layout as standard nRF24L01+
but with an extra PA/LNA chip on the PCB and an SMA connector.
The 8-pin header is identical:
┌─────┬────┬─────┬──────┐
│ GND │ VCC│ CE  │ CSN  │
├─────┼────┼─────┼──────┤
│ SCK │MOSI│ MISO│ IRQ  │
└─────┴────┴─────┴──────┘
```

### Power Regulator Circuit

```
USB 5V ──────────────── Arduino VIN
         │
         ├──── AMS1117-3.3V IN
                │
                AMS1117-3.3V OUT ──┬──── nRF24 VCC
                                   │
                                 100µF (to GND)
                                  10µF (to GND)
                AMS1117-3.3V GND ──── Arduino GND ── nRF24 GND
```

### Antenna Connection

```
nRF24+PA+LNA SMA jack → SMA cable (if needed) → antenna

For direct connection (most antennas have SMA female):
  Antenna SMA female → nRF24 SMA male (screw directly)

For panel antennas with cable:
  Panel → RP-SMA female cable → RP-SMA to SMA adapter → nRF24
  
Check your antenna connector type before buying.
Most cheap rubber duck antennas: SMA female or RP-SMA female.
nRF24+PA+LNA: SMA male.
Match or get the right adapter.
```

### Serial Commands (V4)

```
Open Serial Monitor at 115200 baud after flashing.

sweep    Fast hop across all 79 BT channels (default)
flood    Hammer the 3 BLE advertising channels
wave     Slow 5ms dwell per channel
stop     Stop jamming
status   Show current mode + packet count
```

---

## V5 — HackRF One

### Parts

| Part | Qty | Cost |
|------|-----|------|
| HackRF One | 1 | ~$340 (or clones ~$50) |
| 2.4GHz antenna | 1 | $5–30 |
| PC with Linux/Mac | 1 | For running Python script |
| (Optional) RF amplifier | 1 | ~$40–80 |

### Setup

```bash
# Ubuntu/Debian
sudo apt update
sudo apt install hackrf python3-pip
pip3 install numpy

# Verify HackRF is detected
hackrf_info

# Should show:
# Found HackRF board.
# Board ID Number: 2 (HackRF One)
# ...
```

### Usage

```bash
# Wideband mode (most powerful — covers all BT at once)
python3 bt_jammer_hackrf.py --mode wideband --power 47

# Sweep mode (hop across all 79 BT channels)
python3 bt_jammer_hackrf.py --mode sweep --power 47

# BLE only (target advertising channels)
python3 bt_jammer_hackrf.py --mode ble --power 47

# Run for 60 seconds then stop
python3 bt_jammer_hackrf.py --mode wideband --duration 60

# Press Ctrl+C to stop at any time
```

### HackRF Antenna Connection

```
Plug antenna into the ANT0 SMA port on the HackRF.
(The port labeled "ANT" — not the CLK or the USB port)

HackRF One ports:
┌────────────────────────────────────────────────────┐
│  [USB]   [ANT0]   [CLK]                           │
│           ↑                                        │
│     Your antenna goes here                         │
└────────────────────────────────────────────────────┘

For 2.4GHz: use SMA female antenna.
HackRF has SMA female jack → use SMA male on antenna.
(Standard, not RP-SMA)
```

---

## Troubleshooting

| Problem | Cause | Fix |
|---------|-------|-----|
| nRF24 not detected | Bad power / wrong pins | Check 3.3V power, verify wiring against diagram |
| Digispark not uploading | Wrong upload procedure | Don't plug in BEFORE clicking upload — plug in AFTER |
| nRF24+PA+LNA overheating | Insufficient current | Add AMS1117 regulator + 100µF cap |
| ESP32 BLE error | Library not installed | Install "NimBLE-Arduino" or "ESP32 BLE Arduino" |
| CC2500 no TX | SPI wiring reversed | Check MOSI/MISO are not swapped |
| HackRF "device not found" | Driver issue | Run `sudo hackrf_info`, install udev rules |
| Short range | PCB antenna only | Add external antenna via U.FL or SMA |
| Arduino crashes during TX | Power spike | Add 100µF cap near nRF24 VCC pin |
