#include "history.h"
#include "util.h"
#include <LittleFS.h>

static const char QUEUE[] = "/queue.tsv";  // start \t minutes \t task
static const char WEEK[] = "/week.txt";    // monday, then minutes and sessions for each day
static const int BATCH = 25;

static Week week;
static uint16_t waiting = 0;

// Reads the next complete line. A line cut short by a power loss is skipped.
static bool nextSession(File& f, uint32_t& start, uint8_t& minutes, String& task) {
  while (f.available()) {
    String line = f.readStringUntil('\n');
    int a = line.indexOf('\t'), b = line.indexOf('\t', a + 1);
    if (a < 1 || b < 0) continue;
    start = strtoul(line.c_str(), nullptr, 10);
    minutes = line.substring(a + 1, b).toInt();
    task = line.substring(b + 1);
    if (start && minutes) return true;
  }
  return false;
}

static void countWaiting() {
  waiting = 0;
  File f = LittleFS.open(QUEUE, "r");
  if (!f) return;
  uint32_t s;
  uint8_t m;
  String t;
  while (nextSession(f, s, m, t)) waiting++;
}

static void mondayOf(time_t t, char out[11]) {
  tm now = *localtime(&t);
  tm mon = addDays(now, -weekday(now));
  strftime(out, 11, "%Y-%m-%d", &mon);
}

static void saveWeek() {
  String s = String(week.monday) + "\n";
  for (int i = 0; i < 7; i++) s += String(week.minutes[i]) + " " + week.sessions[i] + "\n";
  replaceFile(WEEK, s);
}

void historyBegin() {
  File f = LittleFS.open(WEEK, "r");
  if (f) {
    String monday = f.readStringUntil('\n');
    if (monday.length() == 10) {
      strcpy(week.monday, monday.c_str());
      for (int i = 0; i < 7; i++) {
        String line = f.readStringUntil('\n');
        week.minutes[i] = line.toInt();
        week.sessions[i] = line.substring(line.indexOf(' ') + 1).toInt();
      }
    }
    f.close();
  }
  countWaiting();
}

bool historyAdd(uint32_t start, uint8_t minutes, const char* task) {
  char monday[11];
  mondayOf(start, monday);
  if (!strcmp(monday, week.monday)) {
    time_t t = start;
    int day = weekday(*localtime(&t));
    week.minutes[day] += minutes;
    week.sessions[day]++;
    saveWeek();
  }
  File f = LittleFS.open(QUEUE, "a");
  if (!f) return false;
  // Starts with a newline too, in case a power cut left the previous line unfinished.
  String line = String("\n") + start + "\t" + minutes + "\t" + task + "\n";
  bool ok = f.print(line) == line.length();
  f.close();
  countWaiting();
  return ok;
}

uint16_t historyPending() { return waiting; }

void historySend(void (*write)(const char*)) {
  write("[");
  File f = LittleFS.open(QUEUE, "r");
  uint32_t s;
  uint8_t m;
  String t;
  for (int n = 0; f && n < BATCH && nextSession(f, s, m, t); n++) {
    String row = String(n ? "," : "") + "[" + s + "," + m + ",\"" + jsonEscape(t.c_str()) + "\"]";
    write(row.c_str());
  }
  write("]");
}

void historyAck(const String& starts) {
  String done = "," + starts + ",", keep;
  {
    File f = LittleFS.open(QUEUE, "r");
    uint32_t s;
    uint8_t m;
    String t;
    while (f && nextSession(f, s, m, t))
      if (done.indexOf("," + String(s) + ",") < 0) keep += String(s) + "\t" + m + "\t" + t + "\n";
  }
  if (keep.length()) replaceFile(QUEUE, keep);
  else LittleFS.remove(QUEUE);
  countWaiting();
}

const Week& historyWeek() { return week; }

void historyRollover(time_t now) {
  char monday[11];
  mondayOf(now, monday);
  if (!strcmp(monday, week.monday)) return;
  week = Week();
  strcpy(week.monday, monday);
  saveWeek();
}

static bool parse7(const String& s, uint16_t out[7]) {
  int at = 0;
  for (int i = 0; i < 7; i++) {
    if (at < 0 || at >= (int)s.length()) return false;
    out[i] = constrain(s.substring(at).toInt(), 0, 1440);
    int comma = s.indexOf(',', at);
    at = comma < 0 ? -1 : comma + 1;
  }
  return true;
}

void historySetWeek(const String& monday, const String& minutes, const String& sessions) {
  uint16_t m[7], n[7];
  if (waiting || monday != week.monday || !parse7(minutes, m) || !parse7(sessions, n)) return;
  bool changed = false;
  for (int i = 0; i < 7; i++) {
    changed |= week.minutes[i] != m[i] || week.sessions[i] != n[i];
    week.minutes[i] = m[i];
    week.sessions[i] = n[i];
  }
  if (changed) saveWeek();
}
