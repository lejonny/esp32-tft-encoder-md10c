#include "Widgets.h"

#include <Adafruit_ST77XX.h>

namespace Widgets {
namespace {
constexpr uint16_t COLOR_BG = ST77XX_BLACK;
constexpr uint16_t COLOR_HEADER = ST77XX_BLUE;
constexpr uint16_t COLOR_TEXT = ST77XX_WHITE;
constexpr uint16_t COLOR_INVERT = ST77XX_YELLOW;
}

void drawHeader(Adafruit_GFX &tft, const String &title) {
  tft.fillRect(0, 0, tft.width(), 18, COLOR_HEADER);
  tft.setTextColor(COLOR_TEXT, COLOR_HEADER);
  tft.setTextSize(1);
  tft.setCursor(4, 4);
  tft.print(title);
}

void drawList(Adafruit_GFX &tft, const std::vector<ListItem> &items, int16_t startY) {
  int16_t y = startY;
  for (const auto &item : items) {
    uint16_t fg = item.selected ? ST77XX_BLACK : COLOR_TEXT;
    uint16_t bg = item.selected ? COLOR_INVERT : COLOR_BG;
    tft.fillRect(0, y, tft.width(), 16, bg);
    tft.setTextColor(fg, bg);
    tft.setCursor(6, y + 4);
    tft.print(item.label);
    y += 16;
  }
  if (y < tft.height()) {
    tft.fillRect(0, y, tft.width(), tft.height() - y, COLOR_BG);
  }
}

void drawKeyValue(Adafruit_GFX &tft, int16_t x, int16_t y, const String &key, const String &value, bool invert) {
  uint16_t bg = invert ? COLOR_INVERT : COLOR_BG;
  uint16_t fg = invert ? ST77XX_BLACK : COLOR_TEXT;
  tft.fillRect(x, y, tft.width() - x, 14, bg);
  tft.setTextColor(fg, bg);
  tft.setCursor(x + 2, y + 3);
  tft.print(key);
  int16_t valX = tft.width() - value.length() * 6 - 6;
  if (valX < x + 40) valX = x + 40;
  tft.setCursor(valX, y + 3);
  tft.print(value);
}

}  // namespace Widgets

