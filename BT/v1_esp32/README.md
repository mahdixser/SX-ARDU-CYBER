# V1 — ESP32 BLE Jammer

## Method
BLE advertising flood across channels 37, 38, 39 (2402/2426/2480 MHz).
Sends max-rate advertising PDUs with random MAC rotation.
TX power: +9 dBm (ESP32 hardware maximum).

## Parts
- ESP32 DevKit v1 (any variant)
- USB cable

## Wiring
None. Flash and run.

## Library
`ESP32 BLE Arduino` — built in with ESP32 board package.
Or install `NimBLE-Arduino` for better performance.

## Board Setup
```
Tools → Board → ESP32 Arduino → ESP32 Dev Module
Tools → Upload Speed → 921600
Tools → Port → your COM port
```

## Antenna
If your ESP32 has a U.FL connector:
1. Remove 0Ω resistor from PCB antenna path
2. Place it on U.FL path (or bridge with solder)
3. Connect: U.FL → SMA pigtail → 2.4GHz antenna

If no U.FL: built-in PCB antenna works, range ~15m.

## Serial Monitor Output
```
========================================
  Bluetooth Jammer v1.0 — ESP32 BLE
========================================
[TX] Power set to +9 dBm (max)
[JAM ] Starting flood...
[JAM ] Pkts:   1500 | Bursts:    30 | PPS:   750 | Runtime: 2s
[JAM ] Pkts:   3800 | Bursts:    76 | PPS:   760 | Runtime: 5s
```

Send any character via Serial Monitor to stop.
