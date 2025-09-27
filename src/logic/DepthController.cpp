#include "DepthController.h"

#include <cmath>

void DepthController::begin(PumpPwm *p, const ConfigData *cfg) {
  pump = p;
  config = cfg;
  if (pump && config) {
    pump->configureMinPwm(config->minPwmUp, config->minPwmDown);
  }
}

void DepthController::setTarget(float depthMm) {
  target = depthMm;
  active = true;
  reached = false;
}

void DepthController::stop() {
  if (pump) {
    pump->stop();
  }
  active = false;
  reached = false;
}

void DepthController::update(float currentDepthMm) {
  if (!active || !pump || !config) {
    return;
  }
  float error = target - currentDepthMm;
  float absError = fabs(error);
  if (absError <= config->hysteresisMm) {
    pump->stop();
    reached = true;
    active = false;
    return;
  }

  bool dirUp = error > 0;
  float pwm = maxPwm;
  if (absError < config->rampThresholdMm) {
    float ratio = absError / config->rampThresholdMm;
    pwm = config->rampMinPwm + (maxPwm - config->rampMinPwm) * ratio;
  }
  pwm = constrain(pwm, (dirUp ? config->minPwmUp : config->minPwmDown), (float)maxPwm);
  pump->run(static_cast<int>(pwm), dirUp);
}

