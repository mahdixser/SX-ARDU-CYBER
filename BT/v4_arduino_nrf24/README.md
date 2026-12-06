# V4 — Arduino Nano + nRF24L01+PA+LNA (Most Powerful Microcontroller Version)

## Method
Multi-mode 2.4GHz jam. Three selectable modes via Serial:
- SWEEP: carrier wave hop across all 79 BT channels, 500µs each
- FLOOD: hammer BLE adv channels at max packet rate
- WAVE:  5ms dwell per channel, thorough coverage

TX Power: +20dBm (100mW) with the PA+LNA module.

## Parts
- Arduino Nano (or Uno / Pro Mini)
- nRF24L01+PA+LNA module with SMA jack
- AMS1117-3.3V regulator module
- 100µF + 10µF capacitors
- 2.4GHz antenna (SMA female) — 2dBi to 14dBi
- Breadboard + jumper wires

## Wiring
```
Arduino Nano    →    nRF24L01+PA+LNA
D9              →    CE
D10             →    CSN
D11 (MOSI)      →    MOSI
D12 (MISO)      →    MISO
D13 (SCK)       →    SCK

Power path:
5V (USB/VIN) → AMS1117-3.3 IN
                AMS1117-3.3 OUT ──┬── nRF24 VCC
                                  └── 100µF cap → GND
                AMS1117-3.3 GND ──── Arduino GND
                                        └── nRF24 GND
```

## Antenna Options
1. Rubber duck 2.4GHz 2dBi   — 360° coverage, range ~200m with PA
2. Panel antenna 2.4GHz 14dBi — directional, range ~500m+
3. Yagi 2.4GHz 14dBi         — narrow beam, max range

All connect directly to nRF24 SMA male jack (SMA female antenna).

## Library
RF24 by TMRh20 — Manage Libraries → search "RF24" → install

## Serial Commands (115200 baud)
```
sweep   Fast hop all 79 channels (default, most effective)
flood   Hammer BLE adv channels (best for BLE devices)
wave    5ms per channel, thorough sweep
stop    Stop all jamming
status  Show current mode + stats
```
