#pragma once

#include <Arduino.h>

class Rotary {
 public:
  bool begin();
  void update();

  int16_t consumeDelta();
  bool consumeShortPress();
  bool consumeLongPress();
  bool isPressed() const { return buttonState; }

 private:
  static void IRAM_ATTR isrEncoder();
  static Rotary *instance;

  volatile int16_t delta = 0;
  volatile bool lastClkState = false;
  volatile bool lastDtState = false;

  uint32_t buttonLastChange = 0;
  uint32_t pressStart = 0;
  bool buttonState = false;
  bool shortPressFlag = false;
  bool longPressFlag = false;
  bool pressHandled = false;
};

