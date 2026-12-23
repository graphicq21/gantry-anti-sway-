// =====================================================================
//  netlink.h  —  ตัวดูแล Wi-Fi "หลุดแล้วต้องกลับมาเอง" (ใช้ร่วมกันทั้ง 2 บอร์ด)
//  !!! ไฟล์นี้ต้องเหมือนกันเป๊ะทั้ง 2 โฟลเดอร์ (แก้ที่ Bord_1_Contoll แล้วรัน python tools/sync_protocol.py) !!!
//
//  ทำไมไม่ใช้ auto-reconnect ของ ESP32 อย่างเดียว:
//    - ต่อได้แต่ไม่ได้ IP / เราเตอร์รีบูตแล้วย้ายช่อง / ไดรเวอร์ค้าง → มันไม่กลับมาเอง ต้องปิด-เปิดไฟ
//    - "ต่ออยู่แต่ส่งไม่ถึง" (สถานะบอกว่าต่อ แต่ข้อมูลไม่ไป) มันไม่รู้ตัว
//
//  บันไดกู้ (ไล่จากเบาไปหนัก):
//    1) หลุดปุ๊บ → ต่อใหม่ใน 0.2 วิ ด้วยช่อง+เราเตอร์ตัวเดิมที่จำไว้ (ไม่ต้องสแกน)
//    2) ไม่ได้   → สแกนทุกช่อง เลือกตัวที่สัญญาณแรงสุด
//    3) พลาดติดกัน 4 รอบ → ปิด-เปิดวิทยุ Wi-Fi ใหม่ทั้งตัว
//    4) (เฉพาะ Board2) นาน 3 นาทีและไม่มีใครต่ออยู่เลย → รีสตาร์ตบอร์ดเอง = เหมือนปิด-เปิดไฟให้
//  ระหว่างต่ออยู่: ping เราเตอร์ทุก 1 วิ → เงียบ 8 ครั้งติด = สายตาย ต่อใหม่
//
//  ลดสัญญาณรบกวน:
//    - ช่องกว้าง 20 MHz (HT20) แทน 40 → โดน Wi-Fi ข้างบ้านกวนน้อยลง ไปได้ไกลขึ้น
//    - สัญญาณดีอยู่แล้ว → ลดกำลังส่งเหลือ 13 dBm: กินไฟกระชากน้อยลง + รบกวนสาย MPU น้อยลง
//      สัญญาณอ่อน/ping หาย (เช่นปิดฝาตู้) → กลับไปส่งเต็มกำลังเอง
// =====================================================================
#pragma once
#include <WiFi.h>
#include <esp_wifi.h>
#include "ping/ping_sock.h"
#include "protocol.h"

constexpr uint32_t NL_FAST_MS     = 4000;    // รอบ "ต่อด้วยช่องเดิม" รอนานสุด
constexpr uint32_t NL_FULL_MS     = 10000;   // รอบ "สแกนทุกช่อง" รอนานสุด (รวมขอ IP)
constexpr int      NL_RADIO_RESET = 4;       // พลาดติดกันกี่รอบ → ปิด-เปิดวิทยุใหม่
constexpr int      NL_DEAD_PINGS  = 8;       // ping เงียบติดกันกี่ครั้ง = ต่ออยู่แต่ส่งไม่ถึง
constexpr uint8_t  NL_WHY_DEAD    = 250;     // รหัสสาเหตุของเราเอง: ping เงียบ (ไม่ชนกับรหัสของไดรเวอร์)
constexpr int8_t   NL_TX_MAX      = 78;      // กำลังส่ง หน่วย 0.25 dBm → 19.5 dBm
constexpr int8_t   NL_TX_LOW      = 52;      // 13 dBm
constexpr float    NL_RSSI_STRONG = -57.0f;  // แรงกว่านี้ → ลดกำลังส่งได้
constexpr float    NL_RSSI_WEAK   = -65.0f;  // อ่อนกว่านี้ → ส่งเต็มกำลัง

enum NlPhase : uint8_t { NL_OFF, NL_JOIN, NL_GAP, NL_UP };

uint8_t  nlPhase = NL_OFF;
bool     nlRouter = true;          // กำลังต่อ: true = เราเตอร์, false = GantryLab
bool     nlFast = false;           // รอบนี้ใช้ช่องเดิมที่จำไว้
uint32_t nlT0 = 0, nlGap = 0;      // เวลาเริ่มขั้นปัจจุบัน / พักกี่ ms ก่อนลองใหม่
int      nlFails = 0;              // พลาดติดกันกี่รอบ (วงนี้)
int      nlMiss = 0;               // พลาดติดกันกี่รอบ (นับรวมทุกวง ไว้ตัดสินใจปิด-เปิดวิทยุ)
uint32_t nlUpMs = 0, nlDownMs = 0; // ต่อได้เมื่อไร / เริ่มขาดเมื่อไร (0 = ตั้งแต่บูต)
uint32_t nlBackMs = 0;             // ครั้งล่าสุดใช้เวลากลับมากี่ ms
uint16_t nlDrops = 0, nlResets = 0;
volatile bool    nlLost = false;   // ไดรเวอร์แจ้งว่าต่อไม่ได้/หลุด
volatile uint8_t nlReason = 0;     // รหัสสาเหตุล่าสุด
int32_t  nlCh = 0;                 // ช่อง + BSSID ของเราเตอร์ที่ต่อได้ครั้งล่าสุด (0 = ยังไม่รู้)
uint8_t  nlBssid[6] = {0, 0, 0, 0, 0, 0};

// ---- ตัวบอร์ดเป็นคนตั้ง ----
uint32_t nlMinGap = 0;             // พักอย่างน้อยเท่านี้ก่อนลองเราเตอร์ใหม่ (มีคนใช้ GantryLab อยู่ → ไม่สแกนถี่)
bool     nlHold = false;           // ห้ามลองตอนนี้ (กำลังทดลองผ่าน GantryLab)
bool     nlCanReset = true;        // ปิด-เปิดวิทยุได้ไหม (Board1: เฉพาะตอนรถจอด, Board2: เฉพาะตอนไม่ได้เปิด GantryLab)
bool     nlApOn = false;           // เปิด GantryLab อยู่ → ส่งเต็มกำลังเสมอ
bool     nlWeakSupply = false;     // บูตเพราะไฟตก → ตอนต่อ 2 รอบแรกใช้กำลังส่งต่ำก่อน (กระชากไฟน้อย)
uint32_t nlHeardMs = 0;            // ได้ยินอีกบอร์ดล่าสุดเมื่อไร (ยังได้ยินอยู่ = เน็ตไม่ตาย ไม่ต้องสน ping)

// ---- คุณภาพสัญญาณ ----
float    nlRssi = 0;               // dBm ปรับให้เรียบแล้ว (0 = ยังไม่มีค่า)
int      nlRssiMinA = 0, nlRssiMinB = 0;   // อ่อนสุดในช่วง 30 วินี้ / 30 วิก่อนหน้า
uint32_t nlMinT = 0, nlTick = 0;
int8_t   nlTx = 0;                 // กำลังส่งที่ตั้งอยู่
volatile uint32_t nlPingHist = 0;  // ผล ping 32 ครั้งล่าสุด (บิต 1 = ตอบ)
volatile int      nlPingN = 0, nlPingRun = 0;   // มีผลกี่ครั้ง / เงียบติดกันกี่ครั้ง
volatile bool     nlPingSeen = false;           // เราเตอร์นี้เคยตอบ ping (บางตัวปิดไว้ → ไม่เอามาตัดสิน)
volatile float    nlPingMs = 0;
esp_ping_handle_t nlPingH = nullptr;

// รหัสสาเหตุหลุด (wifi_err_reason_t) → คำสั้น ๆ
const char* nlReasonText(uint8_t r) {
  switch (r) {
    case 200: return "สัญญาณหาย";                       // BEACON_TIMEOUT: ไม่ได้ยินเราเตอร์ (ไกล/โดนบัง/ไฟตก)
    case 201: return "หาเราเตอร์ไม่เจอ";                // NO_AP_FOUND
    case 2: case 4: case 15: case 202: case 204: return "ยืนยันรหัสไม่ผ่าน";
    case 3: case 8: return "เราเตอร์ตัดออก";
    case 203: return "เราเตอร์ไม่รับ";
    case NL_WHY_DEAD: return "ต่ออยู่แต่ส่งไม่ถึง";
    default:  return "อื่น ๆ";
  }
}

bool hasRouter() { return NET_SSID[0] != 0; }
bool nlUp()      { return nlPhase == NL_UP; }

void nlEvent(WiFiEvent_t e, WiFiEventInfo_t info) {     // ทำงานใน task ของ Wi-Fi → แค่จดไว้ ไม่ทำอะไรหนัก
  if (e != ARDUINO_EVENT_WIFI_STA_DISCONNECTED) return;
  uint8_t r = info.wifi_sta_disconnected.reason;
  if (r == 8) return;                                   // 8 = เราสั่งตัดเอง (ก่อนเริ่มต่อรอบใหม่)
  nlReason = r; nlLost = true;
}

// ----------------------------- ping เราเตอร์ ---------------------------
void nlPingMark(bool ok) {
  nlPingHist = (nlPingHist << 1) | (ok ? 1 : 0);
  if (nlPingN < 32) nlPingN = nlPingN + 1;
  if (ok) { nlPingRun = 0; nlPingSeen = true; } else nlPingRun = nlPingRun + 1;
}

void nlPingOk(esp_ping_handle_t h, void*) {
  uint32_t ms = 0;
  esp_ping_get_profile(h, ESP_PING_PROF_TIMEGAP, &ms, sizeof(ms));
  nlPingMs = nlPingN ? nlPingMs * 0.8f + ms * 0.2f : (float)ms;
  nlPingMark(true);
}
void nlPingNo(esp_ping_handle_t, void*) { nlPingMark(false); }

void nlPingStop() {
  if (!nlPingH) return;
  esp_ping_stop(nlPingH);
  esp_ping_delete_session(nlPingH);
  nlPingH = nullptr;
}

void nlPingStart() {
  nlPingStop();
  nlPingHist = 0; nlPingN = 0; nlPingRun = 0; nlPingSeen = false; nlPingMs = 0;
  IPAddress gw = WiFi.gatewayIP();
  if ((uint32_t)gw == 0) return;
  esp_ping_config_t c = ESP_PING_DEFAULT_CONFIG();
  ip_addr_t t; memset(&t, 0, sizeof(t));
  IP_ADDR4(&t, gw[0], gw[1], gw[2], gw[3]);
  c.target_addr = t;
  c.count = ESP_PING_COUNT_INFINITE;
  c.interval_ms = 1000; c.timeout_ms = 900; c.data_size = 32;
  esp_ping_callbacks_t cb; memset(&cb, 0, sizeof(cb));
  cb.on_ping_success = nlPingOk; cb.on_ping_timeout = nlPingNo;
  if (esp_ping_new_session(&c, &cb, &nlPingH) == ESP_OK) esp_ping_start(nlPingH);
  else nlPingH = nullptr;
}

int nlPingLoss() {                                      // ping หายกี่ % (32 ครั้งล่าสุด)
  int n = nlPingN, ok = 0;
  uint32_t h = nlPingHist;
  for (int i = 0; i < n; i++) ok += (h >> i) & 1;
  return n ? 100 * (n - ok) / n : 0;
}

int nlRssiMin() { return nlRssiMinA < nlRssiMinB ? nlRssiMinA : nlRssiMinB; }   // อ่อนสุดใน 30–60 วิล่าสุด

// ----------------------------- วิทยุ -----------------------------------
void nlPower(int8_t q) {
  if (q == nlTx) return;
  if (esp_wifi_set_max_tx_power(q) == ESP_OK) nlTx = q;
}

void nlRadioSetup() {                                   // ตั้งใหม่ทุกครั้งที่เปิดวิทยุ
  WiFi.setSleep(false);
  esp_wifi_set_ps(WIFI_PS_NONE);                        // ไม่ประหยัดไฟ = latency ต่ำ
  esp_wifi_set_bandwidth(WIFI_IF_STA, WIFI_BW_HT20);    // 20 MHz: โดนกวนน้อยกว่า 40 MHz
  nlTx = 0;
}

void nlRadioReset() {                                   // ปิด-เปิดวิทยุ = ล้างไดรเวอร์ที่ค้าง (บอร์ดไม่รีบูต มอเตอร์ไม่เกี่ยว)
  nlPingStop();
  WiFi.mode(WIFI_OFF);
  vTaskDelay(pdMS_TO_TICKS(300));
  WiFi.mode(WIFI_STA);
  nlRadioSetup();
  nlResets++;
}

// ----------------------------- ต่อ / หลุด / ลองใหม่ ---------------------
void nlJoin() {
  if (nlMiss >= NL_RADIO_RESET && nlCanReset) { nlMiss = 0; nlRadioReset(); }
  nlFast = nlRouter && nlCh > 0 && nlFails % 2 == 0;    // ช่องเดิมก่อน → ไม่ได้ก็สแกนทุกช่อง → สลับไปเรื่อย ๆ
  nlPower(nlWeakSupply && nlFails < 2 ? NL_TX_LOW : NL_TX_MAX);
  WiFi.disconnect();
  vTaskDelay(pdMS_TO_TICKS(100));                       // ให้ไดรเวอร์หยุดของเดิมก่อน ไม่งั้นตั้งวงใหม่ไม่ได้
  nlLost = false;
  // รอบเร็ว: เริ่มที่ช่องเดิม เจอแล้วต่อเลย · รอบเต็ม: สแกนครบทุกช่องแล้วเลือกตัวที่แรงสุด
  WiFi.setScanMethod(nlFast ? WIFI_FAST_SCAN : WIFI_ALL_CHANNEL_SCAN);
  if (nlFast)        WiFi.begin(NET_SSID, NET_PASS, nlCh, nlBssid);
  else if (nlRouter) WiFi.begin(NET_SSID, NET_PASS);
  else               WiFi.begin(AP_SSID, AP_PASS);
  nlPhase = NL_JOIN; nlT0 = millis();
}

void nlTarget(bool router) {                            // เลือกวง แล้วเริ่มต่อทันที
  nlPingStop();
  nlRouter = router; nlFails = 0;
  nlJoin();
}

void nlFail() {                                         // รอบนี้ไม่ได้ → พักแป๊บแล้วลองใหม่ (พักนานขึ้นเรื่อย ๆ ไม่เกิน 4 วิ)
  // ไดรเวอร์เงียบสนิท (ไม่บอกด้วยซ้ำว่าหาไม่เจอ) = น่าจะค้าง → นับ 2 จะได้ปิด-เปิดวิทยุเร็วขึ้น
  nlMiss += nlLost ? 1 : 2;
  WiFi.disconnect();
  nlFails++;
  uint32_t g = nlFails <= 2 ? 300 : nlFails <= 4 ? 1500 : 4000;
  nlGap = nlFast ? 300 : g > nlMinGap ? g : nlMinGap;   // รอบช่องเดิมพลาด → สแกนเต็มต่อเลย ไม่ต้องรอ
  nlPhase = NL_GAP; nlT0 = millis();
}

void nlOnUp() {
  nlPhase = NL_UP; nlUpMs = millis(); nlBackMs = nlUpMs - nlDownMs;
  nlFails = 0; nlMiss = 0; nlHeardMs = nlUpMs;
  if (nlRouter) {                                       // จำไว้ใช้ต่อแบบเร็วครั้งหน้า
    nlCh = WiFi.channel();
    uint8_t* b = WiFi.BSSID();
    if (b) memcpy(nlBssid, b, 6); else nlCh = 0;
  }
  nlRssi = 0; nlRssiMinA = 0; nlRssiMinB = 0; nlMinT = nlUpMs; nlTick = nlUpMs;
  nlPingStart();
}

void nlDrop(bool dead) {
  nlPingStop();
  if (nlDrops < 65535) nlDrops++;
  if (dead) nlReason = NL_WHY_DEAD;
  nlDownMs = millis();
  nlFails = dead ? 1 : 0;                               // สายตาย → ข้ามรอบช่องเดิม ไปสแกนเลือกใหม่เลย
  nlGap = 200; nlPhase = NL_GAP; nlT0 = nlDownMs;
}

void nlQuality() {                                      // ทุก 1 วิ: วัดสัญญาณ + เลือกกำลังส่ง
  int r = WiFi.RSSI();
  if (r < 0) {
    nlRssi = nlRssi < 0 ? nlRssi + 0.3f * (r - nlRssi) : (float)r;
    if (millis() - nlMinT > 30000) { nlMinT = millis(); nlRssiMinB = nlRssiMinA; nlRssiMinA = 0; }
    if (r < nlRssiMinA) nlRssiMinA = r;
  }
  bool lost5 = nlPingSeen && nlPingN >= 5 && (nlPingHist & 0x1F) != 0x1F;
  if (nlApOn || nlRssi < NL_RSSI_WEAK || lost5) nlPower(NL_TX_MAX);
  else if (nlRssi > NL_RSSI_STRONG && nlPingLoss() == 0) nlPower(NL_TX_LOW);
}

void nlInit() {                                         // เรียกครั้งเดียวตอนเริ่ม (ก่อน nlTarget)
  WiFi.persistent(false);                               // ไม่เขียน flash ทุกครั้งที่ต่อ
  WiFi.onEvent(nlEvent);
  WiFi.setAutoReconnect(false);                         // เราคุมเองทั้งหมด ไม่ให้ไลบรารีแย่งสั่งซ้อน
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  WiFi.mode(WIFI_STA);
  nlRadioSetup();
}

void nlStep() {                                         // เรียกบ่อย ๆ (ทุก 2–50 ms) ไม่บล็อกนาน
  uint32_t now = millis();
  bool up = WiFi.status() == WL_CONNECTED;
  switch (nlPhase) {
    case NL_JOIN:
      if (up) nlOnUp();
      else if (nlLost || now - nlT0 > (nlFast ? NL_FAST_MS : NL_FULL_MS)) nlFail();
      break;
    case NL_GAP:
      if (!nlHold && now - nlT0 >= nlGap) nlJoin();
      break;
    case NL_UP:
      if (!up) { nlDrop(false); break; }
      if (nlPingSeen && nlPingRun >= NL_DEAD_PINGS && now - nlHeardMs > 8000) { nlDrop(true); break; }
      if (now - nlTick >= 1000) { nlTick = now; nlQuality(); }
      break;
    default: break;
  }
}
