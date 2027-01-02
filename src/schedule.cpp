#include "schedule.h"
#include <stdlib.h>
#include <string.h>

static const int DAY = 1440, HALF_DAY = 720;

static int lengthOf(const Activity& a) { return (a.end - a.start + DAY) % DAY; }

// Copies up to the end of the line, without splitting a letter or keeping control characters.
// Returns where the next line starts.
static const char* readName(const char* s, char* out, size_t size) {
  const char* end = s + strcspn(s, "\n");
  const char* next = *end ? end + 1 : end;
  while (s < end && (uint8_t)*s <= ' ') s++;
  size_t n = end - s;
  if (n >= size) {
    n = size - 1;
    while (n && ((uint8_t)s[n] & 0xC0) == 0x80) n--;
  }
  while (n && (uint8_t)s[n - 1] <= ' ') n--;
  for (size_t i = 0; i < n; i++) out[i] = (uint8_t)s[i] < ' ' || s[i] == 0x7F ? ' ' : s[i];
  out[n] = 0;
  return next;
}

const char* scheduleParse(const char* s, Schedule& out) {
  static const unsigned long HIGHEST[] = {DAY - 1, DAY - 1, 127, 3};
  out.count = 0;
  while (*s) {
    if (out.count == Schedule::MOST) return "The schedule is full";
    unsigned long n[4];
    for (int i = 0; i < 4; i++) {
      char* end;
      n[i] = strtoul(s, &end, 10);
      if (end == s || *end != '\t' || n[i] > HIGHEST[i]) return "The schedule could not be read";
      s = end + 1;
    }
    Activity& a = out.list[out.count];
    a.start = n[0];
    a.end = n[1];
    a.days = n[2];
    a.color = n[3];
    s = readName(s, a.name, sizeof a.name);
    if (!a.name[0]) return "Give the activity a name";
    if (!a.days) return "Choose at least one day";
    if (lengthOf(a) < 5 || lengthOf(a) > HALF_DAY)
      return "An activity can last from 5 minutes to 12 hours. Check the start and end";
    out.count++;
  }
  return nullptr;
}

int scheduleAhead(const Schedule& s, int weekday, int minute, Slot out[Schedule::MOST]) {
  int n = 0;
  for (int i = 0; i < s.count; i++) {
    const Activity& a = s.list[i];
    // At most one of these days fits, because no activity is longer than 12 hours.
    for (int day = -1; day <= 1; day++) {
      int start = a.start + day * DAY, end = start + lengthOf(a);
      if (!(a.days >> (weekday + day + 7) % 7 & 1) || end <= minute || start >= minute + HALF_DAY) continue;
      int at = n++;
      for (; at && out[at - 1].start > start; at--) out[at] = out[at - 1];
      out[at] = {&a, (int16_t)start, (int16_t)end};
      break;
    }
  }
  return n;
}

const Slot* scheduleShown(const Slot* slots, int count, int minute) {
  const Slot* shown = count ? slots : nullptr;
  for (int i = 1; i < count && slots[i].start <= minute; i++) shown = &slots[i];
  return shown;
}
