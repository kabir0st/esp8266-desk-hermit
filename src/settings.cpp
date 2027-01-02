#include "settings.h"
#include "util.h"
#include <LittleFS.h>
#include <memory>
#include <new>

static const char PATH[] = "/settings.txt";
static const char SCHEDULE[] = "/schedule.tsv";

Settings settings;
static uint32_t changedAt = 0;
static bool dirty = false;

Schedule schedule;
uint32_t scheduleVersion = hash("");

const char* scheduleSave(const String& text) {
  std::unique_ptr<Schedule> s(new (std::nothrow) Schedule);
  if (!s) return "The tracker is out of memory. Try again";
  const char* problem = scheduleParse(text.c_str(), *s);
  if (problem) return problem;
  String clean;
  for (int i = 0; i < s->count; i++) {
    const Activity& a = s->list[i];
    clean += String(a.start) + "\t" + a.end + "\t" + a.days + "\t" + a.color + "\t" + a.name + "\n";
  }
  if (!replaceFile(SCHEDULE, clean)) return "The tracker could not save the schedule. Its storage may be full";
  schedule = *s;
  scheduleVersion = hash(clean.c_str());
  return nullptr;
}

void settingsBegin() {
  File f = LittleFS.open(PATH, "r");
  while (f && f.available()) {
    String line = f.readStringUntil('\n');
    int eq = line.indexOf('=');
    if (eq < 0) continue;
    String key = line.substring(0, eq), value = line.substring(eq + 1);
    if (key == "focus") settings.minutes[0] = constrain(value.toInt(), 1, 90);
    else if (key == "break") settings.minutes[1] = constrain(value.toInt(), 1, 90);
    else if (key == "long") settings.minutes[2] = constrain(value.toInt(), 1, 90);
    else if (key == "view") settings.view = constrain(value.toInt(), 0, 4);
    else if (key == "face") settings.face = constrain(value.toInt(), 0, 3);
    else if (key == "flip") settings.flip = value == "1";
    else if (key == "brightness") settings.brightness = constrain(value.toInt(), 20, 100);
    else if (key == "task") settings.task = value;
    else if (key == "owner") settings.owner = value;
    else if (key == "ownerHost") settings.ownerHost = value;
  }
  f = LittleFS.open(SCHEDULE, "r");
  if (f) {
    String text = f.readString();
    scheduleParse(text.c_str(), schedule);
    scheduleVersion = hash(text.c_str());
  }
}

void settingsChanged() {
  dirty = true;
  changedAt = millis();
}

void settingsLoop() {
  if (!dirty || millis() - changedAt < 1500) return;
  dirty = false;
  replaceFile(PATH, String("focus=") + settings.minutes[0] + "\nbreak=" + settings.minutes[1] +
    "\nlong=" + settings.minutes[2] + "\nview=" + settings.view + "\nface=" + settings.face + "\nflip=" + (settings.flip ? 1 : 0) +
    "\nbrightness=" + settings.brightness + "\ntask=" + settings.task + "\nowner=" + settings.owner + "\nownerHost=" + settings.ownerHost + "\n");
}
