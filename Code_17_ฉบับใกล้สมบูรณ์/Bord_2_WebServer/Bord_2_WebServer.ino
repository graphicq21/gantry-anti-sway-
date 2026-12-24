// =====================================================================
//  Board2_WebServer.ino  —  ESP32 ตัวที่ 2 : "หน้าบ้าน + คนจดผล"
//  - ต่อ Wi-Fi เราเตอร์วงเดียวกับ Board1 (ตั้งชื่อ/รหัสที่ protocol.h: NET_SSID / NET_PASS)
//    → เปิดเว็บที่ IP ของบอร์ดนี้ (ดูใน Serial Monitor) หรือ http://gantry.local
//    เข้าเราเตอร์ไม่ได้เกิน 20 วิ → เปิด GantryLab สำรองให้ก่อน (http://192.168.4.1) แต่ยังลองเราเตอร์ต่อเรื่อย ๆ
//    เราเตอร์กลับมา → ย้ายกลับเองแล้วปิด GantryLab (v10: ไม่ต้องปิด-เปิดไฟแล้ว ดู netlink.h + netTask)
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
//  ไม่ต้องลงไลบรารีเพิ่ม (esp_http_server / LittleFS / Preferences / ESPmDNS มากับ core)
// =====================================================================
#include <Arduino.h>
#include <WiFi.h>
#include <AsyncUDP.h>          // รับ UDP ใน task แยก → เว็บโหลดช้าแค่ไหนแพ็กเก็ตก็ไม่หาย
#include <esp_http_server.h>   // เว็บแบบ keep-alive (ดูหัวข้อ "เว็บเซิร์ฟเวอร์")
#include <lwip/sockets.h>
#include <ESPmDNS.h>
#include <esp_wifi.h>
#include "esp_system.h"
#include <Preferences.h>
#include <LittleFS.h>
#include "esp_timer.h"
#include "protocol.h"
#include "netlink.h"            // ต่อ Wi-Fi / หลุดแล้วต่อใหม่เอง (ใช้ร่วมกับ Board1)
#include "web_page.h"

// ----------------------------- Wi-Fi ---------------------------------
// ชื่อ/รหัส Wi-Fi อยู่ใน protocol.h (ใช้ร่วมกับ Board1)
constexpr int      AP_MAX_CLIENTS = 4;
constexpr uint32_t AP_OPEN_MS     = 20000;   // เข้าเราเตอร์ไม่ได้นานเท่านี้ → เปิด GantryLab สำรอง (แต่ยังลองเราเตอร์ต่อ)
constexpr uint32_t AP_CLOSE_MS    = 8000;    // ต่อเราเตอร์ได้นิ่งนานเท่านี้ → ปิด GantryLab (Board1 จะตามกลับมาเอง)
constexpr uint32_t AP_BUSY_GAP_MS = 20000;   // มีเครื่องต่อ GantryLab อยู่ → ลองเราเตอร์ทุก 20 วิพอ (ตอนสแกน วงจะสะดุด ~2 วิ)
constexpr uint32_t GIVEUP_MS      = 180000;  // ไม่มีเน็ต + ไม่มีใครต่ออยู่เลย 3 นาที → รีสตาร์ตบอร์ดเอง
constexpr uint32_t GIVEUP_LONG_MS = 600000;  // รีสตาร์ตไปแล้ว 3 รอบยังไม่ได้ → เหลือทุก 10 นาที
constexpr uint32_t STUCK_MS       = 45000;   // งานไหนเงียบเกินนี้ = โปรแกรมค้าง → รีสตาร์ตเอง

// ----------------------------- ไฟสถานะ -------------------------------
constexpr int  PIN_LED = 2;              // LED บนบอร์ด ESP32 DevKit ส่วนใหญ่
constexpr bool LED_ACTIVE_HIGH = true;   // ถ้าไฟติด/ดับกลับด้าน เปลี่ยนเป็น false

// ----------------------------- ขนาดบัฟเฟอร์ ---------------------------
constexpr int      RING_N         = 750;   // เก็บข้อมูลสดย้อนหลัง 15 วิ (50 Hz) → เว็บหลุดไม่เกิน 15 วิ กราฟไม่ขาด
constexpr int      MAX_PER_POLL   = 120;
constexpr int      LOG_N          = 30;
constexpr int      MAX_RESULTS    = 400;
constexpr int      CMDQ_N         = 8;
constexpr uint32_t CMD_RESEND_MS  = 60;    // ส่งคำสั่งซ้ำทุก 60 ms จนกว่าจะได้ ACK
constexpr uint32_t CMD_EXPIRE_MS  = 2500;  // เกินนี้ทิ้ง (กันคำสั่งค้างไปโผล่ทีหลัง)
constexpr uint32_t HELLO_MS       = 250;
constexpr uint32_t B1_TIMEOUT_MS  = 3000;  // ไม่ได้ข้อมูลจาก Board1 นานเท่านี้ = ออฟไลน์ (เดิม 1 วิ: Wi-Fi สะดุดนิดเดียวก็ขึ้นหลุด)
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

// steps/mm, หัวราง, ท้ายราง, CoM, ζ1, ω2, ζ2, a limit, v limit, แกนไจโร, กลับมุม, กลับทิศ,
// opts (ยังไม่ใช้ Limit switch, ปรับ L/สเกลมุมเองตอนสั่งแกว่ง), พัลส์/รอบ, rpm สูงสุด, เผื่อท้ายราง,
// สเกลมุม MPU (1 = เห็นครบ), เพดานสั่งแกว่ง °, ทิศแกนแกว่ง (เริ่มจากแกน X แล้ว Board1 หาเอง)
const CtrlConfig CFG_DEFAULT = { 40.0f, -5.0f, 300.0f, 5.0f, 1.0f, 1.0f, 1.0f, 3000.0f, 450.0f, GYRO_AXIS_AUTO, 0, 0,
                                 CFG_OPT_AUTOID, 400, 600, 20.0f, 1.0f, 20.0f, {10000, 0, 0} };

Preferences   prefs;
AsyncUDP      udp;
QueueHandle_t rxQueue;                   // แพ็กเก็ตจาก Board1 รอให้ loop() หยิบไปใช้
uint32_t      mySession;
volatile uint8_t netMode = NET_ROUTER;   // วงที่ใช้อยู่จริง (บอกเว็บ)
volatile bool apOn = false;              // เปิด GantryLab สำรองอยู่ไหม
uint8_t       bootReason = 0;            // สาเหตุที่ Board2 บูต
uint16_t      brownouts = 0;             // ไฟตกสะสมกี่ครั้ง (จำข้ามการปิดเครื่อง)
uint8_t       selfWhy = 0;               // ครั้งนี้บูตเพราะบอร์ดรีสตาร์ตตัวเอง: สาเหตุ (0 = ไม่ใช่)
RTC_NOINIT_ATTR uint32_t rtcMagic;       // หน่วยความจำที่รอดจากการรีสตาร์ต (แต่ไม่รอดจากไฟดับ)
RTC_NOINIT_ATTR uint32_t rtcWhy;
RTC_NOINIT_ATTR uint32_t rtcCount;
volatile uint32_t hbLink = 0, hbNet = 0, hbWeb = 0;   // แต่ละงานยังเดินอยู่ล่าสุดเมื่อไร (ดู stuckCheck)
volatile bool webPongSeen = false;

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

Sample*   ring = nullptr;                // จองจาก heap ตอนบูต (~42 KB ใหญ่เกินช่องตัวแปรปกติ)
uint32_t  nextIdx = 1;
LogEntry  logs[LOG_N];
uint32_t  nextLogId = 1;

PendCmd   cmdQ[CMDQ_N];
int       qHead = 0, qCount = 0;
uint32_t  cmdSeq = 0;

CtrlConfig cfg;
// ลูกตุ้มแต่ละชุด (ก้อน × เชือก) ที่ Board1 วัดของจริงมาแล้ว (v10) ไว้โชว์ + คำนวณแผนวิ่งบนเว็บ
//   แยกช่องตามชุด: เดิมมีค่า CoM ตัวเดียวใช้ร่วมกันทุกก้อนทุกเชือก วัดชุดหนึ่งไปทับอีกชุดจนเพี้ยน (เคยเหลือ L = 30 mm)
struct CalRec { uint16_t mass, rope, Lf, len; uint8_t seePct; };   // Lf = คาบคิดเป็นความยาว, len = ความยาวจริง (mm)
constexpr int CAL_N = 9;
CalRec    cal[CAL_N];
int       calCount = 0;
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
bool netUp()     { return nlUp() || apOn; }

uint32_t myIp() { return netMode == NET_ROUTER ? (uint32_t)WiFi.localIP() : (uint32_t)WiFi.softAPIP(); }

IPAddress bcastIp(bool ap) {                            // ที่อยู่ broadcast ของวง (ส่งถึงทุกเครื่องในวง)
  if (ap) { IPAddress a = WiFi.softAPIP(); return IPAddress(a[0], a[1], a[2], 255); }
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

const char* selfWhyText(uint8_t w) {
  switch (w) {
    case 1:  return "งานเว็บค้าง";
    case 2:  return "งานคุยกับ Board1 ค้าง";
    case 3:  return "งาน Wi-Fi ค้าง";
    case 4:  return "ต่อ Wi-Fi ไม่ได้นานเกิน";
    default: return "ไม่ทราบ";
  }
}

// รีสตาร์ตตัวเอง = ทำแทนการปิด-เปิดไฟ · ผลการทดลองอยู่ใน flash ไม่หาย, Board1 วิ่งต่อปกติ แล้วส่งผลให้ใหม่ตอนเจอกัน
void selfRestart(uint8_t why) {
  if (rtcMagic != 0x47A7CAFE) { rtcMagic = 0x47A7CAFE; rtcCount = 0; }
  rtcCount++; rtcWhy = why;
  Serial.printf("รีสตาร์ตตัวเอง: %s\n", selfWhyText(why));
  delay(50);
  esp_restart();
}

void mdnsRestart() {                                    // ประกาศชื่อ gantry.local ใหม่ทุกครั้งที่ได้วงใหม่
  MDNS.end();
  if (MDNS.begin(B2_HOSTNAME)) MDNS.addService("http", "tcp", 80);
}

void apOpen() {                                         // เปิด GantryLab (ถ้าตั้งเราเตอร์ไว้ = เปิดคู่กับการลองเราเตอร์)
  if (apOn) return;
  WiFi.mode(hasRouter() ? WIFI_AP_STA : WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS, AP_CHANNEL, 0, AP_MAX_CLIENTS);
  esp_wifi_set_bandwidth(WIFI_IF_AP, WIFI_BW_HT20);
  WiFi.setSleep(false);
  esp_wifi_set_ps(WIFI_PS_NONE);
  nlApOn = true; nlPower(NL_TX_MAX);
  apOn = true;
  mdnsRestart();
}

void apClose() {
  apOn = false; nlApOn = false;
  WiFi.enableAP(false);
  mdnsRestart();
}

bool b1Busy() { return b1Online && haveLatest && latest.state != ST_IDLE; }   // Board1 กำลังทำงานอยู่

// ตัดสินใจเรื่องวง (ทุก 20 ms ใน netTask) — ตัวต่อ/ลองใหม่จริงอยู่ใน nlStep() ของ netlink.h
//   เดิม (≤ v9): เข้าเราเตอร์ไม่ทันใน 15 วิตอนบูต → ไปอยู่ GantryLab "ถาวร" จนกว่าจะปิด-เปิดไฟ
//   (ไฟดับทั้งบ้าน: บอร์ดบูต 1 วิ แต่เราเตอร์บูต 1–2 นาที → ติดกับดักนี้ทุกครั้ง)
void netPolicy() {
  static bool wasUp = false, everUp = false;
  static uint32_t lastClientMs = 0;
  uint32_t now = millis();
  bool busyAp = apOn && WiFi.softAPgetStationNum() > 0;
  if (busyAp) lastClientMs = now;
  nlMinGap   = busyAp ? AP_BUSY_GAP_MS : 0;
  nlHold     = busyAp && b1Busy();                       // กำลังทดลองผ่าน GantryLab → ยังไม่ไปสแกนกวน
  nlCanReset = !apOn;
  nlStep();

  bool up = nlUp();
  char b[120];
  if (up != wasUp) {
    wasUp = up;
    if (up) {
      netMode = NET_ROUTER;
      mdnsRestart();
      char ipb[16]; ipStr(myIp(), ipb);
      snprintf(b, sizeof(b), "B2 ต่อ %s %s IP %s (%.1f วิ)", NET_SSID, everUp ? "ได้อีกครั้ง" : "แล้ว", ipb, nlBackMs / 1000.0f);
      addLog(0, 0, b);
      Serial.printf("เปิดเว็บ: http://%s   (หรือ http://%s.local)\n", ipb, B2_HOSTNAME);
      everUp = true;
      if (rtcMagic == 0x47A7CAFE) rtcCount = 0;
    } else {
      snprintf(b, sizeof(b), "B2 หลุดเราเตอร์! (%u %s)", (unsigned)nlReason, nlReasonText(nlReason));
      addLog(2, 0, b);
    }
  }
  if (up) {
    if (apOn && now - nlUpMs > AP_CLOSE_MS && !b1Busy()) {
      addLog(0, 0, "เราเตอร์กลับมาแล้ว → ปิด GantryLab");
      apClose();
    }
    return;
  }
  if (apOn) netMode = NET_HOTSPOT;
  if (!hasRouter()) return;
  // เปิดวงสำรองเฉพาะช่วงพักระหว่างรอบ (เปลี่ยนโหมดกลางการต่อ ไดรเวอร์งง)
  if (!apOn && nlPhase == NL_GAP && now - nlDownMs > AP_OPEN_MS) {
    nlRadioReset(); nlMiss = 0;                          // ล้างวิทยุก่อน เผื่อที่ต่อไม่ได้เพราะไดรเวอร์ค้าง
    apOpen();
    netMode = NET_HOTSPOT;
    snprintf(b, sizeof(b), "เข้า %s ไม่ได้ (%s) → เปิด %s สำรอง", NET_SSID, nlReasonText(nlReason), AP_SSID);
    addLog(1, 0, b);
  }
  // เปิด GantryLab แล้วไม่มีใครเข้ามาเลย + เราเตอร์ก็ไม่ได้ → ล้างวิทยุแล้วเปิดวงใหม่
  if (apOn && !busyAp && nlPhase == NL_GAP && nlMiss >= NL_RADIO_RESET * 2) {
    nlRadioReset(); nlMiss = 0;
    apOn = false; apOpen();
  }
  uint32_t alone = lastClientMs > nlDownMs ? lastClientMs : nlDownMs;
  uint32_t limit = (rtcMagic == 0x47A7CAFE && rtcCount >= 3) ? GIVEUP_LONG_MS : GIVEUP_MS;
  if (now - alone > limit) selfRestart(4);
}

void netTask(void*) {
  for (;;) {
    netPolicy();
    hbNet = millis();
    vTaskDelay(pdMS_TO_TICKS(20));
  }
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
bool fromAp(uint32_t ip) {                               // เครื่องนี้อยู่ในวง GantryLab ไหม
  if (!apOn) return false;
  IPAddress a(ip), g = WiFi.softAPIP();
  return a[0] == g[0] && a[1] == g[1] && a[2] == g[2];
}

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
    if (nlUp() && !fromAp(p.ip)) nlHeardMs = lastRxMs;    // ยังได้ยินผ่านเราเตอร์ = สายไม่ตาย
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
            if (b1Net.idSeq != b1IdSeq) {                 // Board1 เพิ่งวัดลูกตุ้มชุดนี้ (คาบ + ความยาว + ทิศ MPU) → จำแยกตามก้อน/เชือก
              b1IdSeq = b1Net.idSeq;
              applyIdent(b1Net);
            }
            if (b1Net.spdSeq != b1SpdSeq) {               // ทดสอบความเร็วเสร็จ → บันทึกเพดาน rpm + ความเร่ง (v12)
              b1SpdSeq = b1Net.spdSeq;
              applySpeed(b1Net.spdOk, b1Net.spdSet, b1Net.spdAcc);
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
  size_t cn = prefs.getBytesLength("cal");
  if (cn && cn <= sizeof(cal) && cn % sizeof(CalRec) == 0) calCount = prefs.getBytes("cal", cal, cn) / sizeof(CalRec);
  if (prefs.getUChar("cfgv", 0) < 10) {            // ใช้ v10 ครั้งแรก: ล้างค่า CoM / สเกล / แกน ที่ของเดิมวัดไว้เพี้ยน (ค่าอื่นไม่แตะ)
    cfg.com_offset_mm = 5; cfg.theta_scale = 1;
    cfg.gyro_invert = 0; axisFromSingle();
    cfg.opts |= CFG_OPT_AUTOID;
    if (fabsf(cfg.zeta_swing - 0.5f) < 0.01f && fabsf(cfg.wc - 4) < 0.01f) { cfg.zeta_swing = 1; cfg.wc = 1; cfg.zeta_cart = 1; }   // gain เริ่มต้นเดิม → ของใหม่
    prefs.putBytes("cfg", &cfg, sizeof(cfg));
    prefs.putUChar("cfgv", 10);
    addLog(0, 0, "v10: เริ่มวัดลูกตุ้มใหม่ทุกชุด");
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

// Board1 วัดลูกตุ้มชุดที่แขวนอยู่ได้ → จำไว้ในช่องของ "ก้อน × เชือก" นั้น (ปิดเครื่องแล้วไม่หาย)
//   ไม่ต้องส่งค่าตั้งกลับไปหา Board1 (Board1 ใช้ค่าที่วัดอยู่แล้ว) · ทิศ MPU เก็บลงค่าตั้ง ไว้โชว์มุมคร่าว ๆ ตอนเปิดเครื่องใหม่ก่อนเช็ก
void applyIdent(const NetInfo& ni) {
  float Lf = ni.idL_mm, len = ni.idLen_mm;
  if (!(Lf > 40 && Lf < 1000 && len > 40 && len < 1000)) return;
  int k = -1;
  for (int i = 0; i < calCount; i++) if (cal[i].mass == ni.idMass_g && cal[i].rope == ni.idRope_mm) k = i;
  if (k < 0) {
    if (calCount >= CAL_N) { memmove(cal, cal + 1, sizeof(CalRec) * (CAL_N - 1)); calCount--; }   // เต็ม → ทิ้งชุดเก่าสุด
    k = calCount++;
  }
  cal[k].mass = ni.idMass_g; cal[k].rope = ni.idRope_mm;
  cal[k].Lf = (uint16_t)lroundf(Lf); cal[k].len = (uint16_t)lroundf(len);
  cal[k].seePct = (uint8_t)constrain(lroundf(ni.idScale * 100), 1L, 200L);
  for (int i = 0; i < 3; i++) cfg.axis_v[i] = ni.idAxis[i];
  cfg.gyro_axis = GYRO_AXIS_AUTO; cfg.gyro_invert = 0;
  prefs.begin("gantry", false);
  prefs.putBytes("cal", cal, sizeof(CalRec) * calCount);
  prefs.putBytes("cfg", &cfg, sizeof(cfg));
  prefs.end();
  cfgVer++;                                               // เว็บโหลดค่าใหม่ไปโชว์
}

// ทดสอบความเร็วเสร็จ: Board1 หา rpm + ความเร่ง (v12) สูงสุดที่ไม่หลุดสเต็ปได้ → เก็บเป็นเพดาน
void applySpeed(uint16_t okRpm, uint16_t setRpm, uint16_t setAcc) {
  if (setRpm < 30 || setRpm > 3000) return;        // หลุดตั้งแต่ระดับแรก = ไม่เปลี่ยนค่าตั้ง (Board1 เตือนไปแล้ว)
  cfg.max_rpm = setRpm;
  if (setAcc >= 100 && setAcc <= 20000) cfg.a_limit_mms2 = setAcc;
  saveConfig();
  cfgVer++; cfgSynced = false;
  enqueueConfig();
  char s[120];
  snprintf(s, sizeof(s), "บันทึกเพดาน %u rpm เร่ง %.0f mm/s² (ไหวสุด %u rpm)", setRpm, cfg.a_limit_mms2, okRpm);
  addLog(0, 0, s);
}

// =====================================================================
//  เว็บเซิร์ฟเวอร์ (v10: esp_http_server แทน WebServer)
//  ทำไมเปลี่ยน: WebServer ของ Arduino ปิดการเชื่อมต่อทุกครั้งที่ตอบเสร็จ หน้าเว็บถามข้อมูล ~6 ครั้ง/วิ
//    = เปิดสายใหม่ 6 ครั้ง/วิ · สายใหม่ทุกเส้น ESP32 ตั้งเวลา "ส่งซ้ำถ้าไม่มีคำตอบ" ไว้ 3 วิ (LWIP_TCP_RTO_TIME)
//    → สัญญาณอ่อน (ปิดฝาตู้) แพ็กเก็ตหายชิ้นเดียว = ค้าง ~3 วิ = ขึ้น "เว็บช้า/หลุด"
//  แบบใหม่เปิดสายเส้นเดียวใช้ยาว: ระบบรู้จังหวะจริงของเน็ต แพ็กเก็ตหายก็ส่งซ้ำได้เร็ว และส่งแพ็กเก็ตน้อยลง
//    + รับได้หลายเครื่องพร้อมกัน เครื่องหนึ่งเปิดสายค้างไว้ก็ไม่บังเครื่องอื่น
// =====================================================================
httpd_handle_t webH = nullptr;
httpd_req_t*   webReq = nullptr;         // คำขอที่กำลังตอบ (httpd ทำทีละคำขอใน task เดียว → ใช้ตัวแปรรวมได้)
String         webArgs;                  // "a=1&b=2" จาก URL + เนื้อ POST
bool           webBad = false;           // ส่งไม่ออก → ปิดสายนี้ทิ้ง
int            webPatience = 1;          // ยอมรอส่งกี่รอบ (รอบละ 3 วิ)

void webRaw(const char* p, size_t n) {
  int waits = 0;
  while (n && !webBad) {
    int r = httpd_send(webReq, p, n > 4096 ? 4096 : n);
    if (r == HTTPD_SOCK_ERR_TIMEOUT && ++waits < webPatience) continue;
    if (r <= 0) { webBad = true; return; }
    waits = 0; p += r; n -= r; hbWeb = millis();
  }
}

// หัว + เนื้อ ส่งรวมในก้อนเดียว (แพ็กเก็ตน้อยสุด) · extra = หัวเพิ่ม ลงท้าย \r\n ทุกบรรทัด
void webSend(const char* status, const char* type, const char* extra, const char* body, size_t n) {
  bool join = n <= 20000;                // ก้อนใหญ่ (หน้าเว็บใน flash) ส่งตรงจาก flash ไม่ก๊อปเข้า RAM
  String h; h.reserve(260 + (join ? n : 0));
  h += "HTTP/1.1 "; h += status;
  if (type) { h += "\r\nContent-Type: "; h += type; h += "\r\nContent-Length: "; h += String((unsigned long)n); }
  h += "\r\n"; h += extra; h += "\r\n";
  if (join && n) h.concat(body, n);
  webRaw(h.c_str(), h.length());
  if (!join) webRaw(body, n);
}

// ส่งทีละก้อนโดยไม่รู้ความยาวก่อน (ผลการทดลอง / CSV)
void webChunkBegin(const char* type, const char* extra) {
  String h = "HTTP/1.1 200 OK\r\nContent-Type: "; h += type; h += "\r\nTransfer-Encoding: chunked\r\n"; h += extra; h += "\r\n";
  webRaw(h.c_str(), h.length());
}
void webChunk(const String& s) {
  if (!s.length()) return;
  char n[12]; snprintf(n, sizeof(n), "%x\r\n", (unsigned)s.length());
  String o; o.reserve(s.length() + 16); o += n; o += s; o += "\r\n";
  webRaw(o.c_str(), o.length());
}
void webChunkEnd() { webRaw("0\r\n\r\n", 5); }

int argPos(const char* k) {                              // ตำแหน่งค่าของ k ใน webArgs (-1 = ไม่มี)
  size_t kl = strlen(k);
  const char* base = webArgs.c_str();
  for (const char* p = base; p && *p; ) {
    if (*p == '&') { p++; continue; }
    if (!strncmp(p, k, kl) && p[kl] == '=') return (int)(p + kl + 1 - base);
    p = strchr(p, '&');
  }
  return -1;
}
bool hasArg(const char* k) { return argPos(k) >= 0; }
String arg(const char* k) {
  String o; int i = argPos(k);
  if (i < 0) return o;
  for (const char* p = webArgs.c_str() + i; *p && *p != '&'; p++) {
    if (*p == '+') o += ' ';
    else if (*p == '%' && isxdigit((uint8_t)p[1]) && isxdigit((uint8_t)p[2])) {
      char h[3] = {p[1], p[2], 0}; o += (char)strtoul(h, nullptr, 16); p += 2;
    } else o += *p;
  }
  return o;
}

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
  snprintf(b, sizeof(b), "[%lu,%lu,%lu,%.3f,%.2f,%.1f,%.3f,%.2f,%.3f,%.0f,%u,%u,%u,%u,%u,%u,%u,%.3f,%.3f]",
           (unsigned long)idx, (unsigned long)t.t_ms, (unsigned long)t.runId, fin(t.run_t), fin(t.x_mm),
           fin(t.v_mms), fin(t.theta_deg), fin(t.omega_dps), fin(t.amp_deg), fin(t.a_mms2),
           t.state, t.mode, t.flags, t.i2cErr, t.loopMaxUs, t.flags2, t.leg,
           fin(t.thetaY_deg), fin(t.ampY_deg));                   // (v11) แกว่งขวางราง (แกน Y)
  o += b;
}

void sendJson(const String& s) { webSend("200 OK", "application/json", "Cache-Control: no-store\r\n", s.c_str(), s.length()); }
void replyOk()                { sendJson("{\"ok\":true}"); }
void replyErr(const char* e)  { String o = "{\"ok\":false,\"err\":"; jsonStr(o, e); o += "}"; sendJson(o); }
float argF(const char* k, float def) { return hasArg(k) ? arg(k).toFloat() : def; }

// หน้าเว็บบีบอัดมาแล้ว (gzip ~1/3 ของเดิม) · โหลดซ้ำแล้วหน้าเว็บไม่เปลี่ยน → ตอบ 304 ไม่ต้องส่งใหม่เลย
void handleRoot() {
  char inm[48] = "";
  httpd_req_get_hdr_value_str(webReq, "If-None-Match", inm, sizeof(inm));
  webPatience = 4;                                       // เน็ตช้ามากก็ยอมรอจนโหลดหน้าได้
  if (strstr(inm, INDEX_ETAG)) webSend("304 Not Modified", nullptr, "Cache-Control: no-cache\r\nETag: " INDEX_ETAG "\r\n", "", 0);
  else webSend("200 OK", "text/html; charset=utf-8", "Content-Encoding: gzip\r\nCache-Control: no-cache\r\nETag: " INDEX_ETAG "\r\n",
               (const char*)INDEX_GZ, INDEX_GZ_LEN);
}

void handleState() {
  uint32_t since = strtoul(arg("since").c_str(), nullptr, 10);
  uint32_t logSince = strtoul(arg("log").c_str(), nullptr, 10);
  // คำขอที่ค้างในเน็ตนานทำให้เวลาที่ได้ "ช้า" ได้อย่างเดียว (เคยช้า 7 วิ) → คำขอถัดไปที่ใหม่กว่าเล็กน้อย = ใกล้เวลาจริงกว่า ขยับตาม
  //   ต่างเกิน 30 วิ = เครื่องอื่นที่นาฬิกาไม่ตรงกัน ไม่เชื่อ
  if (hasArg("ts")) {
    uint32_t ts = strtoul(arg("ts").c_str(), nullptr, 10), base = ts - millis() / 1000;
    if (ts > 1600000000UL && (!epochBase || (base > epochBase && base - epochBase < 30))) epochBase = base;
  }
  String o; o.reserve(12000);
  int rssi2 = nlUp() ? (int)nlRssi : 0;                          // netlink วัดให้ทุก 1 วิ (ไม่ต้องถามไดรเวอร์ทุกครั้ง)
  int stas  = apOn ? WiFi.softAPgetStationNum() : 0;
  {
  Lk l;
  char b[760];
  char sMe[16], sB1[16], sPeer[16];
  ipStr(myIp(), sMe); ipStr(b1Ip, sB1); ipStr(haveB1Net ? b1Net.peerIp : 0, sPeer);
  snprintf(b, sizeof(b),
           "{\"boot\":%lu,\"up\":%lu,\"b1\":%d,\"age\":%ld,\"rssi\":%d,\"rssi2\":%d,\"loss\":%.1f,\"cl\":%d,\"q\":%d,"
           "\"cfgOk\":%d,\"cv\":%lu,\"rv\":%lu,\"nres\":%d,\"fs\":%d,\"net\":%u,\"ip\":\"%s\",\"b1ip\":\"%s\",\"b1peer\":\"%s\","
           "\"b1rst\":%d,\"b1rb\":%u,\"b1drop\":%u,\"b1up\":%lu,\"b2rst\":%u,\"b2drop\":%u,\"b2why\":%u,\"spd\":[%u,%u,%u,%u],"
           "\"ap\":%d,\"rt\":%d,\"ping\":[%d,%d,%d],\"rmin\":%d,\"bo\":%u,\"self\":%u,\"radio\":%u,\"tx\":%d,\"back\":%lu,\"ssid\":",
           (unsigned long)mySession, (unsigned long)(millis() / 1000), b1Online ? 1 : 0,
           b1Ip ? (long)(millis() - lastRxMs) : -1L, haveB1Net ? (int)b1Net.rssi : 0,
           rssi2, lossPct, stas, qCount,
           cfgSynced ? 1 : 0, (unsigned long)cfgVer, (unsigned long)resultsVer, resultCount, fsOk ? 1 : 0,
           netMode, sMe, sB1, sPeer,
           haveB1Net ? (int)b1Net.resetReason : -1, b1Reboots, haveB1Net ? b1Net.wifiDrops : 0,
           haveB1Net ? (unsigned long)b1Net.uptime_s : 0UL, bootReason, (unsigned)nlDrops, (unsigned)nlReason,
           haveB1Net ? b1Net.spdSeq : 0, haveB1Net ? b1Net.spdOk : 0, haveB1Net ? b1Net.spdSet : 0, haveB1Net ? b1Net.spdAcc : 0,
           apOn ? 1 : 0, hasRouter() ? 1 : 0, nlPingSeen ? nlPingLoss() : -1, (int)(nlPingMs + 0.5f), nlPingN, nlUp() ? nlRssiMin() : 0,
           (unsigned)brownouts, (unsigned)selfWhy, (unsigned)nlResets, (int)nlTx / 4, (unsigned long)nlBackMs);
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

// เน็ตอ่อน → หน้าเว็บส่งคำสั่งเดิมซ้ำอีกสายได้ (เลข rid เดียวกัน) · เคยทำ rid นี้แล้ว → ตอบผลเดิม ไม่ทำซ้ำ (กด Jog ครั้งเดียวไม่วิ่ง 2 ที)
uint32_t    ridSeen[8];
const char* ridErr[8];
int         ridPos = 0;

void handleCmd() {
  const char* err = nullptr;
  uint32_t rid = strtoul(arg("rid").c_str(), nullptr, 10);
  bool dup = false;
  if (rid) for (int i = 0; i < 8; i++) if (ridSeen[i] == rid) { dup = true; err = ridErr[i]; }
  if (!dup) {
    { Lk l; err = doCmd(arg("c")); }
    if (rid) { ridSeen[ridPos] = rid; ridErr[ridPos] = err; ridPos = (ridPos + 1) % 8; }
  }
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
    s.mass_g  = (uint16_t)constrain(argF("mass", 200), 0.0f, 10000.0f);
    seq = enqueueCmd(TOPIC_CMD_SWING, &s, sizeof(s), false);
  } else if (c == "spdtest") {                             // หา rpm สูงสุดที่ไม่หลุดสเต็ป
    seq = enqueueCmd(TOPIC_CMD_SPDTEST, nullptr, 0, false);
  } else return "ไม่รู้จักคำสั่ง";
  if (!seq) return "คิวคำสั่งเต็ม รอแป๊บ";
  return nullptr;
}

void cfgJson(String& o) {
  char b[600];
  snprintf(b, sizeof(b),
           "{\"spm\":%.3f,\"smin\":%.1f,\"smax\":%.1f,\"com\":%.1f,\"z1\":%.3f,\"wc\":%.3f,\"z2\":%.3f,"
           "\"alim\":%.0f,\"vlim\":%.0f,\"axis\":%u,\"ginv\":%u,\"dinv\":%u,"
           "\"lim\":%u,\"ppr\":%u,\"rpm\":%u,\"emar\":%.1f,\"ts\":%.3f,\"swmax\":%.0f,\"auto\":%u,\"av\":[%.3f,%.3f,%.3f],\"cv\":%lu,\"synced\":%d,\"cal\":[",
           cfg.steps_per_mm, cfg.soft_min_mm, cfg.soft_max_mm, cfg.com_offset_mm, cfg.zeta_swing, cfg.wc,
           cfg.zeta_cart, cfg.a_limit_mms2, cfg.v_limit_mms, cfg.gyro_axis, cfg.gyro_invert, cfg.dir_invert,
           (cfg.opts & CFG_OPT_LIMITS) ? 1 : 0, cfg.pulses_per_rev, cfg.max_rpm, cfg.end_margin_mm,
           cfg.theta_scale, cfg.swing_max_deg, (cfg.opts & CFG_OPT_AUTOID) ? 1 : 0,
           cfg.axis_v[0] * 0.0001f, cfg.axis_v[1] * 0.0001f, cfg.axis_v[2] * 0.0001f, (unsigned long)cfgVer,
           cfgSynced ? 1 : 0);
  o += b;
  for (int i = 0; i < calCount; i++) {                     // ชุดที่วัดแล้ว: [ก้อน g, เชือก mm, คาบคิดเป็นความยาว mm, ความยาวจริง mm, MPU เห็น %]
    snprintf(b, sizeof(b), "%s[%u,%u,%u,%u,%u]", i ? "," : "", cal[i].mass, cal[i].rope, cal[i].Lf, cal[i].len, cal[i].seePct);
    o += b;
  }
  o += "]}";
}

void handleConfigGet() { String o; { Lk l; cfgJson(o); } sendJson(o); }

void handleConfigPost() {
  String o;
  { Lk l; applyConfigArgs(); cfgJson(o); }
  sendJson(o);
}

void applyConfigArgs() {                                   // เรียกตอนถือล็อก
  if (hasArg("reset")) { cfg = CFG_DEFAULT; calCount = 0; prefs.begin("gantry", false); prefs.remove("cal"); prefs.end(); }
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
  cfg.opts &= ~CFG_OPT_SHARP;                              // (v12) เลิกใช้: หักล้างแบบเร็วเสมอ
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
  webPatience = 3;
  webChunkBegin("application/json", "Cache-Control: no-store\r\n");
  String o; o.reserve(2400);
  o += "[";
  int n; { Lk l; n = resultCount; }
  for (int i = 0; i < n; ) {
    { Lk l; while (i < n && o.length() < 1800) { if (i) o += ','; appendResultJson(o, i); i++; } }
    webChunk(o); o = "";
    if (webBad) return;
  }
  o += "]";
  webChunk(o);
  webChunkEnd();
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
  webPatience = 4;
  webChunkBegin("text/csv; charset=utf-8", "Content-Disposition: attachment; filename=\"gantry_results.csv\"\r\n");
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
    webChunk(o); o = "";
    if (webBad) return;
  }
  webChunk(o);
  webChunkEnd();
}

void handleResultDel() {
  const char* err = nullptr;
  {
    Lk l;
    int i = arg("i").toInt();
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

void webRoute(bool post, const String& p) {
  if (!post) {
    if      (p == "/")            handleRoot();
    else if (p == "/api/state")   handleState();
    else if (p == "/api/config")  handleConfigGet();
    else if (p == "/api/results") handleResults();
    else if (p == "/results.csv") handleResultsCsv();
    else if (p == "/favicon.ico") webSend("204 No Content", nullptr, "", "", 0);
    else if (p.startsWith("/api")) webSend("404 Not Found", "application/json", "", "{\"ok\":false}", 12);
    else webSend("302 Found", "text/plain", "Location: /\r\n", "", 0);
  } else {
    if      (p == "/api/cmd")           handleCmd();
    else if (p == "/api/config")        handleConfigPost();
    else if (p == "/api/results/del")   handleResultDel();
    else if (p == "/api/results/clear") handleResultClear();
    else webSend("404 Not Found", "application/json", "", "{\"ok\":false}", 12);
  }
}

// ทุกคำขอเข้าทางนี้ (task ของ httpd): อ่านค่าที่ส่งมา → แยกตามที่อยู่ → ตอบ
esp_err_t webEntry(httpd_req_t* r) {
  hbWeb = millis();
  webReq = r; webBad = false; webPatience = 1; webArgs = "";
  const char* q = strchr(r->uri, '?');
  if (q) webArgs = q + 1;
  if (r->content_len > 2048) return ESP_FAIL;            // คำสั่งจริงยาวไม่ถึง 500 ตัว
  if (r->content_len > 0) {
    webArgs += '&';
    int left = (int)r->content_len, waits = 0;
    char b[257];
    while (left > 0) {
      int n = httpd_req_recv(r, b, left > 256 ? 256 : left);
      if (n == HTTPD_SOCK_ERR_TIMEOUT && ++waits < 2) continue;
      if (n <= 0) return ESP_FAIL;                       // ส่งมาไม่ครบ → ไม่ทำคำสั่งครึ่ง ๆ กลาง ๆ
      b[n] = 0; webArgs += b; left -= n;
    }
  }
  String path = r->uri;
  int cutAt = path.indexOf('?');
  if (cutAt >= 0) path.remove(cutAt);
  webRoute(r->method == HTTP_POST, path);
  webReq = nullptr; hbWeb = millis();
  return webBad ? ESP_FAIL : ESP_OK;                     // FAIL = ปิดสายนี้ (เบราว์เซอร์เปิดใหม่เอง)
}

esp_err_t webOpen(httpd_handle_t, int fd) {              // สายใหม่: ส่งทันทีไม่รอรวมก้อน + ตรวจว่าอีกฝั่งยังอยู่
  int on = 1, idle = 10, gap = 5, cnt = 3;
  setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &on, sizeof(on));
  setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, &on, sizeof(on));
  setsockopt(fd, IPPROTO_TCP, TCP_KEEPIDLE, &idle, sizeof(idle));
  setsockopt(fd, IPPROTO_TCP, TCP_KEEPINTVL, &gap, sizeof(gap));
  setsockopt(fd, IPPROTO_TCP, TCP_KEEPCNT, &cnt, sizeof(cnt));
  return ESP_OK;
}

void webStart() {
  httpd_config_t c = HTTPD_DEFAULT_CONFIG();
  c.core_id = 1;                                         // core 0 ให้ Wi-Fi + ลิงก์ Board1
  c.stack_size = 10240;
  c.max_open_sockets = 8;
  c.lru_purge_enable = true;                             // สายเต็ม → ตัดเส้นที่ไม่ได้ใช้นานสุด
  c.recv_wait_timeout = 3; c.send_wait_timeout = 3;
  c.uri_match_fn = httpd_uri_match_wildcard;
  c.open_fn = webOpen;
  if (httpd_start(&webH, &c) != ESP_OK) { webH = nullptr; Serial.println("เปิดเว็บเซิร์ฟเวอร์ไม่ได้!"); return; }
  httpd_uri_t u; memset(&u, 0, sizeof(u));
  u.uri = "/*"; u.handler = webEntry;
  u.method = HTTP_GET;  httpd_register_uri_handler(webH, &u);
  u.method = HTTP_POST; httpd_register_uri_handler(webH, &u);
}

// ---- ยามเฝ้าโปรแกรมค้าง (ทุก 1 วิ จาก timer): งานไหนเงียบเกิน 45 วิ → รีสตาร์ตเอง ----
void webPong(void*) { hbWeb = millis(); webPongSeen = true; }   // httpd ทำงานนี้ได้ = งานเว็บยังไม่ค้าง
void stuckCheck(void*) {
  static int div = 0;
  if (webH && ++div >= 5) { div = 0; httpd_queue_work(webH, webPong, nullptr); }
  uint32_t now = millis();
  if (webPongSeen && now - hbWeb > STUCK_MS && now > hbWeb) selfRestart(1);
  if (now - hbLink > STUCK_MS && now > hbLink) selfRestart(2);
  if (now - hbNet > STUCK_MS && now > hbNet) selfRestart(3);
}

// =====================================================================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== Board2 WebServer (Gantry Anti-Sway) ===");
  pinMode(PIN_LED, OUTPUT); ledSet(false);
  gLock = xSemaphoreCreateRecursiveMutex();
  ring = (Sample*)calloc(RING_N, sizeof(Sample));      // จองก่อนเปิด Wi-Fi ตอนหน่วยความจำยังว่างเป็นก้อนใหญ่
  if (!ring) { Serial.println("หน่วยความจำไม่พอ!"); delay(1000); esp_restart(); }
  mySession = esp_random();
  rxQueue = xQueueCreate(48, sizeof(RxPkt));
  bootReason = (uint8_t)esp_reset_reason();
  prefs.begin("gantry", false);                          // นับไฟตกสะสม (หลักฐานว่าแหล่งจ่ายอ่อน ปิดเครื่องแล้วไม่หาย)
  brownouts = prefs.getUShort("bo", 0);
  if (bootReason == 9) prefs.putUShort("bo", ++brownouts);
  prefs.end();
  Serial.printf("บูตเพราะ: %s (รหัส %u)\n", resetReasonText(bootReason), bootReason);

  loadConfig();
  fsOk = LittleFS.begin(true);
  loadResults();
  Serial.printf("LittleFS: %s, ผลเดิม %d รายการ\n", fsOk ? "OK" : "FAIL", resultCount);

  if (bootReason == 3 && rtcMagic == 0x47A7CAFE) selfWhy = (uint8_t)rtcWhy;
  if (bootReason != 3) rtcMagic = 0;                     // บูตแบบอื่น → ค่าในหน่วยความจำนี้เชื่อไม่ได้
  rtcWhy = 0;

  // ---- Wi-Fi: เริ่มต่อแล้วไปต่อเลย ไม่รอ (netTask คุมทั้งหมด หลุดเมื่อไรก็ต่อใหม่เอง) ----
  WiFi.setHostname(B2_HOSTNAME);
  nlWeakSupply = bootReason == 9;                        // บูตเพราะไฟตก → เริ่มต่อด้วยกำลังส่งต่ำ
  nlInit();
  if (hasRouter()) nlTarget(true);
  else { apOpen(); netMode = NET_HOTSPOT; Serial.printf("ปล่อย Wi-Fi \"%s\" → เปิด http://192.168.4.1\n", AP_SSID); }
  if (udp.listen(NET_UDP_PORT)) udp.onPacket(onUdpPacket);
  else Serial.println("เปิดพอร์ต UDP ไม่ได้!");
  webStart();

  char b[120];
  snprintf(b, sizeof(b), "Board2 บูตเพราะ: %s", selfWhy ? selfWhyText(selfWhy) : resetReasonText(bootReason));
  addLog((bootReason == 1 || bootReason == 3) ? 0 : 2, 0, b);
  if (bootReason == 9) {
    snprintf(b, sizeof(b), "ไฟเลี้ยง B2 ตก (สะสม %u ครั้ง) เช็กแหล่งจ่าย 5V", brownouts);
    addLog(2, 0, b);
  }

  // งานคุยกับ Board1 + งาน Wi-Fi อยู่ core 0 (core เดียวกับไดรเวอร์) แยกจากงานเว็บ (httpd บน core 1)
  hbLink = hbNet = hbWeb = millis();
  xTaskCreatePinnedToCore(linkTask, "link", 6144, nullptr, 3, nullptr, 0);
  xTaskCreatePinnedToCore(netTask,  "net",  6144, nullptr, 2, nullptr, 0);
  esp_timer_create_args_t ta; memset(&ta, 0, sizeof(ta));
  ta.callback = stuckCheck; ta.name = "stuck";
  esp_timer_handle_t th;
  if (esp_timer_create(&ta, &th) == ESP_OK) esp_timer_start_periodic(th, 1000000);
}

void loop() { vTaskDelay(pdMS_TO_TICKS(1000)); }             // งานทั้งหมดอยู่ใน task แล้ว

void linkTask(void*) {
  for (;;) {
    { Lk l; linkStep(); }
    hbLink = millis();
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}

void linkStep() {                                        // เรียกตอนถือล็อก
  processRx();
  processCmdQueue();

  static uint32_t lastHello = 0, lastStat = 0;
  static int lastClients = -1;
  uint32_t now = millis();
  bool up = netUp();

  if (up && now - lastHello >= HELLO_MS) {       // บีคอน + ACK ผลการทดลอง
    lastHello = now;
    HelloPayload hp = {ackSession, ackRunId, (uint8_t)(apOn ? WiFi.softAPgetStationNum() : 0)};
    // รู้จัก Board1 แล้ว → ส่งตรงไปที่ IP (ชัวร์กว่า) / ยังไม่รู้ → broadcast ทุกวงที่เปิดอยู่
    if (b1Online) sendTo(IPAddress(b1Ip), TOPIC_HELLO, 0, &hp, sizeof(hp));
    else {
      if (nlUp()) sendTo(bcastIp(false), TOPIC_HELLO, 0, &hp, sizeof(hp));
      if (apOn)   sendTo(bcastIp(true),  TOPIC_HELLO, 0, &hp, sizeof(hp));
    }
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
    int cl = apOn ? WiFi.softAPgetStationNum() : 0;
    if (apOn && cl != lastClients) {
      char b[80]; snprintf(b, sizeof(b), "เครื่องที่ต่อ Wi-Fi: %d (รวม Board1)", cl);
      addLog(0, 0, b); lastClients = cl;
    }
  }
}
