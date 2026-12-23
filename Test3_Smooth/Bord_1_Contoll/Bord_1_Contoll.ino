// =====================================================================
//  Board1_Controller.ino  —  ESP32 ตัวที่ 1 : "สมอง + กล้ามเนื้อ"
//  - อ่าน MPU6050 (ไจโร) 500 ครั้ง/วิ → มุมแกว่งของลูกตุ้ม
//  - สั่ง TB6600 + NEMA23 ด้วย hardware timer (พัลส์เนียน ไม่สะดุดเพราะ Wi-Fi)
//  - ทดลอง 2 โหมด: ปิดระบบชดเชย (open-loop) / เปิดระบบชดเชย (closed-loop)
//  - คุยกับ Board2 ผ่าน ESP-NOW (ไม่ต้องต่อ Wi-Fi ใด ๆ = ไม่มีหลุด)
//
//  ต่อสาย:
//    MPU6050 SDA → GPIO21, SCL → GPIO22, VCC → 3V3, GND → GND
//    TB6600  PUL+ → GPIO18, DIR+ → GPIO19, PUL− / DIR− → GND
//    (ENA ไม่ต้องต่อ = มอเตอร์ enable ตลอด)
//    ไฟสถานะ: LED บนบอร์ด (GPIO2) หรือต่อ LED เพิ่ม: GPIO2 → R 220Ω → ขายาว LED, ขาสั้น → GND
//             ติดค้าง = คุยกับ Board2 ได้แล้ว, กะพริบ = กำลังหา Board2
//    Limit switch (ยังไม่ติดก็ได้ ตั้ง "ใช้ Limit switch" ในหน้าเว็บ): HOME → GPIO25, END → GPIO26
//    ปุ่ม BOOT บนบอร์ด (GPIO0) = ปุ่มหยุดฉุกเฉินสำรอง
//
//  ใช้ได้กับ ESP32 Arduino core 2.0.x และ 3.x  (บอร์ด: "ESP32 Dev Module")
//  ไม่ต้องลงไลบรารีเพิ่ม
// =====================================================================
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <Wire.h>
#include <stdarg.h>
#include "esp_idf_version.h"
#include "esp_arduino_version.h"
#include "soc/soc.h"
#include "soc/gpio_reg.h"
#include "protocol.h"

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
constexpr float GYRO_LSB_DPS     = 65.5f;   // ±500 °/s
constexpr float TAU_LEAK_IDLE    = 3.0f;    // s  ตอนว่าง: ดึงมุมกลับศูนย์เร็ว (กันดริฟต์)
constexpr float TAU_LEAK_RUN     = 10.0f;   // s  ตอนทดลอง: ดึงช้า ไม่กวนการวัด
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
  0, 0, 0,        // gyro_axis X, ไม่กลับมุม, ไม่กลับทิศ
  0,              // opts: ยังไม่ใช้ Limit switch
  400,            // pulses_per_rev (ตาม DIP)
  600,            // max_rpm
  20.0f           // end_margin_mm
};
CtrlConfig pendingCfg;
bool hasPendingCfg = false;

// ---- ชนิดข้อมูลทั้งหมดต้องประกาศก่อนฟังก์ชันแรก (Arduino สร้าง prototype ให้อัตโนมัติ) ----
struct RxPkt  { uint8_t mac[6]; uint8_t len; uint8_t data[250]; };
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
  if (++isrWd > (uint32_t)(STEP_ISR_HZ / 20)) {   // ลูปควบคุมเงียบ > 50 ms → หยุดมอเตอร์เอง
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
QueueHandle_t rxQueue, cmdQueue, telemQueue, logQueue, resultQueue;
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
bool     mpuOk = false;
uint8_t  mpuWho = 0;
uint16_t i2cErrCount = 0;
int      i2cFailRun = 0;
uint32_t lastRecoverTick = 0;
int16_t  gyroRaw[3] = {0, 0, 0};

bool mpuWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg); Wire.write(val);
  return Wire.endTransmission() == 0;
}

bool mpuInit(bool fullReset) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x75);                                    // WHO_AM_I
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint16_t)MPU_ADDR, (size_t)1, true) != 1) return false;
  mpuWho = Wire.read();
  if (fullReset) { mpuWrite(0x6B, 0x80); delay(100); } // reset ทั้งชิป (ตอนบูตเท่านั้น)
  bool ok = mpuWrite(0x6B, 0x01);                      // ตื่น + ใช้ clock จากไจโร X
  ok &= mpuWrite(0x19, 0x00);                          // sample rate 1 kHz
  ok &= mpuWrite(0x1A, 0x03);                          // DLPF ~44 Hz (หน่วงแค่ ~5 ms)
  ok &= mpuWrite(0x1B, 0x08);                          // gyro ±500 °/s
  ok &= mpuWrite(0x1C, 0x08);                          // accel ±4 g
  return ok;
}

bool mpuReadGyro(int16_t g[3]) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x43);                                    // GYRO_XOUT_H
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint16_t)MPU_ADDR, (size_t)6, true) != 6) return false;
  uint8_t b[6];
  for (int i = 0; i < 6; i++) b[i] = Wire.read();
  g[0] = (int16_t)((b[0] << 8) | b[1]);
  g[1] = (int16_t)((b[2] << 8) | b[3]);
  g[2] = (int16_t)((b[4] << 8) | b[5]);
  return true;
}

void i2cBegin() {
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  Wire.setTimeOut(3);                                  // ms — ห้ามค้างนาน ลูปควบคุมรอไม่ได้
}

// =====================================================================
//  สถานะระบบควบคุม (อยู่ใน controlTask บน core 1 เท่านั้น)
// =====================================================================
B1State state = ST_IDLE;
uint32_t tick = 0;
float vCmd = 0, aCmd = 0;             // mm/s, mm/s²
float thetaDeg = 0, omegaDps = 0, ampDeg = 0;
float gyroBias[3] = {0, 0, 0};
bool  calibrated = false, zeroSet = false, softHit = false;
float wnNow = sqrtf(GRAV / 0.22f);    // ความถี่ธรรมชาติลูกตุ้ม (rad/s) ใช้คำนวณ envelope

// คาลิเบรต
int   calibN = 0, calibTriesLeft = 0;
float calibSum[3], calibSq[3];

// การเคลื่อนที่ / ทดลอง
Trap  prof;
uint32_t profStartTick = 0, waitStartTick = 0, stillTicks = 0;
RunParams runP;
uint32_t runIdCounter = 0, curRunId = 0;
float K1 = 0, K2 = 0, K3 = 0, K4 = 0;
float mMaxMove, mMaxAfter, mLastBad, mOvershoot, mMaxAcc, estA1, estT1;
bool  runSoftHit;
uint16_t loopMaxUs = 0;
int   btnLowTicks = 0;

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

float xMm() { return (float)stepPos / cfg.steps_per_mm; }
bool  limitsOn() { return cfg.opts & CFG_OPT_LIMITS; }
const char* zeroHint() { return limitsOn() ? "กด Back to origin ก่อน" : "jog รถไปหัวราง แล้วกด Set Zero ก่อน"; }

// ความเร็วรถสูงสุดที่ใช้ได้จริง = ค่าน้อยสุดของ (v สูงสุดรวม, รอบมอเตอร์สูงสุด, พัลส์สูงสุดของ ISR)
float vCap() {
  float vHw  = (STEP_ISR_HZ * 0.5f - 1.0f) / cfg.steps_per_mm;
  float vRpm = cfg.max_rpm / 60.0f * cfg.pulses_per_rev / cfg.steps_per_mm;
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
  if (zeroSet) {                         // soft limit: เบรกให้ทันก่อนถึงขอบ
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

void goIdle() {
  state = ST_IDLE; curRunId = 0;
  applyVelocity(0);
  if (hasPendingCfg) {
    hasPendingCfg = false;
    float oldSpm = cfg.steps_per_mm;
    cfg = pendingCfg; dirInvert = cfg.dir_invert; curDir = 0;
    if (fabsf(cfg.steps_per_mm - oldSpm) > 0.001f * oldSpm) {
      zeroSet = false; homed = false;
      logMsg(1, "steps/mm เปลี่ยน → %s", zeroHint());
    }
    if (!limitsOn()) { limitLatch = 0; limHome = limEnd = false; limHomeCnt = limEndCnt = 0; }
  }
}

void beginStop() { state = (fabsf(vCmd) > 0.01f) ? ST_STOPPING : ST_IDLE; if (state == ST_IDLE) goIdle(); }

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
void debounceLimit(int pin, int& cnt, bool& pressed) {
  bool raw = digitalRead(pin) == (LIMIT_WIRED_NO ? LOW : HIGH);
  if (raw) { if (cnt < 3) cnt++; } else { if (cnt > 0) cnt--; }
  if (cnt >= 2) pressed = true;          // ต้องเห็นติดกัน 2 รอบ (4 ms) กันสัญญาณรบกวน
  else if (cnt == 0) pressed = false;
}

void hardStop() { vCmd = 0; aCmd = 0; setStepRate(0); }   // หยุดทันที ไม่ไล่ความเร็วลง

void limitHit(uint8_t which, bool dirMismatch) {
  hardStop();
  if (isRunState()) finishRun(END_LIMIT_SW); else goIdle();
  zeroSet = false; homed = false; limitLatch = which;      // ตำแหน่งอาจคลาด → ต้อง Back to origin
  if (dirMismatch) logMsg(2, "ทิศไม่ตรง! เช็ก 'กลับทิศมอเตอร์' หรือสาย HOME/END สลับกัน");
  logMsg(2, which == 2 ? "ชนลิมิตท้าย (END)! กด Back to origin" : "ชนลิมิต HOME! กด Back to origin");
}

void homingFail(const char* why) {
  hardStop(); goIdle(); zeroSet = false; homed = false;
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
        homed = true; limitLatch = 0; goIdle();
        logMsg(0, "Back to origin เสร็จ ✓ รถอยู่ที่ 0 mm พร้อมทดลอง");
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
  if (limEnd && vCmd > 0.01f)        limitHit(2, false);   // วิ่งเข้าหา END
  else if (limHome && vCmd < -0.01f) limitHit(1, false);   // วิ่งเข้าหา HOME
  else if ((homeEdge || endEdge) && moving) limitHit(endEdge ? 2 : 1, true);  // โดนกดตอนวิ่ง "ออก" = ทิศผิด
}

void startCalib(int tries) {
  calibN = 0; calibTriesLeft = tries;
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

void startRun(const RunParams& p) {
  if (state != ST_IDLE) { logMsg(1, "ไม่รับ RUN: เครื่องยังไม่ว่าง"); return; }
  if (!mpuOk)           { logMsg(2, "ไม่รับ RUN: MPU6050 ไม่ตอบ"); return; }
  if (!calibrated)      { logMsg(1, "ไม่รับ RUN: กดคาลิเบรตไจโรก่อน"); return; }
  if (!zeroSet)         { logMsg(1, "ไม่รับ RUN: %s", zeroHint()); return; }
  RunParams q = p;
  if (q.vmax_mms < 5) q.vmax_mms = 5;
  if (q.amax_mms2 < 10) q.amax_mms2 = 10;
  if (q.thr_deg < 0.2f) q.thr_deg = 0.2f;
  if (q.hold_s < 0.2f) q.hold_s = 0.2f;
  if (q.timeout_s < 3) q.timeout_s = 3;
  float vc = vCap();
  if (q.vmax_mms > vc) {
    logMsg(1, "v %.0f mm/s เกินที่มอเตอร์ไหว → ใช้ %.0f mm/s (เพดาน %u rpm)", q.vmax_mms, vc, cfg.max_rpm);
    q.vmax_mms = vc;
  }
  // จุดเริ่ม: กลับหัวราง (0 mm) หรือเริ่มจากตรงนี้ · จุดปลาย: ท้ายราง หรือ ตามระยะที่ตั้ง
  float start  = (q.opts & RUN_OPT_RETURN) ? 0.0f : xMm();
  float target = (q.opts & RUN_OPT_TO_END) ? cfg.soft_max_mm - cfg.end_margin_mm : start + q.dist_mm;
  if (start < cfg.soft_min_mm) {          // จุดเริ่มเองอยู่นอกขอบ (เช่น ตั้งหัวราง = +5 แต่รถเริ่มที่ 0) → บอกให้ตรงจุด
    if (q.opts & RUN_OPT_RETURN) logMsg(1, "ไม่รับ RUN: หัวราง %.0f mm ต้องติดลบ เช่น -5", cfg.soft_min_mm);
    else                         logMsg(1, "ไม่รับ RUN: รถอยู่ %.0f mm ต่ำกว่าหัวราง (%.0f)", start, cfg.soft_min_mm);
    return;
  }
  if (target < cfg.soft_min_mm || target > cfg.soft_max_mm) {
    logMsg(1, "ไม่รับ RUN: เป้า %.0f mm เกินขอบราง (%.0f..%.0f)", target, cfg.soft_min_mm, cfg.soft_max_mm); return;
  }
  if (fabsf(target - start) < 10) {
    logMsg(1, "ไม่รับ RUN: ระยะวิ่งสั้นไป (%.0f mm) เช็กค่าท้ายราง/ระยะ", target - start); return;
  }
  runP = q; runP.dist_mm = target - start; runTarget = target;
  float L = (runP.rope_mm + cfg.com_offset_mm) / 1000.0f;
  if (L < 0.03f) L = 0.03f;
  wnNow = sqrtf(GRAV / L);
  computeGains(L);
  curRunId = ++runIdCounter;
  prof.plan(xMm(), xMm(), 1, 1);                 // ยังไม่เริ่มวิ่ง (กันผลค้างจากรอบก่อน)
  mMaxMove = 0; mMaxAfter = 0; mLastBad = 0; mOvershoot = 0; mMaxAcc = 0;
  estA1 = -1; estT1 = 0; runSoftHit = false;
  if (runP.mode == MODE_CLOSED) {
    logMsg(0, "Run#%lu ชดเชย %.0f→%.0f mm L=%.3f K=%.2f,%.2f,%.2f,%.3f", (unsigned long)curRunId,
           start, target, L, K1, K2, K3, K4);
    float room = runP.dist_mm > 0 ? cfg.soft_max_mm - target : target - cfg.soft_min_mm;
    if (room < 15) logMsg(1, "เตือน: เหลือที่เผื่อแค่ %.0f mm closed-loop อาจเลยเป้าไปแตะขอบ", room);
  } else {
    logMsg(0, "Run#%lu ไม่ชดเชย %.0f→%.0f mm L=%.3f m", (unsigned long)curRunId, start, target, L);
  }
  if (fabsf(xMm() - start) > 1.0f) {
    planSwingFree(retProf, xMm(), start, runP.vmax_mms, runP.amax_mms2, 2.0f * PI / wnNow);
    profStartTick = tick; softHit = false;
    state = ST_RUN_RETURN;
    logMsg(0, "กลับหัวรางก่อน (%.1f วิ แบบไม่ให้ลูกตุ้มแกว่ง)", retProf.T);
  } else {
    waitStartTick = tick; stillTicks = 0;
    state = ST_WAIT_STILL;
  }
}

void beginProfile() {
  prof.plan(xMm(), runTarget, runP.vmax_mms, runP.amax_mms2);
  runP.dist_mm = runTarget - xMm();
  profStartTick = tick;
  mMaxMove = 0; mMaxAfter = 0; mLastBad = 0; mOvershoot = 0; mMaxAcc = 0;
  estA1 = -1; estT1 = 0; softHit = false; runSoftHit = false;
  state = ST_RUN_MOVE;
}

TestResult lastResult;
void sendResult(uint8_t reason, float t) {
  TestResult r; memset(&r, 0, sizeof(r));
  r.runId = curRunId; r.mode = runP.mode; r.endReason = reason;
  r.softLimitHit = runSoftHit ? 1 : 0;
  r.mass_g = runP.mass_g; r.rope_mm = runP.rope_mm; r.trial = runP.trial;
  r.dist_mm = runP.dist_mm; r.vmax_mms = runP.vmax_mms; r.amax_mms2 = runP.amax_mms2;
  r.profile_s = prof.T; r.thr_deg = runP.thr_deg;
  r.maxSwingMove_deg = mMaxMove; r.maxSwingAfter_deg = mMaxAfter;
  r.overshoot_mm = mOvershoot; r.maxAccel_mms2 = mMaxAcc;
  r.finalErr_mm = xMm() - prof.target();
  r.settle_s = -1; r.total_s = -1; r.settled = 0;
  if (reason == END_NOT_STILL) {
    r.maxSwingMove_deg = r.maxSwingAfter_deg = r.overshoot_mm = r.finalErr_mm = 0; r.profile_s = 0;
  } else if (reason == END_OK) {
    r.settled = 1;
    r.settle_s = mLastBad > prof.T ? mLastBad - prof.T : 0;
  } else if (reason == END_TIMEOUT && estA1 > 0 && ampDeg < estA1 && ampDeg > runP.thr_deg && (t - estT1) > 2.0f) {
    // ยังไม่นิ่งตอนหมดเวลา → ประมาณจากการลดลงแบบ exponential ของ envelope
    float lambda = logf(estA1 / ampDeg) / (t - estT1);
    if (lambda > 1e-4f) {
      r.settled = 2;
      r.settle_s = estT1 + logf(estA1 / runP.thr_deg) / lambda - prof.T;
    }
  }
  if (r.settle_s >= 0) r.total_s = prof.T + r.settle_s;
  static const char* reasonTxt[] = {"นิ่งแล้ว", "หมดเวลา", "กด STOP", "ชนขอบ", "เซนเซอร์", "ไม่นิ่งก่อนเริ่ม", "ชนลิมิต"};
  logMsg(reason == END_OK ? 0 : 1, "จบ Run#%lu (%s) θmax=%.2f° settle=%.2fs",
         (unsigned long)r.runId, reasonTxt[reason < 7 ? reason : 0], r.maxSwingMove_deg, r.settle_s);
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
      if (n.gyro_axis > 2) n.gyro_axis = 0;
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
void sensorStep() {
  int16_t g[3];
  if (mpuOk) {
    if (mpuReadGyro(g)) {
      i2cFailRun = 0;
      memcpy(gyroRaw, g, sizeof(g));
      uint8_t ax = cfg.gyro_axis;
      float w = g[ax] / GYRO_LSB_DPS - gyroBias[ax];
      // ตามไบแอสช้า ๆ ตอนว่างและนิ่ง (แก้ดริฟต์จากอุณหภูมิ)
      if (state == ST_IDLE && calibrated) {
        for (int i = 0; i < 3; i++) {
          float dev = g[i] / GYRO_LSB_DPS - gyroBias[i];
          if (fabsf(dev) < BIAS_TRACK_GATE) gyroBias[i] += dev * (DT / BIAS_TRACK_TAU);
        }
      }
      omegaDps = cfg.gyro_invert ? -w : w;
      float tau = isRunState() ? TAU_LEAK_RUN : TAU_LEAK_IDLE;
      thetaDeg += omegaDps * DT;
      thetaDeg -= thetaDeg * (DT / tau);         // leaky integrator = high-pass กันดริฟต์
      float wn = omegaDps / wnNow;
      ampDeg = sqrtf(thetaDeg * thetaDeg + wn * wn);  // แอมพลิจูดการแกว่ง (ไม่กระเพื่อมตามเฟส)
    } else {
      i2cErrCount++;
      if (++i2cFailRun >= 5) { mpuOk = false; logMsg(2, "MPU6050 หลุด! เช็กสาย SDA%d/SCL%d", PIN_SDA, PIN_SCL); }
    }
  } else if (tick - lastRecoverTick > CTRL_HZ / 2) {  // ลองกู้ทุก 0.5 วิ
    lastRecoverTick = tick;
    Wire.end(); i2cBegin();
    if (mpuInit(false)) { mpuOk = true; i2cFailRun = 0; logMsg(0, "MPU6050 กลับมาแล้ว"); }
  }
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
    logMsg(2, "Watchdog: ลูปควบคุมค้าง มอเตอร์ถูกหยุด");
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
      if (mpuOk) {
        for (int i = 0; i < 3; i++) {
          float w = gyroRaw[i] / GYRO_LSB_DPS;
          calibSum[i] += w; calibSq[i] += w * w;
        }
        calibN++;
      }
      if (calibN >= (int)(CALIB_TIME_S * CTRL_HZ)) {
        uint8_t ax = cfg.gyro_axis;
        float mean = calibSum[ax] / calibN;
        float sd = sqrtf(fmaxf(0, calibSq[ax] / calibN - mean * mean));
        if (sd < CALIB_MAX_STD) {
          for (int i = 0; i < 3; i++) gyroBias[i] = calibSum[i] / calibN;
          calibrated = true; thetaDeg = 0;
          logMsg(0, "คาลิเบรตผ่าน bias=%.2f°/s sd=%.2f", gyroBias[ax], sd);
          goIdle();
        } else if (--calibTriesLeft > 0) {
          logMsg(1, "ลูกตุ้มยังขยับ (sd=%.2f) ลองใหม่...", sd);
          startCalib(calibTriesLeft);
        } else {
          logMsg(1, "คาลิเบรตไม่ผ่าน: ลูกตุ้มไม่นิ่ง (sd=%.2f)", sd);
          goIdle();
        }
      }
      if (!mpuOk && state == ST_CALIB) { logMsg(2, "คาลิเบรตไม่ได้: MPU หลุด"); goIdle(); }
      break;

    case ST_MOVE: {
      float t = (tick - profStartTick) * DT, xr, vr, ar;
      prof.eval(t, xr, vr, ar);
      applyVelocity(vr + KPOS_OPEN * (xr - xMm()));
      if (t >= prof.T + 0.1f) goIdle();
      break;
    }

    case ST_RUN_RETURN: {                               // กลับหัวรางแบบไม่ให้แกว่ง → แล้วค่อยรอนิ่ง
      if (!mpuOk) { finishRun(END_SENSOR); break; }
      float t = (tick - profStartTick) * DT, xr, vr, ar;
      retProf.eval(t, xr, vr, ar);
      applyVelocity(vr + KPOS_OPEN * (xr - xMm()));
      if (t >= retProf.T + 0.1f) {
        waitStartTick = tick; stillTicks = 0;
        state = ST_WAIT_STILL;
      }
      break;
    }

    case ST_WAIT_STILL:
      if (!mpuOk) { finishRun(END_SENSOR); break; }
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
      if (!mpuOk) { finishRun(END_SENSOR); break; }
      float t = (tick - profStartTick) * DT, xr, vr, ar;
      prof.eval(t, xr, vr, ar);
      float x = xMm();
      if (runP.mode == MODE_CLOSED) {
        const float d2r = 0.01745329f;
        float a = ar + K1 * (xr - x) + K2 * (vr - vCmd)
                + K3 * (thetaDeg * d2r) * 1000.0f + K4 * (omegaDps * d2r) * 1000.0f;   // mm/s²
        a = constrain(a, -cfg.a_limit_mms2, cfg.a_limit_mms2);
        applyVelocity(vCmd + a * DT);
      } else {
        applyVelocity(vr + KPOS_OPEN * (xr - x));                                   // ไม่ชดเชย
      }
      if (softHit) runSoftHit = true;

      // ---- เก็บผล ----
      float absTh = fabsf(thetaDeg);
      if (t <= prof.T) mMaxMove = fmaxf(mMaxMove, absTh);
      else             mMaxAfter = fmaxf(mMaxAfter, absTh);
      float over = prof.s * (xMm() - prof.target());
      if (over > mOvershoot) mOvershoot = over;
      if (fabsf(aCmd) > mMaxAcc) mMaxAcc = fabsf(aCmd);
      if (estA1 < 0 && t >= prof.T + EST_START_S) { estA1 = ampDeg; estT1 = t; }

      if (t > prof.T) state = ST_RUN_SETTLE;
      bool ok = (t > prof.T) && ampDeg < runP.thr_deg && fabsf(vCmd) < SETTLE_V_MMS;
      if (!ok) mLastBad = t;
      if (t > prof.T && (t - mLastBad) >= runP.hold_s) finishRun(END_OK);
      else if (t >= runP.timeout_s) finishRun(END_TIMEOUT);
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
    loopMaxUs = 0;
    xQueueSend(telemQueue, &tm, 0);
  }
}

void controlTask(void*) {
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    vTaskDelayUntil(&last, pdMS_TO_TICKS(1000 / CTRL_HZ));
    uint32_t t0 = micros();
    controlStep();
    uint32_t el = micros() - t0;
    if (el > loopMaxUs) loopMaxUs = el > 65535 ? 65535 : el;
  }
}

// =====================================================================
//  ESP-NOW (core 0) — จับคู่อัตโนมัติ + ส่ง/รับ topic
// =====================================================================
// ไม่ได้ยิน Board2 นานเกิน HOP_AFTER_MS → ไล่ฟังช่อง 1–13 ทีละ HOP_DWELL_MS (HELLO มาทุก 250 ms)
// เพราะถ้า Board2 ต่อ Wi-Fi บ้าน/ฮอตสปอต ช่องจะย้ายไปตามเราเตอร์ ไม่ใช่ WIFI_CHANNEL แล้ว
// มอเตอร์ไม่สะดุด: งานคุม + พัลส์อยู่ core 1 ส่วนตรงนี้อยู่ core 0
constexpr uint32_t HOP_AFTER_MS = 5000;
constexpr uint32_t HOP_DWELL_MS = 350;

uint8_t  b2Mac[6] = {0};
bool     havePeer = false, paired = false;
uint32_t lastHelloMs = 0;
uint8_t  wifiChan = WIFI_CHANNEL;

void setWifiChannel(uint8_t ch) {
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);
  wifiChan = ch;
}
uint32_t cmdSession = 0, lastCmdSeq = 0;
uint32_t telemSeq = 0;
bool       resultPending = false;
TestResult pendingResult;

void onEspNowRecv(ESPNOW_RECV_ARGS) {            // ทำงานใน Wi-Fi task → โยนเข้าคิวแล้วจบ
  if (len < (int)sizeof(PktHeader) || len > 250) return;
  RxPkt p; memcpy(p.mac, ESPNOW_SRC_MAC, 6); p.len = len; memcpy(p.data, data, len);
  xQueueSend(rxQueue, &p, 0);
}

bool sendPkt(uint8_t topic, const void* payload, size_t len, uint32_t seq) {
  if (!paired) return false;
  uint8_t buf[250];
  PktHeader h = {PROTO_MAGIC, PROTO_VER, topic, mySession, seq};
  memcpy(buf, &h, sizeof(h));
  memcpy(buf + sizeof(h), payload, len);
  return esp_now_send(b2Mac, buf, sizeof(h) + len) == ESP_OK;
}

void setPeer(const uint8_t* mac) {
  if (havePeer && memcmp(mac, b2Mac, 6) != 0 && esp_now_is_peer_exist(b2Mac)) esp_now_del_peer(b2Mac);
  havePeer = true;
  esp_now_peer_info_t pi; memset(&pi, 0, sizeof(pi));
  memcpy(pi.peer_addr, mac, 6);
  pi.channel = 0;                 // = ช่องปัจจุบัน (WIFI_CHANNEL)
  pi.ifidx = WIFI_IF_STA;
  pi.encrypt = false;
  if (!esp_now_is_peer_exist(mac)) esp_now_add_peer(&pi);
  memcpy(b2Mac, mac, 6);
  paired = true;
}

void handleRx(const RxPkt& p) {
  PktHeader h; memcpy(&h, p.data, sizeof(h));
  if (h.magic != PROTO_MAGIC || h.ver != PROTO_VER) return;
  const uint8_t* pl = p.data + sizeof(h);
  int plen = p.len - (int)sizeof(h);

  if (h.topic == TOPIC_HELLO) {
    if (plen < (int)sizeof(HelloPayload)) return;
    lastHelloMs = millis();
    if (!paired || memcmp(p.mac, b2Mac, 6) != 0) {
      setPeer(p.mac);
      logMsg(0, "จับคู่ Board2 แล้ว %02X:%02X:%02X:%02X:%02X:%02X ช่อง %u MPU=0x%02X",
             p.mac[0], p.mac[1], p.mac[2], p.mac[3], p.mac[4], p.mac[5], wifiChan, mpuWho);
    }
    HelloPayload hp; memcpy(&hp, pl, sizeof(hp));
    if (resultPending && hp.resultAckSession == mySession && hp.resultAckRunId == pendingResult.runId)
      resultPending = false;
    return;
  }

  if (h.topic >= 0x10 && h.topic <= 0x1F) {           // คำสั่ง
    if (!paired || memcmp(p.mac, b2Mac, 6) != 0) return;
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

// ไฟสถานะ: ติดค้าง = ได้ยิน Board2 อยู่ (ต่อสำเร็จ), กะพริบ 1 ครั้ง/วิ = กำลังหา Board2
void updateLed() {
  static int last = -1;
  int on = paired ? 1 : ((millis() % 1000) < 500 ? 1 : 0);
  if (on != last) { last = on; digitalWrite(PIN_LED, (on != 0) == LED_ACTIVE_HIGH ? HIGH : LOW); }
}

void commTask(void*) {
  RxPkt rx; Telemetry tm; LogPayload lg; TestResult res;
  uint32_t lastResultSend = 0; int resultTries = 0;
  for (;;) {
    updateLed();
    while (xQueueReceive(rxQueue, &rx, 0) == pdTRUE) handleRx(rx);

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

    if (paired && millis() - lastHelloMs > 2000) {
      paired = false;                     // ไม่ลบ peer — ถ้า HELLO กลับมาก็คุยต่อได้ทันที
      Serial.println("[B1] ขาดการติดต่อกับ Board2 (การทดลองยังเดินต่อได้) อีก 3 วิจะไล่หาช่องใหม่");
    }
    static uint32_t lastHop = 0;
    if (!paired && millis() - lastHelloMs > HOP_AFTER_MS && millis() - lastHop >= HOP_DWELL_MS) {
      lastHop = millis();
      setWifiChannel(wifiChan % 13 + 1);  // peer ตั้ง channel = 0 (= ช่องปัจจุบัน) จึงย้ายตามไปเอง
    }
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}

// =====================================================================
void setup() {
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

  rxQueue     = xQueueCreate(16, sizeof(RxPkt));
  cmdQueue    = xQueueCreate(8,  sizeof(CmdMsg));
  telemQueue  = xQueueCreate(16, sizeof(Telemetry));
  logQueue    = xQueueCreate(12, sizeof(LogPayload));
  resultQueue = xQueueCreate(2,  sizeof(TestResult));
  mySession   = esp_random();

  i2cBegin();
  mpuOk = mpuInit(true);
  Serial.printf("MPU6050: %s (WHO_AM_I=0x%02X)\n", mpuOk ? "OK" : "ไม่เจอ!", mpuWho);

  // ---- Wi-Fi แบบ STA เฉย ๆ ไม่ต่อ AP ไหน ใช้แค่ ESP-NOW ----
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  WiFi.setSleep(false);
  esp_wifi_set_ps(WIFI_PS_NONE);                 // ปิดประหยัดไฟ = latency ต่ำ ไม่หลุด
  setWifiChannel(WIFI_CHANNEL);                  // เริ่มที่ช่องนี้ ถ้า 5 วิไม่เจอ Board2 จะไล่หาช่องเอง
  Serial.printf("MAC (STA): %s  ช่อง %d\n", WiFi.macAddress().c_str(), WIFI_CHANNEL);
  if (esp_now_init() != ESP_OK) { Serial.println("ESP-NOW init ล้มเหลว → รีบูต"); delay(1000); ESP.restart(); }
  esp_now_register_recv_cb(onEspNowRecv);

  dirInvert = cfg.dir_invert;
  startStepTimer();                               // timer ISR อยู่ core 1 (core เดียวกับ setup)
  if (mpuOk) startCalib(5);                       // คาลิเบรตตอนบูต (ลองได้ 5 รอบ)

  xTaskCreatePinnedToCore(controlTask, "control", 6144, nullptr, 10, nullptr, 1);
  xTaskCreatePinnedToCore(commTask,    "comm",    6144, nullptr, 3,  nullptr, 0);
}

void loop() {
  if (MOTOR_TEST) { motorTestLoop(); return; }
  vTaskDelay(pdMS_TO_TICKS(1000));   // งานทั้งหมดอยู่ใน task แล้ว
}
