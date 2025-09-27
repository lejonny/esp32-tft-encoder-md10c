#include "SensorVL53.h"

#include <Wire.h>
#include <algorithm>

bool SensorVL53::begin(uint8_t smoothingWindow) {
  Wire.begin();
  if (!sensor.init()) {
    hadError = true;
    return false;
  }
  sensor.setDistanceMode(VL53L1X::Long);
  sensor.setMeasurementTimingBudget(50000);
  sensor.startContinuous(50);
  setSmoothingWindow(smoothingWindow);
  hadError = false;
  return true;
}

bool SensorVL53::performSingleRead(float &distanceMm) {
  if (!sensor.dataReady()) {
    sensor.clearInterrupt();
    delay(5);
  }
  distanceMm = sensor.read();
  sensor.clearInterrupt();
  if (distanceMm <= 0 || distanceMm > 4000) {
    hadError = true;
    return false;
  }
  hadError = false;
  return true;
}

float SensorVL53::medianFilter(float sample) {
  if (maxWindow < 3) {
    return sample;
  }
  if (window.size() >= maxWindow) {
    window.erase(window.begin());
  }
  window.push_back(sample);
  std::vector<float> copy = window;
  std::sort(copy.begin(), copy.end());
  return copy[copy.size() / 2];
}

bool SensorVL53::readMillimeters(float &distanceMm) {
  float raw = 0;
  if (!performSingleRead(raw)) {
    return false;
  }
  distanceMm = medianFilter(raw);
  return true;
}

bool SensorVL53::calibrateCylinderHeight(float &heightMm, uint8_t samples) {
  std::vector<float> values;
  values.reserve(samples);
  for (uint8_t i = 0; i < samples; ++i) {
    float raw = 0;
    if (!performSingleRead(raw)) {
      return false;
    }
    values.push_back(raw);
    delay(20);
  }
  std::sort(values.begin(), values.end());
  heightMm = values[values.size() / 2];
  return true;
}

void SensorVL53::setSmoothingWindow(uint8_t windowSize) {
  maxWindow = std::max<uint8_t>(3, windowSize | 1);  // odd minimum 3
  window.clear();
}

