// ============================================================
//  Bluetooth Jammer — Version 3: Digispark ATtiny85 + CC2500
//  Method : Wideband FSK noise injection across BT channels
//  Board  : Digispark (ATtiny85)
//  Module : CC2500 RF transceiver (2.4GHz, TI chip)
// ============================================================
//
//  WHY CC2500 IS BETTER THAN nRF24 FOR JAMMING:
//    - CC2500 supports programmable channel bandwidth up to 812kHz
//    - Wider bandwidth = more spectral noise per channel
//    - Supports continuous TX with PN9 pseudorandom noise sequence
//    - Better frequency agility (faster channel switching)
//    - Native FSK/GFSK — same modulation as Bluetooth Classic
//    - Direct register control for full customization
//
//  TX POWER: Up to +1dBm (CC2500 without PA)
//  With CC2500 + RF2173 PA: up to +20dBm
//
//  ANTENNA OPTIONS:
//    CC2500 modules usually have:
//    - SMA connector (most breakout boards)
//    - U.FL connector (compact modules)
//    - PCB trace antenna (weakest)
//    Use a 2.4GHz omnidirectional antenna: 2dBi–5dBi for best range.
//
//  WIRING (see README for diagram):
//    CC2500 → Digispark ATtiny85
//    ──────────────────────────────
//    VCC  → 3V3
//    GND  → GND
//    CS   → P1   (CSN)
//    SCK  → P2   (SPI CLK)
//    MOSI → P4   (SPI MOSI)
//    MISO → P3   (SPI MISO)
//    GDO0 → P0   (optional — chip ready signal)
//
//  LIBRARIES:
//    None required — direct SPI bit-banging to CC2500 registers.
// ============================================================

#include <Arduino.h>

// ── Pins ────────────────────────────────────────────────────
#define PIN_CS    1    // P1  Chip Select (active low)
#define PIN_SCK   2    // P2  SPI Clock
#define PIN_MOSI  4    // P4  SPI Data Out
#define PIN_MISO  3    // P3  SPI Data In
#define PIN_GDO0  0    // P0  CC2500 output pin (optional)

// ── CC2500 SPI Commands ─────────────────────────────────────
#define CC2500_SRES     0x30   // Reset chip
#define CC2500_STX      0x35   // Enable TX
#define CC2500_SIDLE    0x36   // Idle state
#define CC2500_SFRX     0x3A   // Flush RX FIFO
#define CC2500_SFTX     0x3B   // Flush TX FIFO
#define CC2500_SNOP     0x3D   // No operation
#define CC2500_TXFIFO   0x7F   // TX FIFO burst write

// ── CC2500 Registers ────────────────────────────────────────
#define CC_IOCFG2     0x00
#define CC_IOCFG0     0x02
#define CC_FIFOTHR    0x03
#define CC_SYNC1      0x04
#define CC_SYNC0      0x05
#define CC_PKTLEN     0x06
#define CC_PKTCTRL1   0x07
#define CC_PKTCTRL0   0x08
#define CC_ADDR       0x09
#define CC_CHANNR     0x0A
#define CC_FSCTRL1    0x0B
#define CC_FSCTRL0    0x0C
#define CC_FREQ2      0x0D
#define CC_FREQ1      0x0E
#define CC_FREQ0      0x0F
#define CC_MDMCFG4    0x10
#define CC_MDMCFG3    0x11
#define CC_MDMCFG2    0x12
#define CC_MDMCFG1    0x13
#define CC_MDMCFG0    0x14
#define CC_DEVIATN    0x15
#define CC_MCSM1      0x16
#define CC_MCSM0      0x18
#define CC_FOCCFG     0x19
#define CC_FREND1     0x21
#define CC_FREND0     0x22
#define CC_FSCAL3     0x23
#define CC_FSCAL2     0x24
#define CC_FSCAL1     0x25
#define CC_FSCAL0     0x26
#define CC_TEST2      0x2C
#define CC_TEST1      0x2D
#define CC_TEST0      0x2E
#define CC_PATABLE    0x3E   // PA table (power settings)

// ── Bluetooth channel table ─────────────────────────────────
// BT uses channels: 2402 MHz to 2480 MHz (1 MHz steps = 79 channels)
// CC2500 base freq: 2.4GHz. Channel offset via CHANNR register.
// CC2500 channel spacing set to 1MHz = covers all BT channels
// CHANNR 0 = 2.400 GHz, we offset to start at 2.402 GHz

// Channel indices for BT Classic (0-78) + BLE adv (79,80,81)
// BLE adv: ch37=2.402GHz, ch38=2.426GHz, ch39=2.480GHz
const uint8_t BT_CH_MAP[] = {
  // BLE advertising (highest priority, hit 3x more)
  2, 2, 2, 26, 26, 26, 80, 80, 80,
  // BT Classic sweep
  2,  3,  4,  5,  6,  7,  8,  9, 10, 11,
  12, 13, 14, 15, 16, 17, 18, 19, 20, 21,
  22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
  32, 33, 34, 35, 36, 37, 38, 39, 40, 41,
  42, 43, 44, 45, 46, 47, 48, 49, 50, 51,
  52, 53, 54, 55, 56, 57, 58, 59, 60, 61,
  62, 63, 64, 65, 66, 67, 68, 69, 70, 71,
  72, 73, 74, 75, 76, 77, 78, 79, 80
};
const int BT_CH_COUNT = sizeof(BT_CH_MAP);
int chIdx = 0;

// ── Noise bytes ─────────────────────────────────────────────
uint8_t noiseBuf[64];

// ── Bit-bang SPI ────────────────────────────────────────────
void spiBegin()  { digitalWrite(PIN_CS, LOW);  delayMicroseconds(1); }
void spiEnd()    { digitalWrite(PIN_CS, HIGH); delayMicroseconds(1); }

uint8_t spiXfer(uint8_t b) {
  uint8_t recv = 0;
  for (int i = 7; i >= 0; i--) {
    digitalWrite(PIN_MOSI, (b >> i) & 1);
    digitalWrite(PIN_SCK, HIGH);
    delayMicroseconds(1);
    recv = (recv << 1) | digitalRead(PIN_MISO);
    digitalWrite(PIN_SCK, LOW);
    delayMicroseconds(1);
  }
  return recv;
}

// ── CC2500 register write ────────────────────────────────────
void ccWrite(uint8_t addr, uint8_t val) {
  spiBegin();
  spiXfer(addr & 0x3F);  // write: bit7=0
  spiXfer(val);
  spiEnd();
}

// ── CC2500 strobe command ────────────────────────────────────
uint8_t ccStrobe(uint8_t cmd) {
  spiBegin();
  uint8_t status = spiXfer(cmd);
  spiEnd();
  return status;
}

// ── Burst write to TX FIFO ───────────────────────────────────
void ccWriteFIFO(uint8_t* data, uint8_t len) {
  spiBegin();
  spiXfer(CC2500_TXFIFO | 0x40); // burst write to FIFO
  for (uint8_t i = 0; i < len; i++) spiXfer(data[i]);
  spiEnd();
}

// ── Reset CC2500 ─────────────────────────────────────────────
void ccReset() {
  digitalWrite(PIN_CS, HIGH);
  delayMicroseconds(5);
  digitalWrite(PIN_CS, LOW);
  delayMicroseconds(10);
  digitalWrite(PIN_CS, HIGH);
  delayMicroseconds(40);
  ccStrobe(CC2500_SRES);
  delay(1);
}

// ── Configure CC2500 for maximum Bluetooth disruption ────────
void ccConfigure() {
  // GDO0: assert when TX FIFO threshold reached
  ccWrite(CC_IOCFG0, 0x02);

  // No hw addr check, variable length packet, whitening on
  ccWrite(CC_PKTCTRL1, 0x00);
  ccWrite(CC_PKTCTRL0, 0x05);  // variable len, whitening (PN9 noise)

  // Base frequency: 2.400 GHz
  // F = (FREQ / 2^16) * crystal(26MHz)
  // For 2.400 GHz: FREQ = 2400000000 / (26000000 / 65536) = 0x5C4CCCh
  ccWrite(CC_FREQ2, 0x5C);
  ccWrite(CC_FREQ1, 0x4C);
  ccWrite(CC_FREQ0, 0xCC);

  // Channel spacing = 1 MHz (to step through BT channels exactly)
  // MDMCFG1[7:4] = CHANSPC_E, MDMCFG0 = CHANSPC_M
  // 1MHz spacing: E=3, M=10 → spacing = 1.0009765625 MHz ≈ 1MHz
  ccWrite(CC_MDMCFG1, 0x03);
  ccWrite(CC_MDMCFG0, 0x0A);

  // Data rate = 1 Mbps (match BT Classic data rate for max disruption)
  // DRATE_E=15, DRATE_M=0 → 1Mbps at 26MHz crystal
  ccWrite(CC_MDMCFG4, 0x1C);  // channel BW = 812kHz (widest), DRATE_E=12
  ccWrite(CC_MDMCFG3, 0x2F);  // DRATE_M

  // GFSK modulation (same as Bluetooth)
  ccWrite(CC_MDMCFG2, 0x10);  // GFSK, no sync word check

  // Maximum frequency deviation (maximum spectral spread)
  ccWrite(CC_DEVIATN, 0x62);  // ±380kHz deviation

  // PA table: maximum power (+1dBm = 0xFF for CC2500)
  uint8_t paTable[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  spiBegin();
  spiXfer(CC_PATABLE | 0x40); // burst write to PA table
  for (int i = 0; i < 8; i++) spiXfer(paTable[i]);
  spiEnd();

  // TX power: select PA table entry 7 (max)
  ccWrite(CC_FREND0, 0x17);

  // After TX, go to idle (no RX)
  ccWrite(CC_MCSM1, 0x00);
  ccWrite(CC_MCSM0, 0x18);

  // Calibration settings (from SmartRF studio)
  ccWrite(CC_FSCAL3, 0xEA);
  ccWrite(CC_FSCAL2, 0x2A);
  ccWrite(CC_FSCAL1, 0x00);
  ccWrite(CC_FSCAL0, 0x1F);
  ccWrite(CC_TEST2,  0x88);
  ccWrite(CC_TEST1,  0x31);
  ccWrite(CC_TEST0,  0x09);

  // FS calibration IF settings
  ccWrite(CC_FSCTRL1, 0x0A);  // IF = 101.5625 kHz
  ccWrite(CC_FSCTRL0, 0x00);

  // Max TX FIFO threshold
  ccWrite(CC_FIFOTHR, 0x07);
}

// ── Set channel and transmit noise ───────────────────────────
void jamOnChannel(uint8_t ch) {
  ccStrobe(CC2500_SIDLE);
  delayMicroseconds(100);

  ccWrite(CC_CHANNR, ch);
  delayMicroseconds(130);  // PLL lock time

  ccStrobe(CC2500_SFTX);   // flush TX FIFO

  // Fill TX FIFO with noise
  // Variable packet length: first byte = length
  noiseBuf[0] = 63;  // length byte (63 payload bytes)
  for (int i = 1; i < 64; i++) noiseBuf[i] = random(0, 256);

  ccWriteFIFO(noiseBuf, 64);

  ccStrobe(CC2500_STX);    // start transmitting
  delayMicroseconds(900);  // let it TX for ~900us per channel
}

// ── Setup ───────────────────────────────────────────────────
void setup() {
  pinMode(PIN_CS,   OUTPUT);
  pinMode(PIN_SCK,  OUTPUT);
  pinMode(PIN_MOSI, OUTPUT);
  pinMode(PIN_MISO, INPUT);
  pinMode(PIN_GDO0, INPUT);

  digitalWrite(PIN_CS,  HIGH);
  digitalWrite(PIN_SCK, LOW);

  ccReset();
  ccConfigure();
}

// ── Loop ────────────────────────────────────────────────────
void loop() {
  uint8_t ch = BT_CH_MAP[chIdx];
  jamOnChannel(ch);
  chIdx = (chIdx + 1) % BT_CH_COUNT;
}
