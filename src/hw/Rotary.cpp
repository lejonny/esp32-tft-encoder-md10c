#include "Rotary.h"

namespace {
constexpr uint8_t PIN_CLK = 16;
constexpr uint8_t PIN_DT = 0;
constexpr uint8_t PIN_SW = 5;
constexpr uint32_t DEBOUNCE_MS = 25;
constexpr uint32_t LONG_PRESS_MS = 600;
}

Rotary *Rotary::instance = nullptr;

bool Rotary::begin() {
  pinMode(PIN_CLK, INPUT_PULLUP);
  pinMode(PIN_DT, INPUT_PULLUP);
  pinMode(PIN_SW, INPUT_PULLUP);
  delay(10);
  lastClkState = digitalRead(PIN_CLK);
  lastDtState = digitalRead(PIN_DT);
  instance = this;
  attachInterrupt(digitalPinToInterrupt(PIN_CLK), isrEncoder, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_DT), isrEncoder, CHANGE);
  return true;
}

void IRAM_ATTR Rotary::isrEncoder() {
  Rotary *inst = instance;
  if (!inst) return;
  bool clk = digitalRead(PIN_CLK);
  bool dt = digitalRead(PIN_DT);
  if (clk != inst->lastClkState) {
    inst->delta += (clk == dt) ? -1 : 1;
  } else if (dt != inst->lastDtState) {
    inst->delta += (clk == dt) ? 1 : -1;
  }
  inst->lastClkState = clk;
  inst->lastDtState = dt;
}

void Rotary::update() {
  bool reading = digitalRead(PIN_SW) == LOW;
  uint32_t now = millis();
  if (reading != buttonState && (now - buttonLastChange) > DEBOUNCE_MS) {
    buttonState = reading;
    buttonLastChange = now;
    if (buttonState) {
      pressStart = now;
      pressHandled = false;
    } else {
      uint32_t duration = now - pressStart;
      if (!pressHandled) {
        if (duration >= LONG_PRESS_MS) {
          longPressFlag = true;
        } else {
          shortPressFlag = true;
        }
      }
    }
  }
  if (buttonState && !pressHandled && (now - pressStart) >= LONG_PRESS_MS) {
    longPressFlag = true;
    pressHandled = true;
  }
}

int16_t Rotary::consumeDelta() {
  noInterrupts();
  int16_t d = delta;
  delta = 0;
  interrupts();
  return d;
}

bool Rotary::consumeShortPress() {
  bool flag = shortPressFlag;
  shortPressFlag = false;
  return flag;
}

bool Rotary::consumeLongPress() {
  bool flag = longPressFlag;
  longPressFlag = false;
  return flag;
}

