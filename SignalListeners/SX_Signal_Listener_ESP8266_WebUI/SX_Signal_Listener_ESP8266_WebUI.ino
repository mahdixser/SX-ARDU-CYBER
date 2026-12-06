#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <IRrecv.h>
#include <IRsend.h>
#include <IRutils.h>
#include <RCSwitch.h>

#define IR_RX_PIN     14
#define IR_TX_PIN     12
#define RF_RX_PIN     13
#define RF_TX_PIN     15

#define AP_SSID       "SX-Signal-Listener"
#define AP_PASS       "sxcyber123"
#define AP_CHANNEL    6

#define MAX_SIGNALS   50
#define MAX_RAW_LEN   100
#define IR_TIMEOUT_MS 50

IRrecv irrecv(IR_RX_PIN, 1024, IR_TIMEOUT_MS, true);
IRsend irsend(IR_TX_PIN);
RCSwitch rfSwitch;
ESP8266WebServer server(80);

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
bool listeningIR = true;
bool listeningRF = true;
bool capturing = true;
decode_results irResults;
String eventLog = "";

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
  if (eventLog.length() > 3000) eventLog = eventLog.substring(0, 3000);
  Serial.println(msg);
}

String irProtoName(decode_type_t p) {
  switch (p) {
    case NEC:       return "NEC";
    case SAMSUNG:   return "SAMSUNG";
    case SONY:      return "SONY";
    case RC5:       return "RC5";
    case RC6:       return "RC6";
    case PANASONIC: return "PANASONIC";
    case LG:        return "LG";
    case SHARP:     return "SHARP";
    case WHYNTER:   return "WHYNTER";
    case DISH:      return "DISH";
    case COOLIX:    return "COOLIX";
    case MITSUBISHI: return "MITSUBISHI";
    case PIONEER:   return "PIONEER";
    case DENON:     return "DENON";
    default:        return "RAW/UNKNOWN";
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
    logEvent("IR captured: " + irProtoName(s.irProtocol) + " 0x" + String((uint32_t)s.irValue, HEX));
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
      logEvent("RF captured: " + String(val) + " bits=" + String(s.rfBits) + " proto=" + String(s.rfProtocol));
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
    logEvent("IR replayed: " + irProtoName(s.irProtocol));
  } else {
    rfSwitch.enableTransmit(RF_TX_PIN);
    rfSwitch.setProtocol(s.rfProtocol > 0 ? s.rfProtocol : 1);
    rfSwitch.setPulseLength(s.rfDelay > 0 ? s.rfDelay : 350);
    for (int i = 0; i < 3; i++) {
      rfSwitch.send(s.rfValue, s.rfBits > 0 ? s.rfBits : 24);
      delay(10);
    }
    rfSwitch.disableTransmit();
    logEvent("RF replayed: " + String(s.rfValue));
  }

  delay(100);
  if (listeningIR) irrecv.enableIRIn();
  if (listeningRF) rfSwitch.enableReceive(RF_RX_PIN);
}

String htmlValue64(uint64_t v) {
  if (v == 0) return "0x0";
  return "0x" + String((uint32_t)(v >> 32), HEX) + String((uint32_t)v, HEX);
}

String buildPage(String content) {
  String html = R"rawhtml(<!DOCTYPE html>
<html>
<head>
<meta charset='UTF-8'>
<meta name='viewport' content='width=device-width,initial-scale=1'>
<title>SX Signal Listener</title>
<style>
*{margin:0;padding:0;box-sizing:border-box;}
body{background:#08080f;color:#dde0e8;font-family:'Courier New',monospace;}
.hdr{background:linear-gradient(135deg,#0f1a2e,#1a0f2e);padding:14px 20px;border-bottom:2px solid #aa00ff;display:flex;align-items:center;justify-content:space-between;}
.logo{color:#aa00ff;font-size:1.3em;font-weight:bold;letter-spacing:2px;}
.sub{color:#555;font-size:0.72em;margin-top:2px;}
.nav{display:flex;gap:6px;flex-wrap:wrap;padding:10px 20px;background:#0c0c1e;border-bottom:1px solid #1a1030;}
.nav a{color:#aa00ff;text-decoration:none;padding:5px 12px;border:1px solid #aa00ff33;border-radius:4px;font-size:0.82em;}
.nav a:hover{background:#aa00ff22;border-color:#aa00ff;}
.wrap{max-width:1000px;margin:0 auto;padding:18px;}
.card{background:#0f0f24;border:1px solid #1a1038;border-radius:8px;padding:18px;margin-bottom:14px;}
.ct{color:#aa00ff;font-size:0.95em;font-weight:bold;margin-bottom:12px;border-bottom:1px solid #1a1038;padding-bottom:7px;letter-spacing:1px;}
table{width:100%;border-collapse:collapse;}
th{color:#aa00ff;text-align:left;padding:7px 10px;border-bottom:2px solid #1a1038;font-size:0.78em;}
td{padding:6px 10px;border-bottom:1px solid #111028;font-size:0.80em;vertical-align:middle;}
tr:hover td{background:#0c0c20;}
.btn{display:inline-block;padding:5px 12px;border-radius:4px;border:none;cursor:pointer;font-family:inherit;font-size:0.80em;font-weight:bold;text-decoration:none;}
.p{background:#aa00ff;color:#fff;}.p:hover{background:#8800cc;}
.g{background:#00ff88;color:#000;}.g:hover{background:#00cc66;}
.r{background:#ff3344;color:#fff;}.r:hover{background:#cc2233;}
.b{background:#0066ff;color:#fff;}.b:hover{background:#0044cc;}
.y{background:#ffaa00;color:#000;}.y:hover{background:#cc8800;}
.log{background:#04040e;border:1px solid #1a1038;border-radius:4px;padding:10px;font-size:0.76em;line-height:1.6;max-height:220px;overflow-y:auto;white-space:pre-wrap;color:#cc88ff;}
.ir-badge{background:#1a0a2a;color:#cc88ff;border:1px solid #aa00ff44;padding:1px 7px;border-radius:10px;font-size:0.74em;}
.rf-badge{background:#0a1a2a;color:#88aaff;border:1px solid #0066ff44;padding:1px 7px;border-radius:10px;font-size:0.74em;}
.on{background:#00ff8822;color:#00ff88;border:1px solid #00ff8844;padding:1px 8px;border-radius:10px;font-size:0.74em;}
.off{background:#ff333322;color:#ff4444;border:1px solid #ff444444;padding:1px 8px;border-radius:10px;font-size:0.74em;}
.ii{background:#0c0c1e;border:1px solid #1a1038;border-radius:4px;padding:9px 14px;text-align:center;display:inline-block;min-width:100px;margin:4px;}
.il{color:#555;font-size:0.68em;margin-bottom:3px;}
.iv{color:#aa00ff;font-size:1.05em;font-weight:bold;}
.detail-row{display:flex;gap:8px;margin-bottom:6px;font-size:0.85em;}
.detail-label{color:#666;min-width:90px;}
.detail-value{color:#dde0e8;font-family:'Courier New',monospace;}
pre{background:#04040e;border:1px solid #1a1038;border-radius:4px;padding:10px;font-size:0.74em;overflow-x:auto;color:#88ff88;white-space:pre-wrap;word-break:break-all;}
</style>
</head>
<body>
<div class='hdr'>
<div><div class='logo'>📡 SX Signal Listener</div><div class='sub'>SX Ardu Cyber — ESP8266</div></div>
<div>)rawhtml";

  html += capturing ? "<span class='on'>CAPTURING</span>" : "<span class='off'>PAUSED</span>";
  html += R"rawhtml(</div></div>
<div class='nav'>
<a href='/'>Home</a>
<a href='/signals'>Signals</a>
<a href='/capture/toggle'>⏯ Toggle Capture</a>
<a href='/clear'>🗑 Clear All</a>
</div>
<div class='wrap'>)rawhtml";
  html += content;
  html += "</div></body></html>";
  return html;
}

void handleRoot() {
  String c = "<div class='card'><div class='ct'>STATUS</div>";
  c += "<div style='margin-bottom:12px'>";
  c += "<div class='ii'><div class='il'>Signals</div><div class='iv'>" + String(signalCount) + "</div></div>";
  c += "<div class='ii'><div class='il'>Uptime</div><div class='iv'>" + elapsedStr(millis()) + "</div></div>";
  c += "<div class='ii'><div class='il'>IR Listen</div><div class='iv'><span class='" + String(listeningIR ? "on'>ON" : "off'>OFF") + "</span></div></div>";
  c += "<div class='ii'><div class='il'>RF Listen</div><div class='iv'><span class='" + String(listeningRF ? "on'>ON" : "off'>OFF") + "</span></div></div>";
  c += "<div class='ii'><div class='il'>Capture</div><div class='iv'><span class='" + String(capturing ? "on'>ACTIVE" : "off'>PAUSED") + "</span></div></div>";
  c += "</div>";
  c += "<a href='/capture/toggle' class='" + String(capturing ? "btn r" : "btn g") + "'>" + (capturing ? "⏸ Pause Capture" : "▶ Resume Capture") + "</a> ";
  c += "<a href='/ir/toggle' class='btn p'>Toggle IR</a> ";
  c += "<a href='/rf/toggle' class='btn b'>Toggle RF</a> ";
  c += "<a href='/signals' class='btn y'>View Signals</a>";
  c += "</div>";
  c += "<div class='card'><div class='ct'>EVENT LOG</div><div class='log'>" + eventLog + "</div></div>";
  server.send(200, "text/html", buildPage(c));
}

void handleSignals() {
  String c = "<div class='card'><div class='ct'>CAPTURED SIGNALS (" + String(signalCount) + ")</div>";
  if (signalCount == 0) {
    c += "<p style='color:#666;padding:10px'>No signals captured yet. Make sure capture is active and point a remote at the receiver.</p>";
  } else {
    c += "<table><tr><th>#</th><th>Type</th><th>Protocol / Value</th><th>Details</th><th>Time</th><th>Actions</th></tr>";
    for (int i = signalCount - 1; i >= 0; i--) {
      CapturedSignal& s = signals[i];
      c += "<tr><td>" + String(i + 1) + "</td>";
      if (s.type == SIG_IR) {
        c += "<td><span class='ir-badge'>IR</span></td>";
        c += "<td>" + irProtoName(s.irProtocol) + "</td>";
        c += "<td>Val: 0x" + String((uint32_t)s.irValue, HEX) + " Bits:" + String(s.irBits) + "</td>";
      } else {
        c += "<td><span class='rf-badge'>RF</span></td>";
        c += "<td>" + String(s.rfValue) + "</td>";
        c += "<td>Bits:" + String(s.rfBits) + " P:" + String(s.rfProtocol) + " D:" + String(s.rfDelay) + "</td>";
      }
      c += "<td>" + String(s.timestamp) + "</td>";
      c += "<td>";
      c += "<a href='/signal?id=" + String(i) + "' class='btn p'>Detail</a> ";
      c += "<a href='/replay?id=" + String(i) + "' class='btn g'>▶ Replay</a> ";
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
  String c = "<div class='card'><div class='ct'>SIGNAL #" + String(idx + 1) + " DETAIL</div>";

  c += "<div class='detail-row'><div class='detail-label'>Type</div><div class='detail-value'>";
  c += (s.type == SIG_IR) ? "<span class='ir-badge'>IR</span>" : "<span class='rf-badge'>RF 433MHz</span>";
  c += "</div></div>";
  c += "<div class='detail-row'><div class='detail-label'>Timestamp</div><div class='detail-value'>" + String(s.timestamp) + "</div></div>";

  if (s.type == SIG_IR) {
    c += "<div class='detail-row'><div class='detail-label'>Protocol</div><div class='detail-value'>" + irProtoName(s.irProtocol) + "</div></div>";
    c += "<div class='detail-row'><div class='detail-label'>Value (HEX)</div><div class='detail-value'>0x" + String((uint32_t)s.irValue, HEX) + "</div></div>";
    c += "<div class='detail-row'><div class='detail-label'>Value (DEC)</div><div class='detail-value'>" + String((uint32_t)s.irValue) + "</div></div>";
    c += "<div class='detail-row'><div class='detail-label'>Address</div><div class='detail-value'>0x" + String(s.irAddress, HEX) + "</div></div>";
    c += "<div class='detail-row'><div class='detail-label'>Command</div><div class='detail-value'>0x" + String(s.irCommand, HEX) + "</div></div>";
    c += "<div class='detail-row'><div class='detail-label'>Bits</div><div class='detail-value'>" + String(s.irBits) + "</div></div>";
    c += "<div class='detail-row'><div class='detail-label'>Raw Length</div><div class='detail-value'>" + String(s.rawLen) + " values</div></div>";
    if (s.rawLen > 0) {
      c += "<div class='detail-row'><div class='detail-label'>Raw Data</div></div>";
      c += "<pre>";
      for (int i = 0; i < s.rawLen; i++) {
        c += String(s.rawData[i]);
        if (i < s.rawLen - 1) c += ", ";
        if ((i + 1) % 16 == 0) c += "\n";
      }
      c += "</pre>";
    }
  } else {
    c += "<div class='detail-row'><div class='detail-label'>Value (DEC)</div><div class='detail-value'>" + String(s.rfValue) + "</div></div>";
    c += "<div class='detail-row'><div class='detail-label'>Value (HEX)</div><div class='detail-value'>0x" + String(s.rfValue, HEX) + "</div></div>";
    c += "<div class='detail-row'><div class='detail-label'>Value (BIN)</div><div class='detail-value'>" + String(s.rfValue, BIN) + "</div></div>";
    c += "<div class='detail-row'><div class='detail-label'>Bit Length</div><div class='detail-value'>" + String(s.rfBits) + "</div></div>";
    c += "<div class='detail-row'><div class='detail-label'>Pulse Delay</div><div class='detail-value'>" + String(s.rfDelay) + " µs</div></div>";
    c += "<div class='detail-row'><div class='detail-label'>Protocol</div><div class='detail-value'>" + String(s.rfProtocol) + "</div></div>";
  }

  c += "<br><a href='/replay?id=" + String(idx) + "' class='btn g'>▶ REPLAY THIS SIGNAL</a> ";
  c += "<a href='/delete?id=" + String(idx) + "' class='btn r'>✕ Delete</a> ";
  c += "<a href='/signals' class='btn p'>← Back</a>";
  c += "</div>";
  server.send(200, "text/html", buildPage(c));
}

void handleReplay() {
  if (!server.hasArg("id")) { server.sendHeader("Location", "/signals"); server.send(302); return; }
  int idx = server.arg("id").toInt();
  replaySignal(idx);
  server.sendHeader("Location", "/signal?id=" + String(idx));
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
  logEvent(String("IR listen: ") + (listeningIR ? "ON" : "OFF"));
  server.sendHeader("Location", "/");
  server.send(302);
}

void handleToggleRF() {
  listeningRF = !listeningRF;
  if (listeningRF) rfSwitch.enableReceive(RF_RX_PIN);
  else rfSwitch.disableReceive();
  logEvent(String("RF listen: ") + (listeningRF ? "ON" : "OFF"));
  server.sendHeader("Location", "/");
  server.send(302);
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n[SX Signal Listener ESP8266 WebUI]");

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS, AP_CHANNEL);
  IPAddress ip = WiFi.softAPIP();
  Serial.println("AP: " + String(AP_SSID));
  Serial.println("URL: http://" + ip.toString());

  MDNS.begin("sx-signal");

  irrecv.enableIRIn();
  irsend.begin();
  rfSwitch.enableReceive(RF_RX_PIN);

  server.on("/",                handleRoot);
  server.on("/signals",         handleSignals);
  server.on("/signal",          handleSignalDetail);
  server.on("/replay",          handleReplay);
  server.on("/delete",          handleDelete);
  server.on("/clear",           handleClear);
  server.on("/capture/toggle",  handleToggleCapture);
  server.on("/ir/toggle",       handleToggleIR);
  server.on("/rf/toggle",       handleToggleRF);
  server.begin();

  logEvent("SX Signal Listener started — AP: " + String(AP_SSID));
  logEvent("IP: " + ip.toString());
}

void loop() {
  server.handleClient();
  MDNS.update();
  pollIR();
  pollRF();
  delay(5);
}
