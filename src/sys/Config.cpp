#include "Config.h"

namespace {
constexpr const char *KEY_D0 = "d0";
constexpr const char *KEY_HYST = "hyst";
constexpr const char *KEY_MIN_UP = "minUp";
constexpr const char *KEY_MIN_DN = "minDn";
constexpr const char *KEY_RAMP_T = "rampT";
constexpr const char *KEY_RAMP_MIN = "rampMin";
constexpr const char *KEY_TO_FACTOR = "toFact";
constexpr const char *KEY_SMOOTH_N = "smooth";
}  // namespace

bool ConfigStore::begin() { return prefs.begin(ns, false); }

void ConfigStore::end() { prefs.end(); }

ConfigData ConfigStore::load() {
  ConfigData data;
  data.cylinderHeightMm = prefs.getFloat(KEY_D0, data.cylinderHeightMm);
  data.hysteresisMm = prefs.getFloat(KEY_HYST, data.hysteresisMm);
  data.minPwmUp = prefs.getUShort(KEY_MIN_UP, data.minPwmUp);
  data.minPwmDown = prefs.getUShort(KEY_MIN_DN, data.minPwmDown);
  data.rampThresholdMm = prefs.getFloat(KEY_RAMP_T, data.rampThresholdMm);
  data.rampMinPwm = prefs.getUShort(KEY_RAMP_MIN, data.rampMinPwm);
  data.timeoutFactor = prefs.getFloat(KEY_TO_FACTOR, data.timeoutFactor);
  data.smoothingWindow = prefs.getUChar(KEY_SMOOTH_N, data.smoothingWindow);
  data.smoothingWindow = std::max<uint8_t>(3, data.smoothingWindow | 1);  // odd >=3
  return data;
}

bool ConfigStore::save(const ConfigData &cfg) {
  bool ok = true;
  ok &= prefs.putFloat(KEY_D0, cfg.cylinderHeightMm) > 0;
  ok &= prefs.putFloat(KEY_HYST, cfg.hysteresisMm) > 0;
  ok &= prefs.putUShort(KEY_MIN_UP, cfg.minPwmUp) > 0;
  ok &= prefs.putUShort(KEY_MIN_DN, cfg.minPwmDown) > 0;
  ok &= prefs.putFloat(KEY_RAMP_T, cfg.rampThresholdMm) > 0;
  ok &= prefs.putUShort(KEY_RAMP_MIN, cfg.rampMinPwm) > 0;
  ok &= prefs.putFloat(KEY_TO_FACTOR, cfg.timeoutFactor) > 0;
  ok &= prefs.putUChar(KEY_SMOOTH_N, cfg.smoothingWindow) > 0;
  return ok;
}

