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
