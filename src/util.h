#pragma once
#include <Arduino.h>
#include <time.h>

inline bool timeKnown(time_t t) { return t > 1700000000; }

// Monday = 0
inline int weekday(const tm& t) { return (t.tm_wday + 6) % 7; }

// Local date `days` after `t`. Goes through noon, so clock changes cannot shift it.
inline tm addDays(tm t, int days) {
  t.tm_mday += days;
  t.tm_hour = 12;
  t.tm_min = t.tm_sec = 0;
  t.tm_isdst = -1;
  mktime(&t);
  return t;
}

inline uint32_t hash(const char* s, uint32_t h = 2166136261u) {
  while (*s) h = (h ^ (uint8_t)*s++) * 16777619u;
  return h;
}

String jsonEscape(const char* s);
// Removes control characters and cuts to `maxBytes` without splitting a letter.
String cleanText(const String& s, size_t maxBytes);
// Writes through a temporary file, so a power cut leaves the old or the new content.
bool replaceFile(const char* path, const String& content);
