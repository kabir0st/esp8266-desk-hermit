#pragma once
#include "display.h"
#include "history.h"
#include "pomodoro.h"
#include <time.h>

enum View : uint8_t { DASHBOARD, FOCUS_VIEW, STATS, IDLE_CLOCK };

// Everything a view can show.
struct Frame {
  bool timeKnown = false;
  tm now = {};
  Phase phase = FOCUS;
  Run run = READY;
  uint32_t left = 0, total = 0;  // ms
  uint8_t done = 0;
  const char* task = "";
  Week week;
};

// Draws only what changed since the last call.
void viewsDraw(View view, const Frame& frame);
// 20 to 100. Must be called once before drawing. The display has no backlight pin, so this
// darkens the colours instead. Call viewsClear() afterwards to redraw what is on the screen.
void viewsBrightness(uint8_t percent);
// Makes the next viewsDraw() start from an empty screen.
void viewsClear();
void viewsWifiSetup(const char* network, const char* password);
void viewsMessage(const char* title, const char* line1 = "", const char* line2 = "");
// Draws somewhere other than the screen, `top` pixels down. Used by the screens test build.
void viewsTarget(LovyanGFX* target, int top);
