// Test build only: draws the samples from design/render_mocks.py and prints every pixel
// over serial for tools/compare_screens.py. Build with: pio run -e screens
#ifdef SCREENS
#include "views.h"

static const int STRIP = 24;

static void print(const char* name, View view, const Frame& f) {
  LGFX_Sprite strip(&lcd);
  strip.setColorDepth(16);
  Serial.printf("\n#SHOT %s\n", name);
  if (!strip.createSprite(320, STRIP)) Serial.println("#NOMEM");
  for (int top = 0; top < 240; top += STRIP) {
    viewsTarget(&strip, top);
    viewsClear();
    viewsDraw(view, f);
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
  viewsDraw(view, f);
}

void setup() {
  Serial.begin(460800);
  lcd.init();
  lcd.setRotation(1);
}

void loop() {
  Frame f;
  f.timeKnown = true;
  f.now.tm_year = 126; f.now.tm_mon = 11; f.now.tm_mday = 31; f.now.tm_wday = 4; f.now.tm_yday = 364;
  f.now.tm_hour = 14; f.now.tm_min = 32;
  f.run = RUNNING; f.left = 750000; f.total = 1500000; f.done = 2; f.task = "Write report";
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
  b.phase = BREAK; b.left = 225000; b.total = 300000; b.done = 3; b.now.tm_min = 46;
  print("dashboard-break", DASHBOARD, b);
  Serial.println("#DONE");
  delay(3000);
}
#endif
