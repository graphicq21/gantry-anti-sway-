// =====================================================================
//  protocol.h  —  "ภาษากลาง" ที่ Board1 กับ Board2 ใช้คุยกันผ่าน ESP-NOW
//  !!! ไฟล์นี้ต้องเหมือนกันเป๊ะทั้ง 2 โฟลเดอร์ (Board1 / Board2) !!!
//  แก้ที่ไหน ให้ก๊อปไปทับอีกที่ด้วยทุกครั้ง
// =====================================================================
#pragma once
#include <stdint.h>
#include <stddef.h>
#include "esp_idf_version.h"

// ESP-NOW callback เปลี่ยนรูปแบบตั้งแต่ ESP32 core 3.x (IDF5) → ใช้ macro ให้คอมไพล์ได้ทั้ง 2.x / 3.x
#if ESP_IDF_VERSION_MAJOR >= 5
  #include "esp_random.h"
  #define ESPNOW_RECV_ARGS const esp_now_recv_info_t *espnowInfo, const uint8_t *data, int len
  #define ESPNOW_SRC_MAC   (espnowInfo->src_addr)
  #define ESPNOW_RSSI      (espnowInfo->rx_ctrl ? (int)espnowInfo->rx_ctrl->rssi : 0)
#else
  #define ESPNOW_RECV_ARGS const uint8_t *espnowMac, const uint8_t *data, int len
  #define ESPNOW_SRC_MAC   (espnowMac)
  #define ESPNOW_RSSI      (0)
#endif

#define PROTO_MAGIC   0x47A7   // เลขประจำกลุ่ม กันไปชนกับ ESP-NOW ของกลุ่มอื่นในแล็บ
#define PROTO_VER     3        // v3: เปิด/ปิด Limit switch ได้, จำกัดรอบมอเตอร์, Start = กลับหัวราง → วิ่งไปท้ายราง
#define WIFI_CHANNEL  6        // ช่องเริ่มต้นของ GantryLab (1, 6 หรือ 11) · ถ้า Board2 ต่อ Wi-Fi บ้าน ช่องจะย้ายตามเราเตอร์ แล้ว Board1 ไล่หาเอง

// ---------------------------------------------------------------------
//  TOPIC  = ประเภทข้อความ (คิดเหมือน topic ของ MQTT แต่เป็นตัวเลข 1 ไบต์)
// ---------------------------------------------------------------------
enum Topic : uint8_t {
  // ----- Board2 (เว็บ) ➜ Board1 (ตัวคุมมอเตอร์) -----
  TOPIC_HELLO       = 0x01,  // gantry/hello      : บีคอน+ฮาร์ตบีต 4 ครั้ง/วิ (broadcast) + ตอบรับผลการทดลอง
  TOPIC_CMD_STOP    = 0x10,  // gantry/cmd/stop   : หยุดฉุกเฉิน (ลัดคิว)
  TOPIC_CMD_JOG     = 0x11,  // gantry/cmd/jog    : ขยับไป ±mm จากจุดปัจจุบัน
  TOPIC_CMD_GOTO    = 0x12,  // gantry/cmd/goto   : ไปตำแหน่ง mm (เทียบกับจุดศูนย์)
  TOPIC_CMD_ZERO    = 0x13,  // gantry/cmd/zero   : ตั้งตำแหน่งปัจจุบัน = 0 mm
  TOPIC_CMD_CALIB   = 0x14,  // gantry/cmd/calib  : คาลิเบรตไจโร (ลูกตุ้มต้องนิ่ง)
  TOPIC_CMD_RUN     = 0x15,  // gantry/cmd/run    : เริ่มการทดลอง 1 ครั้ง
  TOPIC_CMD_CONFIG  = 0x16,  // gantry/cmd/config : ส่งค่าตั้งระบบ (steps/mm, gain, แกนไจโร ...)
  TOPIC_CMD_HOME    = 0x17,  // gantry/cmd/home   : Back to origin — วิ่งหาสวิตช์ HOME แล้วตั้งศูนย์อัตโนมัติ

  // ----- Board1 ➜ Board2 -----
  TOPIC_TELEMETRY   = 0x80,  // gantry/telemetry  : ข้อมูลสด 50 ครั้ง/วิ (มุม, ตำแหน่ง, ความเร็ว ...)
  TOPIC_RESULT      = 0x81,  // gantry/result     : สรุปผลเมื่อจบการทดลอง (ส่งซ้ำจนกว่าจะได้ ACK)
  TOPIC_LOG         = 0x82,  // gantry/log        : ข้อความแจ้งเตือน/error ภาษาคน
};

// โหมดการทดลอง (ตามสไลด์ "เปรียบเทียบผล 2 กรณี")
enum RunMode : uint8_t {
  MODE_OPEN   = 0,   // ปิดระบบชดเชย  : สั่งเคลื่อนที่ปกติ ไม่ชดเชย
  MODE_CLOSED = 1,   // เปิดระบบชดเชย : ใช้ feedback จาก MPU6050 ลดการแกว่ง
};

// สถานะของ Board1
enum B1State : uint8_t {
  ST_IDLE = 0,        // ว่าง
  ST_MOVE,            // กำลัง jog / goto
  ST_CALIB,           // กำลังคาลิเบรตไจโร
  ST_WAIT_STILL,      // รอลูกตุ้มนิ่งก่อนเริ่มทดลอง
  ST_RUN_MOVE,        // ทดลอง: ช่วงรถเคลื่อนที่ตามโปรไฟล์
  ST_RUN_SETTLE,      // ทดลอง: รถถึงเป้าแล้ว รอลูกตุ้มเข้าสู่สมดุล
  ST_STOPPING,        // กำลังเบรก
  ST_HOMING,          // กำลัง Back to origin
  ST_RUN_RETURN,      // ทดลอง: กำลังกลับหัวราง (โปรไฟล์ไม่ให้ลูกตุ้มแกว่ง) ก่อนเริ่มจริง
};

// สาเหตุที่จบการทดลอง
enum EndReason : uint8_t {
  END_OK = 0,          // นิ่งแล้ว จบปกติ
  END_TIMEOUT = 1,     // หมดเวลา (ยังไม่นิ่ง) → มีค่าประมาณจากการ decay
  END_USER_STOP = 2,   // ผู้ใช้กด STOP
  END_SOFT_LIMIT = 3,  // ชนขอบระยะที่ตั้งไว้
  END_SENSOR = 4,      // MPU6050 มีปัญหา
  END_NOT_STILL = 5,   // ลูกตุ้มไม่ยอมนิ่งก่อนเริ่ม
  END_LIMIT_SW = 6,    // ชนลิมิตสวิตช์ (HOME/END)
};

// บิตใน Telemetry.flags
#define FLAG_MPU_OK     0x01
#define FLAG_CALIBRATED 0x02
#define FLAG_ZERO_SET   0x04
#define FLAG_SOFTLIMIT  0x08
#define FLAG_WD_TRIP    0x10
#define FLAG_PAIRED     0x20
#define FLAG_LIM_HOME   0x40   // สวิตช์ HOME กำลังถูกกด
#define FLAG_LIM_END    0x80   // สวิตช์ END กำลังถูกกด

// บิตใน Telemetry.flags2
#define F2_HOMED        0x01   // Back to origin สำเร็จแล้ว
#define F2_LATCH_HOME   0x02   // เคยชน HOME ระหว่างวิ่ง → ต้อง Back to origin
#define F2_LATCH_END    0x04   // เคยชน END  ระหว่างวิ่ง → ต้อง Back to origin

// ---------------------------------------------------------------------
//  โครงสร้างแพ็กเก็ต (packed = ไม่มีช่องว่างแทรก ส่งเป็นไบต์ตรง ๆ ได้)
//  ESP-NOW ส่งได้สูงสุด 250 ไบต์/แพ็กเก็ต
// ---------------------------------------------------------------------
struct __attribute__((packed)) PktHeader {
  uint16_t magic;     // = PROTO_MAGIC
  uint8_t  ver;       // = PROTO_VER
  uint8_t  topic;     // Topic
  uint32_t session;   // สุ่มใหม่ทุกครั้งที่บอร์ดผู้ส่งบูต (รู้ว่าอีกฝั่งรีบูต)
  uint32_t seq;       // เลขลำดับ (คำสั่ง: ใช้ทำ ACK / กันคำสั่งซ้ำ)
};

// TOPIC_HELLO
struct __attribute__((packed)) HelloPayload {
  uint32_t resultAckSession;  // ACK ผลการทดลอง: session ของ Board1
  uint32_t resultAckRunId;    //                runId ล่าสุดที่ Board2 เก็บแล้ว
  uint8_t  webClients;        // จำนวนเครื่องที่ต่อ Wi-Fi อยู่ (โชว์เฉย ๆ)
};

// TOPIC_CMD_JOG / TOPIC_CMD_GOTO
struct __attribute__((packed)) MovePayload {
  float value_mm;     // jog: ระยะ ±mm, goto: ตำแหน่ง mm
  float speed_mms;    // ความเร็วสูงสุด mm/s
};

// บิตใน RunParams.opts
#define RUN_OPT_RETURN  0x01   // กลับหัวราง (0 mm) ให้เองก่อนเริ่ม
#define RUN_OPT_TO_END  0x02   // วิ่งไปสุดท้ายราง (เป้า = ขอบสูงสุด − ระยะเผื่อ) แทนการใช้ dist_mm

// TOPIC_CMD_RUN
struct __attribute__((packed)) RunParams {
  uint8_t  mode;        // RunMode
  uint8_t  opts;        // RUN_OPT_*
  uint16_t mass_g;      // มวลลูกตุ้ม (เก็บไว้ลงผล)
  uint16_t rope_mm;     // ความยาวเชือก (ใช้คำนวณ gain + ลงผล)
  uint16_t trial;       // ครั้งที่ (ผู้ใช้ตั้ง)
  float dist_mm;        // ระยะเคลื่อนที่ (+ ไปข้างหน้า / - ถอยหลัง)
  float vmax_mms;       // ความเร็วสูงสุดของโปรไฟล์
  float amax_mms2;      // ความเร่งของโปรไฟล์
  float thr_deg;        // เกณฑ์ "นิ่ง": แอมพลิจูดการแกว่ง < กี่องศา
  float hold_s;         // ต้องนิ่งต่อเนื่องกี่วินาที
  float timeout_s;      // ทดลองนานสุดกี่วินาที
};

// บิตใน CtrlConfig.opts
#define CFG_OPT_LIMITS  0x01   // ติด Limit switch แล้ว → เปิดใช้ HOME/END

// TOPIC_CMD_CONFIG
struct __attribute__((packed)) CtrlConfig {
  float steps_per_mm;   // พัลส์ต่อ 1 mm = พัลส์ต่อรอบ (DIP TB6600) ÷ ระยะเกลียวบอลสกรู (mm/รอบ)
  float soft_min_mm;    // หัวราง: ขอบระยะด้านลบ
  float soft_max_mm;    // ท้ายราง: ขอบระยะด้านบวก (ไกลสุดที่รถไปได้โดยไม่ชน)
  float com_offset_mm;  // ระยะจากปลายเชือกถึงจุดศูนย์กลางมวลลูกตุ้ม
  float zeta_swing;     // ζ1 ความหน่วงที่อยากได้ของการแกว่ง (0.3–0.9)
  float wc;             // ω2 ความ "แข็ง" ของการคุมตำแหน่งรถ (rad/s)
  float zeta_cart;      // ζ2 ความหน่วงของการคุมตำแหน่งรถ
  float a_limit_mms2;   // เพดานความเร่งรวม (กันมอเตอร์หลุดสเต็ป)
  float v_limit_mms;    // เพดานความเร็วรวม
  uint8_t gyro_axis;    // 0 = X, 1 = Y, 2 = Z  (แกนที่ลูกตุ้มหมุนรอบ)
  uint8_t gyro_invert;  // 1 = กลับเครื่องหมายมุม
  uint8_t dir_invert;   // 1 = กลับทิศมอเตอร์
  uint8_t opts;         // CFG_OPT_*  (ตำแหน่งเดิมของ _pad ใน v2 → ค่าตั้งเก่าอ่านต่อได้)
  // ---- เพิ่มใน v3 (ต่อท้าย) ----
  uint16_t pulses_per_rev;  // พัลส์ต่อ 1 รอบมอเตอร์ ตาม DIP SW1-3 ของ TB6600 (200/400/800/1600/...)
  uint16_t max_rpm;         // รอบมอเตอร์สูงสุดที่ยอมให้ (เกินนี้ NEMA23 แรงบิดตก → หลุดสเต็ป)
  float    end_margin_mm;   // วิ่งไปท้ายราง: หยุดก่อนขอบสูงสุดกี่ mm (เผื่อ closed-loop เลยเป้า)
};
#define CTRL_CONFIG_V2_SIZE 40   // ขนาด CtrlConfig เวอร์ชันเก่า (ใช้ย้ายค่าตั้งเดิม)

// TOPIC_TELEMETRY
struct __attribute__((packed)) Telemetry {
  uint32_t t_ms;        // millis() ของ Board1
  uint32_t cmdSession;  // session ของ Board2 ที่ ACK ให้
  uint32_t lastCmdSeq;  // ACK: เลขคำสั่งล่าสุดที่รับแล้ว
  uint32_t runId;       // การทดลองปัจจุบัน (0 = ไม่ได้ทดลอง)
  float    run_t;       // เวลาตั้งแต่เริ่มทดลอง (s)
  float    x_mm;        // ตำแหน่งรถ
  float    v_mms;       // ความเร็วรถ
  float    theta_deg;   // มุมแกว่ง
  float    omega_dps;   // ความเร็วเชิงมุม
  float    amp_deg;     // แอมพลิจูดการแกว่ง (envelope)
  float    a_mms2;      // ความเร่งที่สั่ง
  uint8_t  state;       // B1State
  uint8_t  mode;        // RunMode ของการทดลองปัจจุบัน
  uint8_t  flags;       // FLAG_*
  uint8_t  flags2;      // F2_*
  uint16_t i2cErr;      // นับ error ของ I2C
  uint16_t loopMaxUs;   // เวลาลูปควบคุมนานสุด (us) ไว้ดูว่าระบบไหวไหม
};

// TOPIC_RESULT
struct __attribute__((packed)) TestResult {
  uint32_t runId;
  uint8_t  mode;             // RunMode
  uint8_t  settled;          // 1 = นิ่งจริง, 2 = ประมาณจากการ decay, 0 = ไม่มีค่า
  uint8_t  endReason;        // EndReason
  uint8_t  softLimitHit;     // 1 = เคยแตะ soft limit
  uint16_t mass_g;
  uint16_t rope_mm;
  uint16_t trial;
  uint16_t _pad;
  float dist_mm, vmax_mms, amax_mms2;
  float profile_s;           // เวลาเคลื่อนที่ตามโปรไฟล์ (s)
  float maxSwingMove_deg;    // มุมแกว่งสูงสุด "ขณะเคลื่อนที่"
  float maxSwingAfter_deg;   // มุมแกว่งสูงสุด "หลังถึงเป้า"
  float settle_s;            // เวลาเข้าสู่สมดุล นับจากถึงเป้า (s)  (-1 = ไม่มีค่า)
  float total_s;             // เวลารวมตั้งแต่เริ่ม (s)
  float finalErr_mm;         // ตำแหน่งสุดท้ายคลาดจากเป้า
  float overshoot_mm;        // รถเลยเป้าไปมากสุด
  float thr_deg;             // เกณฑ์นิ่งที่ใช้
  float maxAccel_mms2;       // ความเร่งสูงสุดที่ใช้จริง
};

// TOPIC_LOG
struct __attribute__((packed)) LogPayload {
  uint8_t level;     // 0 info, 1 warn, 2 error
  char    text[119];
};

static_assert(sizeof(PktHeader) + sizeof(Telemetry)  <= 250, "Telemetry too big");
static_assert(sizeof(PktHeader) + sizeof(TestResult) <= 250, "Result too big");
static_assert(sizeof(PktHeader) + sizeof(RunParams)  <= 250, "RunParams too big");
static_assert(sizeof(PktHeader) + sizeof(CtrlConfig) <= 250, "Config too big");
static_assert(sizeof(PktHeader) + sizeof(LogPayload) <= 250, "Log too big");
static_assert(offsetof(CtrlConfig, pulses_per_rev) == CTRL_CONFIG_V2_SIZE, "CtrlConfig v2 layout changed");
