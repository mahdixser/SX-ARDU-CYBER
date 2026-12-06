#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <IRrecv.h>
#include <IRsend.h>
#include <IRutils.h>
#include <RCSwitch.h>

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_SDA      4
#define OLED_SCL      5
#define OLED_RESET    -1

#define IR_RX_PIN     14
#define IR_TX_PIN     12
#define RF_RX_PIN     13
#define RF_TX_PIN     15

#define BTN_UP        0
#define BTN_DOWN      2
#define BTN_SELECT    16

#define MAX_SIGNALS   30
#define MAX_RAW_LEN   100
#define DEBOUNCE_MS   220
#define IR_TIMEOUT_MS 50

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
IRrecv irrecv(IR_RX_PIN, 1024, IR_TIMEOUT_MS, true);
IRsend irsend(IR_TX_PIN);
RCSwitch rfSwitch;

enum SigType { SIG_IR, SIG_RF };

struct CapturedSignal {
  SigType type;
  char timestamp[16];
  unsigned long capturedAt;
  uint16_t rawData[MAX_RAW_LEN];
  uint16_t rawLen;
  decode_type_t irProtocol;
  uint64_t irValue;
  uint16_t irAddress;
  uint16_t irCommand;
  uint8_t irBits;
  unsigned long rfValue;
  unsigned int rfBits;
  unsigned int rfDelay;
  unsigned int rfProtocol;
};

CapturedSignal signals[MAX_SIGNALS];
int signalCount = 0;

enum MenuState {
  MENU_MAIN,
  MENU_LISTENING,
  MENU_LIST,
  MENU_DETAIL,
  MENU_REPLAY_CONFIRM
};

MenuState currentMenu = MENU_MAIN;
int menuIndex = 0;
int scrollOffset = 0;
int selectedSignal = -1;
bool listeningIR = true;
bool listeningRF = true;
unsigned long lastBtnTime = 0;
decode_results irResults;

String elapsedStr(unsigned long ms) {
  unsigned long s = ms / 1000;
  unsigned long h = s / 3600;
  unsigned long m = (s % 3600) / 60;
  s = s % 60;
  char buf[12];
  snprintf(buf, sizeof(buf), "%02lu:%02lu:%02lu", h, m, s);
  return String(buf);
}

String sigTypeStr(SigType t) {
  return t == SIG_IR ? "IR" : "RF";
}

String irProtoShort(decode_type_t p) {
  switch (p) {
    case NEC:      return "NEC";
    case SAMSUNG:  return "SAMS";
    case SONY:     return "SONY";
    case RC5:      return "RC5";
    case RC6:      return "RC6";
    case PANASONIC:return "PANA";
    case LG:       return "LG";
    case SHARP:    return "SHRP";
    case WHYNTER:  return "WHYN";
    case DISH:     return "DISH";
    case COOLIX:   return "CLKX";
    default:       return "RAW";
  }
}

void captureTimestamp(char* buf) {
  String s = elapsedStr(millis());
  strncpy(buf, s.c_str(), 15);
  buf[15] = '\0';
}

bool tryAddSignal(CapturedSignal& sig) {
  if (signalCount >= MAX_SIGNALS) {
    for (int i = 0; i < MAX_SIGNALS - 1; i++) signals[i] = signals[i + 1];
    signals[MAX_SIGNALS - 1] = sig;
    return true;
  }
  signals[signalCount++] = sig;
  return true;
}

void pollIR() {
  if (!listeningIR) return;
  if (irrecv.decode(&irResults)) {
    CapturedSignal s;
    s.type = SIG_IR;
    captureTimestamp(s.timestamp);
    s.capturedAt = millis();
    s.irProtocol = irResults.decode_type;
    s.irValue = irResults.value;
    s.irAddress = irResults.address;
    s.irCommand = irResults.command;
    s.irBits = irResults.bits;
    uint16_t rawLen = min((uint16_t)irResults.rawlen, (uint16_t)MAX_RAW_LEN);
    s.rawLen = rawLen;
    for (int i = 0; i < rawLen; i++) s.rawData[i] = irResults.rawbuf[i] * kRawTick;
    s.rfValue = 0; s.rfBits = 0; s.rfDelay = 0; s.rfProtocol = 0;
    tryAddSignal(s);
    irrecv.resume();
  }
}

void pollRF() {
  if (!listeningRF) return;
  if (rfSwitch.available()) {
    CapturedSignal s;
    s.type = SIG_RF;
    captureTimestamp(s.timestamp);
    s.capturedAt = millis();
    s.rfValue = rfSwitch.getReceivedValue();
    s.rfBits = rfSwitch.getReceivedBitlength();
    s.rfDelay = rfSwitch.getReceivedDelay();
    s.rfProtocol = rfSwitch.getReceivedProtocol();
    s.rawLen = 0;
    s.irProtocol = UNKNOWN;
    s.irValue = 0; s.irAddress = 0; s.irCommand = 0; s.irBits = 0;
    if (s.rfValue != 0) tryAddSignal(s);
    rfSwitch.resetAvailable();
  }
}

void replaySignal(int idx) {
  if (idx < 0 || idx >= signalCount) return;
  CapturedSignal& s = signals[idx];
  if (s.type == SIG_IR) {
    rfSwitch.disableReceive();
    irrecv.disableIRIn();
    if (s.irProtocol != UNKNOWN && s.irProtocol != RAW_TIMER &&
        s.irValue != 0xFFFFFFFF && s.irValue != 0) {
      irsend.send(s.irProtocol, s.irValue, s.irBits);
    } else if (s.rawLen > 0) {
      irsend.sendRaw(s.rawData, s.rawLen, 38);
    }
    delay(100);
    irrecv.enableIRIn();
    rfSwitch.enableReceive(RF_RX_PIN);
  } else {
    irrecv.disableIRIn();
    rfSwitch.disableReceive();
    rfSwitch.enableTransmit(RF_TX_PIN);
    for (int i = 0; i < 3; i++) {
      rfSwitch.setProtocol(s.rfProtocol > 0 ? s.rfProtocol : 1);
      rfSwitch.setPulseLength(s.rfDelay > 0 ? s.rfDelay : 350);
      rfSwitch.send(s.rfValue, s.rfBits > 0 ? s.rfBits : 24);
      delay(10);
    }
    rfSwitch.disableTransmit();
    rfSwitch.enableReceive(RF_RX_PIN);
    irrecv.enableIRIn();
  }
}

bool btnUp() {
  if (millis() - lastBtnTime < DEBOUNCE_MS) return false;
  if (digitalRead(BTN_UP) == LOW) { lastBtnTime = millis(); return true; }
  return false;
}
bool btnDown() {
  if (millis() - lastBtnTime < DEBOUNCE_MS) return false;
  if (digitalRead(BTN_DOWN) == LOW) { lastBtnTime = millis(); return true; }
  return false;
}
bool btnSel() {
  if (millis() - lastBtnTime < DEBOUNCE_MS) return false;
  if (digitalRead(BTN_SELECT) == LOW) { lastBtnTime = millis(); return true; }
  return false;
}

void drawHdr(const char* t) {
  display.fillRect(0, 0, 128, 10, WHITE);
  display.setTextColor(BLACK);
  display.setTextSize(1);
  display.setCursor(2, 1);
  display.print(t);
  display.setTextColor(WHITE);
}

void drawFtr(const char* t) {
  display.setCursor(0, 56);
  display.setTextSize(1);
  display.print(t);
}

void drawMainMenu() {
  display.clearDisplay();
  drawHdr("SX Signal Listener");
  const char* items[] = { "Listen", "Signal List", "IR On/Off", "RF On/Off" };
  int count = 4;
  for (int i = 0; i < count; i++) {
    bool sel = (i == menuIndex);
    if (sel) {
      display.fillRect(0, 11 + i * 11, 128, 11, WHITE);
      display.setTextColor(BLACK);
    } else {
      display.setTextColor(WHITE);
    }
    display.setCursor(4, 13 + i * 11);
    if (i == 2) {
      display.print(listeningIR ? "[ON]  IR Listen" : "[OFF] IR Listen");
    } else if (i == 3) {
      display.print(listeningRF ? "[ON]  RF Listen" : "[OFF] RF Listen");
    } else {
      display.print(items[i]);
    }
    display.setTextColor(WHITE);
  }
  display.setCursor(100, 13);
  display.print(String(signalCount));
  drawFtr("UP/DN:Nav SEL:OK");
  display.display();
}

void drawListenScreen() {
  display.clearDisplay();
  drawHdr("Listening...");
  display.setCursor(0, 12);
  display.print("IR: "); display.println(listeningIR ? "ON" : "OFF");
  display.print("RF: "); display.println(listeningRF ? "ON" : "OFF");
  display.print("Captured: "); display.println(signalCount);
  display.print("Uptime: "); display.println(elapsedStr(millis()));
  if (signalCount > 0) {
    display.print("Last: ");
    display.print(sigTypeStr(signals[signalCount - 1].type));
    display.print(" @");
    display.println(signals[signalCount - 1].timestamp);
  }
  drawFtr("SEL: Back");
  display.display();
}

void drawSignalList() {
  display.clearDisplay();
  drawHdr("Captured Signals");
  if (signalCount == 0) {
    display.setCursor(10, 28);
    display.println("No signals yet.");
    drawFtr("SEL: Back");
    display.display();
    return;
  }
  int visible = 5;
  for (int i = 0; i < visible; i++) {
    int idx = i + scrollOffset;
    if (idx >= signalCount) break;
    bool sel = (idx == menuIndex);
    if (sel) {
      display.fillRect(0, 11 + i * 9, 128, 9, WHITE);
      display.setTextColor(BLACK);
    } else {
      display.setTextColor(WHITE);
    }
    display.setCursor(2, 12 + i * 9);
    String line = String(idx + 1) + " " + sigTypeStr(signals[idx].type);
    if (signals[idx].type == SIG_IR) {
      line += " " + irProtoShort(signals[idx].irProtocol);
    } else {
      line += " " + String(signals[idx].rfValue, HEX);
    }
    line += " " + String(signals[idx].timestamp);
    display.print(line);
    display.setTextColor(WHITE);
  }
  drawFtr("SEL:Detail UP/DN:Nav");
  display.display();
}

void drawDetail(int idx) {
  display.clearDisplay();
  drawHdr("Signal Detail");
  CapturedSignal& s = signals[idx];
  display.setCursor(0, 12);
  display.print("Type: "); display.println(sigTypeStr(s.type));
  display.print("Time: "); display.println(s.timestamp);
  if (s.type == SIG_IR) {
    display.print("Proto: "); display.println(irProtoShort(s.irProtocol));
    display.print("Val: 0x"); display.println((uint32_t)s.irValue, HEX);
    display.print("Bits: "); display.println(s.irBits);
  } else {
    display.print("Val: "); display.println(s.rfValue);
    display.print("Bits: "); display.println(s.rfBits);
    display.print("Proto: "); display.println(s.rfProtocol);
  }
  drawFtr("SEL:Replay UP:Back");
  display.display();
}

void drawReplayConfirm(int idx) {
  display.clearDisplay();
  drawHdr("Replay Signal?");
  CapturedSignal& s = signals[idx];
  display.setCursor(0, 14);
  display.print("Type: "); display.println(sigTypeStr(s.type));
  if (s.type == SIG_IR) {
    display.print("Proto: "); display.println(irProtoShort(s.irProtocol));
    display.print("Val: 0x"); display.println((uint32_t)s.irValue, HEX);
  } else {
    display.print("Val: "); display.println(s.rfValue);
  }
  display.println("");
  display.println("SEL: REPLAY NOW");
  drawFtr("UP: Cancel");
  display.display();
}

void showReplayDone() {
  display.clearDisplay();
  drawHdr("Replayed!");
  display.setCursor(20, 28);
  display.println("Signal Sent!");
  display.display();
  delay(900);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(OLED_SDA, OLED_SCL);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);

  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(BTN_SELECT, INPUT);

  irrecv.enableIRIn();
  irsend.begin();
  rfSwitch.enableReceive(RF_RX_PIN);

  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(4, 10);
  display.println("SX Signal");
  display.setCursor(16, 32);
  display.println("Listener");
  display.setTextSize(1);
  display.setCursor(28, 54);
  display.println("ESP8266");
  display.display();
  delay(2000);
}

void loop() {
  if (currentMenu == MENU_LISTENING || currentMenu == MENU_MAIN) {
    pollIR();
    pollRF();
  }

  switch (currentMenu) {
    case MENU_MAIN:
      drawMainMenu();
      if (btnUp()) {
        if (menuIndex > 0) menuIndex--;
      }
      if (btnDown()) {
        if (menuIndex < 3) menuIndex++;
      }
      if (btnSel()) {
        if (menuIndex == 0) {
          currentMenu = MENU_LISTENING;
        } else if (menuIndex == 1) {
          currentMenu = MENU_LIST;
          menuIndex = 0;
          scrollOffset = 0;
        } else if (menuIndex == 2) {
          listeningIR = !listeningIR;
          if (listeningIR) irrecv.enableIRIn();
          else irrecv.disableIRIn();
        } else if (menuIndex == 3) {
          listeningRF = !listeningRF;
          if (listeningRF) rfSwitch.enableReceive(RF_RX_PIN);
          else rfSwitch.disableReceive();
        }
      }
      break;

    case MENU_LISTENING:
      drawListenScreen();
      if (btnSel()) {
        currentMenu = MENU_MAIN;
        menuIndex = 0;
      }
      break;

    case MENU_LIST:
      drawSignalList();
      if (signalCount == 0) {
        if (btnSel()) { currentMenu = MENU_MAIN; menuIndex = 0; }
        break;
      }
      if (btnUp()) {
        if (menuIndex > 0) menuIndex--;
        if (menuIndex < scrollOffset) scrollOffset--;
      }
      if (btnDown()) {
        if (menuIndex < signalCount - 1) menuIndex++;
        if (menuIndex >= scrollOffset + 5) scrollOffset++;
      }
      if (btnSel()) {
        selectedSignal = menuIndex;
        currentMenu = MENU_DETAIL;
      }
      break;

    case MENU_DETAIL:
      if (selectedSignal >= 0 && selectedSignal < signalCount) {
        drawDetail(selectedSignal);
      }
      if (btnUp()) {
        currentMenu = MENU_LIST;
      }
      if (btnSel()) {
        currentMenu = MENU_REPLAY_CONFIRM;
      }
      break;

    case MENU_REPLAY_CONFIRM:
      if (selectedSignal >= 0 && selectedSignal < signalCount) {
        drawReplayConfirm(selectedSignal);
      }
      if (btnUp()) {
        currentMenu = MENU_DETAIL;
      }
      if (btnSel()) {
        display.clearDisplay();
        drawHdr("Sending...");
        display.setCursor(20, 30);
        display.println("Transmitting...");
        display.display();
        replaySignal(selectedSignal);
        showReplayDone();
        currentMenu = MENU_DETAIL;
      }
      break;
  }

  delay(10);
}
