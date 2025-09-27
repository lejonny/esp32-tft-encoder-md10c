#include "ProgramEngine.h"

#include <cmath>

void ProgramEngine::begin(DepthController *ctrl, PumpPwm *p, SensorVL53 *s, ConfigData *cfg) {
  controller = ctrl;
  pump = p;
  sensor = s;
  config = cfg;
  loadDemoProgram();
}

void ProgramEngine::loadDemoProgram() {
  steps.clear();
  steps.push_back({100, 180});
  steps.push_back({150, -1});
  steps.push_back({50, 120});
  currentStepIndex = 0;
  state_ = ProgramState::IDLE;
  lastPwm = 180;
}

const Step *ProgramEngine::activeStep() const {
  if (currentStepIndex < steps.size()) {
    return &steps[currentStepIndex];
  }
  return nullptr;
}

void ProgramEngine::start() {
  if (state_ == ProgramState::RUNNING || steps.empty()) {
    return;
  }
  currentStepIndex = 0;
  stepStartMs = millis();
  stepStartDepth = 0;
  state_ = ProgramState::RUNNING;
}

void ProgramEngine::stop() {
  if (pump) pump->stop();
  if (controller) controller->stop();
  state_ = ProgramState::STOPPING;
}

void ProgramEngine::reset() {
  stop();
  state_ = ProgramState::IDLE;
  currentStepIndex = 0;
}

bool ProgramEngine::advanceStep(float currentDepthMm) {
  currentStepIndex++;
  if (currentStepIndex >= steps.size()) {
    if (pump) pump->stop();
    if (controller) controller->stop();
    state_ = ProgramState::IDLE;
    return false;
  }
  applyStep(steps[currentStepIndex], currentDepthMm);
  return true;
}

void ProgramEngine::applyStep(const Step &step, float currentDepthMm) {
  if (!controller) return;
  if (step.pwm >= 0) {
    lastPwm = step.pwm;
  }
  controller->setMaxPwm(constrain(lastPwm, 0, 255));
  controller->setTarget(step.depth_mm);
  stepStartMs = millis();
  stepStartDepth = currentDepthMm;
}

void ProgramEngine::enterError() {
  if (pump) pump->stop();
  if (controller) controller->stop();
  state_ = ProgramState::ERROR;
}

void ProgramEngine::update(float currentDepthMm) {
  if (state_ == ProgramState::IDLE) {
    return;
  }
  if (state_ == ProgramState::STOPPING) {
    if (pump) pump->stop();
    state_ = ProgramState::IDLE;
    return;
  }
  if (state_ == ProgramState::ERROR) {
    if (pump) pump->stop();
    return;
  }

  if (!sensor || sensor->lastError()) {
    enterError();
    return;
  }

  if (!controller) {
    enterError();
    return;
  }

  if (currentStepIndex >= steps.size()) {
    state_ = ProgramState::IDLE;
    pump->stop();
    return;
  }

  if (!controller->isActive()) {
    applyStep(steps[currentStepIndex], currentDepthMm);
  }

  controller->update(currentDepthMm);

  uint32_t now = millis();
  float target = controller->targetDepth();
  float distance = fabs(target - currentDepthMm);
  if (distance <= config->hysteresisMm) {
    if (!advanceStep(currentDepthMm)) {
      return;
    }
  }

  uint32_t elapsed = now - stepStartMs;
  float travel = fabs(currentDepthMm - stepStartDepth);
  float needed = fabs(target - stepStartDepth);
  uint32_t timeout = max<uint32_t>(5000, needed * 120 * config->timeoutFactor);
  if (elapsed > timeout && travel < config->hysteresisMm) {
    enterError();
  }
}

