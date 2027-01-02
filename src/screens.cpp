// Test build only: draws the samples from design/render_mocks.py and prints every pixel
// over serial for tools/compare_screens.py. Build with: pio run -e screens
#ifdef SCREENS
#include "views.h"
#include <functional>

static const int STRIP = 24;

static void print(const char* name, const std::function<void()>& draw) {
  LGFX_Sprite strip(&lcd);
  strip.setColorDepth(16);
  Serial.printf("\n#SHOT %s\n", name);
  if (!strip.createSprite(320, STRIP)) Serial.println("#NOMEM");
  for (int top = 0; top < 240; top += STRIP) {
    viewsTarget(&strip, top);
    viewsClear();
    draw();
    for (int y = 0; y < STRIP; y++) {
      bool repeat = y > 0;
      for (int x = 0; x < 320 && repeat; x++) repeat = strip.readPixel(x, y) == strip.readPixel(x, y - 1);
      if (repeat) {
        Serial.println("R =");
        continue;
      }
      uint16_t last = strip.readPixel(0, y);
      int n = 0;
      Serial.print("R");
      for (int x = 0; x <= 320; x++) {
        uint16_t c = x < 320 ? strip.readPixel(x, y) : last ^ 1;
        if (c == last) { n++; continue; }
        Serial.printf(" %x:%d", last, n);
        last = c;
        n = 1;
      }
      Serial.println();
      yield();
    }
  }
  Serial.println("#END");
  viewsTarget(&lcd, 0);
  viewsClear();
  draw();
}

static void print(const char* name, View view, const Frame& f) {
  print(name, [&] { viewsDraw(view, f); });
}

void setup() {
  Serial.begin(460800);
  lcd.init();
  lcd.setRotation(1);
  viewsBrightness(100);
}

void loop() {
  Frame f;
  f.timeKnown = true;
  f.now.tm_year = 126; f.now.tm_mon = 11; f.now.tm_mday = 31; f.now.tm_wday = 4; f.now.tm_yday = 364;
  f.now.tm_hour = 14; f.now.tm_min = 32; f.now.tm_sec = 48;
  f.run = RUNNING; f.left = f.since = 750000; f.total = 1500000; f.done = 2; f.task = "Write report";
  uint16_t minutes[7] = {125, 175, 100, 150, 0, 0, 0};
  uint8_t sessions[7] = {5, 7, 4, 6, 0, 0, 0};
  memcpy(f.week.minutes, minutes, sizeof minutes);
  memcpy(f.week.sessions, sessions, sizeof sessions);
  print("dashboard", DASHBOARD, f);
  print("focus", FOCUS_VIEW, f);
  print("stats", STATS, f);
  print("idle", IDLE_CLOCK, f);
  Frame p = f;
  p.run = PAUSED;
  print("dashboard-paused", DASHBOARD, p);
  Frame b = f;
  b.phase = BREAK; b.left = 225000; b.since = 75000; b.total = 300000; b.done = 3; b.now.tm_min = 46;
  print("dashboard-break", DASHBOARD, b);
  // No mocks exist for the rest. They are for docs/screens.md, and for checking that
  // nothing disappears when dimmed.
  Frame r = f;
  r.run = READY; r.left = r.total; r.done = 0;
  print("dashboard-ready", DASHBOARD, r);
  Frame l = b;
  l.phase = LONG_BREAK; l.left = 600000; l.total = 900000; l.done = 4;
  print("dashboard-long-break", DASHBOARD, l);
  print("focus-paused", FOCUS_VIEW, p);
  print("focus-break", FOCUS_VIEW, b);
  static const char* const FACE[] = {"analog-classic", "analog-numbers", "analog-minimal", "analog-full"};
  for (int i = 0; i < 4; i++) {
    Frame a = r;
    a.face = (Face)i;
    print(FACE[i], ANALOG, a);
  }
  Frame t = f;
  print("analog-focus", ANALOG, t);
  t.face = FULL;
  print("analog-full-focus", ANALOG, t);
  t = b;
  t.face = NUMBERS;
  print("analog-break", ANALOG, t);
  t = p;
  t.face = MINIMAL;
  print("analog-paused", ANALOG, t);
  static Schedule s;
  scheduleParse("840\t900\t127\t1\tRead\n1020\t1080\t127\t0\tWorkout\n1140\t1200\t127\t3\tCook dinner\n"
    "1380\t420\t127\t2\tSleep\n", s);
  // At 16:32, so the next one is the workout
  Frame e = r;
  e.now.tm_hour = 16;
  e.slotCount = scheduleAhead(s, 3, e.minute(), e.slots);
  print("dashboard-schedule", DASHBOARD, e);
  print("idle-schedule", IDLE_CLOCK, e);
  static const char* const PLAN[] = {"schedule-classic", "schedule-numbers", "schedule-minimal", "schedule-full"};
  for (int i = 0; i < 4; i++) {
    e.face = (Face)i;
    print(PLAN[i], ANALOG, e);
  }
  // While cooking, with the timer on
  t = f;
  t.now.tm_hour = 19;
  t.slotCount = scheduleAhead(s, 3, t.minute(), t.slots);
  print("schedule-focus", ANALOG, t);
  print("dashboard-schedule-now", DASHBOARD, t);
  print("wifi-connecting", [] { viewsMessage("Connecting to Wi-Fi..."); });
  print("wifi-setup", [] { viewsWifiSetup("Focus-Setup", "12345678"); });
  print("address", [] { viewsMessage("Open on your computer", "http://focus.local", "or http://192.168.1.50"); });
  viewsBrightness(60);
  print("dashboard-at-60", DASHBOARD, f);
  viewsBrightness(20);
  print("dashboard-at-20", DASHBOARD, f);
  print("dashboard-break-at-20", DASHBOARD, b);
  print("stats-at-20", STATS, f);
  print("analog-at-20", ANALOG, f);
  viewsBrightness(100);
  Serial.println("#DONE");
  delay(3000);
}
#endif
