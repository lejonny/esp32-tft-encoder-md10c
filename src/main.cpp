#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include <Wire.h>

#include "hw/PumpPwm.h"
#include "hw/Rotary.h"
#include "hw/SensorVL53.h"
#include "logic/DepthController.h"
#include "logic/ProgramEngine.h"
#include "sys/Config.h"
#include "ui/Menu.h"

constexpr uint8_t PIN_TFT_CS = 26;
constexpr uint8_t PIN_TFT_DC = 27;
constexpr uint8_t PIN_TFT_RST = 14;
constexpr uint8_t PIN_SPI_MOSI = 13;
constexpr uint8_t PIN_SPI_SCLK = 12;

SPIClass spi(VSPI);
Adafruit_ST7735 tft(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);

Rotary rotary;
PumpPwm pump;
SensorVL53 sensor;
DepthController depthController;
ProgramEngine program;
ConfigStore configStore;
ConfigData config;
MenuSystem menu;

uint32_t lastDebug = 0;

void setupTft() {
  spi.begin(PIN_SPI_SCLK, -1, PIN_SPI_MOSI, PIN_TFT_CS);
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(0);
  tft.fillScreen(ST77XX_BLACK);
}

void setup() {
  Serial.begin(115200);
  delay(200);
  pinMode(0, INPUT_PULLUP);

  if (!configStore.begin()) {
    Serial.println("[ERR] Preferences init failed");
  }
  config = configStore.load();

  setupTft();

  rotary.begin();
  pump.begin();
  pump.configureMinPwm(config.minPwmUp, config.minPwmDown);

  if (!sensor.begin(config.smoothingWindow)) {
    Serial.println("[ERR] Sensor init failed");
  }

  depthController.begin(&pump, &config);
  program.begin(&depthController, &pump, &sensor, &config);
  menu.begin(&tft, &rotary, &sensor, &pump, &depthController, &program, &configStore, &config);
  menu.requestRedraw();
}

void logDebug() {
  uint32_t now = millis();
  if (now - lastDebug < 500) return;
  lastDebug = now;
  Serial.print("Depth:");
  Serial.print(menu.currentDepth());
  Serial.print(" Target:");
  Serial.print(menu.targetDepth());
  Serial.print(" Status:");
  Serial.println(static_cast<int>(menu.status()));
}

void loop() {
  menu.update();
  logDebug();
  delay(10);
}

