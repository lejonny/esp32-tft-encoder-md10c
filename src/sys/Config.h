#pragma once

#include <Preferences.h>
#include <Arduino.h>

struct ConfigData {
  float cylinderHeightMm = 150.0f;
  float hysteresisMm = 4.0f;
  uint16_t minPwmUp = 80;
  uint16_t minPwmDown = 80;
  float rampThresholdMm = 15.0f;
  uint16_t rampMinPwm = 60;
  float timeoutFactor = 1.5f;
  uint8_t smoothingWindow = 5;
};

class ConfigStore {
 public:
  bool begin();
  void end();

  ConfigData load();
  bool save(const ConfigData &cfg);

 private:
  Preferences prefs;
  const char *ns = "md10c";
};

