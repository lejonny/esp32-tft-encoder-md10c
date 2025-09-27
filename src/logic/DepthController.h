#pragma once

#include <Arduino.h>

#include "../hw/PumpPwm.h"
#include "../sys/Config.h"

class DepthController {
 public:
  void begin(PumpPwm *pump, const ConfigData *config);
  void setTarget(float depthMm);
  void setMaxPwm(uint16_t pwm) { maxPwm = pwm; }
  void stop();
  void update(float currentDepthMm);

  bool isActive() const { return active; }
  float targetDepth() const { return target; }
  bool isReached() const { return reached; }

 private:
  PumpPwm *pump = nullptr;
  const ConfigData *config = nullptr;
  float target = 0.0f;
  bool active = false;
  bool reached = false;
  uint16_t maxPwm = 255;
};

