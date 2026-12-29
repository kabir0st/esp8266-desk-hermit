#pragma once
#include <Arduino.h>

// Finished focus sessions wait here until the browser confirms it has saved them.
// The device itself only keeps this week's totals, for the Stats view.

struct Week {
  char monday[11] = "";  // YYYY-MM-DD, empty until the time is known
  uint16_t minutes[7] = {};
  uint8_t sessions[7] = {};
};

void historyBegin();
// False if the session could not be written.
bool historyAdd(uint32_t start, uint8_t minutes, const char* task);
uint16_t historyPending();
// The oldest waiting sessions as JSON: [[start,minutes,"task"],...]
void historySend(void (*write)(const char*));
// Drops the sessions whose start times are in `starts` ("123,456").
void historyAck(const String& starts);

const Week& historyWeek();
// Clears the totals when a new week has begun. `now` must be a valid time.
void historyRollover(time_t now);
// Replaces the totals with the browser's. Ignored for another week or while sessions wait.
void historySetWeek(const String& monday, const String& minutes, const String& sessions);
