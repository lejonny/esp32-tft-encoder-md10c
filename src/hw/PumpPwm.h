#pragma once

#include <Arduino.h>

class PumpPwm {
 public:
  bool begin(uint32_t freq = 20000, uint8_t resolution = 10);
  void configureMinPwm(uint16_t up, uint16_t down);
  void run(int pwm, bool directionUp);
  void stop();
  int currentPwm() const { return currentPwmValue; }
  bool currentDirectionUp() const { return directionUp; }

 private:
  uint8_t channel = 0;
  uint16_t minUp = 60;
  uint16_t minDown = 60;
  int currentPwmValue = 0;
  bool directionUp = true;
};

