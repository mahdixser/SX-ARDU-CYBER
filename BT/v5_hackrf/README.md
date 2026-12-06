# V5 — HackRF One (Professional SDR)

## Method
Full 20MHz wideband noise transmission. Can cover the entire 83.5MHz Bluetooth
spectrum simultaneously. Three modes: wideband, sweep, BLE-only.

## Parts
- HackRF One (or compatible clone)
- 2.4GHz antenna with SMA connector
- PC with Linux/macOS (or Windows with Zadig)
- Optional: RF amplifier for more power

## Setup
```bash
# Ubuntu/Debian
sudo apt install hackrf python3-pip
pip3 install numpy

# Verify hardware
hackrf_info

# Fix permissions (if "device not found")
sudo usermod -aG plugdev $USER
# Then log out and back in

# Install udev rules
sudo cp /usr/lib/udev/rules.d/53-hackrf.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules
```

## Antenna Connection
```
HackRF ANT0 port (SMA female) → 2.4GHz antenna (SMA male)

Port location: middle port on HackRF, labeled "ANT"
Not the CLK port, not the USB port — the middle one.
```

## Usage
```bash
# Most powerful: wideband covers all BT at once
python3 bt_jammer_hackrf.py --mode wideband --power 47

# Sweep across all 79 channels
python3 bt_jammer_hackrf.py --mode sweep --power 47

# BLE devices only
python3 bt_jammer_hackrf.py --mode ble --power 47

# 30 second run
python3 bt_jammer_hackrf.py --mode wideband --duration 30 --power 47

# Ctrl+C to stop
```

## Adding an RF Amplifier
```
HackRF ANT0 → RF amp input → RF amp output → antenna

Recommended: Mini-Circuits ZFL-2500VH+ (need 5V power for amp)
Gain: +27dB (adds ~500mW)
Frequency range: 10–2500 MHz (covers 2.4GHz)

Connection: SMA male → SMA female (direct on most amps)
Power amp separately from HackRF (5V 500mA supply).
```

## Simulation Mode
If HackRF is not connected, the script runs in simulation mode
showing what it would do without transmitting anything.
Useful for testing the script logic before using hardware.
