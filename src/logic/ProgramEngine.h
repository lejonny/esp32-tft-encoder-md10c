#pragma once

#include <Arduino.h>
#include <vector>

#include "../hw/SensorVL53.h"
#include "DepthController.h"

struct Step {
  int depth_mm;
  int pwm;  // -1 uses previous
};

enum class ProgramState { IDLE, RUNNING, STOPPING, ERROR };

class ProgramEngine {
 public:
  void begin(DepthController *controller, PumpPwm *pump, SensorVL53 *sensor, ConfigData *config);
  void loadDemoProgram();
  void update(float currentDepthMm);
  void start();
  void stop();
  void reset();

  ProgramState state() const { return state_; }
  size_t stepIndex() const { return currentStepIndex; }
  size_t stepCount() const { return steps.size(); }
  const Step *activeStep() const;

  int lastCommandedPwm() const { return lastPwm; }

 private:
  bool advanceStep(float currentDepthMm);
  void applyStep(const Step &step, float currentDepthMm);
  void enterError();

  std::vector<Step> steps;
  size_t currentStepIndex = 0;
  ProgramState state_ = ProgramState::IDLE;
  DepthController *controller = nullptr;
  PumpPwm *pump = nullptr;
  SensorVL53 *sensor = nullptr;
  ConfigData *config = nullptr;
  int lastPwm = 180;
  uint32_t stepStartMs = 0;
  float stepStartDepth = 0;
};

