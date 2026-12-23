// =====================================================================
//  Board2_WebServer.ino  —  ESP32 ตัวที่ 2 : "หน้าบ้าน + คนจดผล"
//  - ต่อ Wi-Fi เราเตอร์วงเดียวกับ Board1 (ตั้งชื่อ/รหัสที่ protocol.h: NET_SSID / NET_PASS)
//    → เปิดเว็บที่ IP ของบอร์ดนี้ (ดูใน Serial Monitor) หรือ http://gantry.local
//    ถ้าไม่ได้ตั้งเราเตอร์ หรือเข้าไม่ได้ใน 15 วิ → ปล่อย Wi-Fi เอง (GantryLab) → http://192.168.4.1
//  - เว็บสั่งงาน + กราฟสด + ตารางผล + สรุปเปรียบเทียบ open vs closed
//  - คุยกับ Board1 ผ่าน UDP: หา IP กันเอง (มี ACK + ส่งซ้ำ + กันคำสั่งซ้ำ)
//    งานคุยกับ Board1 อยู่ใน linkTask แยกจากงานเว็บ → มือถือ/คอมโหลดเว็บช้าแค่ไหน ลิงก์ Board1 ก็ไม่สะดุด
//  - เก็บผลการทดลองลง flash (LittleFS) ไฟดับก็ไม่หาย, โหลด CSV ได้
//  - บอกสาเหตุที่ Board1/Board2 บูต (ไฟตก / ไฟกระตุก / แครช) ในหน้าเว็บ
//  - ไฟสถานะ: LED บนบอร์ด (GPIO2) หรือต่อ LED เพิ่ม: GPIO2 → R 220Ω → ขายาว LED, ขาสั้น → GND
//             ติดค้าง = รับข้อมูลจาก Board1 ได้แล้ว, กะพริบช้า = รอ Board1,
//             กะพริบเร็ว = กำลังต่อ/หลุดจากเราเตอร์
//
//  ใช้ได้กับ ESP32 Arduino core 2.0.x และ 3.x  (บอร์ด: "ESP32 Dev Module")
//  ไม่ต้องลงไลบรารีเพิ่ม (WebServer / LittleFS / Preferences / ESPmDNS มากับ core)
// =====================================================================
#include <Arduino.h>
#include <WiFi.h>
#include <AsyncUDP.h>          // รับ UDP ใน task แยก → เว็บโหลดช้าแค่ไหนแพ็กเก็ตก็ไม่หาย
#include <WebServer.h>
#include <ESPmDNS.h>
#include <esp_wifi.h>
#include "esp_system.h"
#include <Preferences.h>
#include <LittleFS.h>
#include "protocol.h"
#include "web_page.h"

// ----------------------------- Wi-Fi ---------------------------------
// ชื่อ/รหัส Wi-Fi อยู่ใน protocol.h (ใช้ร่วมกับ Board1)
constexpr int      AP_MAX_CLIENTS = 4;
constexpr uint32_t ROUTER_WAIT_MS = 15000;   // รอต่อเราเตอร์ตอนบูตนานสุดเท่านี้ ไม่ได้ → ปล่อย Wi-Fi เอง
constexpr uint32_t ROUTER_RETRY_MS = 10000;  // หลุดจากเราเตอร์ → สั่งต่อใหม่ทุก 10 วิ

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
constexpr uint32_t B1_TIMEOUT_MS  = 3000;  // ไม่ได้ข้อมูลจาก Board1 นานเท่านี้ = ออฟไลน์ (เดิม 1 วิ: Wi-Fi สะดุดนิดเดียวก็ขึ้นหลุด)
constexpr uint32_t WEB_IDLE_SOCKET_MS = 400;   // socket ที่เปิดค้างแต่ไม่ส่งคำขอ → ตัดทิ้งหลังเท่านี้ (ดู FastWebServer)
constexpr uint16_t REC_MAGIC = 0x5253, REC_VER = 2;   // v2 (protocol v7): TestResult 64 → 72 ไบต์ (ผล ver 1 แปลงให้ตอนโหลด)

// ---- ชนิดข้อมูล (ต้องอยู่ก่อนฟังก์ชันแรก) ----
struct RxPkt     { uint32_t ip; uint8_t len; uint8_t data[250]; };
struct Sample    { uint32_t idx; Telemetry tm; };
struct LogEntry  { uint32_t id; uint8_t level; uint8_t src; char text[120]; };
struct PendCmd   { uint8_t topic; uint8_t len; uint8_t data[64]; uint32_t seq, created, lastSend; uint16_t tries; };
struct ResultRec { uint16_t magic, ver; uint32_t epoch; uint32_t b1Session; TestResult r; };

// ข้อมูลที่ linkTask (คุยกับ Board1) กับงานเว็บใช้ร่วมกัน → ล็อกก่อนแตะทุกครั้ง
// ล็อกแบบซ้อนได้ (recursive) · ห้ามถือล็อกตอนส่งข้อมูลออกเว็บ (ช้าได้หลายวิ) → สร้างข้อความเสร็จแล้วค่อยปล่อยล็อกแล้วส่ง
SemaphoreHandle_t gLock;
struct Lk { Lk() { xSemaphoreTakeRecursive(gLock, portMAX_DELAY); } ~Lk() { xSemaphoreGiveRecursive(gLock); } };

// WebServer ของ core รับได้ทีละเครื่อง และถ้ามี socket เปิดค้างแต่ยังไม่ส่งคำขอ (Chrome/มือถือเปิดเผื่อไว้ = preconnect)
// มันจะรอ socket นั้นนานถึง 5 วิ (HTTP_MAX_DATA_WAIT) โดยไม่รับเครื่องอื่นเลย → หน้าเว็บขึ้น "เว็บหลุด" เป็นพัก ๆ
// → ตัด socket ที่เงียบเกิน WEB_IDLE_SOCKET_MS ทิ้ง (เบราว์เซอร์เปิดใหม่เองตอนจะใช้จริง)
class FastWebServer : public WebServer {
 public:
  FastWebServer(int port) : WebServer(port) {}
  void handleClient() override {
    if (_currentStatus == HC_WAIT_READ && !_currentClient.available() && millis() - _statusChange > WEB_IDLE_SOCKET_MS) {
      _currentClient.stop();
      _currentStatus = HC_NONE;
    }
    WebServer::handleClient();
  }
};

// steps/mm, หัวราง, ท้ายราง, CoM, ζ1, ω2, ζ2, a limit, v limit, แกนไจโร, กลับมุม, กลับทิศ,
// opts (ยังไม่ใช้ Limit switch, ปรับ L/สเกลมุมเองตอนสั่งแกว่ง), พัลส์/รอบ, rpm สูงสุด, เผื่อท้ายราง,
// สเกลมุม MPU (1 = เห็นครบ), เพดานสั่งแกว่ง °, ทิศแกนแกว่ง (เริ่มจากแกน X แล้ว Board1 หาเอง)
const CtrlConfig CFG_DEFAULT = { 40.0f, -5.0f, 300.0f, 20.0f, 0.5f, 4.0f, 1.0f, 3000.0f, 450.0f, GYRO_AXIS_AUTO, 0, 0,
                                 CFG_OPT_AUTOID, 400, 600, 20.0f, 1.0f, 20.0f, {10000, 0, 0} };

FastWebServer server(80);
Preferences   prefs;
AsyncUDP      udp;
QueueHandle_t rxQueue;                   // แพ็กเก็ตจาก Board1 รอให้ loop() หยิบไปใช้
uint32_t      mySession;
uint8_t       netMode = NET_HOTSPOT;     // วงที่ Board2 ใช้อยู่จริง
uint8_t       bootReason = 0;            // สาเหตุที่ Board2 บูต
bool          routerFailed = false;      // ตั้งเราเตอร์ไว้แต่เข้าไม่ได้ → ใช้ Wi-Fi สำรอง
volatile bool     staEverUp = false;     // เคยต่อเราเตอร์ได้แล้ว (หลังจากนี้ถ้าหลุดถึงนับ)
volatile uint16_t staDrops  = 0;         // Board2 หลุดจากเราเตอร์กี่ครั้ง (โชว์บนเว็บ)
volatile uint8_t  staReason = 0;         // รหัสสาเหตุที่หลุดครั้งล่าสุด (จาก Wi-Fi driver)

// ลิงก์กับ Board1 (หา IP กันเอง: Board2 broadcast HELLO → Board1 ตอบมาจาก IP ของมัน)
uint32_t  b1Ip = 0;
bool      b1Online = false;
uint32_t  b1Session = 0, lastRxMs = 0, tmLastSeq = 0;
uint32_t  winRecv = 0, winLost = 0, lossWinStart = 0;
float     lossPct = 0;
NetInfo   b1Net;                         // IP/สัญญาณ/สาเหตุบูต ที่ Board1 ส่งมา
bool      haveB1Net = false;
uint32_t  b1NetSession = 0;
uint16_t  b1IdSeq = 0;                   // ค่าที่ Board1 วัดเองครั้งล่าสุดที่บันทึกไปแล้ว (NetInfo.idSeq)
uint16_t  b1SpdSeq = 0;                  // ผลทดสอบความเร็วครั้งล่าสุดที่บันทึกไปแล้ว (NetInfo.spdSeq)
uint16_t  b1Reboots = 0;                 // Board1 รีบูตกี่ครั้ง ระหว่างที่ Board2 เปิดอยู่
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
uint32_t  cfgVer = 1;                    // เพิ่มทุกครั้งที่ค่าตั้งเปลี่ยนเอง → เว็บรู้ว่าต้องโหลดค่าตั้งใหม่
uint32_t  cfgSeq = 0, lastCfgTry = 0;

ResultRec results[MAX_RESULTS];
int       resultCount = 0;
uint32_t  resultsVer = 1, ackSession = 0, ackRunId = 0;
bool      fsOk = false;
uint32_t  epochBase = 0;     // เวลาจริงจากเบราว์เซอร์ (ESP32 ไม่มีนาฬิกา)

// =====================================================================
void addLog(uint8_t level, uint8_t src, const char* text) {
  Lk l;
  LogEntry& e = logs[nextLogId % LOG_N];
  e.id = nextLogId++; e.level = level; e.src = src;
  strncpy(e.text, text, sizeof(e.text) - 1); e.text[sizeof(e.text) - 1] = 0;
  Serial.printf("[%s] %s\n", src ? "B1" : "B2", e.text);
}

uint32_t nowEpoch() { return epochBase ? epochBase + millis() / 1000 : 0; }

// ----------------------------- Wi-Fi + UDP -----------------------------
bool hasRouter() { return NET_SSID[0] != 0; }
bool netUp()     { return netMode == NET_HOTSPOT || WiFi.status() == WL_CONNECTED; }

// รหัสสาเหตุหลุดจากเราเตอร์ (wifi_err_reason_t) → คำสั้น ๆ
const char* staReasonText(uint8_t r) {
  switch (r) {
    case 200: return "สัญญาณหาย";                       // BEACON_TIMEOUT: ไม่ได้ยินเราเตอร์ (ไกล/โดนบัง/ไฟตก)
    case 201: return "หาเราเตอร์ไม่เจอ";                // NO_AP_FOUND
    case 2: case 4: case 15: case 202: case 204: return "ยืนยันรหัสไม่ผ่าน";
    case 3: case 8: return "เราเตอร์ตัดออก";
    case 203: return "เราเตอร์ไม่รับ";
    default:  return "อื่น ๆ";
  }
}

void onWifiEvent(WiFiEvent_t e, WiFiEventInfo_t info) {    // ทำงานใน task ของ Wi-Fi → แค่นับ ไม่ทำอะไรหนัก
  if (e == ARDUINO_EVENT_WIFI_STA_GOT_IP) staEverUp = true;
  else if (e == ARDUINO_EVENT_WIFI_STA_DISCONNECTED && staEverUp) {
    staDrops++; staReason = info.wifi_sta_disconnected.reason;
  }
}

uint32_t myIp() { return netMode == NET_ROUTER ? (uint32_t)WiFi.localIP() : (uint32_t)WiFi.softAPIP(); }

IPAddress bcastIp() {                                   // ที่อยู่ broadcast ของวง (ส่งถึงทุกเครื่องในวง)
  if (netMode == NET_HOTSPOT) { IPAddress a = WiFi.softAPIP(); return IPAddress(a[0], a[1], a[2], 255); }
  IPAddress ip = WiFi.localIP(), m = WiFi.subnetMask();
  return IPAddress(ip[0] | (uint8_t)~m[0], ip[1] | (uint8_t)~m[1], ip[2] | (uint8_t)~m[2], ip[3] | (uint8_t)~m[3]);
}

void ipStr(uint32_t ip, char* out) {                    // "" ถ้ายังไม่มี IP
  if (!ip) { out[0] = 0; return; }
  IPAddress a(ip);
  snprintf(out, 16, "%u.%u.%u.%u", a[0], a[1], a[2], a[3]);
}

bool sendTo(IPAddress ip, uint8_t topic, uint32_t seq, const void* pl, size_t len) {
  if (!netUp()) return false;
  uint8_t buf[250];
  PktHeader h = {PROTO_MAGIC, PROTO_VER, topic, mySession, seq};
  memcpy(buf, &h, sizeof(h));
  if (len) memcpy(buf + sizeof(h), pl, len);
  return udp.writeTo(buf, sizeof(h) + len, ip, NET_UDP_PORT) == sizeof(h) + len;
}

void onUdpPacket(AsyncUDPPacket& pk) {                  // ทำงานใน task ของ AsyncUDP → โยนเข้าคิวแล้วจบ
  size_t n = pk.length();
  if (n < sizeof(PktHeader) || n > 250) return;
  RxPkt p; p.ip = (uint32_t)pk.remoteIP(); p.len = (uint8_t)n;
  memcpy(p.data, pk.data(), n);
  xQueueSend(rxQueue, &p, 0);
}

void ledSet(bool on) { digitalWrite(PIN_LED, on == LED_ACTIVE_HIGH ? HIGH : LOW); }

bool startRouter() {                                    // ต่อเราเตอร์ (บล็อกไม่เกิน 15 วิ ตอนบูต)
  WiFi.setHostname(B2_HOSTNAME);
  WiFi.mode(WIFI_STA);
  WiFi.begin(NET_SSID, NET_PASS);
  Serial.printf("กำลังต่อเราเตอร์ \"%s\" ...\n", NET_SSID);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < ROUTER_WAIT_MS) {
    ledSet((millis() % 200) < 100);                     // กะพริบเร็ว = กำลังต่อเราเตอร์
    delay(20);
  }
  if (WiFi.status() != WL_CONNECTED) return false;
  netMode = NET_ROUTER;
  return true;
}

void startHotspot() {                                   // ปล่อย Wi-Fi ของตัวเอง
  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS, AP_CHANNEL, 0, AP_MAX_CLIENTS);
  esp_wifi_set_bandwidth(WIFI_IF_AP, WIFI_BW_HT20);
  netMode = NET_HOTSPOT;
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
  if (urgent && b1Ip) {
    for (int i = 0; i < 3; i++) sendTo(IPAddress(b1Ip), topic, c.seq, data, len);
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
    if (b1Ip && millis() - c.lastSend >= CMD_RESEND_MS) {
      sendTo(IPAddress(b1Ip), c.topic, c.seq, c.data, c.len);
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

// ไฟล์อาจมีผลเก่า ver 1 (TestResult 64 ไบต์) ปนอยู่ → อ่านทีละรายการตามขนาดของ ver นั้น แล้วแปลงเป็น ver 2
// (ช่องใหม่ของผลเก่า: มุมตอนเริ่ม = 0, หยุดแกว่งที่ = ไม่มีค่า) · เจอผลเก่าแล้วเขียนไฟล์ใหม่ทั้งไฟล์ทีเดียว
void loadResults() {
  resultCount = 0;
  if (!fsOk || !LittleFS.exists("/results.bin")) return;
  File f = LittleFS.open("/results.bin", FILE_READ);
  if (!f) return;
  const size_t HEAD = offsetof(ResultRec, r);                       // magic, ver, epoch, b1Session (12 ไบต์)
  bool converted = false;
  ResultRec rec;
  while (f.read((uint8_t*)&rec, HEAD) == HEAD) {
    if (rec.magic != REC_MAGIC) break;                              // ไฟล์เสีย → หยุดอ่าน
    if (rec.ver == 1) {
      memset(&rec.r, 0, sizeof(rec.r));
      if (f.read((uint8_t*)&rec.r, TEST_RESULT_V6_SIZE) != TEST_RESULT_V6_SIZE) break;
      rec.r.startAmp_deg = 0; rec.r.stillAt_s = -1;
      rec.ver = REC_VER; converted = true;
    } else if (rec.ver == REC_VER) {
      if (f.read((uint8_t*)&rec.r, sizeof(rec.r)) != sizeof(rec.r)) break;
    } else break;
    if (resultCount < MAX_RESULTS) results[resultCount++] = rec;
    else { memmove(results, results + 1, sizeof(ResultRec) * (MAX_RESULTS - 1)); results[MAX_RESULTS - 1] = rec; }
  }
  f.close();
  if (converted) {
    rewriteResults();
    Serial.printf("แปลงผลเก่า %d รายการเป็นแบบใหม่แล้ว\n", resultCount);
  }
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
void handlePkt(const RxPkt& p) {
  {
    PktHeader h; memcpy(&h, p.data, sizeof(h));
    if (h.magic != PROTO_MAGIC || h.ver != PROTO_VER || h.topic < 0x80) return;   // < 0x80 = ของ Board2 เอง
    if (p.ip == 0) return;                                // ไม่รู้ IP ผู้ส่ง (เคยทำให้ขึ้น "พบ Board1 ที่ IP " ว่าง ๆ แล้วส่งคำสั่งหาย)
    const uint8_t* pl = p.data + sizeof(h);
    int plen = p.len - (int)sizeof(h);
    char buf[120];

    if (p.ip != b1Ip) {                                   // จับคู่อัตโนมัติจาก IP ผู้ส่ง
      b1Ip = p.ip;
      char s[16]; ipStr(b1Ip, s);
      snprintf(buf, sizeof(buf), "พบ Board1 ที่ IP %s", s);
      addLog(0, 0, buf);
    }
    if (h.session != b1Session) {                         // Board1 บูตใหม่ → ส่งค่าตั้งไปให้
      if (b1Session) { b1Reboots++; snprintf(buf, sizeof(buf), "Board1 รีบูต! (ครั้งที่ %u)", b1Reboots); addLog(2, 0, buf); }
      b1Session = h.session; tmLastSeq = 0; cfgSynced = false;
      addLog(0, 0, "Board1 เริ่มทำงาน → ส่งค่าตั้ง");
      enqueueConfig();
    }
    lastRxMs = millis();
    if (!b1Online) { b1Online = true; addLog(0, 0, "Board1 ออนไลน์"); }

    switch (h.topic) {
      case TOPIC_NETINFO:
        if (plen >= (int)sizeof(NetInfo)) {
          memcpy(&b1Net, pl, sizeof(b1Net)); haveB1Net = true;
          if (b1NetSession != h.session) {                // บอกสาเหตุบูต 1 ครั้งต่อการบูตของ Board1
            b1NetSession = h.session;
            b1IdSeq = b1Net.idSeq;                        // ค่าที่วัดไว้ก่อนเราบูต = บันทึกไปแล้ว ไม่เอามาทับซ้ำ
            b1SpdSeq = b1Net.spdSeq;
            uint8_t r = b1Net.resetReason;
            snprintf(buf, sizeof(buf), "Board1 บูตเพราะ: %s", resetReasonText(r));
            addLog((r == 1 || r == 3) ? 0 : 2, 0, buf);
          } else {
            if (b1Net.idSeq != b1IdSeq) {                 // Board1 เพิ่งวัด L จริง + สเกลมุม + ทิศแกนแกว่งได้ใหม่ → บันทึกลงค่าตั้ง
              b1IdSeq = b1Net.idSeq;
              applyIdent(b1Net);
            }
            if (b1Net.spdSeq != b1SpdSeq) {               // ทดสอบความเร็วเสร็จ → บันทึกเพดาน rpm
              b1SpdSeq = b1Net.spdSeq;
              applySpeed(b1Net.spdOk, b1Net.spdSet);
            }
          }
        }
        break;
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

void processRx() {                                       // หยิบแพ็กเก็ตจากคิวมาจัดการ
  RxPkt p;
  while (xQueueReceive(rxQueue, &p, 0) == pdTRUE) handlePkt(p);
}

// ----------------------------- ค่าตั้ง ---------------------------------
void loadConfig() {
  cfg = CFG_DEFAULT;
  prefs.begin("gantry", false);
  size_t n = prefs.getBytesLength("cfg");
  if (n == sizeof(CtrlConfig)) prefs.getBytes("cfg", &cfg, sizeof(cfg));
  else if (n == CTRL_CONFIG_V8_SIZE) {             // ค่าตั้งจาก v8
    prefs.getBytes("cfg", &cfg, CTRL_CONFIG_V8_SIZE);
    if (cfg.swing_max_deg >= 39.5f) cfg.swing_max_deg = 60.0f;   // ตั้งสุดเพดานเดิม (40) ไว้ = อยากได้มากกว่านี้ → ขยับให้ (แก้ได้ถึง 80)
    axisFromSingle();
  } else if (n == CTRL_CONFIG_V3_SIZE) {             // ค่าตั้งจาก v3–v7 → ใช้ต่อ ส่วนที่เพิ่มใหม่ใช้ค่าเริ่มต้น
    prefs.getBytes("cfg", &cfg, CTRL_CONFIG_V3_SIZE);
    cfg.opts |= CFG_OPT_AUTOID;
    axisFromSingle();
  } else if (n == CTRL_CONFIG_V2_SIZE) {
    prefs.getBytes("cfg", &cfg, CTRL_CONFIG_V2_SIZE);
    cfg.opts = CFG_OPT_AUTOID;
    axisFromSingle();
  }
  prefs.end();
}

// ค่าตั้งเก่าเลือกแกนเดี่ยว (X/Y/Z) → เปลี่ยนเป็น "รวม 3 แกน" โดยเริ่มจากแกนเดิม
//   (ก่อนสั่งแกว่งครั้งแรก มุมที่เห็นเหมือนเดิมทุกอย่าง พอสั่งแกว่งแล้ว Board1 หาทิศจริงให้เอง)
void axisFromSingle() {
  uint8_t a = cfg.gyro_axis > 2 ? 0 : cfg.gyro_axis;
  for (int i = 0; i < 3; i++) cfg.axis_v[i] = (i == a) ? 10000 : 0;
  cfg.gyro_axis = GYRO_AXIS_AUTO;
}

void saveConfig() {
  prefs.begin("gantry", false);
  prefs.putBytes("cfg", &cfg, sizeof(cfg));
  prefs.end();
}

// Board1 วัดความยาวจริง + % ที่ MPU เห็น + ทิศแกนแกว่ง ได้เองตอนสั่งแกว่ง → เก็บลงค่าตั้ง (เว็บโชว์ค่าใหม่ ปิดเครื่องแล้วไม่หาย)
void applyIdent(const NetInfo& ni) {
  float L_mm = ni.idL_mm, scale = ni.idScale;
  if (!(L_mm > 50 && L_mm < 1000 && scale >= 0.2f && scale <= 2.0f)) return;
  cfg.com_offset_mm = L_mm - ni.idRope_mm;
  cfg.theta_scale   = scale;
  if (cfg.gyro_axis == GYRO_AXIS_AUTO)
    for (int i = 0; i < 3; i++) cfg.axis_v[i] = ni.idAxis[i];
  saveConfig();
  cfgVer++; cfgSynced = false;
  enqueueConfig();
  char s[120];
  snprintf(s, sizeof(s), "บันทึกค่าที่วัดได้: CoM %.0f mm, MPU %.0f%%", cfg.com_offset_mm, scale * 100);
  addLog(0, 0, s);
}

// ทดสอบความเร็วเสร็จ: Board1 หา rpm สูงสุดที่ไม่หลุดสเต็ปได้ → เก็บเป็นเพดาน rpm
void applySpeed(uint16_t okRpm, uint16_t setRpm) {
  if (setRpm < 30 || setRpm > 3000) return;        // หลุดตั้งแต่ระดับแรก = ไม่เปลี่ยนค่าตั้ง (Board1 เตือนไปแล้ว)
  cfg.max_rpm = setRpm;
  saveConfig();
  cfgVer++; cfgSynced = false;
  enqueueConfig();
  char s[120];
  snprintf(s, sizeof(s), "บันทึกเพดาน %u rpm (ไหวสุด %u)", setRpm, okRpm);
  addLog(0, 0, s);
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
  snprintf(b, sizeof(b), "[%lu,%lu,%lu,%.3f,%.2f,%.1f,%.3f,%.2f,%.3f,%.0f,%u,%u,%u,%u,%u,%u,%u]",
           (unsigned long)idx, (unsigned long)t.t_ms, (unsigned long)t.runId, fin(t.run_t), fin(t.x_mm),
           fin(t.v_mms), fin(t.theta_deg), fin(t.omega_dps), fin(t.amp_deg), fin(t.a_mms2),
           t.state, t.mode, t.flags, t.i2cErr, t.loopMaxUs, t.flags2, t.leg);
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
  int rssi2 = netMode == NET_ROUTER ? (int)WiFi.RSSI() : 0;      // อ่านนอกล็อก (คุยกับไดรเวอร์ Wi-Fi)
  int stas  = netMode == NET_HOTSPOT ? WiFi.softAPgetStationNum() : 0;
  {
  Lk l;
  char b[560];
  char sMe[16], sB1[16], sPeer[16];
  ipStr(myIp(), sMe); ipStr(b1Ip, sB1); ipStr(haveB1Net ? b1Net.peerIp : 0, sPeer);
  snprintf(b, sizeof(b),
           "{\"boot\":%lu,\"up\":%lu,\"b1\":%d,\"age\":%ld,\"rssi\":%d,\"rssi2\":%d,\"loss\":%.1f,\"cl\":%d,\"q\":%d,"
           "\"cfgOk\":%d,\"cv\":%lu,\"rv\":%lu,\"nres\":%d,\"fs\":%d,\"net\":%u,\"ip\":\"%s\",\"b1ip\":\"%s\",\"b1peer\":\"%s\","
           "\"b1rst\":%d,\"b1rb\":%u,\"b1drop\":%u,\"b1up\":%lu,\"b2rst\":%u,\"b2drop\":%u,\"b2why\":%u,\"spd\":[%u,%u,%u],\"ssid\":",
           (unsigned long)mySession, (unsigned long)(millis() / 1000), b1Online ? 1 : 0,
           b1Ip ? (long)(millis() - lastRxMs) : -1L, haveB1Net ? (int)b1Net.rssi : 0,
           rssi2, lossPct, stas, qCount,
           cfgSynced ? 1 : 0, (unsigned long)cfgVer, (unsigned long)resultsVer, resultCount, fsOk ? 1 : 0,
           netMode, sMe, sB1, sPeer,
           haveB1Net ? (int)b1Net.resetReason : -1, b1Reboots, haveB1Net ? b1Net.wifiDrops : 0,
           haveB1Net ? (unsigned long)b1Net.uptime_s : 0UL, bootReason, (unsigned)staDrops, (unsigned)staReason,
           haveB1Net ? b1Net.spdSeq : 0, haveB1Net ? b1Net.spdOk : 0, haveB1Net ? b1Net.spdSet : 0);
  o += b;
  jsonStr(o, netMode == NET_ROUTER ? NET_SSID : AP_SSID);
  o += ",\"tm\":";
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
  }   // ปล่อยล็อกก่อนส่ง
  sendJson(o);
}

void handleCmd() {
  const char* err;
  { Lk l; err = doCmd(server.arg("c")); }
  if (err) replyErr(err); else replyOk();
}

// สั่งงาน Board1 (เรียกตอนถือล็อก) คืน nullptr = สำเร็จ, หรือข้อความ error
const char* doCmd(const String& c) {
  if (c == "stop") { enqueueCmd(TOPIC_CMD_STOP, nullptr, 0, true); addLog(1, 0, "ส่ง STOP"); return nullptr; }
  if (!b1Online) return "Board1 ออฟไลน์ (เช็กไฟเลี้ยง/Wi-Fi ของ Board1)";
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
    // การทดลองหลัก = วิ่งไป-กลับจนสุดราง · damp=1 → หยุดแกว่งอยู่กับที่ (ไม่วิ่ง)
    p.opts      = RUN_OPT_SHUTTLE | (argF("sync", 1) > 0.5f ? RUN_OPT_SYNC : 0)
                                  | (argF("wait", 0) > 0.5f ? RUN_OPT_WAIT : 0);
    if (argF("damp", 0) > 0.5f) p.opts = RUN_OPT_DAMP;
    p.mass_g    = (uint16_t)constrain(argF("mass", 100), 0.0f, 10000.0f);
    p.rope_mm   = (uint16_t)constrain(argF("rope", 200), 20.0f, 2000.0f);
    p.trial     = (uint16_t)constrain(argF("trial", 1), 0.0f, 999.0f);
    p.dist_mm   = 0;
    p.vmax_mms  = constrain(argF("vmax", 70), 5.0f, 2000.0f);
    p.amax_mms2 = constrain(argF("amax", 800), 10.0f, 20000.0f);
    p.thr_deg   = constrain(argF("thr", 1.0f), 0.2f, 10.0f);
    p.hold_s    = constrain(argF("hold", 1.0f), 0.2f, 10.0f);
    p.timeout_s = constrain(argF("tout", 40), 3.0f, 300.0f);
    p.dwell_s   = constrain(argF("dwell", 1.0f), 0.3f, 10.0f);
    p.trips     = (uint8_t)constrain(argF("trips", 2), 1.0f, 4.0f);
    seq = enqueueCmd(TOPIC_CMD_RUN, &p, sizeof(p), false);
  } else if (c == "swing") {                               // สั่งให้แกว่ง
    SwingParams s; memset(&s, 0, sizeof(s));
    s.amp_deg = constrain(argF("amp", 10), 1.0f, 180.0f);     // เกินเพดาน → Board1 ใช้เพดาน + เตือนบนเว็บ (ไม่ตัดเงียบ ๆ)
    s.rope_mm = (uint16_t)constrain(argF("rope", 200), 20.0f, 2000.0f);
    seq = enqueueCmd(TOPIC_CMD_SWING, &s, sizeof(s), false);
  } else if (c == "spdtest") {                             // หา rpm สูงสุดที่ไม่หลุดสเต็ป
    seq = enqueueCmd(TOPIC_CMD_SPDTEST, nullptr, 0, false);
  } else return "ไม่รู้จักคำสั่ง";
  if (!seq) return "คิวคำสั่งเต็ม รอแป๊บ";
  return nullptr;
}

void cfgJson(String& o) {
  char b[560];
  snprintf(b, sizeof(b),
           "{\"spm\":%.3f,\"smin\":%.1f,\"smax\":%.1f,\"com\":%.1f,\"z1\":%.3f,\"wc\":%.3f,\"z2\":%.3f,"
           "\"alim\":%.0f,\"vlim\":%.0f,\"axis\":%u,\"ginv\":%u,\"dinv\":%u,"
           "\"lim\":%u,\"ppr\":%u,\"rpm\":%u,\"emar\":%.1f,\"ts\":%.3f,\"swmax\":%.0f,\"auto\":%u,\"av\":[%.3f,%.3f,%.3f],\"cv\":%lu,\"synced\":%d}",
           cfg.steps_per_mm, cfg.soft_min_mm, cfg.soft_max_mm, cfg.com_offset_mm, cfg.zeta_swing, cfg.wc,
           cfg.zeta_cart, cfg.a_limit_mms2, cfg.v_limit_mms, cfg.gyro_axis, cfg.gyro_invert, cfg.dir_invert,
           (cfg.opts & CFG_OPT_LIMITS) ? 1 : 0, cfg.pulses_per_rev, cfg.max_rpm, cfg.end_margin_mm,
           cfg.theta_scale, cfg.swing_max_deg, (cfg.opts & CFG_OPT_AUTOID) ? 1 : 0,
           cfg.axis_v[0] * 0.0001f, cfg.axis_v[1] * 0.0001f, cfg.axis_v[2] * 0.0001f, (unsigned long)cfgVer,
           cfgSynced ? 1 : 0);
  o += b;
}

void handleConfigGet() { String o; { Lk l; cfgJson(o); } sendJson(o); }

void handleConfigPost() {
  String o;
  { Lk l; applyConfigArgs(); cfgJson(o); }
  sendJson(o);
}

void applyConfigArgs() {                                   // เรียกตอนถือล็อก
  if (server.hasArg("reset")) cfg = CFG_DEFAULT;
  cfg.steps_per_mm  = constrain(argF("spm",  cfg.steps_per_mm), 1.0f, 2000.0f);
  cfg.soft_min_mm   = constrain(argF("smin", cfg.soft_min_mm), -2000.0f, 2000.0f);
  cfg.soft_max_mm   = constrain(argF("smax", cfg.soft_max_mm), -2000.0f, 2000.0f);
  cfg.com_offset_mm = constrain(argF("com",  cfg.com_offset_mm), -200.0f, 500.0f);   // ติดลบได้ = สั้นกว่าเชือกที่เลือก
  cfg.zeta_swing    = constrain(argF("z1",   cfg.zeta_swing), 0.05f, 2.0f);
  cfg.wc            = constrain(argF("wc",   cfg.wc), 0.5f, 20.0f);
  cfg.zeta_cart     = constrain(argF("z2",   cfg.zeta_cart), 0.1f, 3.0f);
  cfg.a_limit_mms2  = constrain(argF("alim", cfg.a_limit_mms2), 100.0f, 20000.0f);
  cfg.v_limit_mms   = constrain(argF("vlim", cfg.v_limit_mms), 10.0f, 2000.0f);
  uint8_t ax        = (uint8_t)constrain((int)argF("axis", cfg.gyro_axis), 0, GYRO_AXIS_AUTO);
  if (ax == GYRO_AXIS_AUTO && cfg.gyro_axis != GYRO_AXIS_AUTO) axisFromSingle();   // แกนเดี่ยว → รวม 3 แกน: เริ่มจากแกนเดิม
  cfg.gyro_axis     = ax;
  cfg.gyro_invert   = argF("ginv", cfg.gyro_invert) > 0.5f ? 1 : 0;
  cfg.dir_invert    = argF("dinv", cfg.dir_invert) > 0.5f ? 1 : 0;
  bool lim = argF("lim", (cfg.opts & CFG_OPT_LIMITS) ? 1 : 0) > 0.5f;
  cfg.opts = lim ? (cfg.opts | CFG_OPT_LIMITS) : (cfg.opts & ~CFG_OPT_LIMITS);
  bool aut = argF("auto", (cfg.opts & CFG_OPT_AUTOID) ? 1 : 0) > 0.5f;
  cfg.opts = aut ? (cfg.opts | CFG_OPT_AUTOID) : (cfg.opts & ~CFG_OPT_AUTOID);
  cfg.theta_scale    = constrain(argF("ts", cfg.theta_scale), 0.2f, 2.0f);
  cfg.swing_max_deg  = constrain(argF("swmax", cfg.swing_max_deg), 5.0f, SWING_HARD_MAX_DEG);
  cfg.pulses_per_rev = (uint16_t)constrain(argF("ppr", cfg.pulses_per_rev), 200.0f, 51200.0f);
  cfg.max_rpm        = (uint16_t)constrain(argF("rpm", cfg.max_rpm), 30.0f, 3000.0f);
  cfg.end_margin_mm  = constrain(argF("emar", cfg.end_margin_mm), 0.0f, 200.0f);
  if (cfg.soft_max_mm <= cfg.soft_min_mm + 10) cfg.soft_max_mm = cfg.soft_min_mm + 10;
  saveConfig();
  cfgVer++; cfgSynced = false;
  enqueueConfig();
  addLog(0, 0, "บันทึกค่าตั้งแล้ว → ส่งให้ Board1");
}

void appendResultJson(String& o, int i) {
  const ResultRec& rr = results[i]; const TestResult& r = rr.r;
  char b[480];
  snprintf(b, sizeof(b),
           "{\"i\":%d,\"ep\":%lu,\"run\":%lu,\"mode\":%u,\"set\":%u,\"end\":%u,\"sl\":%u,\"m\":%u,\"r\":%u,\"tr\":%u,"
           "\"d\":%.1f,\"v\":%.1f,\"a\":%.0f,\"T\":%.3f,\"mm\":%.3f,\"ma\":%.3f,\"st\":%.3f,\"tt\":%.3f,"
           "\"fe\":%.2f,\"ov\":%.2f,\"th\":%.2f,\"ac\":%.0f,\"o\":%u,\"n\":%u,\"a0\":%.2f,\"sa\":%.2f}",
           i, (unsigned long)rr.epoch, (unsigned long)r.runId, r.mode, r.settled, r.endReason, r.softLimitHit,
           r.mass_g, r.rope_mm, r.trial, fin(r.dist_mm), fin(r.vmax_mms), fin(r.amax_mms2), fin(r.profile_s),
           fin(r.maxSwingMove_deg), fin(r.maxSwingAfter_deg), fin(r.settle_s), fin(r.total_s),
           fin(r.finalErr_mm), fin(r.overshoot_mm), fin(r.thr_deg), fin(r.maxAccel_mms2), r.opts, r.trips,
           fin(r.startAmp_deg), fin(r.stillAt_s));
  o += b;
}

// ส่งผลทีละก้อน: สร้างก้อนตอนถือล็อก → ปล่อยล็อก → ส่ง (ผลระหว่างส่งเพิ่มได้อย่างเดียว ลบได้แค่จากงานเว็บเอง)
void handleResults() {
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");
  String o; o.reserve(2400);
  o += "[";
  int n; { Lk l; n = resultCount; }
  for (int i = 0; i < n; ) {
    { Lk l; while (i < n && o.length() < 1800) { if (i) o += ','; appendResultJson(o, i); i++; } }
    server.sendContent(o); o = "";
  }
  o += "]";
  server.sendContent(o);
  server.sendContent("");
}

void appendResultCsv(String& o, int i) {
  static const char* settleTxt[] = {"none", "measured", "estimated"};
  static const char* endTxt[] = {"ok", "timeout", "user_stop", "soft_limit", "sensor", "not_still", "limit_switch"};
  const ResultRec& rr = results[i]; const TestResult& r = rr.r;
  // test: shuttle = วิ่งไป-กลับ (trips รอบ), damp = หยุดแกว่งอยู่กับที่ (max_swing_moving_deg = มุมตอนเริ่ม),
  //       move = แบบเก่า วิ่งทางเดียวไปท้ายราง
  const char* test = (r.opts & RUN_OPT_DAMP) ? "damp" : (r.opts & RUN_OPT_SHUTTLE) ? "shuttle" : "move";
  char b[420];
  snprintf(b, sizeof(b), "%d,%lu,%lu,%s,%u,%u,%u,%.1f,%.1f,%.0f,%.3f,%.3f,%.3f,%.3f,%s,%.3f,%.2f,%.2f,%.2f,%.0f,%s,%u,%s,%u,%u,%.2f,%.2f\r\n",
           i + 1, (unsigned long)rr.epoch, (unsigned long)r.runId, r.mode == MODE_CLOSED ? "closed" : "open",
           r.mass_g, r.rope_mm, r.trial, r.dist_mm, r.vmax_mms, r.amax_mms2, r.profile_s,
           r.maxSwingMove_deg, r.maxSwingAfter_deg, r.settle_s, settleTxt[r.settled < 3 ? r.settled : 0],
           r.total_s, r.thr_deg, r.finalErr_mm, r.overshoot_mm, r.maxAccel_mms2,
           endTxt[r.endReason < 7 ? r.endReason : 0], r.softLimitHit, test, r.trips,
           (r.opts & RUN_OPT_SWUNG) ? 1 : 0, r.startAmp_deg, r.stillAt_s);
  o += b;
}

void handleResultsCsv() {
  server.sendHeader("Content-Disposition", "attachment; filename=\"gantry_results.csv\"");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/csv; charset=utf-8", "");
  String o; o.reserve(2400);
  o += "\xEF\xBB\xBF";   // BOM ให้ Excel อ่านภาษาไทยออก
  // ไป-กลับ: dist_mm = ระยะ 1 เที่ยว, profile_s = เวลาวิ่งทั้งหมด, max_swing_after_deg = แกว่งค้างหลังจอดครั้งสุดท้าย,
  //          settle_s = รอนิ่งหลังจอด, total_s = เวลาวิ่ง + รอนิ่ง
  // (v7) swung = ออกตัวทั้งที่แกว่งอยู่, start_amp_deg = แกว่งตอนออกตัว,
  //      still_at_s = หยุดแกว่งที่วินาทีเท่าไรนับจากออกตัว (-1 = ไม่มีค่า / ผลเก่า)
  o += "no,epoch,run_id,mode,mass_g,rope_mm,trial,dist_mm,vmax_mms,amax_mms2,profile_s,"
       "max_swing_moving_deg,max_swing_after_deg,settle_s,settle_type,total_s,thr_deg,"
       "final_err_mm,overshoot_mm,max_accel_mms2,end_reason,soft_limit,test,trips,"
       "swung,start_amp_deg,still_at_s\r\n";
  int n; { Lk l; n = resultCount; }
  for (int i = 0; i < n; ) {
    { Lk l; while (i < n && o.length() < 1800) { appendResultCsv(o, i); i++; } }
    server.sendContent(o); o = "";
  }
  server.sendContent("");
}

void handleResultDel() {
  const char* err = nullptr;
  {
    Lk l;
    int i = server.arg("i").toInt();
    if (i < 0 || i >= resultCount) err = "ไม่มีรายการนี้";
    else {
      memmove(results + i, results + i + 1, sizeof(ResultRec) * (resultCount - i - 1));
      resultCount--; resultsVer++;
      rewriteResults();
    }
  }
  if (err) replyErr(err); else replyOk();
}

void handleResultClear() {
  {
    Lk l;
    resultCount = 0; resultsVer++;
    if (fsOk) LittleFS.remove("/results.bin");
    addLog(1, 0, "ล้างผลการทดลองทั้งหมดแล้ว");
  }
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
  pinMode(PIN_LED, OUTPUT); ledSet(false);
  gLock = xSemaphoreCreateRecursiveMutex();
  mySession = esp_random();
  rxQueue = xQueueCreate(48, sizeof(RxPkt));
  bootReason = (uint8_t)esp_reset_reason();
  Serial.printf("บูตเพราะ: %s (รหัส %u)\n", resetReasonText(bootReason), bootReason);

  loadConfig();
  fsOk = LittleFS.begin(true);
  loadResults();
  Serial.printf("LittleFS: %s, ผลเดิม %d รายการ\n", fsOk ? "OK" : "FAIL", resultCount);

  // ---- Wi-Fi: ลองเราเตอร์ก่อน ไม่ได้ → ปล่อย Wi-Fi เอง ----
  WiFi.persistent(false);                        // ไม่เขียน flash ทุกครั้งที่ต่อ
  WiFi.onEvent(onWifiEvent);                     // นับจำนวนครั้ง + สาเหตุที่หลุดจากเราเตอร์ (โชว์บนเว็บ)
  if (!(hasRouter() && startRouter())) {
    routerFailed = hasRouter();
    if (routerFailed) Serial.printf("เข้าเราเตอร์ \"%s\" ไม่ได้ใน %lu วิ → ปล่อย Wi-Fi เอง\n",
                                    NET_SSID, (unsigned long)(ROUTER_WAIT_MS / 1000));
    startHotspot();
  }
  WiFi.setSleep(false);
  esp_wifi_set_ps(WIFI_PS_NONE);                 // ไม่ประหยัดไฟ = latency ต่ำ
  if (udp.listen(NET_UDP_PORT)) udp.onPacket(onUdpPacket);
  else Serial.println("เปิดพอร์ต UDP ไม่ได้!");
  if (MDNS.begin(B2_HOSTNAME)) MDNS.addService("http", "tcp", 80);

  char ipb[16]; ipStr(myIp(), ipb);
  Serial.println("------------------------------------------------");
  if (netMode == NET_ROUTER)
    Serial.printf("ต่อเราเตอร์ \"%s\" แล้ว (สัญญาณ %d dBm)\n", NET_SSID, (int)WiFi.RSSI());
  else
    Serial.printf("ปล่อย Wi-Fi \"%s\" รหัส \"%s\"\n", AP_SSID, AP_PASS);
  Serial.printf("เปิดเว็บ: http://%s   (หรือ http://%s.local)\n", ipb, B2_HOSTNAME);
  Serial.println("------------------------------------------------");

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

  char b[120];
  snprintf(b, sizeof(b), "Board2 บูตเพราะ: %s", resetReasonText(bootReason));
  addLog((bootReason == 1 || bootReason == 3) ? 0 : 2, 0, b);
  if (routerFailed) {
    snprintf(b, sizeof(b), "เข้าเราเตอร์ %s ไม่ได้ → ใช้ Wi-Fi สำรอง %s", NET_SSID, AP_SSID);
    addLog(1, 0, b);
  }
  snprintf(b, sizeof(b), "Board2 %s · IP %s รอ Board1...", netMode == NET_ROUTER ? NET_SSID : AP_SSID, ipb);
  addLog(0, 0, b);

  // งานคุยกับ Board1 แยกไป core 0 (core เดียวกับ Wi-Fi) ไม่ต้องรอคิวกับงานเว็บใน loop() (core 1)
  xTaskCreatePinnedToCore(linkTask, "link", 6144, nullptr, 2, nullptr, 0);
}

// loop() = งานเว็บอย่างเดียว (ส่งหน้าเว็บช้า/มือถือเน็ตกระตุก ก็ไม่ทำให้ HELLO/ข้อมูลสดของ Board1 สะดุด)
void loop() {
  server.handleClient();
  delay(1);
}

void linkTask(void*) {
  for (;;) {
    { Lk l; linkStep(); }
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}

void linkStep() {                                        // เรียกตอนถือล็อก
  processRx();
  processCmdQueue();

  static uint32_t lastHello = 0, lastStat = 0, lastReconnect = 0;
  static int lastClients = -1;
  static bool wasUp = true;
  uint32_t now = millis();
  bool up = netUp();

  // เราเตอร์หลุด → แจ้งในเว็บ (พร้อมสาเหตุ) + สั่งต่อใหม่ทุก 10 วิ (บางกรณีไดรเวอร์ไม่ต่อใหม่ให้เอง)
  if (up != wasUp) {
    wasUp = up;
    char b[120];
    if (up) { char ipb[16]; ipStr(myIp(), ipb); snprintf(b, sizeof(b), "Board2 ต่อเราเตอร์ได้อีกครั้ง IP %s", ipb); addLog(0, 0, b); }
    else    { snprintf(b, sizeof(b), "B2 หลุดเราเตอร์! (%u %s)", (unsigned)staReason, staReasonText(staReason));
              addLog(2, 0, b); lastReconnect = now; }
  }
  if (!up && now - lastReconnect > ROUTER_RETRY_MS) { lastReconnect = now; WiFi.reconnect(); }

  if (up && now - lastHello >= HELLO_MS) {       // บีคอน + ACK ผลการทดลอง
    lastHello = now;
    HelloPayload hp = {ackSession, ackRunId, (uint8_t)(netMode == NET_HOTSPOT ? WiFi.softAPgetStationNum() : 0)};
    // ยังไม่รู้จัก Board1 → broadcast ถึงทุกเครื่องในวง / รู้แล้ว → ส่งตรงไปที่ IP ของ Board1 (ชัวร์กว่า)
    sendTo(b1Online ? IPAddress(b1Ip) : bcastIp(), TOPIC_HELLO, 0, &hp, sizeof(hp));
  }

  if (b1Online && now - lastRxMs > B1_TIMEOUT_MS) { b1Online = false; addLog(2, 0, "Board1 ขาดการติดต่อ!"); }

  // ไฟสถานะ: ติดค้าง = รับข้อมูลจาก Board1 ได้, กะพริบช้า = รอ Board1, กะพริบเร็ว = หลุดเราเตอร์
  static int ledLast = -1;
  int ledOn = !up ? ((now % 200) < 100 ? 1 : 0) : b1Online ? 1 : ((now % 1000) < 500 ? 1 : 0);
  if (ledOn != ledLast) { ledLast = ledOn; ledSet(ledOn != 0); }
  if (b1Online && !cfgSynced && !configQueued() && now - lastCfgTry > 3000) enqueueConfig();

  if (now - lastStat >= 5000) {                  // สถิติแพ็กเก็ตหาย ทุก 5 วิ
    lastStat = now;
    uint32_t tot = winRecv + winLost;
    lossPct = tot ? 100.0f * winLost / tot : 0;
    winRecv = winLost = 0;
    int cl = netMode == NET_HOTSPOT ? WiFi.softAPgetStationNum() : 0;
    if (netMode == NET_HOTSPOT && cl != lastClients) {
      char b[80]; snprintf(b, sizeof(b), "เครื่องที่ต่อ Wi-Fi: %d (รวม Board1)", cl);
      addLog(0, 0, b); lastClients = cl;
    }
  }
}
