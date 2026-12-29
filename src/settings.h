#pragma once
#include <Arduino.h>

struct Settings {
  uint8_t minutes[3] = {25, 5, 15};
  uint8_t view = 0;
  uint8_t face = 0;  // of the analog clock
  bool flip = false;
  uint8_t brightness = 100;  // percent, 20 to 100
  String task;
  String owner;      // the browser that keeps the history
  String ownerHost;  // the address it used to open the page
};

extern Settings settings;

void settingsBegin();
void settingsChanged();  // saves a little later, so quick changes cost one write
void settingsLoop();
