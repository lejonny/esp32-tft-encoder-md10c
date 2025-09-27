#pragma once

#include <Adafruit_GFX.h>
#include <vector>

struct ListItem {
  String label;
  bool selected;
};

namespace Widgets {
void drawHeader(Adafruit_GFX &tft, const String &title);
void drawList(Adafruit_GFX &tft, const std::vector<ListItem> &items, int16_t startY = 18);
void drawKeyValue(Adafruit_GFX &tft, int16_t x, int16_t y, const String &key, const String &value, bool invert = false);
}

