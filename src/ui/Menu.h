#pragma once

#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

#include "../hw/Rotary.h"
#include "../hw/SensorVL53.h"
#include "../hw/PumpPwm.h"
#include "../logic/DepthController.h"
#include "../logic/ProgramEngine.h"
#include "../sys/Config.h"
#include "Widgets.h"

enum class ManualMode { DEPTH, PWM };

enum class RunStatus { IDLE, RUNNING, ERROR };

class MenuSystem {
 public:
  void begin(Adafruit_ST7735 *display, Rotary *rotary, SensorVL53 *sensor,
             PumpPwm *pump, DepthController *controller, ProgramEngine *engine,
             ConfigStore *store, ConfigData *config);
  void update();
  void requestRedraw();
  float currentDepth() const { return currentDepthMm; }
  float targetDepth() const { return targetDepthMm; }
  RunStatus status() const { return runStatus; }

 private:
  enum class Screen { MAIN, RUN, MANUAL, SETTINGS, SETTINGS_EDIT, CALIBRATE };

  enum class SettingItem {
    CALIBRATE,
    HYSTERESIS,
    MIN_PWM_UP,
    MIN_PWM_DOWN,
    RAMP_THRESHOLD,
    RAMP_MIN,
    TIMEOUT_FACTOR,
    SMOOTHING,
    SAVE,
    LOAD
  };

  void readInputs();
  void updateSensor();
  void handleNavigation();
  void render();
  void renderMain();
  void renderRun();
  void renderManual();
  void renderSettings();
  void renderSettingsEdit();
  void renderCalibrate();

  void enterScreen(Screen s);
  void startProgram();
  void stopProgram();
  void applySettingValue();
  SettingItem currentSettingItem() const;

  String formatFloat(float value, uint8_t decimals = 0) const;

  Adafruit_ST7735 *tft = nullptr;
  Rotary *rotary = nullptr;
  SensorVL53 *sensor = nullptr;
  PumpPwm *pump = nullptr;
  DepthController *controller = nullptr;
  ProgramEngine *engine = nullptr;
  ConfigStore *store = nullptr;
  ConfigData *config = nullptr;

  Screen currentScreen = Screen::MAIN;
  bool dirty = true;

  float currentDepthMm = 0.0f;
  float targetDepthMm = 0.0f;
  float cylinderHeightMm = 150.0f;

  RunStatus runStatus = RunStatus::IDLE;
  ManualMode manualMode = ManualMode::DEPTH;
  bool manualDirectionUp = true;
  bool manualMoving = false;
  bool manualPwmActive = false;
  bool manualDirectionPending = false;
  int manualPwm = 120;

  int mainSelection = 0;
  int settingsSelection = 0;
  float editValue = 0.0f;
  bool editing = false;

  uint32_t lastSensorRead = 0;
  uint32_t sensorIntervalMs = 100;

  bool programRunning = false;
  bool shortPress = false;
  bool longPress = false;
  int16_t rotaryDelta = 0;
  uint32_t lastLongPressMs = 0;
};

