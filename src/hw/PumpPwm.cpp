#include "PumpPwm.h"

constexpr gpio_num_t DIR_PIN = GPIO_NUM_4;
constexpr gpio_num_t PWM_PIN = GPIO_NUM_18;

bool PumpPwm::begin(uint32_t freq, uint8_t resolution) {
  pinMode(DIR_PIN, OUTPUT);
  digitalWrite(DIR_PIN, LOW);
  ledcSetup(channel, freq, resolution);
  ledcAttachPin(PWM_PIN, channel);
  stop();
  return true;
}

void PumpPwm::configureMinPwm(uint16_t up, uint16_t down) {
  minUp = up;
  minDown = down;
}

void PumpPwm::run(int pwm, bool dirUp) {
  directionUp = dirUp;
  uint16_t minVal = dirUp ? minUp : minDown;
  int absPwm = abs(pwm);
  if (absPwm > 0 && absPwm < minVal) {
    absPwm = minVal;
  }
  digitalWrite(DIR_PIN, dirUp ? HIGH : LOW);
  ledcWrite(channel, constrain(absPwm, 0, 1023));
  currentPwmValue = absPwm;
}

void PumpPwm::stop() {
  ledcWrite(channel, 0);
  currentPwmValue = 0;
}

