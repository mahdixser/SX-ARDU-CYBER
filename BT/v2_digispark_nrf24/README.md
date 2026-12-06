# V2 — Digispark ATtiny85 + nRF24L01+

## Method
Constant carrier wave on each Bluetooth channel + garbage packet injection.
Hops through all 79 BT Classic channels + 3 BLE advertising channels.
Dwell: 1ms per channel (BLE adv: 2ms).

## Parts
| Part | Where to buy | Price |
|------|-------------|-------|
| Digispark ATtiny85 | AliExpress / Amazon | ~$2 |
| nRF24L01+ (standard) | AliExpress / Amazon | ~$1 |
| OR nRF24L01+PA+LNA | AliExpress | ~$3 |
| AMS1117-3.3 module | AliExpress | ~$0.50 |
| 100µF 10V capacitor | Any electronics store | ~$0.10 |
| Mini breadboard | AliExpress | ~$1 |
| M-M jumper wires | AliExpress | ~$1 |

## Wiring

```
Digispark P0 (GPIO0) → nRF24 CE
Digispark P1 (GPIO1) → nRF24 CSN
Digispark P2 (GPIO2) → nRF24 SCK
Digispark P4 (GPIO4) → nRF24 MOSI
Digispark P3 (GPIO3) → nRF24 MISO

Power (standard nRF24):
  Digispark 3V3 → nRF24 VCC
  Digispark GND → nRF24 GND

Power (PA+LNA version — REQUIRED):
  USB 5V → AMS1117-3.3 IN
  AMS1117-3.3 OUT → nRF24 VCC (also add 100µF cap here to GND)
  AMS1117-3.3 GND → Digispark GND → nRF24 GND
```

## Digispark Pin Layout

```
         ┌─────────────────┐
     P5  │ RST          5V │  ← 5V from USB
     P3  │ ← MISO    GND  │  ← GND
     P4  │ ← MOSI    3V3  │  ← 3.3V (weak, use AMS1117 for PA module)
     P2  │ ← SCK      P1  │  ← CSN / built-in LED
     P0  │ ← CE       USB │
         └─────────────────┘
```

## nRF24L01+ Pin Layout

```
   ┌──── GND  VCC ────┐  ← power
   │     CE   CSN     │  ← control
   │     SCK  MOSI    │  ← SPI
   └──── MISO IRQ ────┘  ← data / interrupt (IRQ unused)
```

## Board Setup in Arduino IDE

```
Add URL: http://digistump.com/package_digistump_index.json
Install: Digistump AVR Boards
Select:  Digispark (Default - 16.5mhz)
```

## Upload Procedure (Critical)

```
1. Click Upload in Arduino IDE
2. WAIT until you see: "Plug in device now..."
3. THEN plug Digispark into USB
4. Programming starts automatically
5. Done in ~5 seconds
6. Unplug and replug to run sketch
```

## Library

```
RF24 by TMRh20
  → Manage Libraries → search "RF24" → install
```

## Indicator
Built-in LED (P1 / same as CSN) will flicker during operation — this is normal.
