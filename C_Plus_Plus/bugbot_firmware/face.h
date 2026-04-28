#pragma once

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

class Face {
public:
  enum class Expression { Idle, Happy, Worried, Scared, Curious };

  explicit Face(Adafruit_SSD1306* d) : display(d) {}

  void begin() {
    display->clearDisplay();
    display->display();
    last_blink_ms = millis();
    blink_period_ms = 2500 + (esp_random() % 2500);
  }

  void setExpression(Expression e) {
    if (e == current) return;
    current = e;
    expr_changed_ms = millis();
  }

  Expression expression() const { return current; }

  void tick() {
    unsigned long now = millis();
    if (now - last_blink_ms > blink_period_ms) {
      last_blink_ms = now;
      blink_active_ms = now;
      blink_period_ms = 2500 + (esp_random() % 2500);
    }
    bool blink = (now - blink_active_ms) < 110UL;

    display->clearDisplay();
    drawEyes(blink);
    drawMouth();
    display->display();
  }

private:
  Adafruit_SSD1306* display;
  Expression current = Expression::Idle;
  unsigned long expr_changed_ms = 0;
  unsigned long last_blink_ms = 0;
  unsigned long blink_active_ms = 0;
  unsigned long blink_period_ms = 3000;

  static constexpr int LX = 38;
  static constexpr int RX = 90;
  static constexpr int CY = 26;
  static constexpr int EW = 18;
  static constexpr int EH = 22;

  void drawEyeBox(int cx, int cy, int w, int h) {
    display->fillRoundRect(cx - w / 2, cy - h / 2, w, h, 4, SSD1306_WHITE);
  }

  void drawClosedEye(int cx, int cy, int w) {
    display->fillRoundRect(cx - w / 2, cy - 1, w, 3, 1, SSD1306_WHITE);
  }

  void drawEyes(bool blink) {
    if (blink) {
      drawClosedEye(LX, CY, EW);
      drawClosedEye(RX, CY, EW);
      return;
    }

    switch (current) {
      case Expression::Happy:
        for (int x = -EW / 2; x <= EW / 2; x++) {
          int dy = -((EW / 2) - abs(x)) / 2;
          display->drawPixel(LX + x, CY + dy, SSD1306_WHITE);
          display->drawPixel(LX + x, CY + dy + 1, SSD1306_WHITE);
          display->drawPixel(RX + x, CY + dy, SSD1306_WHITE);
          display->drawPixel(RX + x, CY + dy + 1, SSD1306_WHITE);
        }
        break;

      case Expression::Worried:
        drawEyeBox(LX, CY, EW, EH);
        drawEyeBox(RX, CY, EW, EH);
        display->drawLine(LX - EW / 2 - 2, CY - EH / 2 - 5,
                          LX + EW / 2 + 2, CY - EH / 2 - 1, SSD1306_WHITE);
        display->drawLine(RX - EW / 2 - 2, CY - EH / 2 - 1,
                          RX + EW / 2 + 2, CY - EH / 2 - 5, SSD1306_WHITE);
        break;

      case Expression::Scared:
        display->drawCircle(LX, CY, EH / 2, SSD1306_WHITE);
        display->drawCircle(RX, CY, EH / 2, SSD1306_WHITE);
        display->fillCircle(LX, CY + 3, 2, SSD1306_WHITE);
        display->fillCircle(RX, CY + 3, 2, SSD1306_WHITE);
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

  void drawMouth() {
    constexpr int CX = 64;
    constexpr int MY = 52;
    switch (current) {
      case Expression::Happy:
        display->drawCircleHelper(CX, MY - 4, 8, 0x4 | 0x8, SSD1306_WHITE);
        display->drawCircleHelper(CX, MY - 4, 9, 0x4 | 0x8, SSD1306_WHITE);
        break;
      case Expression::Worried:
        display->drawCircleHelper(CX, MY + 6, 8, 0x1 | 0x2, SSD1306_WHITE);
        break;
      case Expression::Scared:
        display->drawCircle(CX, MY, 4, SSD1306_WHITE);
        break;
      case Expression::Curious:
        display->drawLine(CX - 6, MY, CX + 6, MY, SSD1306_WHITE);
        display->drawLine(CX + 6, MY, CX + 8, MY - 2, SSD1306_WHITE);
        break;
      case Expression::Idle:
      default:
        display->drawLine(CX - 5, MY, CX + 5, MY, SSD1306_WHITE);
        break;
    }
  }
};
