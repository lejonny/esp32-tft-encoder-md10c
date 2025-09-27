#pragma once

#include <Arduino.h>
#include <VL53L1X.h>
#include <vector>

class SensorVL53 {
 public:
  bool begin(uint8_t smoothingWindow = 5);
  bool readMillimeters(float &distanceMm);
  bool calibrateCylinderHeight(float &heightMm, uint8_t samples = 11);
  void setSmoothingWindow(uint8_t window);

  bool lastError() const { return hadError; }

 private:
  bool performSingleRead(float &distanceMm);
  float medianFilter(float sample);

  VL53L1X sensor;
  std::vector<float> window;
  uint8_t maxWindow = 5;
  bool hadError = false;
};

