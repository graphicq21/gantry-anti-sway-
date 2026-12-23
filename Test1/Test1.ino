
#include <Arduino.h>
#include <Wire.h>
#include <math.h>

// ========================================
// 1. PIN CONFIGURATION
// ========================================
#define STEP_PIN 18
#define DIR_PIN  19
#define SDA_PIN  32
#define SCL_PIN  33

uint8_t MPU_ADDR = 0x68;

// ========================================
// 2. MOTOR CONFIGURATION
// ========================================
const int PULSE_PER_REV = 800;
const float LEAD_MM = 5.0;

const float PULSE_PER_MM =
    PULSE_PER_REV / LEAD_MM;

const long MAX_POSITION = 800;

const float MAX_SPEED = 800.0;
const float MAX_ACCEL = 1600.0;

const int MOTOR_SIGN = 1;

// ========================================
// 3. SENSOR CONFIGURATION
// ========================================
const char SENSOR_AXIS = 'X';
const int ANGLE_SIGN = 1;

const float ALPHA = 0.98;
const int CAL_SAMPLES = 500;

const unsigned long SAMPLE_US = 10000;

// ========================================
// 4. CONTROL PARAMETERS
// ========================================
float Kp = 80.0;

const float DEADBAND = 1.0;
const float MAX_ANGLE = 30.0;

// ========================================
// 5. VARIABLES
// ========================================
float ax, ay, az;
float gx, gy, gz;

float projectedU, projectedV;

float rawAngle = 0;
float angle = 0;
float gyroRate = 0;

float angleOffset = 0;
float gyroOffset = 0;

float motorSpeed = 0;
float desiredSpeed = 0;

long position = 0;
long targetPosition = 0;

bool armed = false;
bool fault = false;
bool calibrated = false;

unsigned long lastSample = 0;
unsigned long lastStep = 0;
unsigned long lastPrint = 0;

// ========================================
// 6. I2C FUNCTIONS
// ========================================
bool checkDevice(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

bool writeRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

int16_t read16() {
  uint16_t hi = Wire.read();
  uint16_t lo = Wire.read();

  return (int16_t)((hi << 8) | lo);
}

float wrapAngle(float a) {
  while (a > 180.0) a -= 360.0;
  while (a < -180.0) a += 360.0;
  return a;
}

// ========================================
// 7. READ MPU6050
// ========================================
bool readMPU() {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);

  if (Wire.endTransmission(false) != 0)
    return false;

  if (Wire.requestFrom(
      MPU_ADDR, (uint8_t)14) != 14)
    return false;

  ax = read16() / 16384.0;
  ay = read16() / 16384.0;
  az = read16() / 16384.0;

  read16(); // Temperature

  // Gyroscope range: +/-500 deg/s
  gx = read16() / 65.5;
  gy = read16() / 65.5;
  gz = read16() / 65.5;

  if (SENSOR_AXIS == 'X') {
    projectedU = ay;
    projectedV = az;
    gyroRate = gx;
  }

  else if (SENSOR_AXIS == 'Y') {
    projectedU = az;
    projectedV = ax;
    gyroRate = gy;
  }

  else if (SENSOR_AXIS == 'Z') {
    projectedU = ax;
    projectedV = ay;
    gyroRate = gz;
  }

  else {
    return false;
  }

  if (hypotf(projectedU, projectedV) < 0.25)
    return false;

  rawAngle = atan2(
    projectedU, projectedV
  ) * RAD_TO_DEG;

  return true;
}

// ========================================
// 8. CALIBRATION
// ========================================
bool calibrateMPU() {

  calibrated = false;

  Serial.println("CALIBRATING MPU6050");
  Serial.println("Keep sensor still at zero");

  delay(3000);

  double sumU = 0;
  double sumV = 0;
  double sumGyro = 0;

  for (int i = 0; i < CAL_SAMPLES; i++) {

    if (!readMPU())
      return false;

    sumU += projectedU;
    sumV += projectedV;
    sumGyro += gyroRate;

    delay(10);
  }

  if (hypot(sumU, sumV) / CAL_SAMPLES < 0.35)
    return false;

  angleOffset = atan2(
    sumU, sumV
  ) * RAD_TO_DEG;

  gyroOffset = sumGyro / CAL_SAMPLES;

  angle = 0;
  gyroRate = 0;

  motorSpeed = 0;
  desiredSpeed = 0;

  calibrated = true;

  Serial.println("CALIBRATION COMPLETE");

  Serial.print("Angle Offset: ");
  Serial.println(angleOffset, 4);

  Serial.print("Gyro Offset: ");
  Serial.println(gyroOffset, 4);

  return true;
}

// ========================================
// 9. SAFETY STOP
// ========================================
void stopSystem(const char *reason) {

  armed = false;
  fault = true;

  motorSpeed = 0;
  desiredSpeed = 0;

  targetPosition = position;

  digitalWrite(STEP_PIN, LOW);

  Serial.print("STOP: ");
  Serial.println(reason);

  Serial.println("Check position before reset");
}

// ========================================
// 10. COMPLEMENTARY FILTER
// ========================================
bool updateAngle(float dt) {

  if (!readMPU())
    return false;

  float accAngle = ANGLE_SIGN *
      wrapAngle(rawAngle - angleOffset);

  gyroRate = ANGLE_SIGN *
      (gyroRate - gyroOffset);

  float predicted = angle + gyroRate * dt;

  angle = wrapAngle(
    predicted +
    (1.0 - ALPHA) *
    wrapAngle(accAngle - predicted)
  );

  return isfinite(angle);
}

// ========================================
// 11. TARGET POSITION CONTROL
// ========================================
void updateTarget() {

  if (!armed || fault)
    return;

  if (fabs(angle) > MAX_ANGLE) {
    stopSystem("ANGLE LIMIT");
    return;
  }

  if (fabs(gyroRate) > 480.0) {
    stopSystem("GYRO LIMIT");
    return;
  }

  if (fabs(angle) <= DEADBAND) {

    targetPosition = 0;

  } else {

    targetPosition = lround(Kp * angle);
  }

  targetPosition = constrain(
    targetPosition,
    -MAX_POSITION,
    MAX_POSITION
  );
}

// ========================================
// 12. ACCELERATION CONTROL
// ========================================
void updateMotorSpeed(float dt) {

  if (!armed || fault)
    return;

  long error = targetPosition - position;

  if (error == 0) {

    desiredSpeed = 0;

  } else {

    // Reduce speed near target position
    float brakingSpeed = sqrtf(
      2.0f * MAX_ACCEL * fabs((float)error)
    );

    float speed = fminf(
      MAX_SPEED, brakingSpeed
    );

    desiredSpeed = error > 0
                   ? speed : -speed;
  }

  // Decelerate to zero before reversing
  float requestedSpeed = desiredSpeed;

  if (motorSpeed * desiredSpeed < 0)
    requestedSpeed = 0;

  float maxChange = MAX_ACCEL * dt;

  float change =
      requestedSpeed - motorSpeed;

  change = constrain(
    change, -maxChange, maxChange
  );

  motorSpeed += change;

  if (fabs(motorSpeed) < 1.0)
    motorSpeed = 0;
}

// ========================================
// 13. STEPPER MOTOR CONTROL
// ========================================
void runMotor() {

  if (!armed || fault)
    return;

  float speed = fabs(motorSpeed);

  if (speed < 1.0)
    return;

  int direction = motorSpeed > 0 ? 1 : -1;

  long nextPosition = position + direction;

  // Software travel boundary
  if (labs(nextPosition) > MAX_POSITION) {

    motorSpeed = 0;
    desiredSpeed = 0;
    return;
  }

  unsigned long interval =
    (unsigned long)(1000000.0 / speed);

  unsigned long now = micros();

  if (now - lastStep < interval)
    return;

  digitalWrite(
    DIR_PIN,
    direction * MOTOR_SIGN > 0 ? HIGH : LOW
  );

  delayMicroseconds(20);

  digitalWrite(STEP_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(STEP_PIN, LOW);

  position = nextPosition;

  lastStep = micros();

  // Prevent further travel at boundary
  if ((position >= MAX_POSITION &&
       motorSpeed > 0) ||
      (position <= -MAX_POSITION &&
       motorSpeed < 0)) {

    motorSpeed = 0;
    desiredSpeed = 0;
  }
}

// ========================================
// 14. SERIAL COMMAND
// ========================================
void serialCommand() {

  while (Serial.available()) {

    char cmd = Serial.read();

    // X = STOP
    if (cmd == 'X' || cmd == 'x') {

      stopSystem("USER STOP");
    }

    // G = START
    else if (cmd == 'G' || cmd == 'g') {

      if (fault || armed || !calibrated)
        continue;

      if (fabs(angle) > DEADBAND ||
          fabs(gyroRate) > 3.0) {

        Serial.println("KEEP SENSOR AT ZERO");
        continue;
      }

      targetPosition = position;

      motorSpeed = 0;
      desiredSpeed = 0;

      lastStep = micros();

      armed = true;

      Serial.println("TRACKING START");
    }
  }
}

// ========================================
// 15. SERIAL DATA
// ========================================
void showData() {

  Serial.print("Setpoint:0.00");

  Serial.print("\tAngle:");
  Serial.print(angle, 2);

  Serial.print("\tGyro:");
  Serial.print(gyroRate, 2);

  Serial.print("\tTarget_mm:");
  Serial.print(
    targetPosition / PULSE_PER_MM, 2
  );

  Serial.print("\tPosition_mm:");
  Serial.print(
    position / PULSE_PER_MM, 2
  );

  Serial.print("\tSpeed:");
  Serial.print(motorSpeed, 1);

  Serial.print("\tRPM:");
  Serial.print(
    motorSpeed * 60.0 / PULSE_PER_REV, 1
  );

  Serial.print("\tRun:");
  Serial.println(armed ? 1 : 0);
}

// ========================================
// 16. SETUP
// ========================================
void setup() {

  Serial.begin(115200);

  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);

  digitalWrite(STEP_PIN, LOW);
  digitalWrite(DIR_PIN, LOW);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);
  Wire.setTimeOut(10);

  delay(1000);

  Serial.println("========================");
  Serial.println("ANTI-SWAY TEST V7.1");
  Serial.println("ANGLE + ACCEL CONTROL");
  Serial.println("========================");

  if (checkDevice(0x68)) {

    MPU_ADDR = 0x68;

  } else if (checkDevice(0x69)) {

    MPU_ADDR = 0x69;

  } else {

    stopSystem("MPU6050 NOT FOUND");
    return;
  }

  bool ok =
    writeRegister(0x6B, 0x01) &&
    writeRegister(0x1A, 0x03) &&
    writeRegister(0x19, 0x09) &&
    writeRegister(0x1B, 0x08) &&
    writeRegister(0x1C, 0x00);

  if (!ok) {

    stopSystem("MPU INIT ERROR");
    return;
  }

  delay(1000);

  if (!calibrateMPU()) {

    stopSystem("CALIBRATION ERROR");
    return;
  }

  position = 0;
  targetPosition = 0;

  Serial.println("========================");
  Serial.println("SYSTEM READY");
  Serial.println("G = START");
  Serial.println("X = STOP");
  Serial.println("========================");

  lastSample = micros();
  lastStep = micros();
}

// ========================================
// 17. MAIN LOOP
// ========================================
void loop() {

  serialCommand();

  if (fault) {
    delay(1);
    return;
  }

  unsigned long now = micros();

  if (now - lastSample >= SAMPLE_US) {

    float dt =
      (now - lastSample) / 1000000.0;

    lastSample = now;

    if (dt > 0.05) {

      stopSystem("CONTROL TIMEOUT");
      return;
    }

    if (!updateAngle(dt)) {

      stopSystem("MPU READ ERROR");
      return;
    }

    updateTarget();
    updateMotorSpeed(dt);
  }

  runMotor();

  if (millis() - lastPrint >= 100) {

    lastPrint = millis();

    showData();
  }
}
