#pragma once
#include <stdint.h>

// Something to do at a set time, on some days of the week.
struct Activity {
  uint16_t start, end;  // minutes after midnight. An end before the start is on the next day.
  uint8_t days;         // the days it starts on: 1 for Monday, 2 for Tuesday, up to 64 for Sunday
  uint8_t color;        // 0 to 3
  char name[49];
};

struct Schedule {
  static const int MOST = 12;
  Activity list[MOST];
  uint8_t count = 0;
};

// Reads lines of start, end, days, color and name, with tabs between them. Returns what is
// wrong, or nullptr. `out` then has the activities before the problem.
const char* scheduleParse(const char* text, Schedule& out);

// An activity on a certain day. The times are in minutes after midnight today, so they are
// below 0 yesterday and above 1440 tomorrow.
struct Slot {
  const Activity* what;
  int16_t start, end;
};

// Finds what is going on now or starts in the next 12 hours, sorted by start. On a 12-hour dial
// this leaves no doubt about morning or evening. `weekday` is 0 for Monday, `minute` is the
// time now. Returns how many there are.
int scheduleAhead(const Schedule& s, int weekday, int minute, Slot out[Schedule::MOST]);

// The one to show by name: the last one that has started, or else the next. nullptr if none.
const Slot* scheduleShown(const Slot* slots, int count, int minute);
