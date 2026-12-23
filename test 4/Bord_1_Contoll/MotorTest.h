// =====================================================================
//  MotorTest.h — โหมดทดสอบ "มอเตอร์ + Limit switch" แบบไม่มีอะไรมาเกี่ยว
//
//  เปิดใช้: ใน Bord_1_Contoll.ino ตั้ง  MOTOR_TEST = true  แล้วอัปโหลด
//    → บอร์ดจะไม่เปิด ESP-NOW / เว็บ / MPU / ลูปควบคุม คุยผ่าน Serial Monitor อย่างเดียว
//    → ถ้าโหมดนี้ยังไม่หมุน = ปัญหาฮาร์ดแวร์แน่นอน (ไฟเลี้ยง, สาย, DIP)
//    → ไฟ LED กะพริบเร็ว = อยู่ในโหมดทดสอบ, ติดค้าง = กำลังหมุน
//
//  วิธีใช้:
//    1. เลื่อนรถไปไว้ "กลางราง" ก่อน
//    2. เปิด Serial Monitor 115200 แล้วพิมพ์ (กด Enter):
//         f = หมุนไปหน้า 1 รอบ     b = หมุนถอยหลัง 1 รอบ
//         F = หมุนไปหน้า 5 รอบ     B = หมุนถอยหลัง 5 รอบ
//    3. กด Limit switch ด้วยมือ → จอขึ้นสถานะ HOME/END
//    4. เสร็จแล้วตั้ง MOTOR_TEST = false แล้วอัปโหลดใหม่ (กลับมาใช้เว็บได้)
//
//  ใช้ขา / LIMIT_WIRED_NO / LED_ACTIVE_HIGH ตัวเดียวกับใน Bord_1_Contoll.ino
// =====================================================================
#pragma once
#include <Arduino.h>

constexpr int MT_PULSES_PER_REV = 1600;  // ตาม DIP SW1-3 ของ TB6600 (SW2 ON อย่างเดียว = 1/8 step = 1600)
constexpr int MT_RPM            = 60;    // หมุนช้า ๆ 1 รอบ/วินาที (แรงบิดเยอะ ไม่หลุดสเต็ป)

bool mtHome() { return digitalRead(PIN_LIM_HOME) == (LIMIT_WIRED_NO ? LOW : HIGH); }
bool mtEnd()  { return digitalRead(PIN_LIM_END)  == (LIMIT_WIRED_NO ? LOW : HIGH); }
void mtLed(bool on) { digitalWrite(PIN_LED, on == LED_ACTIVE_HIGH ? HIGH : LOW); }

void mtPrintLimits() {
  Serial.printf("  Limit: HOME(ขา%d)=%s  END(ขา%d)=%s\n",
                PIN_LIM_HOME, mtHome() ? "กดอยู่" : "ปล่อย", PIN_LIM_END, mtEnd() ? "กดอยู่" : "ปล่อย");
}

void mtSpin(bool forward, int revs) {
  long pulses = (long)MT_PULSES_PER_REV * revs;
  uint32_t halfUs = 60000000UL / ((uint32_t)MT_RPM * MT_PULSES_PER_REV) / 2;
  bool h0 = mtHome(), e0 = mtEnd();
  Serial.printf("หมุน%s %d รอบ (%ld พัลส์, %d rpm)...\n", forward ? "ไปหน้า" : "ถอยหลัง", revs, pulses, MT_RPM);
  digitalWrite(PIN_DIR, forward ? HIGH : LOW);
  delayMicroseconds(100);                         // TB6600 ต้องการเวลาตั้ง DIR ก่อนพัลส์แรก
  mtLed(true);
  for (long i = 0; i < pulses; i++) {
    digitalWrite(PIN_PUL, HIGH); delayMicroseconds(halfUs);
    digitalWrite(PIN_PUL, LOW);  delayMicroseconds(halfUs);
    if ((i & 63) == 0) {
      if ((mtHome() && !h0) || (mtEnd() && !e0)) {   // สวิตช์เพิ่งโดนกดระหว่างหมุน → หยุดทันที
        Serial.printf("  ⛔ Limit switch ทำงาน → หยุดที่พัลส์ %ld\n", i);
        break;
      }
      if ((i & 1023) == 0) yield();
    }
  }
  mtLed(false);
  Serial.println("เสร็จ");
  mtPrintLimits();
}

// เรียกจาก setup() หลังตั้ง pinMode แล้ว
void motorTestSetup() {
  Serial.println();
  Serial.println("##################################################");
  Serial.println("  โหมดทดสอบมอเตอร์ (MOTOR_TEST = true)");
  Serial.println("  เว็บ/ESP-NOW ปิดอยู่ — ใช้เสร็จแล้วตั้งกลับเป็น false");
  Serial.println("  พิมพ์ f / b (1 รอบ) หรือ F / B (5 รอบ) แล้วกด Enter");
  Serial.println("##################################################");
  Serial.printf("ตั้งไว้ %d พัลส์/รอบ, %d rpm\n", MT_PULSES_PER_REV, MT_RPM);
  mtPrintLimits();
}

// เรียกจาก loop()
void motorTestLoop() {
  static bool lastH = false, lastE = false;
  bool h = mtHome(), e = mtEnd();
  if (h != lastH || e != lastE) { lastH = h; lastE = e; mtPrintLimits(); }   // โชว์ทุกครั้งที่สวิตช์เปลี่ยน

  if (Serial.available()) {
    char c = Serial.read();
    if      (c == 'f') mtSpin(true, 1);
    else if (c == 'b') mtSpin(false, 1);
    else if (c == 'F') mtSpin(true, 5);
    else if (c == 'B') mtSpin(false, 5);
  }
  mtLed((millis() % 200) < 100);                  // กะพริบเร็ว 5 ครั้ง/วิ = อยู่ในโหมดทดสอบ
  delay(5);
}
