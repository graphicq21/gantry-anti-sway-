// =====================================================================
//  Board1_Controller.ino  —  ESP32 ตัวที่ 1 : "สมอง + กล้ามเนื้อ"
//  - อ่าน MPU6050 (ไจโร) 500 ครั้ง/วิ → มุมแกว่งของลูกตุ้ม
//  - สั่ง TB6600 + NEMA23 ด้วย hardware timer (พัลส์เนียน ไม่สะดุดเพราะ Wi-Fi)
//  - ทดลองหลัก: วิ่งไป-กลับจนสุดราง เทียบ ปิดระบบ (วิ่งธรรมดา) / เปิดระบบกันแกว่ง
//    กดเริ่มได้ทันที ไม่ต้องรอนิ่ง: สั่งให้แกว่งก่อนแล้วกดเริ่ม = เปิดระบบดูดการแกว่งทิ้งระหว่างวิ่ง
//    + สั่งให้แกว่งแล้วหยุดแกว่งอยู่กับที่ (แบบคลิป AntiSway)
//  - สั่งแกว่ง: ดูมุมจริงแล้วเขย่าจนถึงมุมที่ตั้ง เลี้ยงมุมไว้จนกดเริ่ม + หา L จริง / % ที่ MPU เห็น เอง (v8)
//    แกว่งได้ถึง 80° + รวมไจโร 3 แกน: MPU ติดเอียงก็เห็นการแกว่งครบ (v9)
//  - ทดสอบความเร็ว: ไล่ rpm ขึ้นจนหลุดสเต็ป (เช็กด้วยสวิตช์ HOME) แล้วตั้งเพดาน rpm ให้เอง (v9)
//  - คุยกับ Board2 ผ่าน Wi-Fi วงเดียวกัน (UDP) หา IP ของ Board2 เอง
//    ตั้งชื่อ/รหัส Wi-Fi ที่ protocol.h (NET_SSID / NET_PASS)
//  - แจ้งสาเหตุที่บอร์ดบูต (ไฟตก / ไฟกระตุก / แครช) ขึ้นหน้าเว็บ ไว้หาสาเหตุรีเซ็ตเอง
//  - Wi-Fi หลุดแล้วต่อกลับเอง (netlink.h) + กรองสัญญาณรบกวนไจโร 4 ชั้น (v10 ดู sensorTask)
//
//  ต่อสาย:
//    MPU6050 SDA → GPIO21, SCL → GPIO22, VCC → 3V3, GND → GND
//    TB6600  PUL+ → GPIO18, DIR+ → GPIO19, PUL− / DIR− → GND
//    (ENA ไม่ต้องต่อ = มอเตอร์ enable ตลอด)
//    ไฟสถานะ: LED บนบอร์ด (GPIO2) หรือต่อ LED เพิ่ม: GPIO2 → R 220Ω → ขายาว LED, ขาสั้น → GND
//             ติดค้าง = คุยกับ Board2 ได้แล้ว, กะพริบช้า = ต่อ Wi-Fi แล้ว รอ Board2,
//             กะพริบเร็ว = ยังต่อ Wi-Fi ไม่ได้
//    Limit switch (ยังไม่ติดก็ได้ ตั้ง "ใช้ Limit switch" ในหน้าเว็บ): HOME → GPIO25, END → GPIO26
//    ปุ่ม BOOT บนบอร์ด (GPIO0) = ปุ่มหยุดฉุกเฉินสำรอง
//
//  ใช้ได้กับ ESP32 Arduino core 2.0.x และ 3.x  (บอร์ด: "ESP32 Dev Module")
//  ไม่ต้องลงไลบรารีเพิ่ม
// =====================================================================
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <esp_wifi.h>
#include "esp_system.h"
#include <Wire.h>
#include <stdarg.h>
#include "esp_idf_version.h"
#include "esp_arduino_version.h"
#include "soc/soc.h"
#include "soc/gpio_reg.h"
#include "driver/gpio.h"
#include "protocol.h"
#include "netlink.h"              // ต่อ Wi-Fi / หลุดแล้วต่อใหม่เอง (ใช้ร่วมกับ Board2)

// ----------------------------- ขา -----------------------------------
constexpr int PIN_SDA = 21;
constexpr int PIN_SCL = 22;
constexpr int PIN_PUL = 18;
constexpr int PIN_DIR = 19;
constexpr int PIN_BTN = 0;            // ปุ่ม BOOT
constexpr int PIN_LED = 2;            // ไฟสถานะการเชื่อมต่อ (LED บนบอร์ด ESP32 DevKit ส่วนใหญ่)
constexpr bool LED_ACTIVE_HIGH = true;  // ถ้าไฟติด/ดับกลับด้าน เปลี่ยนเป็น false
constexpr int PIN_LIM_HOME = 25;      // Limit switch หัวราง (ฝั่ง 0 mm)
constexpr int PIN_LIM_END  = 26;      // Limit switch ท้ายราง
// ต่อ COM → GND, ขาสัญญาณ → GPIO (ใช้ pull-up ในชิป ไม่ต้องมีตัวต้านทาน)
//   ต่อขา NO อยู่  → true
//   ย้ายไปขา NC  → false  (ปลอดภัยกว่า: สายหลุด = ระบบหยุดเอง)
constexpr bool LIMIT_WIRED_NO = true;

// ----------------------------- โหมดทดสอบมอเตอร์ -----------------------
// true  = ทดสอบมอเตอร์ + Limit switch ผ่าน Serial Monitor 115200 (เว็บใช้ไม่ได้) ดูวิธีใช้ใน MotorTest.h
// false = ทำงานปกติ  ← ทดสอบเสร็จแล้วอย่าลืมเปลี่ยนกลับ แล้วอัปโหลดใหม่
constexpr bool MOTOR_TEST = false;
#include "MotorTest.h"
constexpr uint32_t PUL_MASK = 1UL << PIN_PUL;
constexpr uint32_t DIR_MASK = 1UL << PIN_DIR;
constexpr uint8_t  MPU_ADDR = 0x68;   // AD0 = GND

// ----------------------------- จังหวะเวลา ----------------------------
constexpr int   CTRL_HZ      = 500;            // ลูปควบคุม 500 Hz
constexpr int   TELEM_DIV    = 10;             // ส่งข้อมูลสด 500/10 = 50 Hz
constexpr int   STEP_ISR_HZ  = 40000;          // ISR พัลส์ 40 kHz → สเต็ปสูงสุด 20 kHz
constexpr float DT           = 1.0f / CTRL_HZ;
constexpr float GRAV         = 9.81f;

// ----------------------------- ค่าคงที่ปรับจูน ------------------------
constexpr float GYRO_LSB_DPS     = 32.8f;   // ±1000 °/s (v9: แกว่ง 80° เชือกสั้นหมุนได้ถึง ~600 °/s เกินช่วง ±500 เดิม)
constexpr float TAU_LEAK_IDLE    = 3.0f;    // s  ตอนว่าง: ดึงมุมกลับศูนย์เร็ว (กันดริฟต์)
// ตอนทดลอง: เดิม 10 วิ แต่ไบแอสไจโรที่เหลือ ε กลายเป็นมุมปลอมค้าง = ε·τ
//   closed-loop จะดันรถออกจากเป้า K3/K1 ≈ 14 mm ต่อ 1° ปลอม → ไหลไปแตะขอบราง
//   2 วิ: มุมปลอมเล็กลง 5 เท่า ส่วนมุมแกว่งจริง (ω ≥ 4.7 rad/s) เพี้ยน < 0.6%
constexpr float TAU_LEAK_RUN     = 2.0f;    // s
constexpr float BIAS_TRACK_TAU   = 20.0f;   // s  ตามค่าไบแอสไจโรตอนนิ่ง (อุณหภูมิเปลี่ยน)
constexpr float BIAS_TRACK_GATE  = 0.25f;   // °/s
constexpr float JOG_ACCEL_MMS2   = 600.0f;
constexpr float STOP_ACCEL_MMS2  = 3000.0f;
constexpr float KPOS_OPEN        = 5.0f;    // 1/s แก้ error ตำแหน่งเล็ก ๆ จากการปัดสเต็ป
constexpr float STILL_AMP_DEG    = 0.6f;    // ถือว่านิ่งพร้อมเริ่ม ถ้าแกว่ง < ค่านี้
constexpr float STILL_TIME_S     = 0.5f;
constexpr float STILL_WAIT_MAX_S = 15.0f;
constexpr float CALIB_TIME_S     = 2.0f;
constexpr float CALIB_MAX_STD    = 0.8f;    // °/s  สั่นเกินนี้ = ไม่นิ่ง คาลิเบรตไม่ผ่าน
constexpr float SETTLE_V_MMS     = 5.0f;    // รถต้องเกือบหยุดด้วยถึงจะนับว่านิ่ง
constexpr float EST_START_S      = 1.0f;    // เริ่มเก็บ envelope สำหรับประมาณเวลา decay
// Back to origin (homing)
constexpr float HOME_FAST_MMS      = 30.0f;  // วิ่งหาสวิตช์ HOME รอบแรก
constexpr float HOME_SLOW_MMS      = 4.0f;   // เข้าหาช้า ๆ รอบสอง (ได้จุดศูนย์แม่นขึ้น)
constexpr float HOME_BACKOFF_MM    = 4.0f;   // ถอยออกจากสวิตช์ก่อนเข้าหาช้า
constexpr float HOME_OFFSET_MM     = 8.0f;   // จุดที่สวิตช์ HOME ทำงาน = -8 mm → รถจอดรอที่ 0 mm (ไม่กดสวิตช์ค้าง)
constexpr float HOME_MAX_TRAVEL_MM = 600.0f; // วิ่งเกินนี้ยังไม่เจอ HOME = มีอะไรผิด
constexpr float HOME_TIMEOUT_S     = 60.0f;
constexpr float HOME_RETURN_MMS    = 50.0f;  // ไม่ใช้ Limit switch: Back to origin = วิ่งกลับ 0 mm ด้วยความเร็วนี้

// ----------------------------- ค่าตั้ง (Board2 ส่งมาทับตอนจับคู่) -------
CtrlConfig cfg = {
  40.0f,          // steps_per_mm : 400 พัลส์/รอบ (DIP half step) ÷ บอลสกรู lead 10 mm/รอบ
  -5.0f, 300.0f,  // หัวราง / ท้ายราง (soft limit)
  20.0f,          // com_offset_mm
  0.5f, 4.0f, 1.0f, // ζ1, ω2, ζ2  (ได้จาก simulation)
  3000.0f,        // a_limit
  450.0f,         // v_limit
  GYRO_AXIS_AUTO, 0, 0,   // รวมไจโร 3 แกน, ไม่กลับมุม, ไม่กลับทิศ
  CFG_OPT_AUTOID, // opts: ยังไม่ใช้ Limit switch, ปรับ L/สเกลมุมเองตอนสั่งแกว่ง
  400,            // pulses_per_rev (ตาม DIP)
  600,            // max_rpm
  20.0f,          // end_margin_mm
  1.0f,           // theta_scale: MPU เห็นมุมครบ 100%
  20.0f,          // swing_max_deg
  {10000, 0, 0}   // axis_v: เริ่มจากแกน X แล้วหาทิศจริงเองตอนสั่งแกว่ง
};
CtrlConfig pendingCfg;
bool hasPendingCfg = false;

// ---- ชนิดข้อมูลทั้งหมดต้องประกาศก่อนฟังก์ชันแรก (Arduino สร้าง prototype ให้อัตโนมัติ) ----
struct RxPkt  { uint32_t ip; uint8_t len; uint8_t data[250]; };
struct CmdMsg { uint8_t topic; uint8_t len; uint8_t data[64]; };

// โปรไฟล์การเคลื่อนที่ทรงสี่เหลี่ยมคางหมู (trapezoid)
struct Trap {
  float x0 = 0, d = 0, s = 1, vp = 0, a = 1, ta = 0, tc = 0, T = 0;
  void plan(float from, float to, float vmax, float amax) {
    x0 = from; float D = to - from; s = (D >= 0) ? 1.0f : -1.0f; d = fabsf(D);
    a = amax > 1 ? amax : 1; vmax = vmax > 1 ? vmax : 1;
    if (d < vmax * vmax / a) { vp = sqrtf(d * a); ta = vp / a; tc = 0; }
    else { vp = vmax; ta = vmax / a; tc = (d - vmax * vmax / a) / vmax; }
    T = 2 * ta + tc;
  }
  void eval(float t, float& x, float& v, float& acc) const {
    float px, pv, pa;
    if (t <= 0)            { px = 0; pv = 0; pa = 0; }
    else if (t < ta)       { px = 0.5f * a * t * t; pv = a * t; pa = a; }
    else if (t < ta + tc)  { px = 0.5f * a * ta * ta + vp * (t - ta); pv = vp; pa = 0; }
    else if (t < T)        { float td = T - t; px = d - 0.5f * a * td * td; pv = a * td; pa = -a; }
    else                   { px = d; pv = 0; pa = 0; }
    x = x0 + s * px; v = s * pv; acc = s * pa;
  }
  float target() const { return x0 + s * d; }
};

// =====================================================================
//  ตัวสร้างพัลส์ (Hardware timer ISR)  — DDS / phase accumulator
// =====================================================================
hw_timer_t* stepTimer = nullptr;
volatile int32_t  stepPos   = 0;     // ตำแหน่ง (สเต็ป)
volatile int32_t  stepInc   = 0;     // ความเร็ว (phase increment มีเครื่องหมาย)
volatile uint32_t isrWd     = 0;     // watchdog: ลูปควบคุมต้องรีเซ็ตตลอด
volatile bool     wdTripped = false;
volatile bool     dirInvert = false;
volatile int8_t   curDir    = 0;
uint32_t phaseAcc  = 0;
bool     pulseHigh = false;

void IRAM_ATTR onStepTimer() {
  if (pulseHigh) { REG_WRITE(GPIO_OUT_W1TC_REG, PUL_MASK); pulseHigh = false; }
  if (++isrWd > (uint32_t)(STEP_ISR_HZ / 10)) {   // ลูปควบคุมเงียบ > 100 ms → หยุดมอเตอร์เอง
    stepInc = 0;
    wdTripped = true;
    return;
  }
  int32_t inc = stepInc;
  if (inc == 0) return;
  int8_t want = (inc > 0) ? 1 : -1;
  if (want != curDir) {                            // เปลี่ยนทิศ: ตั้ง DIR ก่อน แล้วรอ 1 tick (25 us)
    curDir = want;
    bool level = (want > 0) != dirInvert;
    REG_WRITE(level ? GPIO_OUT_W1TS_REG : GPIO_OUT_W1TC_REG, DIR_MASK);
    return;
  }
  uint32_t mag  = (inc > 0) ? (uint32_t)inc : (uint32_t)(-inc);
  uint32_t prev = phaseAcc;
  phaseAcc += mag;
  if (phaseAcc < prev) {                           // ล้น = ถึงเวลาปล่อย 1 พัลส์
    REG_WRITE(GPIO_OUT_W1TS_REG, PUL_MASK);
    pulseHigh = true;
    stepPos += curDir;
  }
}

void startStepTimer() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  stepTimer = timerBegin(1000000);                          // 1 MHz
  timerAttachInterrupt(stepTimer, &onStepTimer);
  timerAlarm(stepTimer, 1000000 / STEP_ISR_HZ, true, 0);    // ทุก 25 us
#else
  stepTimer = timerBegin(0, 80, true);                      // 80 MHz / 80 = 1 MHz
  timerAttachInterrupt(stepTimer, &onStepTimer, true);
  timerAlarmWrite(stepTimer, 1000000 / STEP_ISR_HZ, true);
  timerAlarmEnable(stepTimer);
#endif
}

void setStepRate(float stepsPerSec) {
  const float maxRate = STEP_ISR_HZ * 0.5f - 1.0f;
  if (stepsPerSec >  maxRate) stepsPerSec =  maxRate;
  if (stepsPerSec < -maxRate) stepsPerSec = -maxRate;
  float inc = stepsPerSec * (4294967296.0f / STEP_ISR_HZ);
  if (inc >  2147483000.0f) inc =  2147483000.0f;
  if (inc < -2147483000.0f) inc = -2147483000.0f;
  stepInc = (int32_t)inc;
}

// =====================================================================
//  คิว / ตัวแปรสื่อสารระหว่าง task
// =====================================================================
QueueHandle_t cmdQueue, telemQueue, logQueue, resultQueue;
uint32_t mySession;

void utf8Trim(char* s) {           // ตัดตัวอักษรไทยที่โดนตัดครึ่งท้ายข้อความ
  size_t i = strlen(s); int cont = 0;
  while (i > 0 && ((uint8_t)s[i - 1] & 0xC0) == 0x80) { i--; cont++; }
  if (i == 0) { s[0] = 0; return; }
  uint8_t lead = (uint8_t)s[i - 1];
  if (!(lead & 0x80)) { s[i] = 0; return; }
  int need = (lead >= 0xF0) ? 3 : (lead >= 0xE0) ? 2 : 1;
  if (need != cont) s[i - 1] = 0;
}

void logMsg(uint8_t level, const char* fmt, ...) {
  LogPayload lp; lp.level = level;
  va_list ap; va_start(ap, fmt);
  vsnprintf(lp.text, sizeof(lp.text), fmt, ap);
  va_end(ap);
  utf8Trim(lp.text);
  Serial.printf("[B1][%c] %s\n", "IWE"[level > 2 ? 2 : level], lp.text);
  if (logQueue) xQueueSend(logQueue, &lp, 0);
}

// =====================================================================
//  MPU6050 (อ่านรีจิสเตอร์ตรง ๆ ไม่ต้องใช้ไลบรารี)
// =====================================================================
// อ่าน I2C ใน sensorTask (ไม่ใช่ลูปควบคุม) → I2C มีปัญหาแค่ไหน ลูปควบคุม/มอเตอร์ก็ไม่ค้างตาม
volatile bool     mpuOk = false;        // sensorTask เป็นคนตั้ง
uint8_t           mpuWho = 0;
volatile uint16_t i2cErrCount = 0;
int               i2cFailRun = 0;       // ใช้ใน sensorTask เท่านั้น
int16_t           gyroRaw[3] = {0, 0, 0};  // ค่าล่าสุดที่ลูปควบคุมรับมา
QueueHandle_t     gyroQueue = nullptr;  // sensorTask → ลูปควบคุม (ยาว 1 เก็บค่าล่าสุดค่าเดียว)
QueueHandle_t     accQueue = nullptr;   // ความเร่ง 3 แกน 50 ครั้ง/วิ (ใช้หาแนวลวดตอนนิ่งอย่างเดียว ดู gravityStep)
constexpr uint8_t  GYRO_STALE_TICKS = 25;    // ไม่มีค่าใหม่เกิน 50 ms = ถือว่า MPU หาย
constexpr uint32_t I2C_SLOW_US = 5000;       // อ่านครั้งเดียวเกิน 5 ms = นับว่า I2C ค้าง
uint8_t  gyroAge = 0;                   // ลูปควบคุมไม่ได้ค่าใหม่มากี่รอบแล้ว
bool     gyroNew = false;               // รอบนี้ได้ค่าใหม่ไหม
volatile TickType_t ctrlPhase = 0;      // tick ที่ลูปควบคุมเริ่ม (ให้ sensorTask อ่านก่อน 1 ms)
volatile bool       ctrlStarted = false;

// ---------------------------------------------------------------------
//  I2C แบบซอฟต์แวร์ (บิตแบง) — ค่าเริ่มต้น
//  ทำไม: Wire ของ ESP32 core 2.x ถ้าบัสสะดุด (สัญญาณรบกวน/สายยาว) จะค้าง "ทีละ 1 วิ" เสมอ
//        → มุมหายทั้งวิ การทดลองพัง · แบบซอฟต์แวร์พลาดครั้งไหนเสียแค่ครั้งนั้น (~0.5 ms)
//        แล้วปลดบัสเองทันที (ตี SCL 9 ครั้ง + STOP)
//  ขาเป็น open-drain จริง: "ปล่อย" = ให้ pull-up ดึงขึ้น, "ดึงลง" = ต่อลง GND
// ---------------------------------------------------------------------
//   true  = I2C ซอฟต์แวร์ ~180 kHz (แนะนำ)
//   false = Wire ของ ESP32 400 kHz (แบบเดิม)
constexpr bool     I2C_SOFT    = true;
constexpr int      I2C_HALF_US = 2;              // ครึ่งคาบนาฬิกา (us) ยิ่งมากยิ่งช้าแต่ทนสายยาว
constexpr uint32_t SDA_MASK = 1UL << PIN_SDA;    // GPIO 21/22 (< 32) อยู่รีจิสเตอร์ชุดแรก
constexpr uint32_t SCL_MASK = 1UL << PIN_SCL;

static inline void sdaLow()  { REG_WRITE(GPIO_OUT_W1TC_REG, SDA_MASK); }
static inline void sdaRel()  { REG_WRITE(GPIO_OUT_W1TS_REG, SDA_MASK); }
static inline void sclLow()  { REG_WRITE(GPIO_OUT_W1TC_REG, SCL_MASK); }
static inline bool sdaHigh() { return REG_READ(GPIO_IN_REG) & SDA_MASK; }
static inline void siDly()   { delayMicroseconds(I2C_HALF_US); }
// อ่าน SDA 3 ครั้งในช่วงที่ SCL สูง แล้วเอาเสียงข้างมาก (v10): สไปก์จากสายมอเตอร์/Wi-Fi สั้นกว่า 1 us
// โดนได้แค่ครั้งเดียวจาก 3 → บิตไม่เพี้ยน · ใช้เวลา ~2 us เท่ากับ siDly() เดิม ไม่ช้าลง
static inline bool sdaVote() {
  int n = sdaHigh() ? 1 : 0; delayMicroseconds(1);
  n += sdaHigh() ? 1 : 0;    delayMicroseconds(1);
  n += sdaHigh() ? 1 : 0;
  return n >= 2;
}

static bool sclRelWait() {                       // ปล่อย SCL แล้วรอให้ขึ้นจริง (สายยาว / slave ยืดนาฬิกา)
  REG_WRITE(GPIO_OUT_W1TS_REG, SCL_MASK);
  for (int i = 0; i < 100; i++) {
    if (REG_READ(GPIO_IN_REG) & SCL_MASK) return true;
    delayMicroseconds(1);
  }
  return false;                                  // มีอะไรดึง SCL ลงค้าง
}

static void siStop() {                           // STOP: SDA ขึ้นขณะ SCL สูง (เข้ามาตอน SCL ต่ำ)
  sdaLow(); siDly();
  sclRelWait(); siDly();
  sdaRel(); siDly();
}

static bool siStart() {                          // START / repeated START: SDA ลงขณะ SCL สูง
  sdaRel(); siDly();
  if (!sclRelWait()) return false;
  siDly();
  if (!sdaHigh()) return false;                  // มีอุปกรณ์ดึง SDA ค้าง = บัสค้าง
  sdaLow(); siDly();
  sclLow(); siDly();
  return true;
}

static bool siWrite(uint8_t b) {                 // ส่ง 1 ไบต์ คืน true = ได้ ACK
  for (uint8_t m = 0x80; m; m >>= 1) {
    if (b & m) sdaRel(); else sdaLow();
    siDly();
    if (!sclRelWait()) return false;
    siDly();
    sclLow();
  }
  sdaRel(); siDly();
  if (!sclRelWait()) return false;
  bool ack = !sdaVote();
  sclLow(); siDly();
  return ack;
}

static bool siRead(uint8_t& out, bool ack) {     // อ่าน 1 ไบต์ แล้วตอบ ACK (อ่านต่อ) / NACK (ไบต์สุดท้าย)
  uint8_t b = 0;
  sdaRel();
  for (int i = 0; i < 8; i++) {
    siDly();
    if (!sclRelWait()) return false;
    b = (b << 1) | (sdaVote() ? 1 : 0);
    sclLow();
  }
  if (ack) sdaLow();
  siDly();
  if (!sclRelWait()) return false;
  siDly();
  sclLow();
  sdaRel();
  out = b;
  return true;
}

static void siRecover() {                        // ปลดบัสค้าง: ตี SCL จน slave ปล่อย SDA (≤ 9 ครั้ง) แล้ว STOP
  sdaRel();
  for (int i = 0; i < 9 && !sdaHigh(); i++) {
    sclLow(); siDly();
    sclRelWait(); siDly();
  }
  sclLow(); siDly();
  siStop();
}

static void siInit() {
  REG_WRITE(GPIO_OUT_W1TS_REG, SDA_MASK | SCL_MASK);   // ตั้งระดับ "ปล่อย" ไว้ก่อนเปิดขา กันบัสกระตุก
  gpio_config_t io = {};
  io.pin_bit_mask = (1ULL << PIN_SDA) | (1ULL << PIN_SCL);
  io.mode         = GPIO_MODE_INPUT_OUTPUT_OD;   // open-drain + อ่านขากลับได้
  io.pull_up_en   = GPIO_PULLUP_ENABLE;          // pull-up ในชิป (เสริม pull-up บนบอร์ด MPU)
  io.pull_down_en = GPIO_PULLDOWN_DISABLE;
  io.intr_type    = GPIO_INTR_DISABLE;
  gpio_config(&io);
  siRecover();                                   // เผื่อบัสค้างมาจากก่อนรีเซ็ต
}

static bool siReadRegs(uint8_t reg, uint8_t* buf, int n) {
  bool ok = siStart() && siWrite(MPU_ADDR << 1) && siWrite(reg) &&
            siStart() && siWrite((MPU_ADDR << 1) | 1);
  for (int i = 0; ok && i < n; i++) ok = siRead(buf[i], i < n - 1);
  if (ok) siStop(); else siRecover();
  return ok;
}

static bool siWriteReg(uint8_t reg, uint8_t val) {
  bool ok = siStart() && siWrite(MPU_ADDR << 1) && siWrite(reg) && siWrite(val);
  if (ok) siStop(); else siRecover();
  return ok;
}

// ---- ทางเข้าเดียวของ I2C (เลือกซอฟต์แวร์/Wire ตาม I2C_SOFT) ----
bool i2cWriteReg(uint8_t reg, uint8_t val) {
  if (I2C_SOFT) return siWriteReg(reg, val);
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg); Wire.write(val);
  return Wire.endTransmission() == 0;
}

bool i2cReadRegs(uint8_t reg, uint8_t* buf, int n) {
  if (I2C_SOFT) return siReadRegs(reg, buf, n);
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint16_t)MPU_ADDR, (size_t)n, true) != (size_t)n) return false;
  for (int i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}

void i2cBegin() {
  if (I2C_SOFT) { siInit(); return; }
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  Wire.setTimeOut(3);                                  // ms (แต่ถ้าบัสค้างจริง core 2.x ยังรอ 1 วิ)
}

void i2cRestart() {                                    // กู้บัสตอน MPU หลุด
  if (I2C_SOFT) { siRecover(); return; }
  Wire.end(); i2cBegin();
}

bool mpuWrite(uint8_t reg, uint8_t val) {
  return i2cWriteReg(reg, val);
}

bool mpuInit(bool fullReset) {
  if (!i2cReadRegs(0x75, &mpuWho, 1)) return false;    // WHO_AM_I
  if (fullReset) { mpuWrite(0x6B, 0x80); delay(100); } // reset ทั้งชิป (ตอนบูตเท่านั้น)
  bool ok = mpuWrite(0x6B, 0x01);                      // ตื่น + ใช้ clock จากไจโร X
  ok &= mpuWrite(0x19, 0x00);                          // sample rate 1 kHz
  ok &= mpuWrite(0x1A, 0x03);                          // DLPF ~44 Hz (หน่วงแค่ ~5 ms)
  ok &= mpuWrite(0x1B, 0x10);                          // gyro ±1000 °/s (คู่กับ GYRO_LSB_DPS)
  ok &= mpuWrite(0x1C, 0x08);                          // accel ±4 g
  return ok;
}

bool mpuReadGyro(int16_t g[3]) {
  uint8_t b[6];
  if (!i2cReadRegs(0x43, b, 6)) return false;          // GYRO_XOUT_H … (อ่านรวดเดียว 6 ไบต์ ค่าไม่ปนรอบ)
  g[0] = (int16_t)((b[0] << 8) | b[1]);
  g[1] = (int16_t)((b[2] << 8) | b[3]);
  g[2] = (int16_t)((b[4] << 8) | b[5]);
  return true;
}

bool mpuReadAcc(int16_t a[3]) {
  uint8_t b[6];
  if (!i2cReadRegs(0x3B, b, 6)) return false;          // ACCEL_XOUT_H … (±4 g → 8192 ต่อ 1 g)
  a[0] = (int16_t)((b[0] << 8) | b[1]);
  a[1] = (int16_t)((b[2] << 8) | b[3]);
  a[2] = (int16_t)((b[4] << 8) | b[5]);
  return true;
}

bool gyroFresh() {                                     // มีค่าไจโรใหม่ ๆ ให้ใช้ไหม
  return mpuOk && gyroAge <= GYRO_STALE_TICKS;
}

// =====================================================================
//  สถานะระบบควบคุม (อยู่ใน controlTask บน core 1 เท่านั้น)
// =====================================================================
B1State state = ST_IDLE;
uint32_t tick = 0;
float vCmd = 0, aCmd = 0;             // mm/s, mm/s²
float thetaDeg = 0, omegaDps = 0, ampDeg = 0;   // omegaDps = ค่าหลังกรองแล้ว (ใช้ทุกที่)
float gyroBias[3] = {0, 0, 0};

// ---------------------------------------------------------------------
//  ตัวกรองความถี่ต่ำ (LPF) ของไจโร — Butterworth ลำดับ 2
//  ทำไม: ลูกตุ้ม+MPU ที่ห้อยด้วยสายไฟมี "อาการสั่นถี่" (บิด/โยกตัว ~5–20 Hz) ซ้อนกับการแกว่งจริง (~1 Hz)
//    - เปิดชดเชย: ตัวควบคุมเห็นอาการสั่นนี้แล้วเร่งรถตาม → สั่นหนักขึ้นเป็นวง (สั่นค้าง ±1–3° ไม่ยอมนิ่ง)
//    - แอมพลิจูด = √(θ² + (ω/ωn)²) ใช้ ω ดิบ → สั่นนิดเดียวก็พองเกิน 2° → จับ "นิ่ง" ไม่ได้
//  กรองที่ 4 Hz: ตัดอาการสั่น ≥ 5 Hz ได้หมด แต่การแกว่งจริง ~1 Hz ผ่านเกือบครบ
//  (จำลองแล้ว: θmax ตอนเปิดชดเชยเพิ่มแค่ ~15% นิ่งช้าลง ~0.2 วิ แลกกับไม่สั่นค้าง)
//  ใช้ค่าที่กรองแล้วทั้ง: มุม θ, ตัวควบคุม, แอมพลิจูด, θmax, กราฟบนเว็บ
// ---------------------------------------------------------------------
constexpr float GYRO_LPF_HZ = 4.0f;    // 0 = ไม่กรอง (แบบเดิม)
struct Lpf2 {
  float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
  void setup(float fc, float fs) {
    if (fc <= 0) { b0 = 1; b1 = b2 = a1 = a2 = 0; z1 = z2 = 0; return; }
    const float k = tanf(3.14159265f * fc / fs), q = 0.70710678f;
    const float n = 1.0f / (1.0f + k / q + k * k);
    b0 = k * k * n; b1 = 2 * b0; b2 = b0;
    a1 = 2 * (k * k - 1) * n; a2 = (1 - k / q + k * k) * n;
  }
  void reset(float x) { z1 = x * (1 - b0); z2 = x * (b2 - a2); }   // ให้เอาต์พุตเริ่มที่ x เลย (ไม่กระตุก)
  float step(float x) {
    float y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return y;
  }
};
Lpf2  gyroLpf;
float omegaRawDps = 0;                // ค่าดิบ (ก่อนกรอง ยังไม่แก้สเกล)
float omegaLpRaw = 0;                 // หลังกรอง ยังไม่แก้สเกล (ใช้หาสเกลตอนสั่งแกว่ง)
bool  calibrated = false, zeroSet = false, softHit = false;
float wnNow = sqrtf(GRAV / 0.22f);    // ความถี่ธรรมชาติลูกตุ้มตอนแกว่งมุมเล็ก √(g/L) (rad/s) ใช้คำนวณ envelope

// ---------------------------------------------------------------------
//  รวมไจโร 3 แกน (v9)
//  ไจโรแกนเดียวเห็นการแกว่งครบก็ต่อเมื่อแกนนั้นขนานกับแกนแกว่งพอดี · MPU ติดเอียง α → เห็นแค่ cos α
//    (ของจริงเห็น 0.788 = cos 38° · v8 เอา 0.788 ไปหารกลับ มุมถูกแล้ว แต่ค่าที่ตั้งเองจะโดนวัดทับทุกครั้ง)
//  v9: ส่วนที่หายไปไม่ได้หายไปไหน มันไปโผล่ที่อีก 2 แกน → หาทิศแกนแกว่ง n แล้วใช้ ω = n·(ωx, ωy, ωz)
//      ติดเอียงแค่ไหนก็เห็นครบ สเกลเลยควรได้ ~1.00
//  ลวดบิด: ก้อนหมุนรอบแนวลวด ไจโรเห็นปนมาด้วย → ตอนนิ่ง accelerometer บอกแนวดิ่ง = แนวลวด (grav)
//      แกนแกว่งต้องตั้งฉากกับแนวลวดเสมอ → บังคับ axN ⟂ grav แล้วการบิดหายไปจากค่าที่วัดทั้งหมด
// ---------------------------------------------------------------------
float axN[3] = {1, 0, 0};             // ทิศแกนแกว่งมองจาก MPU (ยาว 1) = cfg.axis_v หรือแกนเดี่ยวที่เลือก
float gyroV[3] = {0, 0, 0};           // ไจโร 3 แกน ลบไบแอสแล้ว (°/s)
float grav[3] = {0, 0, 0};            // แนวดิ่งมองจาก MPU ตอนลูกตุ้มนิ่ง (g)
int   gravN = 0;                      // เก็บมากี่ครั้งแล้ว (< 10 = ยังไม่ใช้)

// แกว่งมุมใหญ่ คาบยาวขึ้น: ω(A) = ω0 · ((1 + √cos(A/2)) / 2)²   (40° ช้าลง 3%, 60° 7%, 80° 12%)
float bigSwingFreq(float ampDegNow) {
  float q = 0.5f * (1.0f + sqrtf(cosf(fminf(ampDegNow, 170.0f) * 0.5f * 0.01745329f)));
  return q * q;
}

// คาลิเบรต
int   calibN = 0, calibTriesLeft = 0;
float calibSum[3], calibSq[3];
float calibP = 0, calibPq = 0;        // ผลรวมของ "แกนที่ใช้จริง" (รวม 3 แกนแล้ว) ไว้ดูว่าลูกตุ้มนิ่งไหม
constexpr float CALIB_MAX_STD_AX = 2.5f;   // °/s  แกนอื่นบิดนิดหน่อยได้ แต่ถ้าหมุนเกินนี้ ไบแอสแกนนั้นจะเพี้ยน

// การเคลื่อนที่ / ทดลอง
Trap  prof;
uint32_t profStartTick = 0, waitStartTick = 0, stillTicks = 0;
RunParams runP;
RunParams swRunP;                     // กดเริ่มระหว่างเขย่า/เลี้ยงมุม → เก็บไว้ ออกตัวทันทีที่มุมถึง
bool      swRunPending = false;
uint32_t runIdCounter = 0, curRunId = 0;
float K1 = 0, K2 = 0, K3 = 0, K4 = 0;
float mMaxMove, mMaxAfter, mLastBad, mOvershoot, mMaxAcc, estA1, estT1;
float mStartAmp = 0, mLastSwing = -1;   // แกว่งตอนออกตัว / ครั้งสุดท้ายที่แกว่ง ≥ เกณฑ์นิ่ง (s นับจากออกตัว, -1 = ไม่เคย)
bool  runSoftHit;
uint16_t loopMaxUs = 0;
int   btnLowTicks = 0;
// วัดอาการ "ลูปควบคุมสะดุด" (ปกติลูปเริ่มทุก 2 ms) → รายงานขึ้นเว็บ ไว้หาว่าอะไรไปแย่ง CPU
constexpr uint32_t STALL_WARN_US = 20000;     // ห่างเกิน 20 ms = นับว่าสะดุด
uint32_t lastGapUs = 0;                       // ช่วงห่างระหว่างรอบล่าสุด (us)
uint32_t stallCount = 0, stallMaxUs = 0, stallInMaxUs = 0, stallLogMs = 0;
long     stallNetAgeMs = -1;                  // สะดุดหนักสุดเกิดหลังส่ง NetInfo กี่ ms
volatile uint32_t netInfoSentMs = 0;          // commTask ตั้งค่าตอนส่ง NetInfo

// Limit switch + homing
bool    limHome = false, limEnd = false, prevHome = false, prevEnd = false;
int     limHomeCnt = 0, limEndCnt = 0;
uint8_t limitLatch = 0;            // 1 = ชน HOME, 2 = ชน END (ต้อง Back to origin)
bool    homed = false;
enum HomePhase : uint8_t { HP_FAST, HP_BACKOFF, HP_SLOW, HP_PARK };
HomePhase hPhase = HP_FAST;
int32_t  hStartSteps = 0, hPhaseSteps = 0, hReleaseSteps = 0;
bool     hReleased = false;
uint32_t hStartTick = 0;

// ทดสอบความเร็ว (ST_SPDTEST) ดูคำอธิบายที่ startSpeedTest
enum SptPhase : uint8_t { SPT_FWD, SPT_BACK, SPT_NEAR, SPT_TOUCH };
SptPhase sptPhase = SPT_FWD;
bool     sptOn = false;               // กำลังทดสอบอยู่ (รวมช่วงที่กลับไปหา HOME ระหว่างทดสอบ)
bool     sptFine = false;             // ช่วงไล่ละเอียดรอบสุดท้าย
int      sptPass = 0;                 // 0 = ลองเร็วขาไป, 1 = ลองเร็วขากลับ
uint16_t sptRpm = 0, sptOkRpm = 0;    // rpm ที่กำลังลอง / สูงสุดที่ผ่านแล้ว
volatile uint16_t spdSeq = 0, spdOk = 0, spdSet = 0;   // ผลล่าสุด → ส่งไปกับ NETINFO

float xMm() { return (float)stepPos / cfg.steps_per_mm; }
bool  limitsOn() { return cfg.opts & CFG_OPT_LIMITS; }
const char* zeroHint() { return limitsOn() ? "กด Back to origin ก่อน" : "jog รถไปหัวราง แล้วกด Set Zero ก่อน"; }

// ความเร็วรถสูงสุดที่ใช้ได้จริง = ค่าน้อยสุดของ (v สูงสุดรวม, รอบมอเตอร์สูงสุด, พัลส์สูงสุดของ ISR)
float vCap() {
  float vHw  = (STEP_ISR_HZ * 0.5f - 1.0f) / cfg.steps_per_mm;
  float rpm  = (state == ST_SPDTEST) ? sptRpm : cfg.max_rpm;          // ตอนทดสอบความเร็ว เพดาน = rpm ที่กำลังลอง
  float vRpm = rpm / 60.0f * cfg.pulses_per_rev / cfg.steps_per_mm;
  float v = cfg.v_limit_mms;
  if (vRpm < v) v = vRpm;
  if (vHw  < v) v = vHw;
  return v;
}

void applyVelocity(float v) {
  float vl = vCap();
  if (v >  vl) v =  vl;
  if (v < -vl) v = -vl;
  if (limHome && v < 0) v = 0;           // สวิตช์ถูกกดอยู่ → ห้ามวิ่งเข้าหามันอีก (ถอยออกได้)
  if (limEnd  && v > 0) v = 0;
  bool toSwitch = state == ST_SPDTEST && sptPhase >= SPT_NEAR;        // ทดสอบความเร็ว: ตั้งใจเลยขอบไปแตะสวิตช์ HOME
  if (zeroSet && !toSwitch) {            // soft limit: เบรกให้ทันก่อนถึงขอบ
    float x = xMm();
    float dPos = cfg.soft_max_mm - x, dNeg = x - cfg.soft_min_mm;
    float vPosMax = dPos > 0 ? sqrtf(2 * cfg.a_limit_mms2 * dPos) : 0;
    float vNegMax = dNeg > 0 ? sqrtf(2 * cfg.a_limit_mms2 * dNeg) : 0;
    if (v >  vPosMax) { v =  vPosMax; softHit = true; }
    if (v < -vNegMax) { v = -vNegMax; softHit = true; }
  }
  aCmd = (v - vCmd) / DT;
  vCmd = v;
  setStepRate(v * cfg.steps_per_mm);
}

void computeGains(float L) {
  // Pole placement: ระบบรถ+ลูกตุ้ม (รถ = double integrator เพราะ stepper คุมความเร่งได้ตรง)
  //   θ'' = -(g/L)θ - a/L ,  a = a_ref + K1(x_ref-x) + K2(v_ref-v) + K3·θ + K4·θ'
  // เลือกโพล: โหมดแกว่ง (ω1 = √(g/L), ζ1)  และ  โหมดรถ (ω2, ζ2)
  float w1 = sqrtf(GRAV / L), z1 = cfg.zeta_swing, z2 = cfg.zeta_cart, w2 = cfg.wc;
  if (w2 > 0.8f * w1) w2 = 0.8f * w1;    // ต้องให้ ω2 < ω1 ไม่งั้น K4 ติดลบ
  K1 = w2 * w2;
  K2 = 2 * z1 * w2 * w2 / w1 + 2 * z2 * w2;
  K3 = 4 * L * z1 * z2 * w1 * w2;
  K4 = 2 * L * z1 * (w1 * w1 - w2 * w2) / w1;
}

void sendResult(uint8_t reason, float t);

void loadAxis() {                       // cfg → axN (เรียกทุกครั้งที่ค่าตั้งเปลี่ยน)
  for (int i = 0; i < 3; i++) axN[i] = (cfg.gyro_axis == i) ? 1.0f : 0.0f;
  if (cfg.gyro_axis != GYRO_AXIS_AUTO) return;
  float s = 0;
  for (int i = 0; i < 3; i++) { axN[i] = cfg.axis_v[i] * 0.0001f; s += axN[i] * axN[i]; }
  s = sqrtf(s);
  if (s < 0.5f) { axN[0] = 1; axN[1] = axN[2] = 0; s = 1; }           // ค่าเสีย/ยังไม่เคยหา → ใช้แกน X ไปก่อน
  for (int i = 0; i < 3; i++) axN[i] /= s;
  cutTwist(axN);
}

// ตัดส่วนที่ขนานกับแนวลวดออกจากเวกเตอร์แกน (ไม่ปรับความยาวกลับเป็น 1: ส่วนที่เห็นการแกว่งยังเท่าเดิม สเกลเลยยังใช้ได้)
void cutTwist(float* v) {
  if (gravN < 10) return;
  float g2 = grav[0] * grav[0] + grav[1] * grav[1] + grav[2] * grav[2];
  float k = (v[0] * grav[0] + v[1] * grav[1] + v[2] * grav[2]) / g2;
  for (int i = 0; i < 3; i++) v[i] -= k * grav[i];
}

// หาแนวลวดจาก accelerometer (เฉพาะตอนว่าง/คาลิเบรต = รถไม่เร่ง)
//   ลูกตุ้มไม่ต้องนิ่งสนิทก็ได้: แรงที่ MPU รู้สึกคือแรงดึงของลวด ชี้ตามแนวลวดตลอดแม้แกว่งอยู่ ส่วนที่เหลือเฉลี่ยแล้วหักล้างกัน
void gravityStep(const int16_t* a) {
  if (state != ST_CALIB && state != ST_IDLE) return;
  float v[3], m = 0;
  for (int i = 0; i < 3; i++) { v[i] = a[i] / 8192.0f; m += v[i] * v[i]; }
  if (m < 0.7f || m > 1.4f) return;                                    // ไม่ใช่ ~1 g = มีคนจับ/กระแทก
  float k = gravN < 50 ? 1.0f / (gravN + 1) : 0.02f;                   // 50 Hz → เฉลี่ย ~1 วิ (ประมาณ 1 คาบ)
  for (int i = 0; i < 3; i++) grav[i] += (v[i] - grav[i]) * k;
  if (gravN < 1000) gravN++;
  if (state == ST_IDLE && cfg.gyro_axis == GYRO_AXIS_AUTO) loadAxis();
}

// เปลี่ยนสเกลมุมกลางทาง: มุมที่อินทิเกรตสะสมไว้ต้องคูณตาม ไม่งั้นมุมจะผิดไปอีกหลายวิ
void setThetaScale(float s) {
  if (!(s >= 0.2f && s <= 2.0f)) s = 1.0f;
  thetaDeg *= cfg.theta_scale / s;
  cfg.theta_scale = s;
}

void goIdle() {
  state = ST_IDLE; curRunId = 0;
  swRunPending = false;                 // STOP / ชนลิมิต ระหว่างเขย่า → ไม่ต้องออกตัวต่อ
  sptOn = false;                        // STOP ระหว่างทดสอบความเร็ว → จบการทดสอบ
  applyVelocity(0);
  if (hasPendingCfg) {
    hasPendingCfg = false;
    float oldSpm = cfg.steps_per_mm, oldScale = cfg.theta_scale;
    cfg = pendingCfg; dirInvert = cfg.dir_invert; curDir = 0;
    loadAxis();
    thetaDeg *= oldScale / cfg.theta_scale;
    if (fabsf(cfg.steps_per_mm - oldSpm) > 0.001f * oldSpm) {
      zeroSet = false; homed = false;
      logMsg(1, "steps/mm เปลี่ยน → %s", zeroHint());
    }
    if (!limitsOn()) { limitLatch = 0; limHome = limEnd = false; limHomeCnt = limEndCnt = 0; }
  }
}

void beginStop() {
  if (state == ST_SPDTEST) { zeroSet = false; homed = false; }       // หยุดกลางการทดสอบ: อาจหลุดสเต็ปไปแล้ว ตำแหน่งเชื่อไม่ได้
  state = (fabsf(vCmd) > 0.01f) ? ST_STOPPING : ST_IDLE; if (state == ST_IDLE) goIdle();
}

bool isRunState() {
  return state == ST_RUN_RETURN || state == ST_WAIT_STILL || state == ST_RUN_MOVE || state == ST_RUN_SETTLE;
}

void finishRun(uint8_t reason) {
  // ยังไม่ได้เริ่มวิ่งจริง (กำลังกลับหัวราง/รอนิ่ง) แล้วโดนหยุด → ยกเลิกเฉย ๆ ไม่ต้องลงผล
  if (state == ST_RUN_RETURN || (state == ST_WAIT_STILL && reason != END_NOT_STILL)) {
    logMsg(1, "ยกเลิก Run#%lu (ยังไม่ได้เริ่มวิ่ง ไม่ลงผล)", (unsigned long)curRunId);
    beginStop();
    return;
  }
  float t = (tick - profStartTick) * DT;
  if (state == ST_WAIT_STILL) t = 0;
  sendResult(reason, t);
  beginStop();
}

// ---------------------------- Limit switch ----------------------------
// กันสัญญาณรบกวนจากสายมอเตอร์ (เคยเจอ "ชนลิมิต" ทั้งที่รถห่างสวิตช์ ~35 mm):
//   เห็น "กด" → +1, เห็น "ปล่อย" → −2  ต้องสะสมถึง 8 (≈16 ms กดค้างจริง) ถึงนับว่ากด
//   สัญญาณรบกวนแบบแว้บ ๆ จะโดนลบออกเร็วกว่าที่สะสม → ไม่หลุด
//   ชนจริงเลยไปแค่ 16 ms × ความเร็ว (60 mm/s → 1 mm, หา HOME ช้า 4 mm/s → 0.06 mm)
constexpr int LIM_DEBOUNCE_N = 8;
void debounceLimit(int pin, int& cnt, bool& pressed) {
  bool raw = digitalRead(pin) == (LIMIT_WIRED_NO ? LOW : HIGH);
  if (raw) { if (cnt < LIM_DEBOUNCE_N) cnt++; } else { cnt = cnt > 2 ? cnt - 2 : 0; }
  if (cnt >= LIM_DEBOUNCE_N) pressed = true;
  else if (cnt == 0) pressed = false;
}

void hardStop() { vCmd = 0; aCmd = 0; setStepRate(0); }   // หยุดทันที ไม่ไล่ความเร็วลง

void limitHit(uint8_t which, bool dirMismatch) {
  hardStop();
  if (isRunState()) finishRun(END_LIMIT_SW); else goIdle();
  zeroSet = false; homed = false; limitLatch = which;      // ตำแหน่งอาจคลาด → ต้อง Back to origin
  if (dirMismatch) logMsg(2, "ทิศไม่ตรง! เช็ก 'กลับทิศมอเตอร์' หรือสาย HOME/END สลับกัน");
  // บอกตำแหน่งที่ชนด้วย: ถ้าห่างจุดสวิตช์จริงมาก = สัญญาณรบกวน ไม่ใช่ชนจริง
  logMsg(2, which == 2 ? "ชนลิมิตท้าย (END) ที่ x=%.0f mm! กด Back to origin" : "ชนลิมิต HOME ที่ x=%.0f mm! กด Back to origin", xMm());
}

void homingFail(const char* why) {
  hardStop(); goIdle(); zeroSet = false; homed = false;               // (goIdle ยกเลิกการทดสอบความเร็วให้ด้วย)
  logMsg(2, "Home ไม่สำเร็จ: %s", why);
}

void startHoming() {
  zeroSet = false; homed = false;
  hStartSteps = hPhaseSteps = stepPos; hStartTick = tick; hReleased = false;
  hPhase = limHome ? HP_BACKOFF : HP_FAST;
  state = ST_HOMING;
  logMsg(0, "Back to origin: วิ่งหา HOME...");
}

float rampTo(float target, float acc) {
  float dv = acc * DT;
  if (target > vCmd + dv) return vCmd + dv;
  if (target < vCmd - dv) return vCmd - dv;
  return target;
}

void homingStep() {
  const float spm = cfg.steps_per_mm;
  if ((tick - hStartTick) * DT > HOME_TIMEOUT_S) { homingFail("ใช้เวลาเกิน 60 วิ"); return; }
  switch (hPhase) {
    case HP_FAST:                                        // 1) วิ่งเร็วไปทาง − จนชน HOME
      if (limHome) { hardStop(); hPhase = HP_BACKOFF; hReleased = false; hPhaseSteps = stepPos; break; }
      if (fabsf((stepPos - hStartSteps) / spm) > HOME_MAX_TRAVEL_MM) { homingFail("วิ่ง 600 mm ไม่เจอ HOME (เช็กสาย/ทิศมอเตอร์)"); return; }
      applyVelocity(rampTo(-HOME_FAST_MMS, JOG_ACCEL_MMS2));
      break;
    case HP_BACKOFF:                                     // 2) ถอยออกจนสวิตช์ปล่อย + อีก 4 mm
      if (!hReleased) {
        if (!limHome) { hReleased = true; hReleaseSteps = stepPos; }
        else if ((stepPos - hPhaseSteps) / spm > 30) { homingFail("ถอยแล้ว HOME ยังกดค้าง (สวิตช์ค้าง/ทิศกลับ?)"); return; }
      } else if ((stepPos - hReleaseSteps) / spm >= HOME_BACKOFF_MM) {
        hardStop(); hPhase = HP_SLOW; hPhaseSteps = stepPos; break;
      }
      applyVelocity(rampTo(HOME_SLOW_MMS * 2, JOG_ACCEL_MMS2));
      break;
    case HP_SLOW:                                        // 3) เข้าหาช้า ๆ → จุดศูนย์แม่น
      if (limHome) {
        hardStop();
        stepPos = (int32_t)lroundf(-HOME_OFFSET_MM * spm);   // จุดที่สวิตช์ทำงาน = -8 mm
        zeroSet = true;
        prof.plan(xMm(), 0.0f, HOME_FAST_MMS, JOG_ACCEL_MMS2);
        profStartTick = tick; hPhase = HP_PARK;
        break;
      }
      if (fabsf((stepPos - hPhaseSteps) / spm) > HOME_BACKOFF_MM + 20) { homingFail("เข้าหาช้าแล้วไม่เจอ HOME"); return; }
      applyVelocity(rampTo(-HOME_SLOW_MMS, JOG_ACCEL_MMS2));
      break;
    case HP_PARK: {                                      // 4) วิ่งไปจอดที่ 0 mm
      float t = (tick - profStartTick) * DT, xr, vr, ar;
      prof.eval(t, xr, vr, ar);
      applyVelocity(vr + KPOS_OPEN * (xr - xMm()));
      if (t >= prof.T + 0.1f) {
        bool testing = sptOn;
        homed = true; limitLatch = 0; goIdle();
        if (testing) sptBegin();                          // กลับมาตั้งศูนย์ระหว่างทดสอบความเร็ว → ลองระดับต่อไป
        else logMsg(0, "Back to origin เสร็จ ✓ รถอยู่ที่ 0 mm พร้อมทดลอง");
      }
      break;
    }
  }
}

void checkLimits() {
  if (!limitsOn()) {                      // ยังไม่ติดสวิตช์ → ไม่อ่านขาเลย (สายลอยจะได้ไม่หลอกระบบ)
    limHome = limEnd = prevHome = prevEnd = false; limHomeCnt = limEndCnt = 0;
    return;
  }
  debounceLimit(PIN_LIM_HOME, limHomeCnt, limHome);
  debounceLimit(PIN_LIM_END,  limEndCnt,  limEnd);
  bool homeEdge = limHome && !prevHome, endEdge = limEnd && !prevEnd;
  prevHome = limHome; prevEnd = limEnd;
  bool moving = fabsf(vCmd) > 0.01f;

  if (state == ST_HOMING) {
    if (endEdge)                    homingFail("ชน END ระหว่างหา HOME → ทิศมอเตอร์กลับ?");
    else if (homeEdge && vCmd > 0.01f) homingFail("HOME ทำงานตอนวิ่งทาง + → ทิศกลับหรือสายสลับ");
    return;
  }
  if (state == ST_SPDTEST) {             // HOME: speedTestStep จัดการเอง (ใช้เช็กตำแหน่ง) · END ไม่ควรโดนเลย
    if (limEnd && vCmd > 0.01f) sptLost("ชน END");
    return;
  }
  if (limEnd && vCmd > 0.01f)        limitHit(2, false);   // วิ่งเข้าหา END
  else if (limHome && vCmd < -0.01f) limitHit(1, false);   // วิ่งเข้าหา HOME
  else if ((homeEdge || endEdge) && moving) limitHit(endEdge ? 2 : 1, true);  // โดนกดตอนวิ่ง "ออก" = ทิศผิด
}

// ---------------------------------------------------------------------
//  ทดสอบความเร็ว (v9): หา rpm สูงสุดที่มอเตอร์ไม่หลุดสเต็ป แล้วตั้งเพดานให้เอง
//  ทำไมต้องวัด: มอเตอร์หลุดที่กี่ rpm ขึ้นกับไฟเลี้ยงไดรเวอร์เป็นหลัก (จำลอง NEMA23: 24 V ~750, 36 V ~1075)
//    ความเร่ง/ไมโครสเต็ปแทบไม่มีผล · ระบบเป็น open-loop ไม่มี encoder → รู้ว่าหลุดได้จากตำแหน่งสวิตช์ HOME เท่านั้น
//  แต่ละระดับ: วิ่งเร็วขาไป กลับช้า → แตะ HOME ช้า ๆ ดูว่าตำแหน่งตรงไหม · แล้วไปช้า กลับเร็ว → แตะ HOME อีกที
//    (วิ่งเร็วทีละขา: ถ้าหลุดขาไป รถจะอยู่ใกล้ HOME กว่าที่คิด ขากลับเลยต้องช้า จะได้ไม่กระแทกสวิตช์)
//  ไล่ 600, 700, 800, ... จนหลุด → ตั้งศูนย์ใหม่ → ลองค่ากลาง (+50) → เพดาน = 95% ของค่าสูงสุดที่ผ่าน
// ---------------------------------------------------------------------
constexpr uint16_t SPT_START_RPM = 600, SPT_STEP_RPM = 100, SPT_FINE_RPM = 50;
constexpr float SPT_SAFE_MMS = 50.0f;    // ขาที่ไม่ได้ทดสอบ วิ่งเท่านี้ (600 rpm ที่ lead 5)
constexpr float SPT_LOST_MM  = 0.3f;     // ตำแหน่ง HOME คลาดเกินนี้ = หลุดสเต็ป (หลุด 1 ครั้งน้อยสุด = 0.1 mm มักเป็นหลาย mm)
constexpr float SPT_KEEP     = 0.95f;    // เผื่อ 5% จากค่าที่ผ่าน

void startSpeedTest() {
  if (state != ST_IDLE) { logMsg(1, "ไม่รับ: เครื่องยังไม่ว่าง"); return; }
  if (!limitsOn())      { logMsg(1, "ทดสอบความเร็วต้องเปิดใช้ Limit switch ก่อน"); return; }
  if (cfg.soft_max_mm - cfg.end_margin_mm < 100) { logMsg(1, "ไม่รับ: รางสั้นไป เช็กขอบราง"); return; }
  sptRpm = SPT_START_RPM; sptOkRpm = 0; sptFine = false;
  startHoming();                          // ตั้งศูนย์ใหม่ก่อนเสมอ → เสร็จแล้วเรียก sptBegin()
  sptOn = true;
  logMsg(0, "ทดสอบความเร็ว: ใช้เวลา ~2-3 นาที เฝ้ารางไว้นะ");
}

void sptMove(float to, float v) {
  prof.plan(xMm(), to, v, v > SPT_SAFE_MMS ? cfg.a_limit_mms2 : JOG_ACCEL_MMS2);
  profStartTick = tick; softHit = false;
}

void sptBegin() {                         // เริ่มระดับ sptRpm (รถอยู่แถว 0 mm ตั้งศูนย์แล้ว)
  float v = sptRpm / 60.0f * cfg.pulses_per_rev / cfg.steps_per_mm;
  if (v > cfg.v_limit_mms || v * cfg.steps_per_mm > STEP_ISR_HZ * 0.5f - 1.0f) { sptDone(false); return; }   // สุดที่บอร์ดสั่งได้
  sptOn = true; sptPass = 0; state = ST_SPDTEST; sptPhase = SPT_FWD;
  sptMove(cfg.soft_max_mm - cfg.end_margin_mm, v);
  logMsg(0, "ลอง %u rpm (%.0f mm/s)...", sptRpm, v);
}

void sptLost(const char* how) {           // หลุดสเต็ปที่ระดับนี้
  hardStop();
  logMsg(0, "%u rpm: หลุดสเต็ป (%s)", sptRpm, how);
  bool again = !sptFine && sptOkRpm > 0;
  if (again) { sptFine = true; sptRpm = sptOkRpm + SPT_FINE_RPM; }
  else sptDone(true);
  goIdle(); limitLatch = 0;
  startHoming();                          // ตำแหน่งเพี้ยนแล้ว → ตั้งศูนย์ใหม่ (again = แล้วลองระดับกลางต่อ)
  sptOn = again;
}

void sptDone(bool lost) {                 // สรุปผล + ตั้งเพดาน rpm
  spdOk = sptOkRpm; spdSet = 0;
  if (sptOkRpm) {
    spdSet = (uint16_t)(sptOkRpm * SPT_KEEP / 10.0f) * 10;
    cfg.max_rpm = spdSet;
    logMsg(0, "ไหวสุด %u rpm → ตั้งเพดาน %u rpm (%.0f mm/s)", sptOkRpm, spdSet, spdSet / 60.0f * cfg.pulses_per_rev / cfg.steps_per_mm);
  } else logMsg(2, "หลุดตั้งแต่ %u rpm! เช็กไฟเลี้ยงไดรเวอร์", SPT_START_RPM);
  spdSeq++;
  if (!lost) { goIdle(); startMove(0.0f, SPT_SAFE_MMS); }       // ตำแหน่งยังถูกอยู่ → กลับไปจอดที่ 0
}

void speedTestStep() {
  float t = (tick - profStartTick) * DT, xr, vr, ar, x = xMm();
  float vTest = sptRpm / 60.0f * cfg.pulses_per_rev / cfg.steps_per_mm;
  if (limHome && vCmd < -0.01f && sptPhase != SPT_TOUCH) { sptLost("ถึง HOME ก่อนกำหนด"); return; }
  if (sptPhase == SPT_TOUCH) {                                   // เข้าหาสวิตช์ช้า ๆ แบบเดียวกับตอนตั้งศูนย์ → เทียบตำแหน่งได้ตรง ๆ
    float err = x + HOME_OFFSET_MM;                              // ตั้งศูนย์ไว้ว่าสวิตช์ทำงานที่ −8 mm
    if (limHome) {
      hardStop();
      if (fabsf(err) > SPT_LOST_MM) { char b[40]; snprintf(b, sizeof(b), "คลาด %.1f mm", err); sptLost(b); return; }
      if (sptPass == 0) {                                        // ขาไปผ่าน → ลองขากลับ
        sptPass = 1; sptPhase = SPT_FWD;
        sptMove(cfg.soft_max_mm - cfg.end_margin_mm, SPT_SAFE_MMS);
        return;
      }
      sptOkRpm = sptRpm;                                         // ผ่านทั้ง 2 ขา
      logMsg(0, "%u rpm: ผ่าน ✓", sptRpm);
      if (sptFine) { sptDone(false); return; }
      sptRpm += SPT_STEP_RPM;
      sptBegin();
      return;
    }
    if (err < -5.0f) { sptLost("คลาดเกิน 5 mm"); return; }       // เลยจุดที่ควรเจอแล้วยังไม่เจอ
    applyVelocity(rampTo(-HOME_SLOW_MMS, JOG_ACCEL_MMS2));
    return;
  }
  prof.eval(t, xr, vr, ar);
  applyVelocity(vr + KPOS_OPEN * (xr - x));
  if (t < prof.T + 0.15f) return;
  switch (sptPhase) {
    case SPT_FWD:                                                // ถึงท้ายราง → กลับ (ขาเร็วหยุดเผื่อไว้ก่อนถึงหัวราง)
      sptPhase = SPT_BACK;
      sptMove(cfg.soft_min_mm + cfg.end_margin_mm, sptPass == 1 ? vTest : SPT_SAFE_MMS);
      break;
    case SPT_BACK: sptPhase = SPT_NEAR; sptMove(3.0f - HOME_OFFSET_MM, HOME_FAST_MMS); break;
    default:       sptPhase = SPT_TOUCH; break;
  }
}

void startCalib(int tries) {
  calibN = 0; calibTriesLeft = tries; calibP = calibPq = 0;
  for (int i = 0; i < 3; i++) { calibSum[i] = 0; calibSq[i] = 0; }
  state = ST_CALIB;
}

void startMove(float target, float speed) {
  if (speed < 1) speed = 1;
  prof.plan(xMm(), target, speed, JOG_ACCEL_MMS2);
  profStartTick = tick; softHit = false;
  state = ST_MOVE;
}

// โปรไฟล์ "ไม่ให้ลูกตุ้มแกว่ง": ให้ช่วงเร่งและช่วงเบรกยาวเท่ากับคาบแกว่งพอดี (n คาบ)
// → ลูกตุ้มแกว่งครบรอบพอดีตอนหยุดเร่ง ไม่เหลือแกว่งค้าง (sim: เหลือ ~0.01° เทียบ jog ธรรมดา ~4°)
void planSwingFree(Trap& p, float from, float to, float vmax, float amax, float Tp) {
  float d = fabsf(to - from);
  for (int n = 1; n <= 20; n++) {
    float ta = n * Tp, v = vmax;
    if (v * ta > d) v = d / ta;          // ระยะสั้น → ไม่มีช่วงวิ่งคงที่
    float a = v / ta;
    if (a <= amax) { p.plan(from, to, v, a); return; }
  }
  p.plan(from, to, vmax, amax);
}

Trap  retProf;                          // โปรไฟล์ตอนกลับหัวรางก่อนเริ่มทดลอง
float runTarget = 0;

// ---------------------------------------------------------------------
//  การทดลองหลัก (v6): วิ่งไป-กลับจนสุดราง แบบคลิป AntiSway
//  หัวราง A = ขอบต่ำสุด + ระยะเผื่อ, ท้ายราง B = ขอบสูงสุด − ระยะเผื่อ (เผื่อให้ตัวชดเชยขยับเลยได้)
//  ไป A แบบไม่ให้แกว่ง → ออกตัวทันที → A→B → จอด → B→A → จอด → ... (trips รอบ) → รอนิ่งที่ A
//  (v7) ไม่ต้องรอลูกตุ้มนิ่งก่อนแล้ว (ติ๊ก RUN_OPT_WAIT = รอแบบ v6):
//   - ลูกตุ้มแกว่งอยู่ (≥ SH_SWING_GO_DEG) เช่นเพิ่งกดสั่งแกว่ง → ออกตัวจากตรงนั้นเลย ไปปลายที่ไกลกว่าก่อน
//     เปิดระบบ = ดูดการแกว่งทิ้งระหว่างวิ่ง · ปิดระบบ = แกว่งค้างไปตลอดทาง (เหมือนคลิป AntiSway)
//   - แกว่งอยู่แต่ชิดปลายราง (< SH_SWING_ROOM_MM) → ไปกลางรางก่อน (ตัวชดเชยต้องมีที่ขยับ ~2 mm/°)
//   - นิ่งอยู่ → ไปหัวราง A แบบไม่ให้แกว่ง แล้วออกตัวทันที
//   จำลองแล้ว (L 0.257, v 53, a 400, 2 รอบ, เริ่มกลางราง แกว่ง 5–15°): เปิด หยุดแกว่งใน 1–4 วิ ทั้งที่ยังวิ่งอยู่
//   จอดปลายรางเหลือ ≤ 1° · ปิด จอดแต่ละครั้งยังแกว่ง 3–8° นิ่งจริงที่ ~33 วิ
//   ปิดระบบ: trapezoid ธรรมดา ออกตัว/เบรกด้วย a ที่ตั้ง (เหมือนเครนทั่วไป)
//   เปิดระบบ: 1) โปรไฟล์ไม่ให้แกว่ง: ช่วงเร่ง/เบรกยาว 1 คาบแกว่งพอดี → ลูกตุ้มเอียงตามแล้วกลับตรงเองตอนเร่งเสร็จ
//            2) feedback จาก MPU แก้เฉพาะ "ส่วนที่แกว่งผิดจากแผน" = θ จริง − θ อ้างอิง (แบบจำลองลูกตุ้ม)
//               ทุกอย่างตรงแผน → ตัวชดเชยแทบไม่ทำอะไร · เชือกยาวคลาด/มีคนไปแตะ → ตัวชดเชยดึงให้หยุดแกว่ง
//  เข้าจังหวะ (RUN_OPT_SYNC): v ให้ ระยะ/v = (k+½)·คาบ และเวลาจอด ≈ จำนวนเต็ม·คาบ
//   → ปิดระบบ: แรงกระตุกตอนออกตัว/เบรกทุกครั้งเสริมกัน แกว่งชัด (เคสแย่สุด) · เปิดระบบใช้ v/เวลาจอดเดียวกัน
//  จำลองแล้ว (L 0.275, v 62, a 800, 2 รอบ): ปิด แกว่ง ~10° รอนิ่งอีก ~48 วิ · เปิด แกว่ง ~0.6° นิ่งทันทีที่จอด
//   (L คลาด ±15% หรือ MPU วัดได้แค่ 60% เปิดระบบยังได้ < 0.7°)
// ---------------------------------------------------------------------
constexpr int   SHUTTLE_MAX_TRIPS  = 4;
constexpr float SHUTTLE_V_HEADROOM = 0.97f;  // v ≤ 97% ของเพดาน (เดิม 90%) จำลองแล้วตัวชดเชยยังหยุดแกว่งได้เท่าเดิม
constexpr float SH_SWING_GO_DEG    = 1.5f;   // แกว่งเท่านี้ขึ้นไป = "เริ่มทั้งที่แกว่ง" ออกตัวจากตรงนั้นเลย
constexpr float SH_SWING_ROOM_MM   = 40.0f;  // แกว่งอยู่แต่ห่างปลายรางน้อยกว่านี้ → ไปกลางรางก่อน
float    shA = 0, shB = 0, shDwell = 1, shTp = 1;
float    shX0 = 0;                           // จุดออกตัวเที่ยวแรก (ปกติ = A, เริ่มทั้งที่แกว่ง = ตรงที่รถอยู่)
bool     shFirstToB = true;                  // เที่ยวแรกไปท้ายราง (B) ไหม
bool     shGoNow = true;                     // กลับหัวราง/ไปกลางรางเสร็จ → ออกตัวเลย (false = รอนิ่งแบบ v6)
int      shLeg = 0, shLegs = 0;              // เที่ยวที่ (0..) / ทั้งหมด (= 2 × trips)
bool     shParked = false;                   // กำลังจอดที่ปลายราง
uint32_t shPhaseTick = 0;                    // tick ที่เริ่มเที่ยว/เริ่มจอด
float    moveEndT = 0;                       // วินาทีที่รถจอดครั้งสุดท้าย (นับจากออกตัว) ยังวิ่งอยู่ = 1e9
// ลูกตุ้มอ้างอิง = แบบจำลองที่ถูกเร่งด้วยโปรไฟล์เดียวกับรถ (θ'' = −(g/L)θ − a/L)
float refTh = 0, refOm = 0;                  // rad, rad/s
float refThM = 0, refOmM = 0;                // °, °/s หลังผ่าน LPF + leaky integrator ตัวเดียวกับค่าที่วัด (หน่วงเท่ากัน)
Lpf2  refLpf;

void refReset() { refTh = 0; refOm = 0; refThM = 0; refOmM = 0; refLpf.reset(0); }

void refStep(float ar) {
  float w2 = wnNow * wnNow;                                 // g/L  →  1/L = ω²/g
  refOm += (-w2 * refTh - ar * 0.001f * w2 / GRAV) * DT;
  refTh += refOm * DT;
  refOmM = refLpf.step(refOm * 57.29578f);
  refThM += refOmM * DT;
  refThM -= refThM * (DT / TAU_LEAK_RUN);
}

bool legToB() { return ((shLeg % 2) == 0) == shFirstToB; }  // เที่ยวที่ shLeg วิ่งไปท้ายราง?

void planLeg() {                     // วางโปรไฟล์เที่ยวที่ shLeg: เที่ยวแรกออกจาก shX0 แล้วสลับ A↔B ไปเรื่อย ๆ
  bool toB = legToB();
  float from = (shLeg == 0) ? shX0 : (toB ? shA : shB), to = toB ? shB : shA;
  if (runP.mode == MODE_CLOSED) planSwingFree(prof, from, to, runP.vmax_mms, runP.amax_mms2, shTp);
  else                          prof.plan(from, to, runP.vmax_mms, runP.amax_mms2);
  shParked = false; shPhaseTick = tick;
}

// อ้างอิงของรถตอนนี้ + เดินเที่ยว/จอด  (จบเที่ยวสุดท้าย → ST_RUN_SETTLE)
void shuttleRef(float& xr, float& vr, float& ar) {
  float tp = (tick - shPhaseTick) * DT;
  if (!shParked) {
    prof.eval(tp, xr, vr, ar);
    if (tp >= prof.T) {
      shParked = true; shPhaseTick = tick;
      if (shLeg + 1 >= shLegs) {
        moveEndT = (tick - profStartTick) * DT;
        runTarget = prof.target();
        state = ST_RUN_SETTLE;
      }
    }
  } else {
    xr = prof.target(); vr = 0; ar = 0;
    if (tp >= shDwell) { shLeg++; planLeg(); }
  }
}

// ---------------------------------------------------------------------
//  สั่งให้แกว่ง (ST_SWING) — v8: "ตั้งกี่องศา ได้เท่านั้น"
//  ของเดิม (v5–v7) คำนวณไว้ก่อนว่าต้องเขย่ากี่รอบ แล้วหยุดตามนั้น → ได้ไม่ตรง เพราะ
//    1) ความยาวที่ตั้งผิด = เขย่าผิดจังหวะ (ของจริง 258 mm แต่ตั้ง 325 → คาบคลาด 12%)
//    2) MPU เห็นไม่ครบ (ราว 73%: จอขึ้น 13° แต่แกว่งจริง ~18°)
//    3) ตั้งเกิน 20° ระบบแอบตัดเหลือ 20°
//  ของใหม่:
//    1) ไปกลางรางแบบไม่ให้แกว่ง (planSwingFree)
//    2) เขย่าตาม "เฟสจริง" ของลูกตุ้มที่ MPU เห็น (PLL: swPsi ไล่ตามเฟส, swWo ไล่ตามความถี่)
//         ความเร็วรถ = −V·sin ψ  → สวนทางการแกว่งพอดีทุกจังหวะ = เติมพลังงานตลอด (V ติดลบ = ดูดออก)
//    3) V ปรับตามมุมที่ขาด: ไกลเป้า = เขย่าแรง, ใกล้เป้า = เบาลง, ถึงแล้ว = เติมแค่ที่หายไปกับแรงเสียดทาน
//    4) ถึงเป้า → เลี้ยงมุมไว้ SWING_HOLD_S วิ รอกดเริ่ม (รถขยับแค่ ~1 mm) กดเมื่อไรก็ได้มุมเดิม
//       ปล่อยที่จังหวะเดียวกันทุกครั้ง (ลูกตุ้มผ่านแนวดิ่ง รถหยุดพอดี) → เทียบปิด/เปิดระบบได้แฟร์
//    5) ระหว่างเขย่า หา L จริง + สเกล MPU จากการตอบสนองต่อรถ (SwingIdent) แล้วแก้ให้เลย
//  จำลองแล้ว (L 258, MPU 73%, เว็บตั้งผิดเป็น 325 / 100%): ตั้ง 5/10/15/20/25/30° ได้จริงคลาดไม่เกิน ~0.5° ใน 3–6 วิ
//  (v9) ตั้งได้ถึง 80° · มุมใหญ่คาบยาวขึ้น → ใช้สูตรพลังงานจริงของลูกตุ้ม (ไม่ใช่สูตรมุมเล็ก) ทั้งตอนวัดมุมและตอนเขย่า
//       + หาทิศแกนแกว่งจากไจโร 3 แกน (swingAxis)
// ---------------------------------------------------------------------
constexpr float SWING_MIN_DEG   = 2.0f;
constexpr float SWING_CYCLES    = 2.5f;      // เร่งให้ถึงเป้าในราวกี่รอบแกว่ง (มุมน้อย = เขย่าเบาตาม)
constexpr float SWING_KH        = 1.6f;      // 1/s  เข้าหามุมเป้าเร็วแค่ไหน
constexpr float SWING_HOLD_S    = 20.0f;     // เลี้ยงมุมไว้รอกดเริ่มนานสุด
constexpr float SWING_PUMP_MAX_S = 15.0f;    // เขย่านานเท่านี้ยังไม่ถึง = แรงไม่พอ ใช้เท่าที่ได้ (เป้าเกิน 20° บวกให้ 0.5 วิ/°)
constexpr float SCALE_SNAP      = 0.06f;     // รวม 3 แกนแล้ววัดสเกลได้ 1 ± 6% = เห็นครบ ใช้ 1.00 ไปเลย (ไจโรคลาดจากโรงงาน ±3% + วัดคลาด ~2–3%)
constexpr float SWING_ID_CHANGE = 0.03f;     // วัดได้ต่างจากที่ตั้งเกิน 3% ถึงจะแก้ (ต่างนิดเดียว = คงเดิม ผลแต่ละรอบจะได้เทียบกันได้)
constexpr float GYRO_DELAY_S    = 0.010f;    // ไจโร + การอ่าน + สเต็ปมอเตอร์ ~6 ms + ตัวกรองค่ากลาง 5 ค่า 4 ms

// หา L และสเกลมุมจากข้อมูลจริงตอนเขย่า (least squares)
//   ลูกตุ้ม: θ'' = −(g/L)θ − cθ' − a/L   และ MPU เห็น y = k·θ'
//   → y'' = −c·y' − (g/L)·y − (k/L)·v''     (v = ความเร็วรถ ผ่านตัวกรอง/ความหน่วงชุดเดียวกับไจโร)
//   รู้ y, v ทุก 2 ms → แก้หา c, g/L, k/L → ได้ L และ k โดยไม่ต้องใช้ไม้โปรแทรกเตอร์
struct SwingIdent {
  float  y0, y1, u0, u1, d0, d1, ua;         // สถานะตัวกรอง (ค่า + อนุพันธ์) และตัวหน่วงของ v
  double N[5][5];
  int    n, t;
  Lpf2   lpu;
  void reset() {
    y0 = y1 = u0 = u1 = d0 = d1 = ua = 0; n = t = 0; memset(N, 0, sizeof(N));
    lpu.setup(GYRO_LPF_HZ, CTRL_HZ); lpu.reset(0);
  }
  void step(float y, float v) {              // y = ไจโรหลังกรอง ยังไม่แก้สเกล (rad/s), v = m/s
    const float W0 = 6.0f, Z = 0.7f;
    ua += (d1 - ua) * 0.425f; d1 = d0; d0 = v;                    // เลียนแบบ DLPF 44 Hz + หน่วง 4 ms ของ MPU
    float u = lpu.step(ua);
    float ay = W0 * W0 * (y - y0) - 2 * Z * W0 * y1;
    float au = W0 * W0 * (u - u0) - 2 * Z * W0 * u1;
    const float r[5] = { -y1, -y0, -au, 0.05f, ay };
    y0 += y1 * DT + 0.5f * ay * DT * DT; y1 += ay * DT;
    u0 += u1 * DT + 0.5f * au * DT * DT; u1 += au * DT;
    if (++t % 5 || t < CTRL_HZ / 2) return;                       // เก็บ 100 Hz หลังตัวกรองเข้าที่ 0.5 วิ
    for (int i = 0; i < 5; i++) for (int j = i; j < 5; j++) N[i][j] += (double)r[i] * r[j];
    n++;
  }
  bool solve(float& L, float& k, float& r2) {
    if (n < 60 || N[4][4] <= 0) return false;
    double A[4][5], z[4];
    for (int i = 0; i < 4; i++) for (int j = 0; j < 5; j++) A[i][j] = (i <= j) ? N[i][j] : N[j][i];
    double wt = 0.005 * N[4][4] / n / (0.2 * 0.2);                // ความรู้เดิม (บอกไว้หลวม ๆ): ความหน่วง c ≈ 0.10 ± 0.2
    A[0][0] += wt; A[0][4] += wt * 0.10;
    for (int i = 0; i < 4; i++) {
      int p = i;
      for (int q = i + 1; q < 4; q++) if (fabs(A[q][i]) > fabs(A[p][i])) p = q;
      if (fabs(A[p][i]) < 1e-12) return false;
      if (p != i) for (int j = 0; j < 5; j++) { double s = A[i][j]; A[i][j] = A[p][j]; A[p][j] = s; }
      for (int q = i + 1; q < 4; q++) {
        double m = A[q][i] / A[i][i];
        for (int j = i; j < 5; j++) A[q][j] -= m * A[i][j];
      }
    }
    for (int i = 3; i >= 0; i--) {
      z[i] = A[i][4];
      for (int j = i + 1; j < 4; j++) z[i] -= A[i][j] * z[j];
      z[i] /= A[i][i];
    }
    double sse = N[4][4];
    for (int i = 0; i < 4; i++) {
      sse -= 2 * z[i] * N[i][4];
      for (int j = 0; j < 4; j++) sse += z[i] * z[j] * ((i <= j) ? N[i][j] : N[j][i]);
    }
    if (z[1] < 12.0) return false;                                // L > 0.8 m = ไม่ใช่ลูกตุ้มนี้
    r2 = (float)(1.0 - sse / N[4][4]);
    L  = (float)(GRAV / z[1]);
    k  = (float)(z[2] * L);
    return true;
  }
};

Trap    swProf;                              // ช่วงวิ่งไปกลางราง
SwingIdent swId;
uint8_t swPhase = 0;                         // 0 = ไปกลางราง, 1 = เขย่า / เลี้ยงมุม
float   swXc = 0, swTarget = 0;              // กลางราง, มุมเป้า
float   swPsi = 0, swWo = 1, swV = 0;        // เฟส, ความถี่ (rad/s), แรงเขย่า (mm/s)
float   swLam = 0.05f, swOkT = 0;            // อัตราที่แกว่งหายเอง (1/s), อยู่ในเกณฑ์มากี่วิแล้ว
bool    swReady = false, swFromStill = false, swIdDone = false;
bool    swIdAdapt = false;                   // รอบนี้วัดได้ต่างจากที่ตั้ง → ใช้ค่าที่วัดได้ (ละเอียดขึ้นเรื่อย ๆ จนถึงเป้า)
uint32_t swT0 = 0, swReadyTick = 0;
uint16_t swRope = 0;
float   swExTh = 0, swExOm = 0;              // ลูกตุ้มจำลองที่ถูกเขย่าเหมือนกัน (ไว้จับว่า MPU เห็นผิดปกติ)
float   swLastL = 0, swLastK = 0;            // ผลวัดครั้งก่อน (ต้องได้ใกล้กัน 2 ครั้งติดถึงเชื่อ)
int     swNeg = 0;
// หาทิศแกนแกว่ง: ไจโรแต่ละแกน × cos(เฟสแกว่ง) สะสมไว้ → เหลือเฉพาะส่วนที่แกว่งตามจังหวะลูกตุ้ม (ลวดบิด/สั่นคนละจังหวะ หักล้างกันเอง)
float   swAxS[3], swAxG[3], swAxC = 0;       // Σ g·cos ψ, Σ g, Σ cos ψ
int     swAxN = 0;
float   swAxR = 1;                           // แกนเดิมเห็นกี่เท่าของแกนใหม่ (SwingIdent ยังคิดบนแกนเดิม ข้อมูลจะได้ต่อเนื่อง)
// ส่งให้ Board2 บันทึก (ดู sendNetInfo)
volatile uint16_t idSeq = 0, idRope = 0;
volatile float    idL = 0, idScale = 1;
volatile int16_t  idAxis[3] = {10000, 0, 0};

void beginShake() {
  swPhase = 1; swT0 = tick;
  swWo = wnNow * bigSwingFreq(ampDeg); swV = 0; swLam = 0.05f; swOkT = 0;
  swFromStill = ampDeg < 1.5f;                                    // เริ่มจากเกือบนิ่งเท่านั้นถึงวัด L/สเกลได้แม่น
  swPsi = swFromStill ? 0.5f * PI : atan2f(thetaDeg, omegaDps / wnNow);
  swExTh = thetaDeg * 0.01745329f; swExOm = omegaDps * 0.01745329f;
  swLastL = swLastK = 0; swNeg = 0; swIdDone = swIdAdapt = false;
  swId.reset();
  for (int i = 0; i < 3; i++) swAxS[i] = swAxG[i] = 0;
  swAxC = 0; swAxN = 0; swAxR = 1;
}

// ทิศแกนแกว่งจริงจากไจโร 3 แกน → ต่างจากที่ใช้อยู่เกิน ~3° ก็เปลี่ยนให้ (มุมที่โชว์ไม่กระโดด: สเกลปรับตามพร้อมกัน)
void swingAxis() {
  if (cfg.gyro_axis != GYRO_AXIS_AUTO || swAxN < CTRL_HZ) return;     // ต้องมีข้อมูล ≥ 1 วิ (~1 คาบ)
  float n[3], len = 0, dot = 0;
  for (int i = 0; i < 3; i++) {
    n[i] = swAxS[i] - swAxG[i] * swAxC / swAxN;                        // ตัดไบแอสที่เหลือทิ้ง
    if (cfg.gyro_invert) n[i] = -n[i];
    len += n[i] * n[i];
  }
  len = sqrtf(len);
  if (len < 1.0f) return;
  for (int i = 0; i < 3; i++) n[i] /= len;
  cutTwist(n);                                                         // แกนแกว่งต้องตั้งฉากกับแนวลวด
  len = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
  if (len < 0.5f) return;
  for (int i = 0; i < 3; i++) { n[i] /= len; dot += n[i] * axN[i]; }
  if (dot > 0.9986f || dot < 0.2f) return;                            // ตรงอยู่แล้ว / ผิดปกติ ไม่เชื่อ
  for (int i = 0; i < 3; i++) cfg.axis_v[i] = (int16_t)lroundf(n[i] * 10000.0f);
  loadAxis();
  gyroLpf.z1 /= dot; gyroLpf.z2 /= dot;                               // แกนใหม่เห็นการแกว่งมากขึ้น 1/dot เท่า → ปรับค่าที่ค้างในตัวกรองตาม
  cfg.theta_scale /= dot; swAxR *= dot;
  swIdAdapt = true;
}

float effScale(float k) {                     // k ที่วัดบนแกนเดิม → สเกลของแกนที่ใช้อยู่ตอนนี้
  k /= swAxR;
  return (cfg.gyro_axis == GYRO_AXIS_AUTO && fabsf(k - 1) < SCALE_SNAP) ? 1.0f : k;
}

void startSwing(const SwingParams& p) {
  if (state != ST_IDLE && state != ST_SWING) { logMsg(1, "ไม่รับสั่งแกว่ง: เครื่องยังไม่ว่าง"); return; }
  if (!gyroFresh())     { logMsg(2, "ไม่รับสั่งแกว่ง: MPU6050 ไม่ตอบ"); return; }
  if (!calibrated)      { logMsg(1, "ไม่รับสั่งแกว่ง: กดคาลิเบรตไจโรก่อน"); return; }
  if (!zeroSet)         { logMsg(1, "%s", zeroHint()); return; }
  if (p.amp_deg > cfg.swing_max_deg + 0.05f)                      // ไม่แอบตัดเงียบ ๆ แล้ว → บอกทุกครั้ง
    logMsg(1, "ขอ %.0f° เกินเพดาน → ใช้ %.0f° แทน", p.amp_deg, cfg.swing_max_deg);
  swTarget = constrain(p.amp_deg, SWING_MIN_DEG, cfg.swing_max_deg);
  swReady = false; swOkT = 0;
  if (state == ST_SWING) {                                        // กำลังเขย่า/เลี้ยงอยู่ → เปลี่ยนเป้าได้เลย
    if (swPhase == 1) swT0 = tick;
    logMsg(0, "เปลี่ยนเป้าเป็น %.0f°", swTarget);
    return;
  }
  swRope = p.rope_mm;
  float L = (p.rope_mm + cfg.com_offset_mm) / 1000.0f;
  if (L < 0.03f) L = 0.03f;
  wnNow = sqrtf(GRAV / L);
  swXc = 0.5f * (cfg.soft_min_mm + cfg.soft_max_mm);
  softHit = false;
  if (fabsf(xMm() - swXc) > 1.0f) {
    planSwingFree(swProf, xMm(), swXc, fminf(50.0f, vCap()), JOG_ACCEL_MMS2, 2.0f * PI / wnNow);
    swPhase = 0; profStartTick = tick;
  } else beginShake();
  state = ST_SWING;
  logMsg(0, "สั่งแกว่ง %.0f° (L=%.0f mm คาบ %.2fs)", swTarget, L * 1000, 2.0f * PI / wnNow);
}

// ดูผลวัด L / สเกล (เรียกทุก 0.25 วิ ตอนเขย่า)  คืน false = มุมกลับด้าน ต้องหยุด
bool swingIdentify() {
  float L, k, r2;
  if (!swId.solve(L, k, r2) || r2 < 0.97f || L < 0.08f || L > 0.8f) return true;
  if (k < -0.3f) return ++swNeg < 2;                              // รถไปทางหนึ่ง ลูกตุ้มต้องเอียงอีกทาง → ได้ค่าลบ = เครื่องหมายผิด
  swNeg = 0;
  if (k < 0.3f || k > 1.3f) return true;
  bool agree = swLastK > 0 && fabsf(k / swLastK - 1) < 0.03f && fabsf(L / swLastL - 1) < 0.03f;
  swLastK = k; swLastL = L;
  if (!agree) return true;
  swIdDone = true;
  float Lcfg = (swRope + cfg.com_offset_mm) / 1000.0f;
  if (cfg.opts & CFG_OPT_AUTOID) swingAxis();
  if (fabsf(effScale(k) / cfg.theta_scale - 1) > SWING_ID_CHANGE || fabsf(L / Lcfg - 1) > SWING_ID_CHANGE) swIdAdapt = true;
  if (swIdAdapt && (cfg.opts & CFG_OPT_AUTOID)) {
    setThetaScale(effScale(k));
    cfg.com_offset_mm = L * 1000.0f - swRope;
  }
  return true;
}

// ถึงเป้าแล้ว: สรุปค่าที่วัดได้ขึ้น log + ส่งให้ Board2 บันทึก (commTask ส่งไปกับ NETINFO ภายใน 1 วิ)
void swingIdReport() {
  if (!swIdAdapt) return;                                         // ตรงกับที่ตั้งอยู่แล้ว → ไม่แตะ
  if (cfg.opts & CFG_OPT_AUTOID) {
    float L = swRope + cfg.com_offset_mm;
    idL = L; idScale = cfg.theta_scale; idRope = swRope;
    for (int i = 0; i < 3; i++) idAxis[i] = cfg.axis_v[i];
    idSeq++;
    logMsg(0, "วัดจริง: L %.0f mm คาบ %.2fs MPU เห็น %.0f%% → ปรับแล้ว", L, 2 * PI * sqrtf(L * 0.001f / GRAV), cfg.theta_scale * 100);
    if (cfg.gyro_axis == GYRO_AXIS_AUTO)
      logMsg(0, "รวม 3 แกน: X %.2f Y %.2f Z %.2f (แกนเดียวเห็นแค่ %.0f%%)", axN[0], axN[1], axN[2],
             100 * cfg.theta_scale * fmaxf(fabsf(axN[0]), fmaxf(fabsf(axN[1]), fabsf(axN[2]))));
  } else logMsg(1, "วัดจริง: L %.0f mm MPU เห็น %.0f%% (ปิดปรับเองไว้)", swLastL * 1000, effScale(swLastK) * 100);
}

// เขย่า / เลี้ยงมุม 1 รอบลูป (swPhase 1)
void swingPump() {
  const float d2r = 0.01745329f;
  float A = ampDeg, w = swWo, tPump = (tick - swT0) * DT;
  // ---- เฟสจริงของลูกตุ้ม: θ = A·sin φ, θ' = A·ω·cos φ  (ชดเชยเวลาที่ตัวกรอง 4 Hz + ไจโรหน่วงไว้)
  float lag = w * GYRO_DELAY_S + 1.0f / (w * TAU_LEAK_IDLE);
  if (GYRO_LPF_HZ > 0) { float r = w / (2 * PI * GYRO_LPF_HZ); lag += atan2f(1.41421356f * r, 1 - r * r); }
  float ph = atan2f(thetaDeg, (omegaDps - thetaDeg / TAU_LEAK_IDLE) / w) + lag;
  float gate = constrain((A * cfg.theta_scale - 0.8f) / 1.5f, 0.0f, 1.0f);   // แกว่งน้อยเกิน เฟสยังเชื่อไม่ได้
  float e = ph - swPsi;
  e = atan2f(sinf(e), cosf(e)) * gate;
  swWo = constrain(swWo + 2.0f * e * DT, 3.5f, 14.0f);
  float dPsi = swWo + 3.0f * e, psi0 = swPsi;
  swPsi += dPsi * DT;
  wnNow = swWo / bigSwingFreq(A);                                 // ความถี่ตอนมุมเล็ก (แกว่งกว้าง = คาบยาวขึ้น ต้องคิดกลับ)
  if (cfg.gyro_axis == GYRO_AXIS_AUTO && swFromStill && gate > 0.5f) {   // เก็บข้อมูลหาทิศแกนแกว่ง (ใช้ใน swingAxis)
    float c = cosf(swPsi);
    for (int i = 0; i < 3; i++) { swAxS[i] += gyroV[i] * c; swAxG[i] += gyroV[i]; }
    swAxC += c; swAxN++;
  }
  // ---- แรงเขย่าตามมุมที่ยังขาด
  float L = GRAV / (wnNow * wnNow) * 1000.0f;                     // mm
  float err = swTarget - A;
  float vMax = fminf(0.8f * vCap(), 0.8f * cfg.a_limit_mms2 / swWo);
  float vTop = fminf(vMax, 2 * L * swTarget * d2r / (SWING_CYCLES * 2 * PI / swWo));
  float want = 2 * L * d2r * (SWING_KH * err + swLam * A);
  // ปรับ swLam เฉพาะตอนแรงเขย่ายังไม่ชนเพดาน (ไม่งั้นสะสมเกินตอนไล่ขึ้นมุมใหญ่ แล้วแกว่งเลยเป้า 3–6°)
  if (fabsf(err) < 0.15f * swTarget && fabsf(want) < vTop) swLam = constrain(swLam + 0.32f * err / swTarget * DT, 0.0f, 0.6f);
  want = constrain(want, -vTop, vTop);
  float dv = vMax * 2.0f * DT;
  swV += constrain(want - swV, -dv, dv);
  float xr = swXc + swV / swWo * cosf(swPsi), vr = -swV * sinf(swPsi) * dPsi / swWo;
  applyVelocity(vr + KPOS_OPEN * (xr - xMm()));
  // ---- หา L / สเกล (เฉพาะช่วงที่กำลังโต เริ่มจากนิ่ง มุมยังไม่ใหญ่ = สูตรเส้นตรงยังแม่น)
  if (!swReady && swFromStill) {
    // ex = มุมที่ "ควรจะได้" จากการเขย่าขนาดนี้ (ลูกตุ้มจำลอง) ไม่ขึ้นกับสเกลของ MPU ที่ยังไม่รู้
    swExOm += (-swWo * swWo * swExTh - 0.1f * swExOm - aCmd / L) * DT;
    swExTh += swExOm * DT;
    float ex = sqrtf(swExTh * swExTh + swExOm * swExOm / (swWo * swWo)) / d2r;
    if (ex < 13.0f || swId.t < 2 * CTRL_HZ) swId.step(omegaLpRaw * swAxR * d2r, vCmd * 0.001f);
    if ((tick - swT0) % (CTRL_HZ / 4) == 0 && tPump > 1.4f && A * cfg.theta_scale > 1.5f && !swingIdentify()) {
      logMsg(2, "มุมกลับด้าน! สลับ 'กลับเครื่องหมายมุม'");
      beginStop(); return;
    }
    // กันเขย่าแรงเกินทั้งที่ MPU มองไม่เห็น (แกนผิด/สายหลุดจากลูกตุ้ม)
    if (ex > swTarget + 5.0f && A < 0.5f * ex) {
      logMsg(2, "MPU เห็นแค่ %.1f° (ควร ~%.0f°) เช็กแกนไจโร", A, ex);
      beginStop(); return;
    }
  }
  // ---- ถึงเป้าหรือยัง
  swOkT = fabsf(err) < fmaxf(0.3f, 0.1f + 0.02f * swTarget) ? swOkT + DT : 0;
  if (!swReady) {
    bool idWait = swFromStill && !swIdDone && tPump < 5.0f;       // ให้เวลาวัด L/สเกลก่อน (มุมน้อยถึงเป้าเร็วกว่าวัดเสร็จ)
    bool late = tPump > SWING_PUMP_MAX_S + 0.5f * fmaxf(0, swTarget - 20.0f);
    if ((swOkT > 0.4f && !idWait) || late) {
      swReady = true; swReadyTick = tick;
      swingIdReport();
      if (late) logMsg(1, "แกว่งได้แค่ %.1f° (ตั้ง %.0f°)", A, swTarget);
      else      logMsg(0, swRunPending ? "แกว่ง %.1f° แล้ว (ตั้ง %.0f°) ออกตัว" : "แกว่ง %.1f° แล้ว (ตั้ง %.0f°) กดเริ่มได้เลย", A, swTarget);
    }
  }
  // ---- ปล่อย: ลูกตุ้มผ่านแนวดิ่ง (ψ = π) รถหยุดพอดี → มุมไม่เปลี่ยน และทุกรอบเริ่มที่จังหวะเดียวกัน
  bool cross = psi0 < PI && swPsi >= PI;
  if (swPsi >= 2 * PI) swPsi -= 2 * PI;
  else if (swPsi < 0) swPsi += 2 * PI;
  if (swReady && cross) {
    if (swRunPending) {
      RunParams rp = swRunP;
      goIdle();
      startRun(rp);
    } else if ((tick - swReadyTick) * DT > SWING_HOLD_S) {
      logMsg(0, "ครบ %.0f วิ ไม่ได้กดเริ่ม → ปล่อย", SWING_HOLD_S);
      goIdle();
    }
  }
}

// หยุดแกว่งอยู่กับที่ (RUN_OPT_DAMP): ลูกตุ้มแกว่งอยู่แล้ว (กดสั่งแกว่ง หรือแกว่งด้วยมือ)
//   เปิดชดเชย = closed-loop ตัวเดิม แต่เป้าคือ "ตรงนี้" (x_ref คงที่, v_ref = a_ref = 0)
//              → รถขยับตามมุมแกว่งเพื่อดูดพลังงาน แล้วค่อยกลับมาที่เดิม
//              (จำลอง L 0.225: แกว่ง 15° นิ่งใน ~1.8 วิ รถออกไปไกลสุด ~17 mm)
//   ปิดชดเชย = รถจอดนิ่ง ปล่อยลูกตุ้มหยุดเอง (ไว้เทียบเวลา — ช้ามาก ส่วนใหญ่ได้ค่าประมาณจาก decay)
//   ผลใช้ช่องเดิม: θmax ขณะเคลื่อนที่ = แอมพลิจูดตอนเริ่ม, เวลาเข้าสู่สมดุล = นับจากกดเริ่ม,
//                 รถเลยเป้า = รถออกห่างจุดเดิมไกลสุด
void startDamp(const RunParams& q) {
  if (ampDeg < 2.0f * q.thr_deg) {
    logMsg(1, "ลูกตุ้มแกว่งแค่ %.1f° กด สั่งให้แกว่ง ก่อน", ampDeg); return;
  }
  float x = xMm();
  if (x < cfg.soft_min_mm || x > cfg.soft_max_mm) { logMsg(1, "ไม่รับ: รถอยู่นอกขอบราง %.0f mm", x); return; }
  runP = q; runP.dist_mm = 0; runTarget = x;
  float L = (runP.rope_mm + cfg.com_offset_mm) / 1000.0f;
  if (L < 0.03f) L = 0.03f;
  wnNow = sqrtf(GRAV / L);
  computeGains(L);
  curRunId = ++runIdCounter;
  prof.plan(x, x, 1, 1);                         // ไม่มีโปรไฟล์ → ทั้งรอบนับเป็นช่วง "หลังจอด"
  profStartTick = tick; moveEndT = 0;
  refReset();                                    // θ อ้างอิง = 0 ตลอด → ตัวชดเชยใช้ θ จริงตรง ๆ (สูตรเดิม)
  mMaxMove = ampDeg; mMaxAfter = 0; mLastBad = 0; mOvershoot = 0; mMaxAcc = 0;
  mStartAmp = ampDeg; mLastSwing = 0;
  estA1 = -1; estT1 = 0; softHit = false; runSoftHit = false;
  state = ST_RUN_SETTLE;
  logMsg(0, "Run#%lu หยุดแกว่ง %s เริ่ม %.1f° x=%.0f L=%.3f", (unsigned long)curRunId,
         runP.mode == MODE_CLOSED ? "ชดเชย" : "ไม่ชดเชย", ampDeg, x, L);
  float room = fminf(cfg.soft_max_mm - x, x - cfg.soft_min_mm);
  if (runP.mode == MODE_CLOSED && room < 40) logMsg(1, "เตือน: เหลือที่ข้างละ %.0f mm รถอาจแตะขอบ", room);
}

void startRun(const RunParams& p) {
  if (state == ST_SWING) {                                // กดเริ่มตอนกำลังเขย่า/เลี้ยงมุม → ออกตัวทันทีที่มุมถึง
    swRunP = p; swRunPending = true;
    if (!swReady) logMsg(0, "แกว่งถึง %.0f° แล้วเริ่มทันที", swTarget);
    return;
  }
  if (state != ST_IDLE) { logMsg(1, "ไม่รับ RUN: เครื่องยังไม่ว่าง"); return; }
  if (!gyroFresh())     { logMsg(2, "ไม่รับ RUN: MPU6050 ไม่ตอบ"); return; }
  if (!calibrated)      { logMsg(1, "ไม่รับ RUN: กดคาลิเบรตไจโรก่อน"); return; }
  if (!zeroSet)         { logMsg(1, "ไม่รับ RUN: %s", zeroHint()); return; }
  RunParams q = p;
  if (q.vmax_mms < 5) q.vmax_mms = 5;
  if (q.amax_mms2 < 10) q.amax_mms2 = 10;
  if (q.thr_deg < 0.2f) q.thr_deg = 0.2f;
  if (q.hold_s < 0.2f) q.hold_s = 0.2f;
  if (q.timeout_s < 3) q.timeout_s = 3;
  if (q.opts & RUN_OPT_DAMP) {                   // ไม่วิ่งตามโปรไฟล์ → ลงผลเป็นเพดาน v/a ที่ตัวชดเชยใช้ได้
    q.vmax_mms = vCap(); q.amax_mms2 = cfg.a_limit_mms2; q.trips = 0;
    startDamp(q); return;
  }
  // ---- วิ่งไป-กลับจนสุดราง (ดูคำอธิบายที่ planLeg / shuttleRef) ----
  q.opts    = RUN_OPT_SHUTTLE | (q.opts & (RUN_OPT_SYNC | RUN_OPT_WAIT));
  q.trips   = (uint8_t)constrain((int)q.trips, 1, SHUTTLE_MAX_TRIPS);
  q.dwell_s = constrain(q.dwell_s, 0.3f, 10.0f);
  float vc = vCap() * SHUTTLE_V_HEADROOM;
  if (q.vmax_mms > vc + 0.05f) {
    if (!(q.opts & RUN_OPT_SYNC)) logMsg(1, "v %.0f mm/s เกินที่มอเตอร์ไหว → ใช้ %.1f mm/s", q.vmax_mms, vc);
    q.vmax_mms = vc;
  }
  if (q.amax_mms2 > cfg.a_limit_mms2) q.amax_mms2 = cfg.a_limit_mms2;
  float A = cfg.soft_min_mm + cfg.end_margin_mm, B = cfg.soft_max_mm - cfg.end_margin_mm;
  if (B - A < 50) { logMsg(1, "ไม่รับ RUN: รางสั้นไป (%.0f..%.0f mm) เช็กขอบราง/ระยะเผื่อ", A, B); return; }
  float L = (q.rope_mm + cfg.com_offset_mm) / 1000.0f;
  if (L < 0.03f) L = 0.03f;
  wnNow = sqrtf(GRAV / L);
  float Tp = 2.0f * PI / wnNow, d = B - A;
  if (q.opts & RUN_OPT_SYNC) {                   // เข้าจังหวะ (สูตรเดียวกับ shuttlePlan() ในหน้าเว็บ)
    int k = (int)ceilf(d / (q.vmax_mms * Tp) - 0.5f - 1e-4f);
    if (k < 0) k = 0;
    q.vmax_mms = d / ((k + 0.5f) * Tp);          // ระยะ/v = (k+½) คาบ → แรงกระตุกตอนออกตัวกับตอนเบรกเสริมกัน
    float ta = q.vmax_mms / q.amax_mms2;
    long j = lroundf((q.dwell_s + ta) / Tp);
    if (j < 1) j = 1;
    q.dwell_s = j * Tp - ta;                     // เบรกเสร็จ → ออกตัวเที่ยวกลับ ห่างกันเต็มคาบพอดี
  }
  runP = q; runP.dist_mm = d;
  shA = A; shB = B; shTp = Tp; shDwell = q.dwell_s;
  runTarget = A; moveEndT = 1e9f;
  computeGains(L);
  curRunId = ++runIdCounter;
  prof.plan(xMm(), xMm(), 1, 1);                 // ยังไม่เริ่มวิ่ง (กันผลค้างจากรอบก่อน)
  mMaxMove = 0; mMaxAfter = 0; mLastBad = 0; mOvershoot = 0; mMaxAcc = 0;
  mStartAmp = ampDeg; mLastSwing = -1;
  estA1 = -1; estT1 = 0; runSoftHit = false;
  logMsg(0, "Run#%lu ไป-กลับ %u รอบ %s %.0f↔%.0f mm v%.1f จอด%.2fs", (unsigned long)curRunId, q.trips,
         runP.mode == MODE_CLOSED ? "เปิดระบบ" : "ปิดระบบ", A, B, q.vmax_mms, q.dwell_s);
  logMsg(0, "L=%.3f คาบ %.3fs K=%.1f,%.1f,%.1f,%.2f", L, Tp, K1, K2, K3, K4);
  // ออกตัวจากไหน (ดูคำอธิบายบนหัว planLeg)
  float x = xMm(), goTo = A;
  bool wait = q.opts & RUN_OPT_WAIT;
  shGoNow = !wait;
  if (!wait && ampDeg >= SH_SWING_GO_DEG) {
    if (fminf(x - A, B - x) >= SH_SWING_ROOM_MM) goTo = x;          // แกว่งอยู่ → ออกตัวจากตรงนี้เลย
    else {
      goTo = 0.5f * (A + B);
      logMsg(0, "แกว่งอยู่แต่ชิดปลายราง → ไปกลางรางก่อน");
    }
  }
  if (fabsf(x - goTo) > 1.0f) {
    planSwingFree(retProf, x, goTo, runP.vmax_mms, runP.amax_mms2, Tp);
    profStartTick = tick; softHit = false;
    state = ST_RUN_RETURN;
    logMsg(0, "ไป %.0f mm ก่อน (%.1f วิ ไม่ให้แกว่ง)", goTo, retProf.T);
  } else if (wait) {
    waitStartTick = tick; stillTicks = 0;
    state = ST_WAIT_STILL;
  } else beginProfile();
}

void beginProfile() {                            // ออกตัวเที่ยวแรก (นิ่งอยู่ หรือแกว่งอยู่ก็ได้)
  profStartTick = tick;
  shLeg = 0; shLegs = 2 * runP.trips; moveEndT = 1e9f;
  shX0 = xMm();
  shFirstToB = (shB - shX0) >= (shX0 - shA);     // ไปปลายที่ไกลกว่าก่อน (อยู่หัวราง = ไปท้ายราง)
  refReset();                                    // ลูกตุ้มอ้างอิงเริ่มจากนิ่ง → แกว่งที่มีอยู่ทั้งหมดคือ "ส่วนที่ต้องดูดทิ้ง"
  mMaxMove = 0; mMaxAfter = 0; mLastBad = 0; mOvershoot = 0; mMaxAcc = 0;
  mStartAmp = ampDeg; mLastSwing = (ampDeg >= runP.thr_deg) ? 0 : -1;
  estA1 = -1; estT1 = 0; softHit = false; runSoftHit = false;
  if (ampDeg >= SH_SWING_GO_DEG) {
    runP.opts |= RUN_OPT_SWUNG;
    logMsg(0, "ออกตัวทั้งที่แกว่ง %.1f° จาก x=%.0f", ampDeg, shX0);
  } else runP.opts &= ~RUN_OPT_SWUNG;
  planLeg();
  state = ST_RUN_MOVE;
}

TestResult lastResult;
void sendResult(uint8_t reason, float t) {
  TestResult r; memset(&r, 0, sizeof(r));
  float mv = fminf(moveEndT, t);                 // เวลาที่รถวิ่ง (โดนหยุดกลางทาง = ถึงตอนหยุด)
  if (mv < 0) mv = 0;
  r.runId = curRunId; r.mode = runP.mode; r.endReason = reason;
  r.softLimitHit = runSoftHit ? 1 : 0;
  r.mass_g = runP.mass_g; r.rope_mm = runP.rope_mm; r.trial = runP.trial; r.opts = runP.opts;
  r.trips = (runP.opts & RUN_OPT_SHUTTLE) ? runP.trips : 0;
  r.dist_mm = runP.dist_mm; r.vmax_mms = runP.vmax_mms; r.amax_mms2 = runP.amax_mms2;
  r.profile_s = mv; r.thr_deg = runP.thr_deg;
  r.maxSwingMove_deg = mMaxMove; r.maxSwingAfter_deg = mMaxAfter;
  r.overshoot_mm = mOvershoot; r.maxAccel_mms2 = mMaxAcc;
  r.finalErr_mm = xMm() - runTarget;
  r.settle_s = -1; r.total_s = -1; r.settled = 0;
  r.startAmp_deg = mStartAmp; r.stillAt_s = -1;
  if (reason == END_NOT_STILL) {
    r.maxSwingMove_deg = r.maxSwingAfter_deg = r.overshoot_mm = r.finalErr_mm = 0; r.profile_s = 0;
    r.startAmp_deg = ampDeg;
  } else if (reason == END_OK) {
    r.settled = 1;
    r.settle_s = mLastBad > mv ? mLastBad - mv : 0;
    r.stillAt_s = mLastSwing > 0 ? mLastSwing : 0;
  } else if (reason == END_TIMEOUT && estA1 > 0 && ampDeg < estA1 && ampDeg > runP.thr_deg && (t - estT1) > 2.0f) {
    // ยังไม่นิ่งตอนหมดเวลา → ประมาณจากการลดลงแบบ exponential ของ envelope
    float lambda = logf(estA1 / ampDeg) / (t - estT1);
    if (lambda > 1e-4f) {
      r.settled = 2;
      r.settle_s = estT1 + logf(estA1 / runP.thr_deg) / lambda - mv;
      r.stillAt_s = mv + r.settle_s;
    }
  }
  if (r.settle_s >= 0) r.total_s = mv + r.settle_s;
  static const char* reasonTxt[] = {"นิ่งแล้ว", "หมดเวลา", "กด STOP", "ชนขอบ", "เซนเซอร์", "ไม่นิ่งก่อนเริ่ม", "ชนลิมิต"};
  const char* why = reasonTxt[reason < 7 ? reason : 0];
  if (r.trips && (r.opts & RUN_OPT_SWUNG))
    logMsg(reason == END_OK ? 0 : 1, "จบ Run#%lu (%s) เริ่ม %.1f° นิ่งที่ %.1fs", (unsigned long)r.runId, why,
           r.startAmp_deg, r.stillAt_s);
  else if (r.trips)
    logMsg(reason == END_OK ? 0 : 1, "จบ Run#%lu (%s) θวิ่ง %.1f° หลังจอด %.1f°", (unsigned long)r.runId, why,
           r.maxSwingMove_deg, r.maxSwingAfter_deg);
  else
    logMsg(reason == END_OK ? 0 : 1, "จบ Run#%lu (%s) θmax=%.2f° settle=%.2fs",
           (unsigned long)r.runId, why, r.maxSwingMove_deg, r.settle_s);
  lastResult = r;
  xQueueSend(resultQueue, &r, 0);
}

// ------------------------------------------------------------------
void handleCmd(const CmdMsg& c) {
  switch (c.topic) {
    case TOPIC_CMD_STOP:
      if (isRunState()) finishRun(END_USER_STOP);
      else if (state != ST_IDLE) beginStop();
      logMsg(1, "STOP");
      break;

    case TOPIC_CMD_JOG:
    case TOPIC_CMD_GOTO: {
      MovePayload m; memcpy(&m, c.data, sizeof(m));
      if (state != ST_IDLE) { logMsg(1, "ไม่รับคำสั่ง: เครื่องยังไม่ว่าง"); break; }
      if (c.topic == TOPIC_CMD_GOTO && !zeroSet) { logMsg(1, "%s", zeroHint()); break; }
      float target = (c.topic == TOPIC_CMD_JOG) ? xMm() + m.value_mm : m.value_mm;
      if ((limEnd && target > xMm()) || (limHome && target < xMm())) { logMsg(1, "ทางนี้ติดลิมิตสวิตช์อยู่ ขยับไม่ได้"); break; }
      if (zeroSet) target = constrain(target, cfg.soft_min_mm, cfg.soft_max_mm);
      startMove(target, m.speed_mms);
      break;
    }

    case TOPIC_CMD_ZERO:
      if (state != ST_IDLE) { logMsg(1, "หยุดก่อนค่อย Set Zero"); break; }
      stepPos = 0; zeroSet = true; limitLatch = 0;
      logMsg(0, "ตั้งจุดศูนย์แล้ว (0 mm)");
      break;

    case TOPIC_CMD_HOME:
      if (state != ST_IDLE) { logMsg(1, "หยุดก่อนค่อย Back to origin"); break; }
      if (limitsOn()) { startHoming(); break; }
      // ยังไม่ติด Limit switch → Back to origin = วิ่งกลับจุด 0 ที่ตั้งไว้เอง
      if (!zeroSet) { logMsg(1, "ยังไม่ได้ใช้ Limit switch: jog รถไปหัวราง แล้วกด Set Zero ก่อน 1 ครั้ง"); break; }
      startMove(0.0f, HOME_RETURN_MMS);
      logMsg(0, "Back to origin: กลับ 0 mm");
      break;

    case TOPIC_CMD_CALIB:
      if (state != ST_IDLE) { logMsg(1, "หยุดก่อนค่อยคาลิเบรต"); break; }
      startCalib(1);
      logMsg(0, "คาลิเบรตไจโร 2 วิ ห้ามแตะลูกตุ้ม...");
      break;

    case TOPIC_CMD_RUN: {
      RunParams p; memcpy(&p, c.data, sizeof(p));
      startRun(p);
      break;
    }

    case TOPIC_CMD_SWING: {
      SwingParams p; memcpy(&p, c.data, sizeof(p));
      startSwing(p);
      break;
    }

    case TOPIC_CMD_SPDTEST: startSpeedTest(); break;

    case TOPIC_CMD_CONFIG: {
      CtrlConfig n; memcpy(&n, c.data, sizeof(n));
      n.steps_per_mm = constrain(n.steps_per_mm, 1.0f, 2000.0f);
      n.a_limit_mms2 = constrain(n.a_limit_mms2, 100.0f, 20000.0f);
      n.v_limit_mms  = constrain(n.v_limit_mms, 10.0f, 2000.0f);
      n.zeta_swing   = constrain(n.zeta_swing, 0.05f, 2.0f);
      n.zeta_cart    = constrain(n.zeta_cart, 0.1f, 3.0f);
      n.wc           = constrain(n.wc, 0.5f, 20.0f);
      n.pulses_per_rev = constrain(n.pulses_per_rev, (uint16_t)200, (uint16_t)51200);
      n.max_rpm        = constrain(n.max_rpm, (uint16_t)30, (uint16_t)3000);
      n.end_margin_mm  = constrain(n.end_margin_mm, 0.0f, 200.0f);
      n.theta_scale    = constrain(n.theta_scale, 0.2f, 2.0f);
      n.swing_max_deg  = constrain(n.swing_max_deg, 5.0f, SWING_HARD_MAX_DEG);
      if (n.gyro_axis > GYRO_AXIS_AUTO) n.gyro_axis = GYRO_AXIS_AUTO;
      pendingCfg = n; hasPendingCfg = true;
      if (state == ST_IDLE) goIdle();          // ว่างอยู่ → ใช้เลย
      else logMsg(0, "รับค่าตั้งแล้ว จะใช้เมื่อหยุด");
      logMsg(0, "Config: %.2f st/mm, %u พัลส์/รอบ, ≤%u rpm (%.0f mm/s), Limit %s",
             n.steps_per_mm, n.pulses_per_rev, n.max_rpm,
             n.max_rpm / 60.0f * n.pulses_per_rev / n.steps_per_mm, (n.opts & CFG_OPT_LIMITS) ? "เปิด" : "ปิด");
      break;
    }
  }
}

// ------------------------------------------------------------------
// รับค่าไจโรจาก sensorTask (ไม่แตะ I2C เอง → ลูปนี้ไม่มีวันค้างเพราะ I2C)
void sensorStep() {
  int16_t g[3], acc[3];
  if (accQueue && xQueueReceive(accQueue, acc, 0) == pdTRUE) gravityStep(acc);
  gyroNew = gyroQueue && xQueueReceive(gyroQueue, g, 0) == pdTRUE;
  if (gyroNew) {
    gyroAge = 0;
    memcpy(gyroRaw, g, sizeof(g));
    float w = 0;
    for (int i = 0; i < 3; i++) {
      gyroV[i] = g[i] / GYRO_LSB_DPS - gyroBias[i];
      w += axN[i] * gyroV[i];                  // อัตราหมุนรอบ "แกนแกว่งจริง" (ดู loadAxis)
      // ตามไบแอสช้า ๆ ตอนว่างและนิ่ง (แก้ดริฟต์จากอุณหภูมิ)
      if (state == ST_IDLE && calibrated && fabsf(gyroV[i]) < BIAS_TRACK_GATE) gyroBias[i] += gyroV[i] * (DT / BIAS_TRACK_TAU);
    }
    omegaRawDps = cfg.gyro_invert ? -w : w;
  } else if (gyroAge < 255) gyroAge++;
  if (!gyroFresh()) return;                    // ไม่มีค่าใหม่นานเกิน → หยุดอินทิเกรต (ลูปยังเดินต่อ)
  // รอบไหนค่าใหม่ยังไม่มา (ช้ากว่ากันนิดเดียว) ใช้ค่าเดิมไปก่อน
  omegaLpRaw = gyroLpf.step(omegaRawDps);      // ตัดอาการสั่นถี่ (ดู GYRO_LPF_HZ)
  omegaDps = omegaLpRaw / cfg.theta_scale;     // MPU เห็นไม่ครบ (เช่น 73%) → ขยายกลับเป็นมุมจริง
  float tau = isRunState() ? TAU_LEAK_RUN : TAU_LEAK_IDLE;
  thetaDeg += omegaDps * DT;
  thetaDeg -= thetaDeg * (DT / tau);           // leaky integrator = high-pass กันดริฟต์
  // อนุพันธ์ของ θ ที่รั่ว = ω − θ/τ → ใช้ตัวนี้ แอมพลิจูดจะไม่กระเพื่อมตามเฟส (เดิมกระเพื่อม ~±3%)
  // แอมพลิจูดจากพลังงานของลูกตุ้ม: sin²(A/2) = sin²(θ/2) + (θ'/2ω0)²  → ตรงทุกมุม
  //   (มุมเล็ก = √(θ² + (θ'/ω0)²) แบบเดิมเป๊ะ แต่สูตรเดิมที่ 60° เพี้ยน ~3° ที่ 80° ~5°)
  float hv = (omegaDps - thetaDeg / tau) * 0.01745329f / (2.0f * wnNow), hs = sinf(thetaDeg * 0.5f * 0.01745329f);
  ampDeg = 2.0f * asinf(sqrtf(fminf(hs * hs + hv * hv, 0.9999f))) * 57.29578f;
}

// ระหว่างทดลอง: ไม่มีค่ามุม → จบการทดลอง (คืน true = จบแล้ว)
bool sensorLostInRun() {
  if (gyroFresh()) return false;
  if (mpuOk) logMsg(2, "MPU6050 ไม่ส่งค่าเกิน %dms (I2C ค้าง) หยุดทดลอง", GYRO_STALE_TICKS * 1000 / CTRL_HZ);
  else       logMsg(2, "MPU6050 หลุด หยุดทดลอง");
  finishRun(END_SENSOR);
  return true;
}

void controlStep() {
  tick++;
  isrWd = 0;

  CmdMsg c;
  while (xQueueReceive(cmdQueue, &c, 0) == pdTRUE) handleCmd(c);

  // ปุ่ม BOOT = STOP
  if (digitalRead(PIN_BTN) == LOW) {
    if (++btnLowTicks == 10) {
      if (isRunState()) finishRun(END_USER_STOP); else if (state != ST_IDLE) beginStop();
      logMsg(1, "กดปุ่ม BOOT → STOP");
    }
  } else btnLowTicks = 0;

  if (wdTripped) {
    wdTripped = false;
    vCmd = 0;
    if (isRunState()) finishRun(END_SENSOR);
    goIdle();
    logMsg(2, "Watchdog: ลูปควบคุมค้าง %lums มอเตอร์ถูกหยุด", (unsigned long)(lastGapUs / 1000));
  }

  sensorStep();
  checkLimits();

  switch (state) {
    case ST_IDLE:
      applyVelocity(0);
      break;

    case ST_HOMING:
      homingStep();
      break;

    case ST_STOPPING: {
      float dv = fminf(STOP_ACCEL_MMS2, cfg.a_limit_mms2) * DT;   // เบรกไม่แรงเกินที่มอเตอร์ไหว (กันหลุดสเต็ป)
      float v = (fabsf(vCmd) <= dv) ? 0 : vCmd - (vCmd > 0 ? dv : -dv);
      applyVelocity(v);
      if (v == 0) goIdle();
      break;
    }

    case ST_CALIB:
      if (gyroNew) {                                  // นับเฉพาะค่าใหม่ (ไม่นับค่าซ้ำ)
        for (int i = 0; i < 3; i++) {
          float w = gyroRaw[i] / GYRO_LSB_DPS;
          calibSum[i] += w; calibSq[i] += w * w;
        }
        float p = (axN[0] * gyroRaw[0] + axN[1] * gyroRaw[1] + axN[2] * gyroRaw[2]) / GYRO_LSB_DPS;
        calibP += p; calibPq += p * p;
        calibN++;
      }
      if (calibN >= (int)(CALIB_TIME_S * CTRL_HZ)) {
        float mean = calibP / calibN;
        float sd = sqrtf(fmaxf(0, calibPq / calibN - mean * mean)), sdAx = 0;
        if (cfg.gyro_axis == GYRO_AXIS_AUTO)
          for (int i = 0; i < 3; i++) {
            float m = calibSum[i] / calibN;
            sdAx = fmaxf(sdAx, sqrtf(fmaxf(0, calibSq[i] / calibN - m * m)));
          }
        if (sdAx > CALIB_MAX_STD_AX) sd = sdAx;
        if (sd < CALIB_MAX_STD) {
          for (int i = 0; i < 3; i++) gyroBias[i] = calibSum[i] / calibN;
          calibrated = true; thetaDeg = 0;
          gyroLpf.reset(0);                           // ไบแอสเปลี่ยน → เริ่มตัวกรองใหม่ที่ 0
          logMsg(0, "คาลิเบรตผ่าน bias=%.2f°/s sd=%.2f", mean, sd);
          goIdle();
        } else if (--calibTriesLeft > 0) {
          logMsg(1, "ลูกตุ้มยังขยับ (sd=%.2f) ลองใหม่...", sd);
          startCalib(calibTriesLeft);
        } else {
          logMsg(1, "คาลิเบรตไม่ผ่าน: ลูกตุ้มไม่นิ่ง (sd=%.2f)", sd);
          goIdle();
        }
      }
      if (!gyroFresh() && state == ST_CALIB) { logMsg(2, "คาลิเบรตไม่ได้: MPU หลุด/ค้าง"); goIdle(); }
      break;

    case ST_MOVE: {
      float t = (tick - profStartTick) * DT, xr, vr, ar;
      prof.eval(t, xr, vr, ar);
      applyVelocity(vr + KPOS_OPEN * (xr - xMm()));
      if (t >= prof.T + 0.1f) goIdle();
      break;
    }

    case ST_RUN_RETURN: {                               // ไปจุดออกตัวแบบไม่ให้แกว่ง → ออกตัวเลย (หรือรอนิ่ง)
      if (sensorLostInRun()) break;
      float t = (tick - profStartTick) * DT, xr, vr, ar;
      retProf.eval(t, xr, vr, ar);
      applyVelocity(vr + KPOS_OPEN * (xr - xMm()));
      if (t >= retProf.T + 0.1f) {
        if (shGoNow) beginProfile();
        else { waitStartTick = tick; stillTicks = 0; state = ST_WAIT_STILL; }
      }
      break;
    }

    case ST_SWING: {                                    // สั่งให้แกว่ง (ดู startSwing)
      if (!gyroFresh()) { logMsg(2, "MPU6050 ไม่ส่งค่า หยุดสั่งแกว่ง"); beginStop(); break; }
      if (swPhase == 0) {                               // 1) ไปกลางรางแบบไม่ให้แกว่ง
        float t = (tick - profStartTick) * DT, xr, vr, ar;
        swProf.eval(t, xr, vr, ar);
        applyVelocity(vr + KPOS_OPEN * (xr - xMm()));
        if (t >= swProf.T + 0.1f) beginShake();
        break;
      }
      swingPump();                                      // 2) เขย่าตามเฟสจริงจนถึงมุมที่ตั้ง แล้วเลี้ยงไว้
      break;
    }

    case ST_SPDTEST: speedTestStep(); break;            // หา rpm สูงสุดที่ไม่หลุดสเต็ป

    case ST_WAIT_STILL:
      if (sensorLostInRun()) break;
      applyVelocity(0);
      stillTicks = (ampDeg < STILL_AMP_DEG) ? stillTicks + 1 : 0;
      if (stillTicks >= (uint32_t)(STILL_TIME_S * CTRL_HZ)) beginProfile();
      else if ((tick - waitStartTick) * DT > STILL_WAIT_MAX_S) {
        logMsg(1, "ลูกตุ้มไม่นิ่ง (%.1f°) จับให้นิ่งแล้วกดใหม่", ampDeg);
        finishRun(END_NOT_STILL);
      }
      break;

    case ST_RUN_MOVE:
    case ST_RUN_SETTLE: {
      if (sensorLostInRun()) break;
      float t = (tick - profStartTick) * DT, xr = runTarget, vr = 0, ar = 0;
      if (state == ST_RUN_MOVE) shuttleRef(xr, vr, ar);      // วิ่งไป-กลับ (จบเที่ยวสุดท้าย → SETTLE)
      bool moving = (state == ST_RUN_MOVE);
      refStep(ar);                                          // ลูกตุ้มอ้างอิงแกว่งตามโปรไฟล์เดียวกัน
      float x = xMm();
      if (runP.mode == MODE_CLOSED) {
        // a = a_ref + K1(x_ref−x) + K2(v_ref−v) + K3·(θ−θ_ref) + K4·(θ̇−θ̇_ref)
        // หยุดแกว่งอยู่กับที่ / ตอนรอนิ่ง: ไม่มีโปรไฟล์ → θ_ref ≈ 0 = สูตรเดิม (ดึงลูกตุ้มให้หยุดแกว่ง)
        const float d2r = 0.01745329f;
        float a = ar + K1 * (xr - x) + K2 * (vr - vCmd)
                + K3 * ((thetaDeg - refThM) * d2r) * 1000.0f + K4 * ((omegaDps - refOmM) * d2r) * 1000.0f;   // mm/s²
        a = constrain(a, -cfg.a_limit_mms2, cfg.a_limit_mms2);
        applyVelocity(vCmd + a * DT);
        // ชดเชยจนรถไปแตะขอบราง → จบรอบเลย
        // ถ้าปล่อยต่อ รถจะชนขอบแล้วหยุดกึก ซ้ำทุกคาบ = ปั๊มให้ลูกตุ้มแกว่งหนักขึ้นเรื่อย ๆ (เคยได้ 37°)
        if (softHit) {
          runSoftHit = true;
          logMsg(1, "ชดเชยจนรถแตะขอบ x=%.0f mm หยุดรอบนี้", xMm());
          finishRun(END_SOFT_LIMIT);
          break;
        }
      } else {
        applyVelocity(vr + KPOS_OPEN * (xr - x));                                   // ไม่ชดเชย
      }
      if (softHit) runSoftHit = true;

      // ---- เก็บผล ----
      if (ampDeg >= runP.thr_deg) mLastSwing = t;          // "หยุดแกว่งที่" = ครั้งสุดท้ายที่ยังแกว่งเกินเกณฑ์
      float absTh = fabsf(thetaDeg);
      if (moving) mMaxMove = fmaxf(mMaxMove, absTh);
      else        mMaxAfter = fmaxf(mMaxAfter, absTh);
      // หยุดแกว่งอยู่กับที่: รถออกห่างจุดเดิมไกลสุด · ไป-กลับ: รถเลยปลายราง (A/B) ออกไปมากสุด
      float over = (runP.opts & RUN_OPT_DAMP) ? fabsf(x - runTarget) : fmaxf(x - shB, shA - x);
      if (over > mOvershoot) mOvershoot = over;
      if (fabsf(aCmd) > mMaxAcc) mMaxAcc = fabsf(aCmd);
      if (moving) { mLastBad = t; break; }                  // ยังวิ่งอยู่ → ยังไม่นับเวลานิ่ง

      if (estA1 < 0 && t >= moveEndT + EST_START_S) { estA1 = ampDeg; estT1 = t; }
      bool ok = ampDeg < runP.thr_deg && fabsf(vCmd) < SETTLE_V_MMS;
      if (!ok) mLastBad = t;
      if ((t - mLastBad) >= runP.hold_s) finishRun(END_OK);
      else if (t - moveEndT >= runP.timeout_s) finishRun(END_TIMEOUT);   // รอนิ่งนานสุด นับจากจอดครั้งสุดท้าย
      break;
    }
  }

  // ---- ส่งข้อมูลสด 50 Hz ----
  if (tick % TELEM_DIV == 0) {
    Telemetry tm; memset(&tm, 0, sizeof(tm));
    tm.t_ms = millis();
    tm.runId = isRunState() ? curRunId : 0;
    tm.run_t = (state == ST_RUN_MOVE || state == ST_RUN_SETTLE) ? (tick - profStartTick) * DT : 0;
    tm.x_mm = xMm(); tm.v_mms = vCmd;
    tm.theta_deg = thetaDeg; tm.omega_dps = omegaDps; tm.amp_deg = ampDeg; tm.a_mms2 = aCmd;
    tm.state = state; tm.mode = isRunState() ? runP.mode : 0;
    tm.flags = (mpuOk ? FLAG_MPU_OK : 0) | (calibrated ? FLAG_CALIBRATED : 0) |
               (zeroSet ? FLAG_ZERO_SET : 0) | (softHit ? FLAG_SOFTLIMIT : 0) |
               (limHome ? FLAG_LIM_HOME : 0) | (limEnd ? FLAG_LIM_END : 0);
    tm.flags2 = (homed ? F2_HOMED : 0) | (limitLatch == 1 ? F2_LATCH_HOME : 0) | (limitLatch == 2 ? F2_LATCH_END : 0);
    tm.i2cErr = i2cErrCount; tm.loopMaxUs = loopMaxUs;
    if (state == ST_RUN_MOVE && (runP.opts & RUN_OPT_SHUTTLE))
      tm.leg = (uint8_t)((shLeg + 1) | (shParked ? LEG_PARKED : 0) | (legToB() ? 0 : LEG_TO_A));
    if (state == ST_SWING) tm.leg = swPhase == 0 ? SWING_STEP_CENTER : swReady ? SWING_STEP_HOLD : SWING_STEP_PUMP;
    if (state == ST_SPDTEST) tm.leg = (uint8_t)(sptRpm / 10 > 255 ? 255 : sptRpm / 10);
    loopMaxUs = 0;
    xQueueSend(telemQueue, &tm, 0);
  }
}

void controlTask(void*) {
  TickType_t last = xTaskGetTickCount();
  ctrlPhase = last; ctrlStarted = true;          // บอก sensorTask ว่าลูปนี้ตื่นที่ tick ไหน
  uint32_t prevStart = micros();
  for (;;) {
    vTaskDelayUntil(&last, pdMS_TO_TICKS(1000 / CTRL_HZ));
    uint32_t t0 = micros();
    lastGapUs = t0 - prevStart; prevStart = t0;
    controlStep();
    uint32_t el = micros() - t0;
    if (el > loopMaxUs) loopMaxUs = el > 65535 ? 65535 : el;

    // ---- นับอาการสะดุด แล้วรายงานรวบยอดทุก 5 วิ (ไม่ spam) ----
    if (el > stallInMaxUs) stallInMaxUs = el;
    if (lastGapUs > STALL_WARN_US) {
      stallCount++;
      if (lastGapUs > stallMaxUs) { stallMaxUs = lastGapUs; stallNetAgeMs = (long)(millis() - netInfoSentMs); }
    }
    if (millis() - stallLogMs >= 5000) {
      if (stallCount)
        logMsg(1, "ลูปสะดุด %lu ครั้ง/5วิ นานสุด %lums (ในลูป %lums, NetInfo %ldms)",
               (unsigned long)stallCount, (unsigned long)(stallMaxUs / 1000),
               (unsigned long)(stallInMaxUs / 1000), stallNetAgeMs);
      stallCount = 0; stallMaxUs = 0; stallInMaxUs = 0; stallLogMs = millis();
    }
  }
}

// =====================================================================
//  sensorTask (core 1, priority ต่ำกว่าลูปควบคุม) — อ่าน MPU6050 ทุก 2 ms
//  ถ้า I2C มีปัญหา ค้างแค่ task นี้ ลูปควบคุม/มอเตอร์เดินต่อปกติ
//  อ่านก่อนลูปควบคุม 1 ms ทุกรอบ → ลูปควบคุมได้ค่าใหม่เสมอ (อายุ ~1 ms)
//
//  กรองสัญญาณรบกวน 4 ชั้น ก่อนถึงตัวควบคุม:
//    1) โหวต 3 ครั้งต่อบิตตอนอ่าน I2C (sdaVote)            → กันบิตเพี้ยน
//    2) ค่ากระโดด > 60 °/s ใน 2 ms (ลูกตุ้มจริง < 10)       → ทิ้ง ใช้ค่าเดิม (โดดค้าง 3 ครั้งติด = ของจริง รับ)
//    3) ค่ากลางของ 5 ค่าล่าสุด (median)                     → สไปก์เดี่ยว/คู่ที่รอดชั้น 2 หายเกลี้ยง หน่วงแค่ 4 ms
//       (ต่างจากค่าเฉลี่ย: เฉลี่ยแค่เกลี่ยสไปก์ให้เตี้ยลง ส่วนค่ากลาง "ไม่เอาสไปก์มาคิดเลย")
//    4) LPF 4 Hz ในลูปควบคุม (GYRO_LPF_HZ)                 → ตัดอาการสั่นถี่ของลวด/ก้อน
//  + ถ้าค่าเท่าเดิมเป๊ะทั้ง 3 แกน 100 ครั้งติด (0.2 วิ) = MPU รีเซ็ตเอง/ค้าง (ของจริงมีนอยส์นิด ๆ เสมอ) → ตั้งค่าให้ใหม่
// =====================================================================
constexpr int GYRO_JUMP_RAW  = (int)(60.0f * GYRO_LSB_DPS);
constexpr int GYRO_SPIKE_RAW = (int)(8.0f * GYRO_LSB_DPS);    // ต่างจากค่ากลางเกินนี้ = นับเป็นสไปก์ (ไว้รายงาน)
constexpr int GYRO_FROZEN_N  = 100;
int16_t  gcLast[3] = {0, 0, 0};
int16_t  gcBufX[5] = {0, 0, 0, 0, 0}, gcBufY[5] = {0, 0, 0, 0, 0}, gcBufZ[5] = {0, 0, 0, 0, 0};
int      gcPos = 0, gcJumpRun = 0, gcSame = 0;
int      gcN = 0;                                                  // เก็บมากี่ค่าแล้ว (ครบ 5 ถึงเริ่มส่งออก)
uint32_t jumpCnt = 0, spikeCnt = 0;

int med5(const int16_t* v) {                                     // ค่ากลางของ 5 ค่า
  int a = v[0], b = v[1], c = v[2], d = v[3], e = v[4], t = 0;
  if (a > b) { t = a; a = b; b = t; }
  if (d > e) { t = d; d = e; e = t; }
  if (a > d) { t = a; a = d; d = t; t = b; b = e; e = t; }       // a เล็กสุดของ 4 ตัว → ทิ้งได้
  if (c > b) { t = c; c = b; b = t; }                            // c ≤ b, d ≤ e เหลือหาตัวที่ 2 ของ {c, b, d, e}
  if (c > d) return c < e ? c : e;
  return b < d ? b : d;
}

void gyroCleanReset() { gcN = 0; gcJumpRun = 0; gcSame = 0; }

// กรองค่าดิบ 3 แกน (แก้ใน g เลย) คืน false = ค่านี้ใช้ไม่ได้ ให้ลูปควบคุมใช้ค่าเดิมไปก่อน
bool gyroClean(int16_t* g) {
  if (gcN > 0) {
    bool jump = false;
    for (int i = 0; i < 3; i++) if (abs(g[i] - gcLast[i]) > GYRO_JUMP_RAW) jump = true;
    if (jump && gcJumpRun < 2) { gcJumpRun++; jumpCnt++; return false; }
    gcSame = (g[0] == gcLast[0] && g[1] == gcLast[1] && g[2] == gcLast[2]) ? gcSame + 1 : 0;
  }
  gcJumpRun = 0;
  for (int i = 0; i < 3; i++) gcLast[i] = g[i];
  gcBufX[gcPos] = g[0]; gcBufY[gcPos] = g[1]; gcBufZ[gcPos] = g[2];
  gcPos = (gcPos + 1) % 5;
  if (gcN < 5 && ++gcN < 5) return false;                          // ยังไม่ครบ 5 ค่า (8 ms แรก) → อย่าเพิ่งเชื่อ ค่าแรกอาจเพี้ยนเอง
  int mx = med5(gcBufX), my = med5(gcBufY), mz = med5(gcBufZ);
  if (abs(g[0] - mx) > GYRO_SPIKE_RAW || abs(g[1] - my) > GYRO_SPIKE_RAW || abs(g[2] - mz) > GYRO_SPIKE_RAW) spikeCnt++;
  g[0] = mx; g[1] = my; g[2] = mz;
  return true;
}
// การเตือน I2C (ไม่ให้เด้งบนเว็บทุก 5 วิ):
//   พลาด/ค่าโดดนิดหน่อย = ไม่กระทบมุม (ใช้ค่าเดิมแทนแค่ 2 ms) → ไม่เตือน สรุปเงียบ ๆ ใน log ทุก 1 นาที
//   เตือน (เด้งบนเว็บ) เฉพาะ: ค้าง > 5 ms หรือ พลาด+ค่าโดด > 50 ครั้ง/5วิ (2%) และไม่เกิน 1 ครั้ง/30 วิ
constexpr uint32_t I2C_WARN_BAD   = 50;
constexpr uint32_t I2C_WARN_GAPMS = 30000;
constexpr uint32_t I2C_SUM_MS     = 60000;

void sensorTask(void*) {
  while (!ctrlStarted) vTaskDelay(1);
  TickType_t last = ctrlPhase - 1;               // ลูปควบคุมตื่นที่ tick คู่ (นับจาก ctrlPhase) → task นี้ตื่น tick คี่
  uint32_t lastRecoverMs = 0, rptMs = millis(), slowCnt = 0, slowMaxUs = 0;
  uint32_t warnMs = 0, sumMs = millis(), sumReads = 0, sumErrs = 0, sumJumps = 0;
  bool     warned = false;
  uint16_t errAtRpt = i2cErrCount;
  uint8_t  accDiv = 0;
  for (;;) {
    TickType_t now = xTaskGetTickCount();
    if ((TickType_t)(now - last) > 4)            // ตามหลังเพราะ I2C ค้าง → ไม่อ่านชดย้อนหลัง แค่จัดจังหวะใหม่
      last = now - (((now - ctrlPhase) & 1) ? 2 : 1);
    vTaskDelayUntil(&last, pdMS_TO_TICKS(1000 / CTRL_HZ));

    uint32_t t0 = micros();
    if (mpuOk) {
      int16_t g[3];
      sumReads++;
      if (mpuReadGyro(g)) {
        i2cFailRun = 0;
        if (gyroClean(g)) xQueueOverwrite(gyroQueue, g);
        if (gcSame >= GYRO_FROZEN_N) {                             // MPU รีเซ็ตเอง (ไฟกระตุก) → อ่านได้แต่ค่าตาย
          mpuOk = false; gyroCleanReset();
          logMsg(2, "MPU ค้าง (ค่าไม่ขยับ) → ตั้งค่าใหม่");
          continue;
        }
        if (++accDiv >= 10) {                                      // ความเร่ง 50 ครั้ง/วิพอ (ไม่เพิ่มงาน I2C มาก)
          int16_t a[3]; accDiv = 0;
          if (mpuReadAcc(a)) xQueueOverwrite(accQueue, a); else i2cErrCount++;
        }
      } else {
        i2cErrCount++;
        if (++i2cFailRun >= 5) {
          mpuOk = false; gyroCleanReset();
          logMsg(2, "MPU6050 หลุด! เช็กสาย SDA%d/SCL%d", PIN_SDA, PIN_SCL);
        }
      }
    } else if (millis() - lastRecoverMs >= 500) {  // ลองกู้ทุก 0.5 วิ
      lastRecoverMs = millis();
      i2cRestart();
      if (mpuInit(false)) { i2cFailRun = 0; mpuOk = true; logMsg(0, "MPU6050 กลับมาแล้ว"); }
    }
    uint32_t el = micros() - t0;
    if (el > I2C_SLOW_US) { slowCnt++; if (el > slowMaxUs) slowMaxUs = el; }

    // เช็กทุก 5 วิ: เตือนเฉพาะตอนหนักจริง (ดูเงื่อนไขที่ I2C_WARN_BAD)
    if (millis() - rptMs >= 5000) {
      uint16_t errs = i2cErrCount - errAtRpt;
      sumErrs += errs; sumJumps += jumpCnt;
      bool bad = slowCnt || (errs + jumpCnt) > I2C_WARN_BAD;
      if (bad && (!warned || millis() - warnMs >= I2C_WARN_GAPMS)) {
        logMsg(1, "I2C/5วิ: พลาด %u ค้าง %lu (%lums) ค่าโดด %lu MPU %s",
               (unsigned)errs, (unsigned long)slowCnt, (unsigned long)(slowMaxUs / 1000),
               (unsigned long)jumpCnt, mpuOk ? "OK" : "ไม่ตอบ");
        warned = true; warnMs = millis();
      }
      slowCnt = 0; slowMaxUs = 0; jumpCnt = 0; errAtRpt = i2cErrCount; rptMs = millis();
    }
    // สรุปทุก 1 นาที แบบ info (ขึ้นในกล่อง log อย่างเดียว ไม่เด้ง) ไว้ดูว่าสายรบกวนแค่ไหน
    if (millis() - sumMs >= I2C_SUM_MS) {
      if (sumErrs || sumJumps || spikeCnt)
        logMsg(0, "I2C/นาที: พลาด %lu โดด %lu กรองสไปก์ %lu (%.2f%%)",
               (unsigned long)sumErrs, (unsigned long)sumJumps, (unsigned long)spikeCnt,
               sumReads ? 100.0f * (sumErrs + sumJumps + spikeCnt) / sumReads : 0.0f);
      sumErrs = 0; sumJumps = 0; spikeCnt = 0; sumReads = 0; sumMs = millis();
    }
  }
}

// =====================================================================
//  Wi-Fi + UDP (core 0) — ต่อวงเดียวกับ Board2 → หา IP กันเอง → ส่ง/รับ topic
//
//  หา IP กันยังไง:
//    1) Board2 ส่ง HELLO แบบ broadcast (ถึงทุกเครื่องในวง) 4 ครั้ง/วิ
//    2) Board1 ได้ HELLO → จำ "IP ผู้ส่ง" = IP ของ Board2 → ส่งข้อมูลตรงไปที่ IP นั้น
//    3) Board2 ได้ข้อมูลจาก Board1 → จำ IP ของ Board1 → ส่งคำสั่งตรงกลับมา
//    4) Board1 ส่ง NETINFO ทุก 1 วิ บอก IP ตัวเอง + IP Board2 ที่เห็น → เว็บโชว์ให้เช็กว่าตรงกัน
// =====================================================================
// หลุดแล้วกลับมาเองยังไง (v10): ตัวต่อ/ลองใหม่/ปิด-เปิดวิทยุ อยู่ใน netlink.h (ใช้ร่วมกับ Board2)
//   ตรงนี้ตัดสินแค่ "จะไปหา Board2 ที่วงไหน":
//     เราเตอร์ก่อนเสมอ → พลาด 3 รอบ ลอง GantryLab 1 รอบ → ไม่มี กลับมาเราเตอร์ วนไปเรื่อย ๆ
//     อยู่วงเราเตอร์แต่ไม่เจอ Board2 → สแกนดูก่อนว่ามี GantryLab จริงไหม (เดิม: ทิ้งเราเตอร์ไปลองทันที ทั้งที่ Board2 แค่รีบูต)
//     อยู่ GantryLab แล้ววงหาย = Board2 กลับไปเราเตอร์แล้ว → ตามกลับไปทันที
constexpr int      ROUTER_TRIES  = 3;      // ต่อเราเตอร์พลาดกี่รอบ ถึงลอง GantryLab
constexpr uint32_t NOPEER_SCAN_MS = 15000; // อยู่วงเราเตอร์แต่ไม่เจอ Board2 นานเท่านี้ → สแกนหา GantryLab (ซ้ำทุก 15 วิ)
constexpr uint32_t NOPEER_AP_MS  = 15000;  // อยู่ GantryLab แต่ไม่ได้ยิน Board2 → กลับไปเราเตอร์
constexpr uint32_t B2_LOST_MS    = 5000;   // ไม่ได้ยิน HELLO (4 ครั้ง/วิ) นานเท่านี้ = ขาดการติดต่อกับ Board2

WiFiUDP  udp;
bool     udpUp = false;                  // ต่อ Wi-Fi ได้ + เปิดพอร์ต UDP แล้ว
bool     apScanning = false;             // กำลังสแกนหา GantryLab
uint32_t netScanMs = 0;
uint8_t  bootReason = 0;                 // esp_reset_reason() ตอนบูต

uint32_t b2Ip = 0;                       // IP ของ Board2 (ได้จาก HELLO)
bool     paired = false;
uint32_t lastHelloMs = 0, lastNetInfoMs = 0;
uint32_t cmdSession = 0, lastCmdSeq = 0;
uint32_t telemSeq = 0;
bool       resultPending = false;
TestResult pendingResult;

// สแกนหา GantryLab เสร็จหรือยัง: -1 = ยังสแกนอยู่, 0 = ไม่มี, 1 = มี
int apScanResult() {
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) return -1;
  int found = 0;
  for (int i = 0; i < n; i++) if (WiFi.SSID(i) == AP_SSID) found = 1;
  WiFi.scanDelete();
  return found;
}

void netStep() {
  nlCanReset = state == ST_IDLE;                         // รถวิ่งอยู่ ไม่ปิด-เปิดวิทยุ (รอจอดก่อน)
  nlStep();
  bool up = nlUp();
  uint32_t now = millis();
  if (up && !udpUp) {                                    // เพิ่งต่อติด
    udpUp = udp.begin(NET_UDP_PORT);
    apScanning = false; netScanMs = now;
    Serial.printf("[B1] ต่อ Wi-Fi \"%s\" แล้ว  IP ของ Board1 = %s  สัญญาณ %d dBm (ใช้เวลา %lu ms)\n",
                  WiFi.SSID().c_str(), WiFi.localIP().toString().c_str(), (int)WiFi.RSSI(), (unsigned long)nlBackMs);
  } else if (!up && udpUp) {                             // หลุด → netlink ต่อวงเดิมให้เองทันที
    udp.stop(); udpUp = false; paired = false; apScanning = false;
    Serial.printf("[B1] หลุด Wi-Fi! (%u %s) การทดลองยังเดินต่อได้ → ต่อใหม่\n", (unsigned)nlReason, nlReasonText(nlReason));
    if (!nlRouter && hasRouter()) nlTarget(true);        // GantryLab หายไป = Board2 กลับไปเราเตอร์แล้ว
    return;
  }
  if (!hasRouter()) return;                              // ไม่ได้ตั้งเราเตอร์ → อยู่ GantryLab อย่างเดียว

  if (!up) {
    if (nlPhase != NL_GAP) return;                       // รอรอบนี้จบก่อนค่อยตัดสิน
    if (nlRouter && nlFails >= ROUTER_TRIES) nlTarget(false);
    else if (!nlRouter && nlFails >= 1)      nlTarget(true);
    return;
  }
  if (paired) { apScanning = false; return; }
  uint32_t heard = lastHelloMs > nlUpMs ? lastHelloMs : nlUpMs;
  if (!nlRouter) {
    if (now - heard > NOPEER_AP_MS) { udp.stop(); udpUp = false; nlTarget(true); }
    return;
  }
  if (apScanning) {
    int r = apScanResult();
    if (r < 0) return;
    apScanning = false; netScanMs = now;
    if (r > 0) {
      Serial.println("[B1] เจอ GantryLab (Board2 เข้าเราเตอร์ไม่ได้) → ย้ายตามไป");
      udp.stop(); udpUp = false;
      nlTarget(false);
    }
  } else if (now - heard > NOPEER_SCAN_MS && now - netScanMs > NOPEER_SCAN_MS) {
    netScanMs = now;
    apScanning = WiFi.scanNetworks(true, false, false, 120) == WIFI_SCAN_RUNNING;
  }
}

bool sendTo(uint32_t ip, uint8_t topic, const void* payload, size_t len, uint32_t seq) {
  if (!udpUp || !ip) return false;
  uint8_t buf[250];
  PktHeader h = {PROTO_MAGIC, PROTO_VER, topic, mySession, seq};
  memcpy(buf, &h, sizeof(h));
  if (len) memcpy(buf + sizeof(h), payload, len);
  if (!udp.beginPacket(IPAddress(ip), NET_UDP_PORT)) return false;
  udp.write(buf, sizeof(h) + len);
  return udp.endPacket();
}

bool sendPkt(uint8_t topic, const void* payload, size_t len, uint32_t seq) {
  if (!paired) return false;
  return sendTo(b2Ip, topic, payload, len, seq);
}

// ส่งทุก 1 วิ: เจอ Board2 แล้ว → ส่งตรงไปที่ IP ของ Board2
//             ยังไม่เจอ → "ประกาศตัว" (GantryLab: ส่งหา gateway = Board2 / เราเตอร์: broadcast ทั้งวง)
//             Board2 ได้แล้วจะรู้ IP ของ Board1 และส่ง HELLO ตรงกลับมา = หากันเจอแม้ HELLO broadcast หาย
void sendNetInfo() {
  NetInfo ni;
  ni.ip          = (uint32_t)WiFi.localIP();
  ni.peerIp      = paired ? b2Ip : 0;
  ni.uptime_s    = millis() / 1000;
  ni.rssi        = (int8_t)WiFi.RSSI();
  ni.netMode     = nlRouter ? NET_ROUTER : NET_HOTSPOT;
  ni.resetReason = bootReason;
  ni.wifiDrops   = (uint8_t)(nlDrops > 255 ? 255 : nlDrops);
  ni.idSeq = idSeq; ni.idRope_mm = idRope; ni.idL_mm = idL; ni.idScale = idScale;
  for (int i = 0; i < 3; i++) ni.idAxis[i] = idAxis[i];
  ni.spdSeq = spdSeq; ni.spdOk = spdOk; ni.spdSet = spdSet;
  uint32_t dst = b2Ip;
  if (!paired) {
    if (!nlRouter) dst = (uint32_t)WiFi.gatewayIP();
    else {
      IPAddress ip = WiFi.localIP(), m = WiFi.subnetMask();
      dst = (uint32_t)IPAddress(ip[0] | (uint8_t)~m[0], ip[1] | (uint8_t)~m[1], ip[2] | (uint8_t)~m[2], ip[3] | (uint8_t)~m[3]);
    }
  }
  sendTo(dst, TOPIC_NETINFO, &ni, sizeof(ni), 0);
  lastNetInfoMs = millis();
  netInfoSentMs = lastNetInfoMs;
}

void handleRx(const RxPkt& p) {
  PktHeader h; memcpy(&h, p.data, sizeof(h));
  if (h.magic != PROTO_MAGIC || h.ver != PROTO_VER) return;
  const uint8_t* pl = p.data + sizeof(h);
  int plen = p.len - (int)sizeof(h);

  if (h.topic == TOPIC_HELLO) {
    if (plen < (int)sizeof(HelloPayload)) return;
    lastHelloMs = millis(); nlHeardMs = lastHelloMs;
    if (!paired || p.ip != b2Ip) {                    // เจอ Board2 (หรือ Board2 เปลี่ยน IP)
      b2Ip = p.ip; paired = true;
      Serial.printf("[B1] เจอ Board2 ที่ IP %s\n", IPAddress(p.ip).toString().c_str());
      logMsg(0, "B1 %s คุยกับ B2 %s ได้แล้ว MPU=0x%02X",
             WiFi.localIP().toString().c_str(), IPAddress(p.ip).toString().c_str(), mpuWho);
      sendNetInfo();
    }
    HelloPayload hp; memcpy(&hp, pl, sizeof(hp));
    if (resultPending && hp.resultAckSession == mySession && hp.resultAckRunId == pendingResult.runId)
      resultPending = false;
    return;
  }

  if (h.topic >= 0x10 && h.topic <= 0x1F) {           // คำสั่ง
    if (!paired || p.ip != b2Ip) return;
    lastHelloMs = millis();
    if (h.session != cmdSession) { cmdSession = h.session; lastCmdSeq = 0; }  // Board2 รีบูต
    if (h.seq <= lastCmdSeq) return;                  // คำสั่งซ้ำ (ส่งซ้ำเพราะยังไม่เห็น ACK)
    CmdMsg c; c.topic = h.topic;
    c.len = (uint8_t)(plen > 64 ? 64 : (plen < 0 ? 0 : plen));
    memset(c.data, 0, sizeof(c.data));
    memcpy(c.data, pl, c.len);
    if (xQueueSend(cmdQueue, &c, 0) == pdTRUE) lastCmdSeq = h.seq;  // ACK ไปกับ telemetry
  }
}

// ไฟสถานะ: ติดค้าง = คุยกับ Board2 ได้, กะพริบช้า 1 ครั้ง/วิ = ต่อ Wi-Fi แล้ว รอ Board2,
//          กะพริบเร็ว 5 ครั้ง/วิ = ยังต่อ Wi-Fi ไม่ได้
void updateLed() {
  static int last = -1;
  uint32_t t = millis();
  int on = paired ? 1 : udpUp ? ((t % 1000) < 500 ? 1 : 0) : ((t % 200) < 100 ? 1 : 0);
  if (on != last) { last = on; digitalWrite(PIN_LED, (on != 0) == LED_ACTIVE_HIGH ? HIGH : LOW); }
}

void pollUdp() {
  RxPkt rx;
  for (int k = 0; k < 16 && udpUp; k++) {               // อ่านทีละไม่เกิน 16 แพ็กเก็ต/รอบ
    int n = udp.parsePacket();
    if (n <= 0) break;
    rx.ip = (uint32_t)udp.remoteIP();
    int got = udp.read(rx.data, sizeof(rx.data));
    while (udp.available() > 0) udp.read();             // แพ็กเก็ตยาวผิดปกติ → ทิ้งส่วนเกิน
    if (got < (int)sizeof(PktHeader)) continue;
    rx.len = (uint8_t)got;
    handleRx(rx);
  }
}

void commTask(void*) {
  Telemetry tm; LogPayload lg; TestResult res;
  uint32_t lastResultSend = 0; int resultTries = 0;

  // ---- เปิด Wi-Fi แบบ STA จาก core 0 (task นี้) ----
  WiFi.setHostname(B1_HOSTNAME);                 // ชื่อที่โชว์ในหน้าเราเตอร์
  nlWeakSupply = bootReason == 9;                // บูตเพราะไฟตก → เริ่มต่อด้วยกำลังส่งต่ำ
  nlInit();
  Serial.printf("MAC (STA): %s  (Wi-Fi เปิดบน core %d)\n", WiFi.macAddress().c_str(), xPortGetCoreID());
  nlTarget(hasRouter());
  for (;;) {
    updateLed();
    netStep();
    pollUdp();
    if (udpUp && millis() - lastNetInfoMs >= 1000) sendNetInfo();

    while (xQueueReceive(telemQueue, &tm, 0) == pdTRUE) {
      tm.cmdSession = cmdSession; tm.lastCmdSeq = lastCmdSeq;
      if (paired) tm.flags |= FLAG_PAIRED;
      sendPkt(TOPIC_TELEMETRY, &tm, sizeof(tm), ++telemSeq);
    }

    if (paired) while (xQueueReceive(logQueue, &lg, 0) == pdTRUE)
      sendPkt(TOPIC_LOG, &lg, 1 + strlen(lg.text) + 1, 0);

    if (xQueueReceive(resultQueue, &res, 0) == pdTRUE) {
      pendingResult = res; resultPending = true; resultTries = 0; lastResultSend = 0;
    }
    if (resultPending && paired && millis() - lastResultSend > 300) {   // ส่งซ้ำจนกว่าจะได้ ACK
      lastResultSend = millis();
      sendPkt(TOPIC_RESULT, &pendingResult, sizeof(pendingResult), pendingResult.runId);
      if (++resultTries > 60) { resultPending = false; logMsg(2, "ส่งผล Run#%lu ไม่สำเร็จ", (unsigned long)pendingResult.runId); }
    }

    // ไม่ได้ยิน HELLO นานเกิน → ถือว่าหลุด (เดิม 2 วิ: Wi-Fi สะดุดแป๊บเดียวก็ขึ้น "คุยกับ B2 ได้แล้ว" ซ้ำ ๆ)
    if (paired && millis() - lastHelloMs > B2_LOST_MS) {
      paired = false;                     // จำ IP ไว้ — ถ้า HELLO กลับมาก็คุยต่อได้ทันที
      Serial.println("[B1] ขาดการติดต่อกับ Board2 (การทดลองยังเดินต่อได้)");
    }
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}

// =====================================================================
void setup() {
  // logMsg() พิมพ์ Serial จากลูปควบคุม: ไม่มีบัฟเฟอร์ = รอ UART ส่งทีละตัว (115200 ≈ 11 ไบต์/ms)
  // log 3 บรรทัดตอนเริ่มทดลอง → ลูปค้าง ~21 ms ("ลูปสะดุด … ในลูป 21ms") → ให้บัฟเฟอร์ 2 KB เขียนแล้วไปต่อเลย
  Serial.setTxBufferSize(2048);
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== Board1 Controller (Gantry Anti-Sway) ===");

  pinMode(PIN_PUL, OUTPUT); digitalWrite(PIN_PUL, LOW);
  pinMode(PIN_DIR, OUTPUT); digitalWrite(PIN_DIR, LOW);
  pinMode(PIN_BTN, INPUT_PULLUP);
  pinMode(PIN_LIM_HOME, INPUT_PULLUP);
  pinMode(PIN_LIM_END,  INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT); digitalWrite(PIN_LED, LED_ACTIVE_HIGH ? LOW : HIGH);   // ดับไว้ก่อน
  if (MOTOR_TEST) { motorTestSetup(); return; }   // โหมดทดสอบ: ไม่เปิดอย่างอื่นเลย

  bootReason = (uint8_t)esp_reset_reason();
  Serial.printf("บูตเพราะ: %s (รหัส %u)\n", resetReasonText(bootReason), bootReason);

  cmdQueue    = xQueueCreate(8,  sizeof(CmdMsg));
  telemQueue  = xQueueCreate(16, sizeof(Telemetry));
  logQueue    = xQueueCreate(12, sizeof(LogPayload));
  resultQueue = xQueueCreate(2,  sizeof(TestResult));
  gyroQueue   = xQueueCreate(1,  sizeof(int16_t) * 3);
  accQueue    = xQueueCreate(1,  sizeof(int16_t) * 3);
  mySession   = esp_random();

  i2cBegin();
  mpuOk = mpuInit(true);
  // ใช้ logMsg → ขึ้นบนเว็บด้วย (ค้างในคิวจนเจอ Board2)
  if (mpuOk) logMsg(0, "MPU6050 OK (WHO_AM_I=0x%02X)", mpuWho);
  else       logMsg(2, "ไม่เจอ MPU6050! เช็กสาย SDA%d/SCL%d", PIN_SDA, PIN_SCL);

  // Wi-Fi ไม่เปิดที่นี่: setup() อยู่ core 1 (core ของลูปควบคุม) → ให้ commTask บน core 0 เป็นคนเปิด
  // งานของ Wi-Fi (interrupt/ไดรเวอร์) จะได้ไปอยู่ core 0 ไม่มาแย่งลูปควบคุม

  dirInvert = cfg.dir_invert;
  gyroLpf.setup(GYRO_LPF_HZ, (float)CTRL_HZ);     // ตัวกรองไจโร (ทำงานทุกรอบลูปควบคุม 500 Hz)
  refLpf.setup(GYRO_LPF_HZ, (float)CTRL_HZ);      // ตัวกรองเดียวกันสำหรับลูกตุ้มอ้างอิง (หน่วงเท่ากัน)
  startStepTimer();                               // timer ISR อยู่ core 1 (core เดียวกับ setup)
  if (mpuOk) startCalib(5);                       // คาลิเบรตตอนบูต (ลองได้ 5 รอบ)

  // priority 20 > task จัดการเหตุการณ์ Wi-Fi ของ Arduino (19) ที่อยู่ core 1 → ลูปควบคุมไม่โดนแย่ง
  // (ลูปทำงานแค่ ~0.2 ms ทุก 2 ms ที่เหลือหลับ ไม่ทำให้ task อื่นอด)
  xTaskCreatePinnedToCore(controlTask, "control", 6144, nullptr, 20, nullptr, 1);
  // อ่าน MPU แยก task (priority ต่ำกว่าลูปควบคุม) → I2C ค้างแค่ไหน ลูปควบคุมก็ไม่ค้างตาม
  xTaskCreatePinnedToCore(sensorTask,  "sensor",  4096, nullptr, 18, nullptr, 1);
  xTaskCreatePinnedToCore(commTask,    "comm",    8192, nullptr, 3,  nullptr, 0);   // Wi-Fi/UDP ใช้ stack มากกว่า ESP-NOW
}

void loop() {
  if (MOTOR_TEST) { motorTestLoop(); return; }
  vTaskDelay(pdMS_TO_TICKS(1000));   // งานทั้งหมดอยู่ใน task แล้ว
}
