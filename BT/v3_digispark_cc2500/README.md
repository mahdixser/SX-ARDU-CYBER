# V3 — Digispark ATtiny85 + CC2500

## Method
Direct CC2500 register control. GFSK FSK noise injection with 812kHz channel
bandwidth. PN9 whitening generates pseudorandom noise. Hops all 79 BT channels.
No external library needed — pure SPI bit-banging.

## Parts
- Digispark ATtiny85
- CC2500 breakout board with SMA connector
- 2.4GHz antenna (SMA female)
- Jumper wires x8

## Wiring
```
Digispark → CC2500
P1 → CS   (chip select)
P2 → SCK  (SPI clock)
P4 → SI   (MOSI)
P3 → SO   (MISO)
P0 → GDO0 (optional)
3V3 → VCC
GND → GND
```

## Why CC2500 is Better for BT Jamming
- GFSK modulation = matches BT modulation scheme exactly
- 812kHz bandwidth = wider spectral footprint per channel
- PN9 whitening = hardware pseudorandom noise generation
- Lower cost than nRF24+PA+LNA but better noise characteristics

## Antenna
SMA female antenna screws directly onto CC2500 module SMA jack.
No adapter needed.
Recommended: 2.4GHz rubber duck, 2dBi, ~$3 on AliExpress.

## Board Setup
Same as V2 — see v2_digispark_nrf24/README.md for Digispark setup.
No extra libraries needed for V3.
