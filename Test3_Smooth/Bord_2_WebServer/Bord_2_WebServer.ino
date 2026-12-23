// =====================================================================
//  Board2_WebServer.ino  —  ESP32 ตัวที่ 2 : "หน้าบ้าน + คนจดผล"
//  - ปล่อย Wi-Fi ของตัวเอง (SoftAP) ชื่อ GantryLab → เปิด http://192.168.4.1
//    ไม่ต้องพึ่งเราเตอร์/เน็ตของมหาลัย = ไม่หลุดตอนพรีเซนต์
//  - เว็บสั่งงาน + กราฟสด + ตารางผล + สรุปเปรียบเทียบ open vs closed
//  - คุยกับ Board1 ผ่าน ESP-NOW (มี ACK + ส่งซ้ำ + กันคำสั่งซ้ำ)
//  - เก็บผลการทดลองลง flash (LittleFS) ไฟดับก็ไม่หาย, โหลด CSV ได้
//  - ไฟสถานะ: LED บนบอร์ด (GPIO2) หรือต่อ LED เพิ่ม: GPIO2 → R 220Ω → ขายาว LED, ขาสั้น → GND
//             ติดค้าง = รับข้อมูลจาก Board1 ได้แล้ว, กะพริบ = กำลังรอ Board1
//
//  ใช้ได้กับ ESP32 Arduino core 2.0.x และ 3.x  (บอร์ด: "ESP32 Dev Module")
//  ไม่ต้องลงไลบรารีเพิ่ม (WebServer / LittleFS / Preferences มากับ core)
// =====================================================================
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <Preferences.h>
#include <LittleFS.h>
#include "protocol.h"
#include "web_page.h"

// ----------------------------- Wi-Fi ---------------------------------
const char* AP_SSID = "GantryLab";      // เปลี่ยนชื่อได้ (กลุ่มอื่นในแล็บจะได้ไม่ซ้ำ)
const char* AP_PASS = "gantry1234";     // อย่างน้อย 8 ตัว
constexpr int AP_MAX_CLIENTS = 4;

// ----------------------------- ไฟสถานะ -------------------------------
constexpr int  PIN_LED = 2;              // LED บนบอร์ด ESP32 DevKit ส่วนใหญ่
constexpr bool LED_ACTIVE_HIGH = true;   // ถ้าไฟติด/ดับกลับด้าน เปลี่ยนเป็น false

// ----------------------------- ขนาดบัฟเฟอร์ ---------------------------
constexpr int      RING_N         = 400;   // เก็บข้อมูลสดย้อนหลัง 8 วิ (50 Hz)
constexpr int      MAX_PER_POLL   = 120;
constexpr int      LOG_N          = 30;
constexpr int      MAX_RESULTS    = 400;
constexpr int      CMDQ_N         = 8;
constexpr uint32_t CMD_RESEND_MS  = 60;    // ส่งคำสั่งซ้ำทุก 60 ms จนกว่าจะได้ ACK
constexpr uint32_t CMD_EXPIRE_MS  = 2500;  // เกินนี้ทิ้ง (กันคำสั่งค้างไปโผล่ทีหลัง)
constexpr uint32_t HELLO_MS       = 250;
constexpr uint32_t B1_TIMEOUT_MS  = 1000;
constexpr uint16_t REC_MAGIC = 0x5253, REC_VER = 1;

// ---- ชนิดข้อมูล (ต้องอยู่ก่อนฟังก์ชันแรก) ----
struct RxPkt     { uint8_t mac[6]; uint8_t len; int8_t rssi; uint8_t data[250]; };
struct Sample    { uint32_t idx; Telemetry tm; };
struct LogEntry  { uint32_t id; uint8_t level; uint8_t src; char text[120]; };
struct PendCmd   { uint8_t topic; uint8_t len; uint8_t data[64]; uint32_t seq, created, lastSend; uint16_t tries; };
struct ResultRec { uint16_t magic, ver; uint32_t epoch; uint32_t b1Session; TestResult r; };

// steps/mm, หัวราง, ท้ายราง, CoM, ζ1, ω2, ζ2, a limit, v limit, แกนไจโร, กลับมุม, กลับทิศ,
// opts (0 = ยังไม่ใช้ Limit switch), พัลส์/รอบ, rpm สูงสุด, เผื่อท้ายราง
const CtrlConfig CFG_DEFAULT = { 40.0f, -5.0f, 300.0f, 20.0f, 0.5f, 4.0f, 1.0f, 3000.0f, 450.0f, 0, 0, 0,
                                 0, 400, 600, 20.0f };

WebServer     server(80);
Preferences   prefs;
QueueHandle_t rxQueue;
uint32_t      mySession;
const uint8_t BCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// ลิงก์กับ Board1
uint8_t   b1Mac[6] = {0};
bool      b1Peer = false, b1Online = false;
uint32_t  b1Session = 0, lastRxMs = 0, tmLastSeq = 0;
uint32_t  winRecv = 0, winLost = 0, lossWinStart = 0;
float     lossPct = 0;
int       rssiAvg = 0;
Telemetry latest;
bool      haveLatest = false;

Sample    ring[RING_N];
uint32_t  nextIdx = 1;
LogEntry  logs[LOG_N];
uint32_t  nextLogId = 1;

PendCmd   cmdQ[CMDQ_N];
int       qHead = 0, qCount = 0;
uint32_t  cmdSeq = 0;

CtrlConfig cfg;
bool      cfgSynced = false;
uint32_t  cfgSeq = 0, lastCfgTry = 0;

ResultRec results[MAX_RESULTS];
int       resultCount = 0;
uint32_t  resultsVer = 1, ackSession = 0, ackRunId = 0;
bool      fsOk = false;
uint32_t  epochBase = 0;     // เวลาจริงจากเบราว์เซอร์ (ESP32 ไม่มีนาฬิกา)

// =====================================================================
void addLog(uint8_t level, uint8_t src, const char* text) {
  LogEntry& e = logs[nextLogId % LOG_N];
  e.id = nextLogId++; e.level = level; e.src = src;
  strncpy(e.text, text, sizeof(e.text) - 1); e.text[sizeof(e.text) - 1] = 0;
  Serial.printf("[%s] %s\n", src ? "B1" : "B2", e.text);
}

uint32_t nowEpoch() { return epochBase ? epochBase + millis() / 1000 : 0; }

// ----------------------------- ESP-NOW --------------------------------
void onEspNowRecv(ESPNOW_RECV_ARGS) {                 // Wi-Fi task → โยนเข้าคิว
  if (len < (int)sizeof(PktHeader) || len > 250) return;
  RxPkt p; memcpy(p.mac, ESPNOW_SRC_MAC, 6); p.len = len; p.rssi = ESPNOW_RSSI;
  memcpy(p.data, data, len);
  xQueueSend(rxQueue, &p, 0);
}

bool sendTo(const uint8_t* mac, uint8_t topic, uint32_t seq, const void* pl, size_t len) {
  uint8_t buf[250];
  PktHeader h = {PROTO_MAGIC, PROTO_VER, topic, mySession, seq};
  memcpy(buf, &h, sizeof(h));
  if (len) memcpy(buf + sizeof(h), pl, len);
  return esp_now_send(mac, buf, sizeof(h) + len) == ESP_OK;
}

void addPeer(const uint8_t* mac) {
  if (esp_now_is_peer_exist(mac)) return;
  esp_now_peer_info_t pi; memset(&pi, 0, sizeof(pi));
  memcpy(pi.peer_addr, mac, 6);
  pi.channel = 0; pi.ifidx = WIFI_IF_AP; pi.encrypt = false;
  esp_now_add_peer(&pi);
}

// ----------------------------- คิวคำสั่ง (มี ACK) -----------------------
bool isAcked(uint32_t seq) {
  return haveLatest && latest.cmdSession == mySession && latest.lastCmdSeq >= seq;
}

uint32_t enqueueCmd(uint8_t topic, const void* data, uint8_t len, bool urgent) {
  if (urgent) { qHead = 0; qCount = 0; }               // STOP ลัดคิว ล้างคำสั่งที่ค้างทิ้ง
  if (qCount >= CMDQ_N) return 0;
  PendCmd& c = cmdQ[(qHead + qCount) % CMDQ_N];
  qCount++;
  c.topic = topic; c.len = len; if (len) memcpy(c.data, data, len);
  c.seq = ++cmdSeq; c.created = millis(); c.lastSend = 0; c.tries = 0;
  if (urgent && b1Peer) {
    for (int i = 0; i < 3; i++) sendTo(b1Mac, topic, c.seq, data, len);
    c.lastSend = millis();
  }
  return c.seq;
}

bool configQueued() {
  for (int i = 0; i < qCount; i++) if (cmdQ[(qHead + i) % CMDQ_N].topic == TOPIC_CMD_CONFIG) return true;
  return false;
}

void enqueueConfig() {
  lastCfgTry = millis();
  uint32_t s = enqueueCmd(TOPIC_CMD_CONFIG, &cfg, sizeof(cfg), false);
  if (s) cfgSeq = s;
}

void processCmdQueue() {
  while (qCount > 0) {
    PendCmd& c = cmdQ[qHead];
    bool done = false;
    if (isAcked(c.seq)) {
      if (c.seq == cfgSeq) cfgSynced = true;
      done = true;
    } else if (millis() - c.created > CMD_EXPIRE_MS) {
      addLog(1, 0, "คำสั่งหมดเวลา: Board1 ไม่ตอบ");
      done = true;
    }
    if (done) { qHead = (qHead + 1) % CMDQ_N; qCount--; continue; }
    if (b1Peer && millis() - c.lastSend >= CMD_RESEND_MS) {
      sendTo(b1Mac, c.topic, c.seq, c.data, c.len);
      c.lastSend = millis(); c.tries++;
    }
    break;
  }
}

// ----------------------------- ผลการทดลอง -----------------------------
void rewriteResults() {
  if (!fsOk) return;
  File f = LittleFS.open("/results.bin", FILE_WRITE);
  if (!f) return;
  for (int i = 0; i < resultCount; i++) f.write((const uint8_t*)&results[i], sizeof(ResultRec));
  f.close();
}

void loadResults() {
  resultCount = 0;
  if (!fsOk || !LittleFS.exists("/results.bin")) return;
  File f = LittleFS.open("/results.bin", FILE_READ);
  if (!f) return;
  ResultRec rec;
  while (f.read((uint8_t*)&rec, sizeof(rec)) == sizeof(rec)) {
    if (rec.magic != REC_MAGIC || rec.ver != REC_VER) continue;
    if (resultCount < MAX_RESULTS) results[resultCount++] = rec;
    else { memmove(results, results + 1, sizeof(ResultRec) * (MAX_RESULTS - 1)); results[MAX_RESULTS - 1] = rec; }
  }
  f.close();
}

void storeResult(const TestResult& r, uint32_t sess) {
  ackSession = sess; ackRunId = r.runId;                 // HELLO รอบถัดไปจะ ACK ให้ Board1
  for (int i = resultCount - 1; i >= 0 && i >= resultCount - 20; i--)
    if (results[i].b1Session == sess && results[i].r.runId == r.runId) return;   // ซ้ำ
  if (resultCount >= MAX_RESULTS) { addLog(2, 0, "ผลเต็ม 400 รายการ: โหลด CSV แล้วกดล้าง"); return; }
  ResultRec rec; rec.magic = REC_MAGIC; rec.ver = REC_VER; rec.epoch = nowEpoch(); rec.b1Session = sess; rec.r = r;
  results[resultCount++] = rec;
  resultsVer++;
  if (fsOk) {
    File f = LittleFS.open("/results.bin", FILE_APPEND);
    if (f) { f.write((const uint8_t*)&rec, sizeof(rec)); f.close(); }
  }
}

// ----------------------------- รับข้อมูลจาก Board1 ---------------------
void processRx() {
  RxPkt p;
  while (xQueueReceive(rxQueue, &p, 0) == pdTRUE) {
    PktHeader h; memcpy(&h, p.data, sizeof(h));
    if (h.magic != PROTO_MAGIC || h.ver != PROTO_VER || h.topic < 0x80) continue;
    const uint8_t* pl = p.data + sizeof(h);
    int plen = p.len - (int)sizeof(h);
    char buf[120];

    if (!b1Peer || memcmp(p.mac, b1Mac, 6) != 0) {       // จับคู่อัตโนมัติจาก MAC ผู้ส่ง
      if (b1Peer && esp_now_is_peer_exist(b1Mac)) esp_now_del_peer(b1Mac);
      memcpy(b1Mac, p.mac, 6); addPeer(b1Mac); b1Peer = true;
      snprintf(buf, sizeof(buf), "พบ Board1 %02X:%02X:%02X:%02X:%02X:%02X",
               p.mac[0], p.mac[1], p.mac[2], p.mac[3], p.mac[4], p.mac[5]);
      addLog(0, 0, buf);
    }
    if (h.session != b1Session) {                         // Board1 บูตใหม่ → ส่งค่าตั้งไปให้
      b1Session = h.session; tmLastSeq = 0; cfgSynced = false;
      addLog(0, 0, "Board1 เริ่มทำงาน → ส่งค่าตั้ง");
      enqueueConfig();
    }
    lastRxMs = millis();
    if (!b1Online) { b1Online = true; addLog(0, 0, "Board1 ออนไลน์"); }
    if (p.rssi) rssiAvg = rssiAvg ? (rssiAvg * 7 + p.rssi) / 8 : p.rssi;

    switch (h.topic) {
      case TOPIC_TELEMETRY:
        if (plen >= (int)sizeof(Telemetry)) {
          Telemetry tm; memcpy(&tm, pl, sizeof(tm));
          if (tmLastSeq && h.seq > tmLastSeq + 1 && h.seq - tmLastSeq < 1000) winLost += h.seq - tmLastSeq - 1;
          winRecv++; tmLastSeq = h.seq;
          latest = tm; haveLatest = true;
          Sample& s = ring[nextIdx % RING_N]; s.idx = nextIdx++; s.tm = tm;
        }
        break;
      case TOPIC_RESULT:
        if (plen >= (int)sizeof(TestResult)) {
          TestResult r; memcpy(&r, pl, sizeof(r));
          storeResult(r, h.session);
        }
        break;
      case TOPIC_LOG: {
        LogPayload lp; memset(&lp, 0, sizeof(lp));
        memcpy(&lp, pl, plen < (int)sizeof(lp) ? plen : sizeof(lp));
        lp.text[sizeof(lp.text) - 1] = 0;
        addLog(lp.level, 1, lp.text);
        break;
      }
    }
  }
}

// ----------------------------- ค่าตั้ง ---------------------------------
void loadConfig() {
  cfg = CFG_DEFAULT;
  prefs.begin("gantry", false);
  size_t n = prefs.getBytesLength("cfg");
  if (n == sizeof(CtrlConfig)) prefs.getBytes("cfg", &cfg, sizeof(cfg));
  else if (n == CTRL_CONFIG_V2_SIZE) {             // ค่าตั้งจากเวอร์ชันก่อน → ใช้ต่อ ส่วนที่เพิ่มใหม่ใช้ค่าเริ่มต้น
    prefs.getBytes("cfg", &cfg, CTRL_CONFIG_V2_SIZE);
    cfg.opts = 0;
  }
  prefs.end();
}
void saveConfig() {
  prefs.begin("gantry", false);
  prefs.putBytes("cfg", &cfg, sizeof(cfg));
  prefs.end();
}

// =====================================================================
//  เว็บ
// =====================================================================
void jsonStr(String& o, const char* s) {
  o += '"';
  for (; *s; s++) {
    char c = *s;
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  o += '"';
}

float fin(float v) { return isfinite(v) ? v : 0; }

void appendSample(String& o, uint32_t idx, const Telemetry& t) {
  char b[200];
  snprintf(b, sizeof(b), "[%lu,%lu,%lu,%.3f,%.2f,%.1f,%.3f,%.2f,%.3f,%.0f,%u,%u,%u,%u,%u,%u]",
           (unsigned long)idx, (unsigned long)t.t_ms, (unsigned long)t.runId, fin(t.run_t), fin(t.x_mm),
           fin(t.v_mms), fin(t.theta_deg), fin(t.omega_dps), fin(t.amp_deg), fin(t.a_mms2),
           t.state, t.mode, t.flags, t.i2cErr, t.loopMaxUs, t.flags2);
  o += b;
}

void sendJsonCode(const String& s, int code) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", s);
}
void sendJson(const String& s) { sendJsonCode(s, 200); }
void replyOk()                { sendJson("{\"ok\":true}"); }
void replyErr(const char* e)  { String o = "{\"ok\":false,\"err\":"; jsonStr(o, e); o += "}"; sendJson(o); }
float argF(const char* k, float def) { return server.hasArg(k) ? server.arg(k).toFloat() : def; }

void handleRoot() {
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleState() {
  uint32_t since = strtoul(server.arg("since").c_str(), nullptr, 10);
  uint32_t logSince = strtoul(server.arg("log").c_str(), nullptr, 10);
  if (!epochBase && server.hasArg("ts")) {
    uint32_t ts = strtoul(server.arg("ts").c_str(), nullptr, 10);
    if (ts > 1600000000UL) epochBase = ts - millis() / 1000;
  }
  String o; o.reserve(12000);
  char b[260];
  snprintf(b, sizeof(b),
           "{\"boot\":%lu,\"up\":%lu,\"b1\":%d,\"age\":%ld,\"rssi\":%d,\"loss\":%.1f,\"cl\":%d,\"q\":%d,"
           "\"cfgOk\":%d,\"rv\":%lu,\"nres\":%d,\"fs\":%d,\"mac\":\"%02X:%02X:%02X:%02X:%02X:%02X\",\"tm\":",
           (unsigned long)mySession, (unsigned long)(millis() / 1000), b1Online ? 1 : 0,
           b1Peer ? (long)(millis() - lastRxMs) : -1L, rssiAvg, lossPct, WiFi.softAPgetStationNum(), qCount,
           cfgSynced ? 1 : 0, (unsigned long)resultsVer, resultCount, fsOk ? 1 : 0,
           b1Mac[0], b1Mac[1], b1Mac[2], b1Mac[3], b1Mac[4], b1Mac[5]);
  o += b;
  if (haveLatest) appendSample(o, nextIdx - 1, latest); else o += "null";

  // ข้อมูลสดตั้งแต่ since (เบราว์เซอร์จำตำแหน่งไว้ → ไม่หาย ไม่ซ้ำ)
  uint32_t oldest = nextIdx > (uint32_t)RING_N ? nextIdx - RING_N : 1;
  uint32_t from = since + 1;
  bool gap = false;
  if (since == 0) from = nextIdx > (uint32_t)MAX_PER_POLL ? nextIdx - MAX_PER_POLL : 1;
  else if (from < oldest) { gap = true; from = oldest; }
  if (from < oldest) from = oldest;
  if (from > nextIdx) from = nextIdx;
  uint32_t to = nextIdx;                                  // exclusive
  if (to - from > (uint32_t)MAX_PER_POLL) to = from + MAX_PER_POLL;
  o += ",\"gap\":"; o += gap ? "1" : "0";
  o += ",\"s\":[";
  for (uint32_t i = from; i < to; i++) {
    if (i != from) o += ',';
    appendSample(o, i, ring[i % RING_N].tm);
  }
  o += "],\"last\":"; o += String((unsigned long)(to - 1));

  o += ",\"logs\":[";
  uint32_t lfrom = logSince + 1;
  if (nextLogId > (uint32_t)LOG_N && lfrom < nextLogId - LOG_N) lfrom = nextLogId - LOG_N;
  bool first = true;
  for (uint32_t id = lfrom; id < nextLogId; id++) {
    const LogEntry& e = logs[id % LOG_N];
    if (!first) o += ',';
    first = false;
    snprintf(b, sizeof(b), "[%lu,%u,%u,", (unsigned long)e.id, e.level, e.src);
    o += b; jsonStr(o, e.text); o += ']';
  }
  o += "]}";
  sendJson(o);
}

void handleCmd() {
  String c = server.arg("c");
  if (c == "stop") { enqueueCmd(TOPIC_CMD_STOP, nullptr, 0, true); addLog(1, 0, "ส่ง STOP"); replyOk(); return; }
  if (!b1Online) { replyErr("Board1 ออฟไลน์ (เช็กไฟเลี้ยง/ช่อง Wi-Fi)"); return; }
  uint32_t seq = 0;
  if (c == "jog" || c == "goto") {
    MovePayload m;
    m.value_mm  = constrain(argF(c == "jog" ? "d" : "p", 0), -1000.0f, 1000.0f);
    m.speed_mms = constrain(argF("sp", 50), 1.0f, 2000.0f);
    seq = enqueueCmd(c == "jog" ? TOPIC_CMD_JOG : TOPIC_CMD_GOTO, &m, sizeof(m), false);
  } else if (c == "zero") {
    seq = enqueueCmd(TOPIC_CMD_ZERO, nullptr, 0, false);
  } else if (c == "calib") {
    seq = enqueueCmd(TOPIC_CMD_CALIB, nullptr, 0, false);
  } else if (c == "home") {
    seq = enqueueCmd(TOPIC_CMD_HOME, nullptr, 0, false);
  } else if (c == "run") {
    RunParams p; memset(&p, 0, sizeof(p));
    p.mode      = argF("mode", 0) > 0.5f ? MODE_CLOSED : MODE_OPEN;
    p.opts      = (argF("ret", 1) > 0.5f ? RUN_OPT_RETURN : 0) | (argF("toend", 1) > 0.5f ? RUN_OPT_TO_END : 0);
    p.mass_g    = (uint16_t)constrain(argF("mass", 100), 0.0f, 10000.0f);
    p.rope_mm   = (uint16_t)constrain(argF("rope", 200), 20.0f, 2000.0f);
    p.trial     = (uint16_t)constrain(argF("trial", 1), 0.0f, 999.0f);
    p.dist_mm   = constrain(argF("dist", 250), -1000.0f, 1000.0f);
    p.vmax_mms  = constrain(argF("vmax", 80), 5.0f, 2000.0f);
    p.amax_mms2 = constrain(argF("amax", 800), 10.0f, 20000.0f);
    p.thr_deg   = constrain(argF("thr", 1.0f), 0.2f, 10.0f);
    p.hold_s    = constrain(argF("hold", 1.0f), 0.2f, 10.0f);
    p.timeout_s = constrain(argF("tout", 40), 3.0f, 300.0f);
    seq = enqueueCmd(TOPIC_CMD_RUN, &p, sizeof(p), false);
  } else { replyErr("ไม่รู้จักคำสั่ง"); return; }
  if (!seq) { replyErr("คิวคำสั่งเต็ม รอแป๊บ"); return; }
  replyOk();
}

void cfgJson(String& o) {
  char b[480];
  snprintf(b, sizeof(b),
           "{\"spm\":%.3f,\"smin\":%.1f,\"smax\":%.1f,\"com\":%.1f,\"z1\":%.3f,\"wc\":%.3f,\"z2\":%.3f,"
           "\"alim\":%.0f,\"vlim\":%.0f,\"axis\":%u,\"ginv\":%u,\"dinv\":%u,"
           "\"lim\":%u,\"ppr\":%u,\"rpm\":%u,\"emar\":%.1f,\"synced\":%d}",
           cfg.steps_per_mm, cfg.soft_min_mm, cfg.soft_max_mm, cfg.com_offset_mm, cfg.zeta_swing, cfg.wc,
           cfg.zeta_cart, cfg.a_limit_mms2, cfg.v_limit_mms, cfg.gyro_axis, cfg.gyro_invert, cfg.dir_invert,
           (cfg.opts & CFG_OPT_LIMITS) ? 1 : 0, cfg.pulses_per_rev, cfg.max_rpm, cfg.end_margin_mm,
           cfgSynced ? 1 : 0);
  o += b;
}

void handleConfigGet() { String o; cfgJson(o); sendJson(o); }

void handleConfigPost() {
  if (server.hasArg("reset")) cfg = CFG_DEFAULT;
  cfg.steps_per_mm  = constrain(argF("spm",  cfg.steps_per_mm), 1.0f, 2000.0f);
  cfg.soft_min_mm   = constrain(argF("smin", cfg.soft_min_mm), -2000.0f, 2000.0f);
  cfg.soft_max_mm   = constrain(argF("smax", cfg.soft_max_mm), -2000.0f, 2000.0f);
  cfg.com_offset_mm = constrain(argF("com",  cfg.com_offset_mm), 0.0f, 500.0f);
  cfg.zeta_swing    = constrain(argF("z1",   cfg.zeta_swing), 0.05f, 2.0f);
  cfg.wc            = constrain(argF("wc",   cfg.wc), 0.5f, 20.0f);
  cfg.zeta_cart     = constrain(argF("z2",   cfg.zeta_cart), 0.1f, 3.0f);
  cfg.a_limit_mms2  = constrain(argF("alim", cfg.a_limit_mms2), 100.0f, 20000.0f);
  cfg.v_limit_mms   = constrain(argF("vlim", cfg.v_limit_mms), 10.0f, 2000.0f);
  cfg.gyro_axis     = (uint8_t)constrain((int)argF("axis", cfg.gyro_axis), 0, 2);
  cfg.gyro_invert   = argF("ginv", cfg.gyro_invert) > 0.5f ? 1 : 0;
  cfg.dir_invert    = argF("dinv", cfg.dir_invert) > 0.5f ? 1 : 0;
  bool lim = argF("lim", (cfg.opts & CFG_OPT_LIMITS) ? 1 : 0) > 0.5f;
  cfg.opts = lim ? (cfg.opts | CFG_OPT_LIMITS) : (cfg.opts & ~CFG_OPT_LIMITS);
  cfg.pulses_per_rev = (uint16_t)constrain(argF("ppr", cfg.pulses_per_rev), 200.0f, 51200.0f);
  cfg.max_rpm        = (uint16_t)constrain(argF("rpm", cfg.max_rpm), 30.0f, 3000.0f);
  cfg.end_margin_mm  = constrain(argF("emar", cfg.end_margin_mm), 0.0f, 200.0f);
  if (cfg.soft_max_mm <= cfg.soft_min_mm + 10) cfg.soft_max_mm = cfg.soft_min_mm + 10;
  saveConfig();
  cfgSynced = false;
  enqueueConfig();
  addLog(0, 0, "บันทึกค่าตั้งแล้ว → ส่งให้ Board1");
  String o; cfgJson(o); sendJson(o);
}

void appendResultJson(String& o, int i) {
  const ResultRec& rr = results[i]; const TestResult& r = rr.r;
  char b[420];
  snprintf(b, sizeof(b),
           "{\"i\":%d,\"ep\":%lu,\"run\":%lu,\"mode\":%u,\"set\":%u,\"end\":%u,\"sl\":%u,\"m\":%u,\"r\":%u,\"tr\":%u,"
           "\"d\":%.1f,\"v\":%.0f,\"a\":%.0f,\"T\":%.3f,\"mm\":%.3f,\"ma\":%.3f,\"st\":%.3f,\"tt\":%.3f,"
           "\"fe\":%.2f,\"ov\":%.2f,\"th\":%.2f,\"ac\":%.0f}",
           i, (unsigned long)rr.epoch, (unsigned long)r.runId, r.mode, r.settled, r.endReason, r.softLimitHit,
           r.mass_g, r.rope_mm, r.trial, fin(r.dist_mm), fin(r.vmax_mms), fin(r.amax_mms2), fin(r.profile_s),
           fin(r.maxSwingMove_deg), fin(r.maxSwingAfter_deg), fin(r.settle_s), fin(r.total_s),
           fin(r.finalErr_mm), fin(r.overshoot_mm), fin(r.thr_deg), fin(r.maxAccel_mms2));
  o += b;
}

void handleResults() {
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");
  String o; o.reserve(2400);
  o += "[";
  for (int i = 0; i < resultCount; i++) {
    if (i) o += ',';
    appendResultJson(o, i);
    if (o.length() > 1800) { server.sendContent(o); o = ""; }
  }
  o += "]";
  server.sendContent(o);
  server.sendContent("");
}

void handleResultsCsv() {
  server.sendHeader("Content-Disposition", "attachment; filename=\"gantry_results.csv\"");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/csv; charset=utf-8", "");
  String o; o.reserve(2400);
  o += "\xEF\xBB\xBF";   // BOM ให้ Excel อ่านภาษาไทยออก
  o += "no,epoch,run_id,mode,mass_g,rope_mm,trial,dist_mm,vmax_mms,amax_mms2,profile_s,"
       "max_swing_moving_deg,max_swing_after_deg,settle_s,settle_type,total_s,thr_deg,"
       "final_err_mm,overshoot_mm,max_accel_mms2,end_reason,soft_limit\r\n";
  static const char* settleTxt[] = {"none", "measured", "estimated"};
  static const char* endTxt[] = {"ok", "timeout", "user_stop", "soft_limit", "sensor", "not_still", "limit_switch"};
  char b[360];
  for (int i = 0; i < resultCount; i++) {
    const ResultRec& rr = results[i]; const TestResult& r = rr.r;
    snprintf(b, sizeof(b), "%d,%lu,%lu,%s,%u,%u,%u,%.1f,%.0f,%.0f,%.3f,%.3f,%.3f,%.3f,%s,%.3f,%.2f,%.2f,%.2f,%.0f,%s,%u\r\n",
             i + 1, (unsigned long)rr.epoch, (unsigned long)r.runId, r.mode == MODE_CLOSED ? "closed" : "open",
             r.mass_g, r.rope_mm, r.trial, r.dist_mm, r.vmax_mms, r.amax_mms2, r.profile_s,
             r.maxSwingMove_deg, r.maxSwingAfter_deg, r.settle_s, settleTxt[r.settled < 3 ? r.settled : 0],
             r.total_s, r.thr_deg, r.finalErr_mm, r.overshoot_mm, r.maxAccel_mms2,
             endTxt[r.endReason < 7 ? r.endReason : 0], r.softLimitHit);
    o += b;
    if (o.length() > 1800) { server.sendContent(o); o = ""; }
  }
  server.sendContent(o);
  server.sendContent("");
}

void handleResultDel() {
  int i = server.arg("i").toInt();
  if (i < 0 || i >= resultCount) { replyErr("ไม่มีรายการนี้"); return; }
  memmove(results + i, results + i + 1, sizeof(ResultRec) * (resultCount - i - 1));
  resultCount--; resultsVer++;
  rewriteResults();
  replyOk();
}

void handleResultClear() {
  resultCount = 0; resultsVer++;
  if (fsOk) LittleFS.remove("/results.bin");
  addLog(1, 0, "ล้างผลการทดลองทั้งหมดแล้ว");
  replyOk();
}

void handleNotFound() {
  if (server.uri().startsWith("/api")) { sendJsonCode("{\"ok\":false,\"err\":\"not found\"}", 404); return; }
  server.sendHeader("Location", "/");
  server.send(302, "text/plain", "");
}

// =====================================================================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== Board2 WebServer (Gantry Anti-Sway) ===");
  pinMode(PIN_LED, OUTPUT); digitalWrite(PIN_LED, LED_ACTIVE_HIGH ? LOW : HIGH);
  mySession = esp_random();
  rxQueue = xQueueCreate(48, sizeof(RxPkt));

  loadConfig();
  fsOk = LittleFS.begin(true);
  loadResults();
  Serial.printf("LittleFS: %s, ผลเดิม %d รายการ\n", fsOk ? "OK" : "FAIL", resultCount);

  // ---- Wi-Fi AP ของตัวเอง: ช่องตายตัว, ไม่ประหยัดไฟ, 20 MHz ----
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS, WIFI_CHANNEL, 0, AP_MAX_CLIENTS);
  esp_wifi_set_bandwidth(WIFI_IF_AP, WIFI_BW_HT20);
  WiFi.setSleep(false);
  esp_wifi_set_ps(WIFI_PS_NONE);
  Serial.printf("Wi-Fi: %s / %s  ช่อง %d → http://%s\n", AP_SSID, AP_PASS, WIFI_CHANNEL,
                WiFi.softAPIP().toString().c_str());

  if (esp_now_init() != ESP_OK) { Serial.println("ESP-NOW init ล้มเหลว → รีบูต"); delay(1000); ESP.restart(); }
  esp_now_register_recv_cb(onEspNowRecv);
  addPeer(BCAST);

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/api/cmd", HTTP_POST, handleCmd);
  server.on("/api/config", HTTP_GET, handleConfigGet);
  server.on("/api/config", HTTP_POST, handleConfigPost);
  server.on("/api/results", HTTP_GET, handleResults);
  server.on("/api/results/del", HTTP_POST, handleResultDel);
  server.on("/api/results/clear", HTTP_POST, handleResultClear);
  server.on("/results.csv", HTTP_GET, handleResultsCsv);
  server.on("/favicon.ico", HTTP_GET, []() { server.send(204); });
  server.onNotFound(handleNotFound);
  server.begin();
  addLog(0, 0, "Board2 พร้อม รอ Board1...");
}

void loop() {
  server.handleClient();
  processRx();
  processCmdQueue();

  static uint32_t lastHello = 0, lastStat = 0;
  static int lastClients = -1;
  uint32_t now = millis();

  if (now - lastHello >= HELLO_MS) {             // บีคอน + ACK ผลการทดลอง
    lastHello = now;
    HelloPayload hp = {ackSession, ackRunId, (uint8_t)WiFi.softAPgetStationNum()};
    sendTo(BCAST, TOPIC_HELLO, 0, &hp, sizeof(hp));
  }

  if (b1Online && now - lastRxMs > B1_TIMEOUT_MS) { b1Online = false; addLog(2, 0, "Board1 ขาดการติดต่อ!"); }

  // ไฟสถานะ: ติดค้าง = รับข้อมูลจาก Board1 ได้, กะพริบ 1 ครั้ง/วิ = รอ Board1
  static int ledLast = -1;
  int ledOn = b1Online ? 1 : ((now % 1000) < 500 ? 1 : 0);
  if (ledOn != ledLast) { ledLast = ledOn; digitalWrite(PIN_LED, (ledOn != 0) == LED_ACTIVE_HIGH ? HIGH : LOW); }
  if (b1Online && !cfgSynced && !configQueued() && now - lastCfgTry > 3000) enqueueConfig();

  if (now - lastStat >= 5000) {                  // สถิติแพ็กเก็ตหาย ทุก 5 วิ
    lastStat = now;
    uint32_t tot = winRecv + winLost;
    lossPct = tot ? 100.0f * winLost / tot : 0;
    winRecv = winLost = 0;
    int cl = WiFi.softAPgetStationNum();
    if (cl != lastClients) {
      char b[64]; snprintf(b, sizeof(b), "เครื่องที่ต่อ Wi-Fi: %d", cl);
      addLog(0, 0, b); lastClients = cl;
    }
  }
  delay(1);
}
