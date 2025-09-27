#include "Menu.h"

#include <Arduino.h>
#include <algorithm>
#include <vector>

namespace {
constexpr float DEPTH_STEP_MM = 1.0f;
constexpr int PWM_STEP = 5;
constexpr uint32_t DOUBLE_LONG_MS = 1200;
}

void MenuSystem::begin(Adafruit_ST7735 *display, Rotary *rot, SensorVL53 *sens,
                        PumpPwm *p, DepthController *ctrl, ProgramEngine *eng,
                        ConfigStore *cfgStore, ConfigData *cfg) {
  tft = display;
  rotary = rot;
  sensor = sens;
  pump = p;
  controller = ctrl;
  engine = eng;
  store = cfgStore;
  config = cfg;
  cylinderHeightMm = config ? config->cylinderHeightMm : 150.0f;
  targetDepthMm = cylinderHeightMm / 2.0f;
  manualPwm = config ? max<int>(config->minPwmUp, 120) : 120;
  if (controller && config) {
    controller->begin(pump, config);
  }
  if (sensor && config) {
    sensor->setSmoothingWindow(config->smoothingWindow);
  }
  enterScreen(Screen::MAIN);
  if (tft) {
    tft->fillScreen(ST77XX_BLACK);
    tft->setTextWrap(false);
  }
}

void MenuSystem::requestRedraw() { dirty = true; }

void MenuSystem::update() {
  updateSensor();
  readInputs();
  handleNavigation();
  if (engine) {
    engine->update(currentDepthMm);
    switch (engine->state()) {
      case ProgramState::IDLE:
        programRunning = false;
        if (runStatus == RunStatus::RUNNING) {
          runStatus = RunStatus::IDLE;
        }
        break;
      case ProgramState::RUNNING:
        programRunning = true;
        runStatus = RunStatus::RUNNING;
        break;
      case ProgramState::ERROR:
        programRunning = false;
        runStatus = RunStatus::ERROR;
        break;
      case ProgramState::STOPPING:
        programRunning = false;
        break;
    }
  }
  render();
  shortPress = false;
  longPress = false;
  rotaryDelta = 0;
}

void MenuSystem::updateSensor() {
  if (!sensor || !config) return;
  uint32_t now = millis();
  if (now - lastSensorRead < sensorIntervalMs) return;
  lastSensorRead = now;
  float distance = 0;
  if (sensor->readMillimeters(distance)) {
    cylinderHeightMm = config->cylinderHeightMm;
    float depth = cylinderHeightMm - distance;
    depth = constrain(depth, 0.0f, cylinderHeightMm);
    currentDepthMm = depth;
  } else {
    runStatus = RunStatus::ERROR;
    if (pump) pump->stop();
    if (controller) controller->stop();
  }
}

void MenuSystem::readInputs() {
  if (!rotary) return;
  rotary->update();
  rotaryDelta += rotary->consumeDelta();
  if (rotary->consumeShortPress()) {
    shortPress = true;
  }
  if (rotary->consumeLongPress()) {
    longPress = true;
  }
}

MenuSystem::SettingItem MenuSystem::currentSettingItem() const {
  int maxIndex = static_cast<int>(SettingItem::LOAD);
  int idx = constrain(settingsSelection, 0, maxIndex);
  return static_cast<SettingItem>(idx);
}

void MenuSystem::handleNavigation() {
  switch (currentScreen) {
    case Screen::MAIN: {
      if (rotaryDelta != 0) {
        mainSelection = constrain(mainSelection + (rotaryDelta > 0 ? 1 : -1), 0, 2);
        dirty = true;
      }
      if (shortPress) {
        if (mainSelection == 0) {
          enterScreen(Screen::RUN);
        } else if (mainSelection == 1) {
          enterScreen(Screen::MANUAL);
        } else {
          enterScreen(Screen::SETTINGS);
        }
      }
      break;
    }
    case Screen::RUN: {
      if (shortPress) {
        if (programRunning) {
          stopProgram();
        } else {
          startProgram();
        }
        dirty = true;
      }
      if (longPress) {
        stopProgram();
        enterScreen(Screen::MAIN);
      }
      break;
    }
    case Screen::MANUAL: {
      if (manualMode == ManualMode::DEPTH) {
        if (rotaryDelta != 0) {
          targetDepthMm += DEPTH_STEP_MM * rotaryDelta;
          targetDepthMm = constrain(targetDepthMm, 0.0f, cylinderHeightMm);
          dirty = true;
        }
        if (shortPress) {
          if (manualMoving) {
            if (controller) controller->stop();
            manualMoving = false;
          } else {
            if (controller) {
              controller->setMaxPwm(manualPwm);
              controller->setTarget(targetDepthMm);
              manualMoving = true;
            }
          }
          dirty = true;
        }
      } else {  // PWM mode
        if (rotaryDelta != 0) {
          manualPwm += PWM_STEP * (rotaryDelta > 0 ? 1 : -1);
          manualPwm = constrain(manualPwm, 0, 255);
          if (manualPwmActive && pump) {
            pump->run(manualPwm, manualDirectionUp);
          }
          dirty = true;
        }
        if (shortPress) {
          if (manualPwmActive) {
            if (pump) pump->stop();
            manualPwmActive = false;
            manualDirectionPending = false;
          } else if (manualDirectionPending) {
            manualPwmActive = true;
            if (pump) pump->run(manualPwm, manualDirectionUp);
            manualDirectionPending = false;
          } else {
            manualDirectionUp = !manualDirectionUp;
            manualDirectionPending = true;
          }
          dirty = true;
        }
      }

      if (longPress) {
        uint32_t now = millis();
        bool actionActive = manualMoving || manualPwmActive;
        if (actionActive) {
          if (controller) controller->stop();
          if (pump) pump->stop();
          manualMoving = false;
          manualPwmActive = false;
          manualDirectionPending = false;
        } else {
          if (now - lastLongPressMs < DOUBLE_LONG_MS) {
            enterScreen(Screen::MAIN);
          } else {
            manualMode = (manualMode == ManualMode::DEPTH) ? ManualMode::PWM : ManualMode::DEPTH;
            manualDirectionPending = false;
            manualMoving = false;
            manualPwmActive = false;
            if (pump) pump->stop();
            if (controller) controller->stop();
            dirty = true;
          }
          lastLongPressMs = now;
        }
      }
      break;
    }
    case Screen::SETTINGS: {
      int maxIndex = static_cast<int>(SettingItem::LOAD);
      if (rotaryDelta != 0) {
        settingsSelection = constrain(settingsSelection + (rotaryDelta > 0 ? 1 : -1), 0, maxIndex);
        dirty = true;
      }
      if (shortPress) {
        SettingItem item = currentSettingItem();
        if (item == SettingItem::CALIBRATE) {
          enterScreen(Screen::CALIBRATE);
        } else if (item == SettingItem::SAVE) {
          if (store) store->save(*config);
          dirty = true;
        } else if (item == SettingItem::LOAD) {
          if (store) {
            ConfigData loaded = store->load();
            *config = loaded;
            cylinderHeightMm = config->cylinderHeightMm;
            targetDepthMm = constrain(targetDepthMm, 0.0f, cylinderHeightMm);
            if (controller) controller->begin(pump, config);
            if (sensor) sensor->setSmoothingWindow(config->smoothingWindow);
          }
          dirty = true;
        } else {
          enterScreen(Screen::SETTINGS_EDIT);
          editing = true;
          switch (item) {
            case SettingItem::HYSTERESIS:
              editValue = config->hysteresisMm;
              break;
            case SettingItem::MIN_PWM_UP:
              editValue = config->minPwmUp;
              break;
            case SettingItem::MIN_PWM_DOWN:
              editValue = config->minPwmDown;
              break;
            case SettingItem::RAMP_THRESHOLD:
              editValue = config->rampThresholdMm;
              break;
            case SettingItem::RAMP_MIN:
              editValue = config->rampMinPwm;
              break;
            case SettingItem::TIMEOUT_FACTOR:
              editValue = config->timeoutFactor;
              break;
            case SettingItem::SMOOTHING:
              editValue = config->smoothingWindow;
              break;
            default:
              break;
          }
        }
      }
      if (longPress) {
        enterScreen(Screen::MAIN);
      }
      break;
    }
    case Screen::SETTINGS_EDIT: {
      if (rotaryDelta != 0) {
        SettingItem item = currentSettingItem();
        float delta = (rotaryDelta > 0 ? 1.0f : -1.0f);
        switch (item) {
          case SettingItem::HYSTERESIS:
          case SettingItem::RAMP_THRESHOLD:
            editValue += delta;
            break;
          case SettingItem::TIMEOUT_FACTOR:
            editValue += 0.1f * delta;
            break;
          case SettingItem::SMOOTHING:
            editValue += delta;
            break;
          default:
            editValue += 5.0f * delta;
            break;
        }
        dirty = true;
      }
      if (shortPress) {
        applySettingValue();
        enterScreen(Screen::SETTINGS);
        editing = false;
      }
      if (longPress) {
        enterScreen(Screen::SETTINGS);
        editing = false;
      }
      break;
    }
    case Screen::CALIBRATE: {
      if (shortPress) {
          if (sensor && config) {
            float height = 0;
            if (sensor->calibrateCylinderHeight(height)) {
              config->cylinderHeightMm = height;
              cylinderHeightMm = height;
              targetDepthMm = constrain(targetDepthMm, 0.0f, cylinderHeightMm);
              if (controller) controller->begin(pump, config);
              if (store) store->save(*config);
              dirty = true;
            }
          }
      }
      if (longPress) {
        enterScreen(Screen::SETTINGS);
      }
      break;
    }
  }
}

void MenuSystem::applySettingValue() {
  if (!config) return;
  SettingItem item = currentSettingItem();
  switch (item) {
    case SettingItem::HYSTERESIS:
      config->hysteresisMm = constrain(editValue, 1.0f, 20.0f);
      break;
    case SettingItem::MIN_PWM_UP:
      config->minPwmUp = constrain(static_cast<int>(editValue), 0, 255);
      break;
    case SettingItem::MIN_PWM_DOWN:
      config->minPwmDown = constrain(static_cast<int>(editValue), 0, 255);
      break;
    case SettingItem::RAMP_THRESHOLD:
      config->rampThresholdMm = constrain(editValue, 1.0f, 150.0f);
      break;
    case SettingItem::RAMP_MIN:
      config->rampMinPwm = constrain(static_cast<int>(editValue), 0, 255);
      break;
    case SettingItem::TIMEOUT_FACTOR:
      config->timeoutFactor = constrain(editValue, 0.1f, 5.0f);
      break;
    case SettingItem::SMOOTHING:
      config->smoothingWindow = constrain(static_cast<int>(editValue), 3, 15);
      if ((config->smoothingWindow % 2) == 0) {
        config->smoothingWindow += 1;
      }
      if (sensor) sensor->setSmoothingWindow(config->smoothingWindow);
      break;
    default:
      break;
  }
  if (controller && config) {
    controller->begin(pump, config);
  }
}

void MenuSystem::render() {
  if (!dirty || !tft) return;
  switch (currentScreen) {
    case Screen::MAIN:
      renderMain();
      break;
    case Screen::RUN:
      renderRun();
      break;
    case Screen::MANUAL:
      renderManual();
      break;
    case Screen::SETTINGS:
      renderSettings();
      break;
    case Screen::SETTINGS_EDIT:
      renderSettingsEdit();
      break;
    case Screen::CALIBRATE:
      renderCalibrate();
      break;
  }
  dirty = false;
}

void MenuSystem::renderMain() {
  Widgets::drawHeader(*tft, "MENÜ");
  std::vector<ListItem> items = {
      {"> RUN", mainSelection == 0},
      {"> MANUAL", mainSelection == 1},
      {"> SETTINGS", mainSelection == 2}};
  Widgets::drawList(*tft, items);
}

String MenuSystem::formatFloat(float value, uint8_t decimals) const {
  char buffer[16];
  dtostrf(value, 0, decimals, buffer);
  return String(buffer);
}

void MenuSystem::renderRun() {
  Widgets::drawHeader(*tft, "RUN");
  tft->setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  Widgets::drawKeyValue(*tft, 0, 20, "Tiefe", formatFloat(currentDepthMm, 0) + "mm");
  float target = targetDepthMm;
  if (controller && controller->isActive()) {
    target = controller->targetDepth();
  } else if (engine && engine->activeStep()) {
    target = engine->activeStep()->depth_mm;
  }
  Widgets::drawKeyValue(*tft, 0, 36, "Ziel", formatFloat(target, 0) + "mm");
  Widgets::drawKeyValue(*tft, 0, 52, "PWM", String(engine ? engine->lastCommandedPwm() : manualPwm));
  String stepInfo = engine ? String(engine->stepIndex() + 1) + "/" + String(engine->stepCount()) : "-";
  Widgets::drawKeyValue(*tft, 0, 68, "Step", stepInfo);
  String statusText = runStatus == RunStatus::RUNNING ? "RUN" : (runStatus == RunStatus::ERROR ? "ERR" : "IDLE");
  Widgets::drawKeyValue(*tft, 0, 84, "Status", statusText, runStatus == RunStatus::ERROR);
}

void MenuSystem::renderManual() {
  Widgets::drawHeader(*tft, manualMode == ManualMode::DEPTH ? "MANUAL TIEFE" : "MANUAL PWM");
  Widgets::drawKeyValue(*tft, 0, 20, "Ist", formatFloat(currentDepthMm, 0) + "mm");
  if (manualMode == ManualMode::DEPTH) {
    Widgets::drawKeyValue(*tft, 0, 36, "Soll", formatFloat(targetDepthMm, 0) + "mm", manualMoving);
    Widgets::drawKeyValue(*tft, 0, 52, "PWM", String(manualPwm));
    Widgets::drawKeyValue(*tft, 0, 68, "Status", manualMoving ? "MOVE" : "STOP");
  } else {
    Widgets::drawKeyValue(*tft, 0, 36, "PWM", String(manualPwm), manualPwmActive);
    Widgets::drawKeyValue(*tft, 0, 52, "Richtung", manualDirectionUp ? "Drück" : "Saug",
                          manualDirectionPending);
    Widgets::drawKeyValue(*tft, 0, 68, "Status", manualPwmActive ? "RUN" : (manualDirectionPending ? "DIR" : "STOP"));
  }
}

void MenuSystem::renderSettings() {
  if (!config) return;
  Widgets::drawHeader(*tft, "SETTINGS");
  std::vector<ListItem> items;
  items.push_back({"Kalibrieren", settingsSelection == 0});
  items.push_back({"Hysterese: " + formatFloat(config->hysteresisMm, 0) + "mm", settingsSelection == 1});
  items.push_back({"MinPWM↑: " + String(config->minPwmUp), settingsSelection == 2});
  items.push_back({"MinPWM↓: " + String(config->minPwmDown), settingsSelection == 3});
  items.push_back({"RampSchw: " + formatFloat(config->rampThresholdMm, 0), settingsSelection == 4});
  items.push_back({"RampMin: " + String(config->rampMinPwm), settingsSelection == 5});
  items.push_back({"TimeoutF: " + formatFloat(config->timeoutFactor, 1), settingsSelection == 6});
  items.push_back({"SmoothN: " + String(config->smoothingWindow), settingsSelection == 7});
  items.push_back({"Save", settingsSelection == 8});
  items.push_back({"Load", settingsSelection == 9});
  Widgets::drawList(*tft, items);
}

void MenuSystem::renderSettingsEdit() {
  if (!config) return;
  Widgets::drawHeader(*tft, "EDIT");
  String label;
  switch (currentSettingItem()) {
    case SettingItem::HYSTERESIS:
      label = "Hysterese";
      break;
    case SettingItem::MIN_PWM_UP:
      label = "MinPWM↑";
      break;
    case SettingItem::MIN_PWM_DOWN:
      label = "MinPWM↓";
      break;
    case SettingItem::RAMP_THRESHOLD:
      label = "RampSchw";
      break;
    case SettingItem::RAMP_MIN:
      label = "RampMin";
      break;
    case SettingItem::TIMEOUT_FACTOR:
      label = "TimeoutF";
      break;
    case SettingItem::SMOOTHING:
      label = "SmoothN";
      break;
    default:
      label = "Value";
      break;
  }
  Widgets::drawKeyValue(*tft, 0, 30, label, formatFloat(editValue, 1));
  Widgets::drawKeyValue(*tft, 0, 46, "Kurz", "Save");
  Widgets::drawKeyValue(*tft, 0, 62, "Lang", "Back");
}

void MenuSystem::renderCalibrate() {
  if (!config) return;
  Widgets::drawHeader(*tft, "CALIBRATE");
  tft->setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft->setCursor(4, 24);
  tft->println("Leer & Tisch");
  tft->setCursor(4, 36);
  tft->println("Kurz=Start");
  tft->setCursor(4, 48);
  tft->println("Lang=Zurück");
  tft->setCursor(4, 64);
  tft->print("H: ");
  tft->print(formatFloat(config->cylinderHeightMm, 0));
  tft->println("mm");
}

void MenuSystem::enterScreen(Screen s) {
  currentScreen = s;
  dirty = true;
}

void MenuSystem::startProgram() {
  if (engine) {
    engine->start();
    runStatus = RunStatus::RUNNING;
    programRunning = true;
  }
}

void MenuSystem::stopProgram() {
  if (engine) {
    engine->stop();
    runStatus = RunStatus::IDLE;
    programRunning = false;
  }
  if (pump) pump->stop();
  if (controller) controller->stop();
}

