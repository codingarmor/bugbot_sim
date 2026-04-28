// BugBot — ESP32-S3 firmware
//
// Hardware:
//   - 3x HC-SR04 ultrasonic (front, left, right)
//   - MPU6050 IMU (heading via gyro Z integration)
//   - 2x TCRT5000 IR cliff sensors (analog out)
//   - TB6612FNG dual motor driver + 2x N20 gearmotors
//   - SSD1306 128x64 I2C OLED (face)
//
// Libraries (Arduino Library Manager):
//   Adafruit MPU6050, Adafruit SSD1306, Adafruit GFX, Adafruit Unified Sensor

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "face.h"

// ---------- Pin map (ESP32-S3 DevKitC) — adjust to your wiring ----------
constexpr int PIN_SDA = 8;
constexpr int PIN_SCL = 9;

constexpr int PIN_SONAR_F_TRIG = 4;
constexpr int PIN_SONAR_F_ECHO = 5;
constexpr int PIN_SONAR_L_TRIG = 6;
constexpr int PIN_SONAR_L_ECHO = 7;
constexpr int PIN_SONAR_R_TRIG = 15;
constexpr int PIN_SONAR_R_ECHO = 16;

constexpr int PIN_CLIFF_L = 1;   // ADC1
constexpr int PIN_CLIFF_R = 2;   // ADC1

constexpr int PIN_STBY = 10;
constexpr int PIN_AIN1 = 11;
constexpr int PIN_AIN2 = 12;
constexpr int PIN_PWMA = 13;
constexpr int PIN_BIN1 = 14;
constexpr int PIN_BIN2 = 21;
constexpr int PIN_PWMB = 18;

// ---------- PWM ----------
constexpr int PWM_CH_A = 0;
constexpr int PWM_CH_B = 1;
constexpr int PWM_FREQ = 20000;
constexpr int PWM_RES_BITS = 8;
constexpr int PWM_MAX = (1 << PWM_RES_BITS) - 1;

// ---------- Tunables ----------
constexpr int FRONT_SAFE_CM   = 35;
constexpr int FRONT_PANIC_CM  = 18;
constexpr int CRUISE_PWM      = 180;
constexpr int TURN_PWM        = 110;
constexpr int BACKUP_PWM      = 150;
constexpr int IDLE_TURN_PWM   = 60;

// Cliff sensor: TCRT5000 modules vary. Higher analog reading typically
// means a closer surface; an unexpected drop = cliff. Tune empirically.
constexpr int CLIFF_FLOOR_MIN = 1500;

constexpr unsigned long IDLE_LOOK_MS  = 1500;
constexpr unsigned long CRUISE_TIMEOUT_MS = 8000;
constexpr unsigned long CLIFF_BACKUP_MS = 700;

// ---------- Globals ----------
Adafruit_MPU6050 imu;
Adafruit_SSD1306 display(128, 64, &Wire, -1);
Face face(&display);

bool imu_ok = false;
float gyro_bias_z = 0.0f;
float heading_deg = 0.0f;
unsigned long last_imu_ms = 0;

enum class Mode { CRUISE, AVOID, CLIFF_BACKUP, IDLE_LOOK };
Mode mode = Mode::IDLE_LOOK;
unsigned long mode_entered_ms = 0;

// ---------- Ultrasonic ----------
long pingCm(int trig, int echo) {
  digitalWrite(trig, LOW);
  delayMicroseconds(2);
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);
  unsigned long us = pulseIn(echo, HIGH, 25000UL);   // ~4.3 m max
  if (us == 0) return 999;                            // out-of-range = far
  return (long)(us / 58UL);
}

// ---------- Motors ----------
void motorWrite(int ch, int in1, int in2, int speed) {
  bool fwd = speed >= 0;
  int s = constrain(abs(speed), 0, PWM_MAX);
  digitalWrite(in1, fwd ? HIGH : LOW);
  digitalWrite(in2, fwd ? LOW  : HIGH);
  ledcWrite(ch, s);
}

void drive(int left, int right) {
  digitalWrite(PIN_STBY, HIGH);
  motorWrite(PWM_CH_A, PIN_AIN1, PIN_AIN2, left);
  motorWrite(PWM_CH_B, PIN_BIN1, PIN_BIN2, right);
}

void coast() {
  ledcWrite(PWM_CH_A, 0);
  ledcWrite(PWM_CH_B, 0);
}

// ---------- IMU ----------
void calibrateGyro() {
  const int N = 200;
  float sum = 0;
  for (int i = 0; i < N; i++) {
    sensors_event_t a, g, t;
    imu.getEvent(&a, &g, &t);
    sum += g.gyro.z;
    delay(5);
  }
  gyro_bias_z = sum / N;
}

void updateHeading() {
  if (!imu_ok) return;
  unsigned long now = millis();
  if (last_imu_ms == 0) { last_imu_ms = now; return; }
  float dt = (now - last_imu_ms) / 1000.0f;
  last_imu_ms = now;
  sensors_event_t a, g, t;
  imu.getEvent(&a, &g, &t);
  float wz = g.gyro.z - gyro_bias_z;
  heading_deg += wz * dt * 57.29578f;
  while (heading_deg >  180.0f) heading_deg -= 360.0f;
  while (heading_deg < -180.0f) heading_deg += 360.0f;
}

// ---------- Mode helpers ----------
void enterMode(Mode m) {
  mode = m;
  mode_entered_ms = millis();
}
unsigned long timeInMode() { return millis() - mode_entered_ms; }

// ---------- Setup ----------
void setup() {
  Serial.begin(115200);
  delay(50);
  Serial.println(F("BugBot booting..."));

  Wire.begin(PIN_SDA, PIN_SCL);

  pinMode(PIN_SONAR_F_TRIG, OUTPUT); pinMode(PIN_SONAR_F_ECHO, INPUT);
  pinMode(PIN_SONAR_L_TRIG, OUTPUT); pinMode(PIN_SONAR_L_ECHO, INPUT);
  pinMode(PIN_SONAR_R_TRIG, OUTPUT); pinMode(PIN_SONAR_R_ECHO, INPUT);

  pinMode(PIN_CLIFF_L, INPUT);
  pinMode(PIN_CLIFF_R, INPUT);

  pinMode(PIN_STBY, OUTPUT); digitalWrite(PIN_STBY, LOW);
  pinMode(PIN_AIN1, OUTPUT); pinMode(PIN_AIN2, OUTPUT);
  pinMode(PIN_BIN1, OUTPUT); pinMode(PIN_BIN2, OUTPUT);

  ledcSetup(PWM_CH_A, PWM_FREQ, PWM_RES_BITS);
  ledcAttachPin(PIN_PWMA, PWM_CH_A);
  ledcSetup(PWM_CH_B, PWM_FREQ, PWM_RES_BITS);
  ledcAttachPin(PIN_PWMB, PWM_CH_B);

  if (display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    face.begin();
    face.setExpression(Face::Expression::Idle);
  } else {
    Serial.println(F("OLED init failed"));
  }

  if (imu.begin()) {
    imu.setAccelerometerRange(MPU6050_RANGE_8_G);
    imu.setGyroRange(MPU6050_RANGE_500_DEG);
    imu.setFilterBandwidth(MPU6050_BAND_21_HZ);
    Serial.println(F("MPU6050 calibrating gyro — keep still..."));
    calibrateGyro();
    imu_ok = true;
    Serial.printf("Gyro Z bias = %.4f rad/s\n", gyro_bias_z);
  } else {
    Serial.println(F("MPU6050 not found — heading disabled"));
  }

  enterMode(Mode::IDLE_LOOK);
  Serial.println(F("Ready."));
}

// ---------- Loop ----------
void loop() {
  long dF = pingCm(PIN_SONAR_F_TRIG, PIN_SONAR_F_ECHO);
  delay(25);
  long dL = pingCm(PIN_SONAR_L_TRIG, PIN_SONAR_L_ECHO);
  delay(25);
  long dR = pingCm(PIN_SONAR_R_TRIG, PIN_SONAR_R_ECHO);

  int cliffL = analogRead(PIN_CLIFF_L);
  int cliffR = analogRead(PIN_CLIFF_R);
  bool cliff = (cliffL < CLIFF_FLOOR_MIN) || (cliffR < CLIFF_FLOOR_MIN);

  updateHeading();

  if (cliff && mode != Mode::CLIFF_BACKUP) {
    enterMode(Mode::CLIFF_BACKUP);
  } else {
    switch (mode) {
      case Mode::CRUISE:
        if (dF < FRONT_SAFE_CM) enterMode(Mode::AVOID);
        else if (timeInMode() > CRUISE_TIMEOUT_MS) enterMode(Mode::IDLE_LOOK);
        break;
      case Mode::AVOID:
        if (dF >= FRONT_SAFE_CM + 10) enterMode(Mode::CRUISE);
        break;
      case Mode::CLIFF_BACKUP:
        if (!cliff && timeInMode() > CLIFF_BACKUP_MS) enterMode(Mode::AVOID);
        break;
      case Mode::IDLE_LOOK:
        if (timeInMode() > IDLE_LOOK_MS) enterMode(Mode::CRUISE);
        break;
    }
  }

  switch (mode) {
    case Mode::CRUISE:
      face.setExpression(Face::Expression::Happy);
      drive(CRUISE_PWM, CRUISE_PWM);
      break;

    case Mode::AVOID: {
      face.setExpression(Face::Expression::Worried);
      if (dF < FRONT_PANIC_CM) {
        drive(-BACKUP_PWM, -BACKUP_PWM);
        delay(180);
      } else if (dL > dR) {
        drive(-TURN_PWM, TURN_PWM);
      } else {
        drive(TURN_PWM, -TURN_PWM);
      }
      break;
    }

    case Mode::CLIFF_BACKUP:
      face.setExpression(Face::Expression::Scared);
      drive(-BACKUP_PWM, -BACKUP_PWM);
      break;

    case Mode::IDLE_LOOK:
      face.setExpression(Face::Expression::Curious);
      drive(IDLE_TURN_PWM, -IDLE_TURN_PWM);
      break;
  }

  face.tick();

  static unsigned long last_log = 0;
  if (millis() - last_log > 500) {
    last_log = millis();
    Serial.printf("mode=%d  dF=%ld dL=%ld dR=%ld  cliff=%d/%d  heading=%.1f\n",
                  (int)mode, dF, dL, dR, cliffL, cliffR, heading_deg);
  }
}
