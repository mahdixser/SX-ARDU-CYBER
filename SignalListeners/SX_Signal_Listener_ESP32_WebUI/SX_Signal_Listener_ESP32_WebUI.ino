#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <IRrecv.h>
#include <IRsend.h>
#include <IRutils.h>
#include <RCSwitch.h>

#define IR_RX_PIN     15
#define IR_TX_PIN     4
#define RF_RX_PIN     18
#define RF_TX_PIN     19

#define AP_SSID       "SX-Signal-Listener"
#define AP_PASS       "sxcyber123"
#define AP_CHANNEL    6

#define MAX_SIGNALS   80
#define MAX_RAW_LEN   120
#define IR_TIMEOUT_MS 50

IRrecv irrecv(IR_RX_PIN, 1024, IR_TIMEOUT_MS, true);
IRsend irsend(IR_TX_PIN);
RCSwitch rfSwitch;
WebServer server(80);

enum SigType { SIG_IR, SIG_RF };

struct CapturedSignal {
  SigType type;
  char timestamp[16];
  unsigned long capturedAt;
  uint16_t rawData[MAX_RAW_LEN];
  uint16_t rawLen;
  decode_type_t irProtocol;
  uint64_t irValue;
  uint32_t irAddress;
  uint16_t irCommand;
  uint8_t irBits;
  unsigned long rfValue;
  unsigned int rfBits;
  unsigned int rfDelay;
  unsigned int rfProtocol;
};

CapturedSignal signals[MAX_SIGNALS];
int signalCount = 0;
bool listeningIR = true;
bool listeningRF = true;
bool capturing = true;
decode_results irResults;
String eventLog = "";
unsigned long totalIR = 0;
unsigned long totalRF = 0;

String elapsedStr(unsigned long ms) {
  unsigned long s = ms / 1000;
  unsigned long h = s / 3600;
  unsigned long m = (s % 3600) / 60;
  s = s % 60;
  char buf[12];
  snprintf(buf, sizeof(buf), "%02lu:%02lu:%02lu", h, m, s);
  return String(buf);
}

void logEvent(String msg) {
  eventLog = "[" + elapsedStr(millis()) + "] " + msg + "\n" + eventLog;
  if (eventLog.length() > 4000) eventLog = eventLog.substring(0, 4000);
  Serial.println(msg);
}

String irProtoName(decode_type_t p) {
  switch (p) {
    case NEC:        return "NEC";
    case SAMSUNG:    return "SAMSUNG";
    case SONY:       return "SONY";
    case RC5:        return "RC5";
    case RC6:        return "RC6";
    case PANASONIC:  return "PANASONIC";
    case LG:         return "LG";
    case SHARP:      return "SHARP";
    case PIONEER:    return "PIONEER";
    case DENON:      return "DENON";
    case MITSUBISHI: return "MITSUBISHI";
    case COOLIX:     return "COOLIX";
    case WHYNTER:    return "WHYNTER";
    case DISH:       return "DISH";
    case HITACHI:    return "HITACHI";
    case TOSHIBA_AC: return "TOSHIBA_AC";
    case FUJITSU_AC: return "FUJITSU_AC";
    case DAIKIN:     return "DAIKIN";
    default:         return "RAW/UNKNOWN";
  }
}

void captureTimestamp(char* buf) {
  String s = elapsedStr(millis());
  strncpy(buf, s.c_str(), 15);
  buf[15] = '\0';
}

void addSignal(CapturedSignal& sig) {
  if (signalCount >= MAX_SIGNALS) {
    for (int i = 0; i < MAX_SIGNALS - 1; i++) signals[i] = signals[i + 1];
    signals[MAX_SIGNALS - 1] = sig;
  } else {
    signals[signalCount++] = sig;
  }
}

void pollIR() {
  if (!listeningIR || !capturing) return;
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
    uint16_t rlen = min((uint16_t)irResults.rawlen, (uint16_t)MAX_RAW_LEN);
    s.rawLen = rlen;
    for (int i = 0; i < rlen; i++) s.rawData[i] = irResults.rawbuf[i] * kRawTick;
    s.rfValue = 0; s.rfBits = 0; s.rfDelay = 0; s.rfProtocol = 0;
    addSignal(s);
    totalIR++;
    logEvent("IR: " + irProtoName(s.irProtocol) + " 0x" + String((uint32_t)s.irValue, HEX) + " addr=0x" + String(s.irAddress, HEX));
    irrecv.resume();
  }
}

void pollRF() {
  if (!listeningRF || !capturing) return;
  if (rfSwitch.available()) {
    unsigned long val = rfSwitch.getReceivedValue();
    if (val != 0) {
      CapturedSignal s;
      s.type = SIG_RF;
      captureTimestamp(s.timestamp);
      s.capturedAt = millis();
      s.rfValue = val;
      s.rfBits = rfSwitch.getReceivedBitlength();
      s.rfDelay = rfSwitch.getReceivedDelay();
      s.rfProtocol = rfSwitch.getReceivedProtocol();
      s.rawLen = 0;
      s.irProtocol = UNKNOWN;
      s.irValue = 0; s.irAddress = 0; s.irCommand = 0; s.irBits = 0;
      addSignal(s);
      totalRF++;
      logEvent("RF: " + String(val) + " (0x" + String(val, HEX) + ") b=" + String(s.rfBits) + " p=" + String(s.rfProtocol));
    }
    rfSwitch.resetAvailable();
  }
}

void replaySignal(int idx) {
  if (idx < 0 || idx >= signalCount) return;
  CapturedSignal& s = signals[idx];
  rfSwitch.disableReceive();
  irrecv.disableIRIn();

  if (s.type == SIG_IR) {
    if (s.irProtocol != UNKNOWN && s.irValue != 0xFFFFFFFF && s.irValue != 0) {
      irsend.send(s.irProtocol, s.irValue, s.irBits);
    } else if (s.rawLen > 0) {
      irsend.sendRaw(s.rawData, s.rawLen, 38);
    }
    logEvent("REPLAY IR: " + irProtoName(s.irProtocol) + " 0x" + String((uint32_t)s.irValue, HEX));
  } else {
    rfSwitch.enableTransmit(RF_TX_PIN);
    rfSwitch.setProtocol(s.rfProtocol > 0 ? s.rfProtocol : 1);
    rfSwitch.setPulseLength(s.rfDelay > 0 ? s.rfDelay : 350);
    for (int i = 0; i < 3; i++) {
      rfSwitch.send(s.rfValue, s.rfBits > 0 ? s.rfBits : 24);
      delay(10);
    }
    rfSwitch.disableTransmit();
    logEvent("REPLAY RF: " + String(s.rfValue) + " (0x" + String(s.rfValue, HEX) + ")");
  }

  delay(100);
  if (listeningIR) irrecv.enableIRIn();
  if (listeningRF) rfSwitch.enableReceive(RF_RX_PIN);
}

String buildPage(String content, String activePage = "") {
  String html = R"rawhtml(<!DOCTYPE html>
<html>
<head>
<meta charset='UTF-8'>
<meta name='viewport' content='width=device-width,initial-scale=1'>
<title>SX Signal Listener — ESP32</title>
<style>
*{margin:0;padding:0;box-sizing:border-box;}
body{background:#060610;color:#dde0e8;font-family:'Courier New',monospace;}
.hdr{background:linear-gradient(135deg,#0e102a,#1e0e2e);padding:14px 20px;border-bottom:2px solid #cc00ff;display:flex;align-items:center;justify-content:space-between;}
.logo{color:#cc00ff;font-size:1.3em;font-weight:bold;letter-spacing:2px;}
.sub{color:#444;font-size:0.70em;margin-top:3px;}
.nav{display:flex;gap:5px;flex-wrap:wrap;padding:10px 20px;background:#0a0a1e;border-bottom:1px solid #160830;}
.nav a{color:#cc00ff;text-decoration:none;padding:5px 11px;border:1px solid #cc00ff33;border-radius:4px;font-size:0.80em;}
.nav a:hover,.nav a.act{background:#cc00ff22;border-color:#cc00ff;}
.wrap{max-width:1040px;margin:0 auto;padding:16px;}
.card{background:#0d0d22;border:1px solid #180830;border-radius:8px;padding:16px;margin-bottom:12px;}
.ct{color:#cc00ff;font-size:0.93em;font-weight:bold;margin-bottom:11px;border-bottom:1px solid #180830;padding-bottom:7px;letter-spacing:1px;}
table{width:100%;border-collapse:collapse;}
th{color:#cc00ff;text-align:left;padding:7px 10px;border-bottom:2px solid #180830;font-size:0.76em;white-space:nowrap;}
td{padding:6px 10px;border-bottom:1px solid #100828;font-size:0.79em;vertical-align:middle;}
tr:hover td{background:#0a0820;}
.btn{display:inline-block;padding:5px 11px;border-radius:4px;border:none;cursor:pointer;font-family:inherit;font-size:0.79em;font-weight:bold;text-decoration:none;white-space:nowrap;}
.p{background:#cc00ff;color:#fff;}.p:hover{background:#9900cc;}
.g{background:#00ff88;color:#000;}.g:hover{background:#00cc66;}
.r{background:#ff3344;color:#fff;}.r:hover{background:#cc2233;}
.b{background:#0066ff;color:#fff;}.b:hover{background:#0044cc;}
.y{background:#ffaa00;color:#000;}.y:hover{background:#cc8800;}
.o{background:#ff7700;color:#000;}.o:hover{background:#cc5500;}
.log{background:#020208;border:1px solid #180830;border-radius:4px;padding:10px;font-size:0.74em;line-height:1.65;max-height:260px;overflow-y:auto;white-space:pre-wrap;color:#dd88ff;}
.ir{background:#1a0a2e;color:#dd88ff;border:1px solid #cc00ff44;padding:1px 7px;border-radius:10px;font-size:0.73em;}
.rf{background:#0a1a2e;color:#88aaff;border:1px solid #0066ff44;padding:1px 7px;border-radius:10px;font-size:0.73em;}
.on{background:#00ff8820;color:#00ff88;border:1px solid #00ff8840;padding:1px 8px;border-radius:10px;font-size:0.73em;}
.off{background:#ff334420;color:#ff4444;border:1px solid #ff444440;padding:1px 8px;border-radius:10px;font-size:0.73em;}
.ii{background:#0a0a1e;border:1px solid #180830;border-radius:4px;padding:8px 12px;text-align:center;display:inline-block;min-width:90px;margin:3px;}
.il{color:#444;font-size:0.66em;margin-bottom:3px;}
.iv{color:#cc00ff;font-size:1.0em;font-weight:bold;}
.dl{display:flex;gap:8px;margin-bottom:7px;font-size:0.84em;align-items:flex-start;}
.dk{color:#555;min-width:110px;flex-shrink:0;}
.dv{color:#dde0e8;word-break:break-all;}
pre{background:#020208;border:1px solid #180830;border-radius:4px;padding:10px;font-size:0.72em;overflow-x:auto;color:#88ff88;white-space:pre-wrap;word-break:break-all;max-height:200px;overflow-y:auto;}
.flex{display:flex;gap:6px;flex-wrap:wrap;margin-bottom:10px;}
.sep{margin:0 4px;color:#444;}
</style>
</head>
<body>
<div class='hdr'>
<div><div class='logo'>📡 SX Signal Listener</div><div class='sub'>SX Ardu Cyber — ESP32 Edition</div></div>
<div>)rawhtml";

  html += capturing ? "<span class='on'>CAPTURING</span>" : "<span class='off'>PAUSED</span>";
  html += R"rawhtml(</div></div>
<div class='nav'>
<a href='/'>Home</a>
<a href='/signals'>Signals</a>
<a href='/capture/toggle'>⏯ Capture</a>
<a href='/ir/toggle'>IR</a>
<a href='/rf/toggle'>RF</a>
<a href='/clear'>🗑 Clear</a>
</div>
<div class='wrap'>)rawhtml";
  html += content;
  html += "</div></body></html>";
  return html;
}

void handleRoot() {
  String c = "<div class='card'><div class='ct'>STATUS</div><div class='flex'>";
  c += "<div class='ii'><div class='il'>Signals</div><div class='iv'>" + String(signalCount) + "/" + String(MAX_SIGNALS) + "</div></div>";
  c += "<div class='ii'><div class='il'>Total IR</div><div class='iv'>" + String(totalIR) + "</div></div>";
  c += "<div class='ii'><div class='il'>Total RF</div><div class='iv'>" + String(totalRF) + "</div></div>";
  c += "<div class='ii'><div class='il'>Uptime</div><div class='iv'>" + elapsedStr(millis()) + "</div></div>";
  c += "<div class='ii'><div class='il'>IR</div><div class='iv'><span class='" + String(listeningIR ? "on'>ON" : "off'>OFF") + "</span></div></div>";
  c += "<div class='ii'><div class='il'>RF</div><div class='iv'><span class='" + String(listeningRF ? "on'>ON" : "off'>OFF") + "</span></div></div>";
  c += "<div class='ii'><div class='il'>Capture</div><div class='iv'><span class='" + String(capturing ? "on'>ACTIVE" : "off'>PAUSED") + "</span></div></div>";
  c += "</div>";
  c += "<div class='flex'>";
  c += "<a href='/capture/toggle' class='btn " + String(capturing ? "o" : "g") + "'>" + (capturing ? "⏸ Pause" : "▶ Resume") + "</a>";
  c += "<a href='/ir/toggle' class='btn p'>Toggle IR</a>";
  c += "<a href='/rf/toggle' class='btn b'>Toggle RF</a>";
  c += "<a href='/signals' class='btn y'>View All Signals</a>";
  c += "<a href='/clear' class='btn r'>Clear All</a>";
  c += "</div></div>";
  c += "<div class='card'><div class='ct'>EVENT LOG</div><div class='log'>" + eventLog + "</div></div>";
  server.send(200, "text/html", buildPage(c));
}

void handleSignals() {
  String c = "<div class='card'><div class='ct'>CAPTURED SIGNALS (" + String(signalCount) + ")</div>";
  if (signalCount == 0) {
    c += "<p style='color:#555;padding:10px'>No signals captured. Ensure capture is active, then point a remote at the receiver.</p>";
  } else {
    c += "<table><tr><th>#</th><th>Type</th><th>Protocol / Value</th><th>Decoded Info</th><th>Timestamp</th><th>Actions</th></tr>";
    for (int i = signalCount - 1; i >= 0; i--) {
      CapturedSignal& s = signals[i];
      c += "<tr><td>" + String(i + 1) + "</td>";
      if (s.type == SIG_IR) {
        c += "<td><span class='ir'>IR</span></td>";
        c += "<td>" + irProtoName(s.irProtocol) + "</td>";
        c += "<td>0x" + String((uint32_t)s.irValue, HEX) + " (" + String(s.irBits) + "b) addr:0x" + String(s.irAddress, HEX) + "</td>";
      } else {
        c += "<td><span class='rf'>RF</span></td>";
        c += "<td>" + String(s.rfValue) + "</td>";
        c += "<td>0x" + String(s.rfValue, HEX) + " b=" + String(s.rfBits) + " p=" + String(s.rfProtocol) + " " + String(s.rfDelay) + "µs</td>";
      }
      c += "<td>" + String(s.timestamp) + "</td>";
      c += "<td class='flex'>";
      c += "<a href='/signal?id=" + String(i) + "' class='btn p'>Detail</a>";
      c += "<a href='/replay?id=" + String(i) + "' class='btn g'>▶</a>";
      c += "<a href='/delete?id=" + String(i) + "' class='btn r'>✕</a>";
      c += "</td></tr>";
    }
    c += "</table>";
  }
  c += "</div>";
  server.send(200, "text/html", buildPage(c));
}

void handleSignalDetail() {
  if (!server.hasArg("id")) { server.sendHeader("Location", "/signals"); server.send(302); return; }
  int idx = server.arg("id").toInt();
  if (idx < 0 || idx >= signalCount) { server.sendHeader("Location", "/signals"); server.send(302); return; }

  CapturedSignal& s = signals[idx];
  String c = "<div class='card'><div class='ct'>SIGNAL #" + String(idx + 1) + " — FULL DETAIL</div>";
  c += "<div class='dl'><div class='dk'>Type</div><div class='dv'>";
  c += (s.type == SIG_IR) ? "<span class='ir'>IR (Infrared)</span>" : "<span class='rf'>RF 433 MHz</span>";
  c += "</div></div>";
  c += "<div class='dl'><div class='dk'>Timestamp</div><div class='dv'>" + String(s.timestamp) + " (elapsed since boot)</div></div>";

  if (s.type == SIG_IR) {
    c += "<div class='dl'><div class='dk'>Protocol</div><div class='dv'>" + irProtoName(s.irProtocol) + "</div></div>";
    c += "<div class='dl'><div class='dk'>Value (HEX)</div><div class='dv'>0x" + String((uint32_t)s.irValue, HEX) + "</div></div>";
    c += "<div class='dl'><div class='dk'>Value (DEC)</div><div class='dv'>" + String((uint32_t)s.irValue) + "</div></div>";
    c += "<div class='dl'><div class='dk'>Value (BIN)</div><div class='dv'>" + String((uint32_t)s.irValue, BIN) + "</div></div>";
    c += "<div class='dl'><div class='dk'>Address</div><div class='dv'>0x" + String(s.irAddress, HEX) + " (" + String(s.irAddress) + ")</div></div>";
    c += "<div class='dl'><div class='dk'>Command</div><div class='dv'>0x" + String(s.irCommand, HEX) + " (" + String(s.irCommand) + ")</div></div>";
    c += "<div class='dl'><div class='dk'>Bits</div><div class='dv'>" + String(s.irBits) + "</div></div>";
    c += "<div class='dl'><div class='dk'>Raw Length</div><div class='dv'>" + String(s.rawLen) + " timing values</div></div>";
    if (s.rawLen > 0) {
      c += "<div class='dl'><div class='dk'>Raw Timings (µs)</div></div>";
      c += "<pre>";
      for (int i = 0; i < s.rawLen; i++) {
        c += (i % 2 == 0 ? "+" : "-");
        c += String(s.rawData[i]);
        if (i < s.rawLen - 1) c += ", ";
        if ((i + 1) % 12 == 0) c += "\n";
      }
      c += "</pre>";
      c += "<p style='color:#555;font-size:0.75em;margin-top:4px'>+ = mark (LED on), - = space (LED off)</p>";
    }
  } else {
    c += "<div class='dl'><div class='dk'>Value (DEC)</div><div class='dv'>" + String(s.rfValue) + "</div></div>";
    c += "<div class='dl'><div class='dk'>Value (HEX)</div><div class='dv'>0x" + String(s.rfValue, HEX) + "</div></div>";
    c += "<div class='dl'><div class='dk'>Value (BIN)</div><div class='dv'>" + String(s.rfValue, BIN) + "</div></div>";
    c += "<div class='dl'><div class='dk'>Bit Length</div><div class='dv'>" + String(s.rfBits) + " bits</div></div>";
    c += "<div class='dl'><div class='dk'>Pulse Delay</div><div class='dv'>" + String(s.rfDelay) + " µs</div></div>";
    c += "<div class='dl'><div class='dk'>Protocol #</div><div class='dv'>" + String(s.rfProtocol) + " (RCSwitch)</div></div>";
  }

  c += "<br><div class='flex'>";
  c += "<a href='/replay?id=" + String(idx) + "' class='btn g'>▶ REPLAY SIGNAL</a>";
  c += "<a href='/delete?id=" + String(idx) + "' class='btn r'>✕ Delete</a>";
  c += "<a href='/signals' class='btn p'>← Back</a>";
  c += "</div></div>";
  server.send(200, "text/html", buildPage(c));
}

void handleReplay() {
  if (!server.hasArg("id")) { server.sendHeader("Location", "/signals"); server.send(302); return; }
  int idx = server.arg("id").toInt();
  replaySignal(idx);
  String ref = server.hasArg("from") ? server.arg("from") : "/signal?id=" + String(idx);
  server.sendHeader("Location", ref);
  server.send(302);
}

void handleDelete() {
  if (!server.hasArg("id")) { server.sendHeader("Location", "/signals"); server.send(302); return; }
  int idx = server.arg("id").toInt();
  if (idx >= 0 && idx < signalCount) {
    for (int i = idx; i < signalCount - 1; i++) signals[i] = signals[i + 1];
    signalCount--;
    logEvent("Signal #" + String(idx + 1) + " deleted");
  }
  server.sendHeader("Location", "/signals");
  server.send(302);
}

void handleClear() {
  signalCount = 0;
  logEvent("All signals cleared");
  server.sendHeader("Location", "/");
  server.send(302);
}

void handleToggleCapture() {
  capturing = !capturing;
  logEvent(capturing ? "Capture RESUMED" : "Capture PAUSED");
  server.sendHeader("Location", "/");
  server.send(302);
}

void handleToggleIR() {
  listeningIR = !listeningIR;
  if (listeningIR) irrecv.enableIRIn();
  else irrecv.disableIRIn();
  logEvent(String("IR: ") + (listeningIR ? "ENABLED" : "DISABLED"));
  server.sendHeader("Location", "/");
  server.send(302);
}

void handleToggleRF() {
  listeningRF = !listeningRF;
  if (listeningRF) rfSwitch.enableReceive(RF_RX_PIN);
  else rfSwitch.disableReceive();
  logEvent(String("RF: ") + (listeningRF ? "ENABLED" : "DISABLED"));
  server.sendHeader("Location", "/");
  server.send(302);
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n[SX Signal Listener — ESP32 WebUI]");

  WiFi.mode(WIFI_MODE_AP);
  WiFi.softAP(AP_SSID, AP_PASS, AP_CHANNEL);
  IPAddress ip = WiFi.softAPIP();
  Serial.println("AP: " + String(AP_SSID));
  Serial.println("URL: http://" + ip.toString());

  MDNS.begin("sx-signal");

  irrecv.enableIRIn();
  irsend.begin();
  rfSwitch.enableReceive(RF_RX_PIN);

  server.on("/",               handleRoot);
  server.on("/signals",        handleSignals);
  server.on("/signal",         handleSignalDetail);
  server.on("/replay",         handleReplay);
  server.on("/delete",         handleDelete);
  server.on("/clear",          handleClear);
  server.on("/capture/toggle", handleToggleCapture);
  server.on("/ir/toggle",      handleToggleIR);
  server.on("/rf/toggle",      handleToggleRF);
  server.begin();

  logEvent("SX Signal Listener ESP32 started");
  logEvent("AP: " + String(AP_SSID) + " | IP: " + ip.toString());
}

void loop() {
  server.handleClient();
  pollIR();
  pollRF();
  delay(2);
}
