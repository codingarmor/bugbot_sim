// face_demo — standalone OLED expression cycler.
//
// Wire SSD1306 128x64 to the ESP32-S3 default I2C pins (SDA=8, SCL=9).
// Cycles through every expression so you can validate the OLED
// before integrating with the rest of the bot.
//
// Libraries: Adafruit SSD1306, Adafruit GFX.

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

constexpr int PIN_SDA = 8;
constexpr int PIN_SCL = 9;

Adafruit_SSD1306 display(128, 64, &Wire, -1);

enum class Expression { Idle, Happy, Worried, Scared, Curious };
const char* exprName(Expression e) {
  switch (e) {
    case Expression::Idle:    return "idle";
    case Expression::Happy:   return "happy";
    case Expression::Worried: return "worried";
    case Expression::Scared:  return "scared";
    case Expression::Curious: return "curious";
  }
  return "?";
}

constexpr int LX = 38, RX = 90, CY = 26, EW = 18, EH = 22;
constexpr int CX = 64, MY = 52;

void drawEyeBox(int cx, int cy, int w, int h) {
  display.fillRoundRect(cx - w / 2, cy - h / 2, w, h, 4, SSD1306_WHITE);
}

void drawClosedEye(int cx, int cy, int w) {
  display.fillRoundRect(cx - w / 2, cy - 1, w, 3, 1, SSD1306_WHITE);
}

void drawEyes(Expression e, bool blink) {
  if (blink) {
    drawClosedEye(LX, CY, EW);
    drawClosedEye(RX, CY, EW);
    return;
  }
  switch (e) {
    case Expression::Happy:
      for (int x = -EW / 2; x <= EW / 2; x++) {
        int dy = -((EW / 2) - abs(x)) / 2;
        display.drawPixel(LX + x, CY + dy, SSD1306_WHITE);
        display.drawPixel(LX + x, CY + dy + 1, SSD1306_WHITE);
        display.drawPixel(RX + x, CY + dy, SSD1306_WHITE);
        display.drawPixel(RX + x, CY + dy + 1, SSD1306_WHITE);
      }
      break;
    case Expression::Worried:
      drawEyeBox(LX, CY, EW, EH);
      drawEyeBox(RX, CY, EW, EH);
      display.drawLine(LX - EW / 2 - 2, CY - EH / 2 - 5,
                       LX + EW / 2 + 2, CY - EH / 2 - 1, SSD1306_WHITE);
      display.drawLine(RX - EW / 2 - 2, CY - EH / 2 - 1,
                       RX + EW / 2 + 2, CY - EH / 2 - 5, SSD1306_WHITE);
      break;
    case Expression::Scared:
      display.drawCircle(LX, CY, EH / 2, SSD1306_WHITE);
      display.drawCircle(RX, CY, EH / 2, SSD1306_WHITE);
      display.fillCircle(LX, CY + 3, 2, SSD1306_WHITE);
      display.fillCircle(RX, CY + 3, 2, SSD1306_WHITE);
      break;
    case Expression::Curious:
      drawEyeBox(LX, CY, EW, EH);
      drawEyeBox(RX, CY - 5, EW, EH);
      break;
    case Expression::Idle:
    default:
      drawEyeBox(LX, CY, EW, EH);
      drawEyeBox(RX, CY, EW, EH);
      break;
  }
}

void drawMouth(Expression e) {
  switch (e) {
    case Expression::Happy:
      display.drawCircleHelper(CX, MY - 4, 8, 0x4 | 0x8, SSD1306_WHITE);
      display.drawCircleHelper(CX, MY - 4, 9, 0x4 | 0x8, SSD1306_WHITE);
      break;
    case Expression::Worried:
      display.drawCircleHelper(CX, MY + 6, 8, 0x1 | 0x2, SSD1306_WHITE);
      break;
    case Expression::Scared:
      display.drawCircle(CX, MY, 4, SSD1306_WHITE);
      break;
    case Expression::Curious:
      display.drawLine(CX - 6, MY, CX + 6, MY, SSD1306_WHITE);
      display.drawLine(CX + 6, MY, CX + 8, MY - 2, SSD1306_WHITE);
      break;
    case Expression::Idle:
    default:
      display.drawLine(CX - 5, MY, CX + 5, MY, SSD1306_WHITE);
      break;
  }
}

void drawLabel(Expression e) {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print(exprName(e));
}

void setup() {
  Serial.begin(115200);
  Wire.begin(PIN_SDA, PIN_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("OLED init failed"));
    while (true) delay(1000);
  }
  display.clearDisplay();
  display.display();
}

void loop() {
  static const Expression cycle[] = {
    Expression::Idle, Expression::Happy, Expression::Worried,
    Expression::Scared, Expression::Curious
  };
  static int idx = 0;
  static unsigned long last_change = 0;
  static unsigned long last_blink = 0;
  static unsigned long blink_active = 0;
  static unsigned long blink_period = 3000;

  unsigned long now = millis();

  if (now - last_change > 2500) {
    last_change = now;
    idx = (idx + 1) % (sizeof(cycle) / sizeof(cycle[0]));
    Serial.printf("expr=%s\n", exprName(cycle[idx]));
  }

  if (now - last_blink > blink_period) {
    last_blink = now;
    blink_active = now;
    blink_period = 2000 + (esp_random() % 2500);
  }
  bool blink = (now - blink_active) < 110UL;

  display.clearDisplay();
  drawEyes(cycle[idx], blink);
  drawMouth(cycle[idx]);
  drawLabel(cycle[idx]);
  display.display();
  delay(20);
}
