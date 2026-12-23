// =====================================================================
//  protocol.h  —  "ภาษากลาง" ที่ Board1 กับ Board2 ใช้คุยกันผ่าน Wi-Fi (UDP)
//  !!! ไฟล์นี้ต้องเหมือนกันเป๊ะทั้ง 2 โฟลเดอร์ (Board1 / Board2) !!!
//  แก้ที่ไหน ให้ก๊อปไปทับอีกที่ด้วยทุกครั้ง (หรือรัน python tools/sync_protocol.py)
// =====================================================================
#pragma once
#include <stdint.h>
#include <stddef.h>
#include "esp_idf_version.h"
#if ESP_IDF_VERSION_MAJOR >= 5
  #include "esp_random.h"
#endif

#define PROTO_MAGIC   0x47A7   // เลขประจำกลุ่ม กันไปชนกับแพ็กเก็ตของกลุ่มอื่นในวงเน็ตเดียวกัน
#define PROTO_VER     12       // v12: หักล้างแบบเร็วอย่างเดียว (ตัดแบบนุ่มออก) + ปุ่ม ⚡ หาความเร่งสูงสุดที่ไม่หลุดสเต็ปด้วย (NetInfo.spdAcc)
                               // (v11: หักล้างนุ่ม + ส่งมุมแกว่งขวางราง (แกน Y) มาโชว์, v10: เปลี่ยนก้อน/เชือกได้ทุกชุด: เช็กคาบ + ทิศ MPU เองก่อนวิ่ง, ตัวประมาณมุมปรับตามคาบลูกตุ้ม,
                               //  v9: แกว่งได้ถึง 80° + รวมไจโร 3 แกน + หา rpm สูงสุดเอง, v8: สั่งแกว่งได้มุมตรงกับที่ตั้ง + หา L / % ที่ MPU เห็น เอง, v7: เริ่มวิ่งได้ทันทีแม้ลูกตุ้มแกว่งอยู่, v6: วิ่งไป-กลับจนสุดราง, v5: สั่งให้แกว่ง/หยุดแกว่ง, v4: Wi-Fi + UDP)

// ---------------------------------------------------------------------
//  วง Wi-Fi ที่ 2 บอร์ดใช้ร่วมกัน  ← ตั้งตรงนี้ที่เดียว (แล้วก๊อปไฟล์นี้ไปทับอีกบอร์ด)
//
//  1) วงเราเตอร์ (NET_SSID ไม่ว่าง): ทั้ง 2 บอร์ด + มือถือ/คอม ต่อ Wi-Fi ตัวเดียวกัน
//     → Board1 หา IP ของ Board2 เอง → เปิดเว็บที่ IP ของ Board2 (ดูใน Serial Monitor)
//       หรือ http://gantry.local
//     ใช้ฮอตสปอตมือถือแทนเราเตอร์ก็ได้ · Wi-Fi ต้องเป็น 2.4 GHz
//     Wi-Fi มหาลัยที่ต้องล็อกอินผ่านหน้าเว็บ หรือกันเครื่องคุยกันเอง (client isolation) ใช้ไม่ได้
//  2) เว้น NET_SSID ว่าง หรือ Board2 เข้าเราเตอร์ไม่ได้เกิน 20 วิ (ชั่วคราว เราเตอร์กลับมาแล้วย้ายกลับเอง ดู netlink.h)
//     → Board2 ปล่อย Wi-Fi เอง (GantryLab) แล้ว Board1 เข้ามาต่อ → เปิด http://192.168.4.1
// ---------------------------------------------------------------------
#define NET_SSID      ""  // ใส่ชื่อ/รหัส Wi-Fi ของคุณเอง (ตัดออกก่อนอัป GitHub)             // ชื่อ Wi-Fi เราเตอร์ เช่น "MyHome_2.4G"
#define NET_PASS      ""  // ใส่ชื่อ/รหัส Wi-Fi ของคุณเอง (ตัดออกก่อนอัป GitHub)             // รหัส Wi-Fi เราเตอร์
#define AP_SSID       "GantryLab"    // Wi-Fi สำรองที่ Board2 ปล่อยเอง
#define AP_PASS       "gantry1234"   // อย่างน้อย 8 ตัว
#define AP_CHANNEL    6
#define NET_UDP_PORT  4210           // พอร์ตที่ 2 บอร์ดส่งข้อมูลหากัน
#define B2_HOSTNAME   "gantry"       // → http://gantry.local
#define B1_HOSTNAME   "gantry-b1"

enum NetMode : uint8_t { NET_ROUTER = 0, NET_HOTSPOT = 1 };

// สาเหตุที่บอร์ดบูต (ค่าจาก esp_reset_reason()) → ข้อความสั้น ๆ ไว้โชว์ในเว็บ/log
static inline const char* resetReasonText(uint8_t r) {
  switch (r) {
    case 1:  return "ไฟเข้าใหม่ (ไฟดับ/สายหลวม/ขา EN)";
    case 2:  return "ขา reset ภายนอก";
    case 3:  return "โปรแกรมสั่งรีบูต";
    case 4:  return "โปรแกรมแครช (panic)";
    case 5: case 6: case 7: return "watchdog (โปรแกรมค้าง)";
    case 8:  return "ตื่นจาก deep sleep";
    case 9:  return "ไฟตก (brownout)";
    default: return "ไม่ทราบ";
  }
}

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
  TOPIC_CMD_SWING   = 0x18,  // gantry/cmd/swing  : สั่งให้แกว่ง — เขย่ารถไปมาตามจังหวะลูกตุ้มจนแกว่งได้มุมที่ตั้ง
  TOPIC_CMD_SPDTEST = 0x19,  // gantry/cmd/spdtest: (v9) หา rpm สูงสุดที่มอเตอร์ไม่หลุดสเต็ป แล้วตั้งเพดานให้เอง (ต้องมี Limit switch)

  // ----- Board1 ➜ Board2 -----
  TOPIC_TELEMETRY   = 0x80,  // gantry/telemetry  : ข้อมูลสด 50 ครั้ง/วิ (มุม, ตำแหน่ง, ความเร็ว ...)
  TOPIC_RESULT      = 0x81,  // gantry/result     : สรุปผลเมื่อจบการทดลอง (ส่งซ้ำจนกว่าจะได้ ACK)
  TOPIC_LOG         = 0x82,  // gantry/log        : ข้อความแจ้งเตือน/error ภาษาคน
  TOPIC_NETINFO     = 0x83,  // gantry/netinfo    : IP/สัญญาณ/สาเหตุบูตของ Board1 ทุก 1 วิ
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
  ST_SWING,           // กำลังสั่งให้แกว่ง (ไปกลางราง แล้วเขย่ารถตามคาบแกว่ง)
  ST_SPDTEST,         // (v9) กำลังหา rpm สูงสุดที่ไม่หลุดสเต็ป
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
//  1 แพ็กเก็ต UDP = PktHeader + ข้อมูล 1 ก้อน (คุมไว้ไม่เกิน 250 ไบต์)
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
// IP ของ Board2 ไม่ต้องใส่ในแพ็กเก็ต: Board1 อ่านจาก "IP ผู้ส่ง" ของ HELLO แล้วตอบกลับไปที่ IP นั้น

// TOPIC_CMD_JOG / TOPIC_CMD_GOTO
struct __attribute__((packed)) MovePayload {
  float value_mm;     // jog: ระยะ ±mm, goto: ตำแหน่ง mm
  float speed_mms;    // ความเร็วสูงสุด mm/s
};

// บิตใน RunParams.opts / TestResult.opts
#define RUN_OPT_RETURN  0x01   // (เลิกใช้ตั้งแต่ v6 เหลือไว้อ่านผลเก่า) กลับหัวรางก่อนเริ่ม
#define RUN_OPT_TO_END  0x02   // (เลิกใช้ตั้งแต่ v6 เหลือไว้อ่านผลเก่า) วิ่งทางเดียวไปท้ายราง
#define RUN_OPT_DAMP    0x04   // หยุดแกว่งอยู่กับที่: ลูกตุ้มแกว่งอยู่แล้ว รถไม่ต้องวิ่งไปไหน
                               //   เปิดชดเชย = รถขยับดูดการแกว่ง · ปิดชดเชย = รถจอดนิ่ง ปล่อยหยุดเอง
#define RUN_OPT_SHUTTLE 0x08   // วิ่งไป-กลับจนสุดราง trips รอบ (การทดลองหลักตั้งแต่ v6)
#define RUN_OPT_SYNC    0x10   // เข้าจังหวะ: ปรับ v + เวลาจอด ให้ลงคาบแกว่งพอดี
                               //   → ปิดระบบ: แรงกระตุกตอนออกตัว/เบรกทุกครั้งเสริมกัน แกว่งชัด (เคสแย่สุด)
                               //   → เปิดระบบใช้ v/เวลาจอดเดียวกัน (เทียบกันได้ตรง ๆ)
#define RUN_OPT_WAIT    0x20   // (v7) รอลูกตุ้มนิ่งที่หัวรางก่อนออกตัว แบบ v6 · ไม่ติ๊ก = ออกตัวทันที แกว่งอยู่ก็ได้
#define RUN_OPT_SWUNG   0x40   // (v7, Board1 ใส่ในผลเอง) ตอนออกตัวลูกตุ้มแกว่งอยู่ ≥ SWING_GO (ดู startAmp_deg)

// TOPIC_CMD_RUN
struct __attribute__((packed)) RunParams {
  uint8_t  mode;        // RunMode
  uint8_t  opts;        // RUN_OPT_*
  uint16_t mass_g;      // มวลลูกตุ้ม (เก็บไว้ลงผล)
  uint16_t rope_mm;     // ความยาวเชือก (ใช้คำนวณ gain + คาบแกว่ง + ลงผล)
  uint16_t trial;       // ครั้งที่ (ผู้ใช้ตั้ง)
  float dist_mm;        // (Board1 คำนวณเอง = ระยะ 1 เที่ยว)
  float vmax_mms;       // ความเร็วสูงสุดของโปรไฟล์
  float amax_mms2;      // ความเร่งของโปรไฟล์ (ปิดระบบใช้ตรง ๆ)
  float thr_deg;        // เกณฑ์ "นิ่ง": แอมพลิจูดการแกว่ง < กี่องศา
  float hold_s;         // ต้องนิ่งต่อเนื่องกี่วินาที
  float timeout_s;      // รอนิ่งนานสุดกี่วินาที (นับจากรถจอดครั้งสุดท้าย)
  // ---- เพิ่มใน v6 ----
  float   dwell_s;      // จอดที่ปลายรางกี่วินาที ก่อนวิ่งกลับ
  uint8_t trips;        // วิ่งไป-กลับกี่รอบ (1 รอบ = ไปท้ายราง + กลับหัวราง)
};

// TOPIC_CMD_SWING
struct __attribute__((packed)) SwingParams {
  float    amp_deg;     // อยากให้แกว่งกี่องศา (มุมจริง · เกิน CtrlConfig.swing_max_deg → ใช้เพดาน + เตือน)
  uint16_t rope_mm;     // ความยาวเชือก (ใช้หาคาบแกว่ง = จังหวะเขย่า)
  uint16_t mass_g;      // (v10) มวลลูกตุ้ม: ก้อนเบาแกว่งเร็วกว่า เพราะลวดแข็งช่วยดึงกลับ
};

// บิตใน CtrlConfig.opts
#define CFG_OPT_LIMITS  0x01   // ติด Limit switch แล้ว → เปิดใช้ HOME/END
#define CFG_OPT_AUTOID  0x02   // (v10) วัดเอง: คาบ + ความยาว + ทิศ MPU ของก้อน/เชือกที่แขวนอยู่ (ไม่ใช้ com_offset_mm / theta_scale / gyro_axis)
#define CFG_OPT_SHARP   0x04   // (v11 เท่านั้น) เลือกหักล้างแบบเร็ว · v12 เลิกใช้: หักล้างแบบเร็วเสมอ (บิตนี้ว่าง Board2 ล้างทิ้ง)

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
  uint8_t gyro_axis;    // 0 = X, 1 = Y, 2 = Z  (แกนที่ลูกตุ้มหมุนรอบ)  3 = GYRO_AXIS_AUTO รวม 3 แกนตามทิศใน axis_v
  uint8_t gyro_invert;  // 1 = กลับเครื่องหมายมุม
  uint8_t dir_invert;   // 1 = กลับทิศมอเตอร์
  uint8_t opts;         // CFG_OPT_*  (ตำแหน่งเดิมของ _pad ใน v2 → ค่าตั้งเก่าอ่านต่อได้)
  // ---- เพิ่มใน v3 (ต่อท้าย) ----
  uint16_t pulses_per_rev;  // พัลส์ต่อ 1 รอบมอเตอร์ ตาม DIP SW1-3 ของ TB6600 (200/400/800/1600/...)
  uint16_t max_rpm;         // รอบมอเตอร์สูงสุดที่ยอมให้ (เกินนี้ NEMA23 แรงบิดตก → หลุดสเต็ป)
  float    end_margin_mm;   // วิ่งไปท้ายราง: หยุดก่อนขอบสูงสุดกี่ mm (เผื่อ closed-loop เลยเป้า)
  // ---- เพิ่มใน v8 (ต่อท้าย) ----
  float    theta_scale;     // MPU เห็นกี่เท่าของมุมจริง (1 = ครบ, 0.73 = เห็น 73%) → มุมที่ใช้ทุกที่ = ไจโร ÷ ค่านี้
  float    swing_max_deg;   // เพดาน "สั่งให้แกว่ง" (มุมจริง °) กันลูกตุ้มชนเสา
  // ---- เพิ่มใน v9 (ต่อท้าย) ----
  int16_t  axis_v[3];       // ทิศของแกนแกว่งมองจากตัว MPU (เวกเตอร์ยาว 1 × 10000) Board1 หาเองตอนสั่งแกว่ง
                            //   ใช้เมื่อ gyro_axis = GYRO_AXIS_AUTO · MPU ติดเอียงแค่ไหนก็เห็นการแกว่งครบ ไม่ต้องติดให้ตรงเป๊ะ
};
#define GYRO_AXIS_AUTO      3
#define SWING_HARD_MAX_DEG  80.0f // เพดานสูงสุดที่ตั้งได้ (ใกล้ 90° เชือกหย่อนตอนสุดช่วงแกว่ง ลูกตุ้มจะกระตุก)
#define CTRL_CONFIG_V2_SIZE 40   // ขนาด CtrlConfig เวอร์ชันเก่า (ใช้ย้ายค่าตั้งเดิม)
#define CTRL_CONFIG_V3_SIZE 48   // ขนาดของ v3–v7
#define CTRL_CONFIG_V8_SIZE 56   // ขนาดของ v8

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
  uint8_t  leg;         // วิ่งไป-กลับ: เที่ยวที่ (1..) +0x80 = กำลังจอดที่ปลายราง +0x40 = เที่ยวนี้วิ่งไปหัวราง
                        //             0 = ไม่ได้วิ่งไป-กลับ
                        // ตอน ST_SWING ใช้ช่องนี้บอกขั้น (SWING_STEP_*) · ตอน ST_SPDTEST = rpm ที่กำลังลอง ÷ 10
  float    thetaY_deg;  // (v11) มุมแกว่งขวางราง (แกน Y) — รถวิ่งแกน X อย่างเดียว คุมส่วนนี้ไม่ได้ ส่งมาให้เห็นเฉย ๆ
  float    ampY_deg;    // (v11) แอมพลิจูดแกว่งขวางราง
};
#define SWING_STEP_CENTER 1   // (v8) กำลังไปกลางราง
#define SWING_STEP_PUMP   2   //      กำลังเขย่าให้ถึงมุมที่ตั้ง
#define SWING_STEP_HOLD   3   //      ถึงแล้ว เลี้ยงมุมไว้ รอกดเริ่ม
#define SWING_STEP_CHECK  4   // (v10) กำลังเช็กลูกตุ้มก่อนทดลอง (เขย่าเบา ๆ แล้วทำให้นิ่ง)
#define LEG_PARKED 0x80
#define LEG_TO_A   0x40   // (v7) เริ่มจากกลางรางได้ → เที่ยวแรกอาจวิ่งไปหัวราง ดูเลขคู่/คี่อย่างเดียวไม่พอ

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
  uint8_t  opts;             // RUN_OPT_* ของรอบนี้ (SHUTTLE = วิ่งไป-กลับ, DAMP = หยุดแกว่งอยู่กับที่)
  uint8_t  trips;            // วิ่งไป-กลับกี่รอบ (0 = ผลเก่าแบบวิ่งทางเดียว / หยุดแกว่ง)  ← ช่อง _pad เดิม ขนาดเท่าเดิม
  float dist_mm, vmax_mms, amax_mms2;   // ไป-กลับ: ระยะ 1 เที่ยว, v ที่ใช้จริง, a
  float profile_s;           // เวลาที่รถวิ่ง (ไป-กลับ: ตั้งแต่ออกตัวเที่ยวแรก จนจอดเที่ยวสุดท้าย รวมเวลาจอดกลางทาง)
  float maxSwingMove_deg;    // มุมแกว่งสูงสุด "ขณะวิ่ง" (หยุดแกว่ง: = แอมพลิจูดตอนเริ่ม)
  float maxSwingAfter_deg;   // มุมแกว่งสูงสุด "หลังจอดครั้งสุดท้าย"
  float settle_s;            // เวลาเข้าสู่สมดุล นับจากจอดครั้งสุดท้าย (s)  (-1 = ไม่มีค่า)
  float total_s;             // เวลารวม = เวลาวิ่ง + เวลารอนิ่ง (s)
  float finalErr_mm;         // ตำแหน่งสุดท้ายคลาดจากเป้า
  float overshoot_mm;        // รถเลยเป้าไปมากสุด
  float thr_deg;             // เกณฑ์นิ่งที่ใช้
  float maxAccel_mms2;       // ความเร่งสูงสุดที่ใช้จริง
  // ---- เพิ่มใน v7 (ต่อท้าย: Board2 แปลงผลเก่า 64 ไบต์ให้เอง) ----
  float startAmp_deg;        // แอมพลิจูดการแกว่งตอนออกตัว (เริ่มทั้งที่แกว่งอยู่ = มุมนั้น)
  float stillAt_s;           // "หยุดแกว่งที่วินาทีเท่าไร" นับจากออกตัว = ครั้งสุดท้ายที่แกว่ง ≥ เกณฑ์นิ่ง
                             //   (ไม่เคยเกินเลย = 0, หมดเวลา = ค่าประมาณ, -1 = ไม่มีค่า)
};

// TOPIC_LOG
struct __attribute__((packed)) LogPayload {
  uint8_t level;     // 0 info, 1 warn, 2 error
  char    text[119];
};

// TOPIC_NETINFO (Board1 ➜ Board2 ทุก 1 วิ) — ไว้ "เช็ก IP กันระหว่างบอร์ด" และดูว่า Board1 รีเซ็ตเพราะอะไร
struct __attribute__((packed)) NetInfo {
  uint32_t ip;           // IP ของ Board1 เอง
  uint32_t peerIp;       // IP ของ Board2 ที่ Board1 กำลังส่งหา (ต้องตรงกับ IP จริงของ Board2)
  uint32_t uptime_s;     // Board1 เปิดมากี่วิแล้ว
  int8_t   rssi;         // ความแรง Wi-Fi ที่ Board1 รับได้ (dBm) ยิ่งใกล้ 0 ยิ่งดี
  uint8_t  netMode;      // NetMode ที่ Board1 ต่ออยู่
  uint8_t  resetReason;  // esp_reset_reason() ตอนบูตล่าสุด → resetReasonText()
  uint8_t  wifiDrops;    // หลุด Wi-Fi กี่ครั้งตั้งแต่บูต
  // ---- เพิ่มใน v8: ค่าที่ Board1 วัดได้เองตอนสั่งแกว่ง → Board2 บันทึกลงค่าตั้ง ----
  uint16_t idSeq;        // เพิ่มทีละ 1 ทุกครั้งที่ปรับค่า (0 = ยังไม่เคยวัดตั้งแต่บูต)
  uint16_t idRope_mm;    // ความยาวเชือกที่เว็บเลือกไว้ตอนนั้น
  float    idL_mm;       // คาบที่วัดได้ คิดกลับเป็นความยาวลูกตุ้มธรรมดา (mm) : คาบ = 2π√(L/g)
  float    idScale;      // MPU เห็นกี่เท่าของมุมจริง
  // ---- เพิ่มใน v9 ----
  int16_t  idAxis[3];    // ทิศแกนแกว่งที่หาได้ (ความหมายเดียวกับ CtrlConfig.axis_v)
  uint16_t spdSeq;       // เพิ่มทีละ 1 ทุกครั้งที่ทดสอบความเร็วเสร็จ (0 = ยังไม่เคยตั้งแต่บูต)
  uint16_t spdOk;        // rpm สูงสุดที่ลองแล้วไม่หลุดสเต็ป (0 = หลุดตั้งแต่ระดับแรก)
  uint16_t spdSet;       // rpm ที่ตั้งเป็นเพดานให้ (เผื่อไว้แล้ว)  0 = ไม่ได้เปลี่ยน
  // ---- เพิ่มใน v10 ----
  uint16_t idMass_g;     // วัดไว้กับก้อนไหน
  float    idLen_mm;     // ความยาวจริงถึงจุดศูนย์กลางมวล (ยาวกว่า idL_mm เพราะลวดแข็งทำให้แกว่งเร็วขึ้น)
  // ---- เพิ่มใน v12 ----
  uint16_t spdAcc;       // ความเร่งที่ตั้งเป็น "a สูงสุดรวม" ให้ (mm/s² เผื่อไว้แล้ว) จากปุ่ม ⚡  0 = ไม่ได้เปลี่ยน
};

static_assert(sizeof(PktHeader) + sizeof(NetInfo)    <= 250, "NetInfo too big");
static_assert(sizeof(PktHeader) + sizeof(Telemetry)  <= 250, "Telemetry too big");
static_assert(sizeof(PktHeader) + sizeof(TestResult) <= 250, "Result too big");
static_assert(sizeof(TestResult) == 72, "TestResult เปลี่ยนขนาด → ผลเก่าใน results.bin อ่านไม่ได้ (ต้อง bump REC_VER + แปลงผลเก่าใน Board2)");
#define TEST_RESULT_V6_SIZE 64   // ขนาดเดิม (v4–v6) ไว้ให้ Board2 อ่านผลเก่าแล้วแปลง
static_assert(sizeof(PktHeader) + sizeof(RunParams)  <= 250, "RunParams too big");
static_assert(sizeof(RunParams) <= 64 && sizeof(SwingParams) <= 64, "command payload > 64 bytes (CmdMsg.data)");
static_assert(sizeof(PktHeader) + sizeof(CtrlConfig) <= 250, "Config too big");
static_assert(sizeof(PktHeader) + sizeof(LogPayload) <= 250, "Log too big");
static_assert(offsetof(CtrlConfig, pulses_per_rev) == CTRL_CONFIG_V2_SIZE, "CtrlConfig v2 layout changed");
static_assert(offsetof(CtrlConfig, theta_scale) == CTRL_CONFIG_V3_SIZE, "CtrlConfig v3 layout changed");
static_assert(offsetof(CtrlConfig, axis_v) == CTRL_CONFIG_V8_SIZE, "CtrlConfig v8 layout changed");
static_assert(sizeof(CtrlConfig) <= 64, "CtrlConfig > 64 bytes (CmdMsg.data)");
