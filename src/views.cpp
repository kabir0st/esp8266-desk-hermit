#include "views.h"
#include "fonts.h"
#include "util.h"

using namespace lgfx::v1::fonts;

// Set by viewsBrightness()
static uint32_t BG, INK, MUTED, LINE, TRACK, GREY, FOCUS_COLOR, BREAK_COLOR;

static const char* const DAY2[] = {"Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"};
static const char* const DAY3[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
static const char* const DAY[] = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"};
static const char* const MONTH[] = {"January", "February", "March", "April", "May", "June",
  "July", "August", "September", "October", "November", "December"};
static const char* const PHASE[] = {"Focus", "Break", "Long break"};

LGFX lcd;
static LovyanGFX* out = &lcd;
static int top = 0;
static int shown = -1;     // view on the screen, -1 for none
static uint8_t gen = 1;    // goes up when everything must be redrawn

void viewsTarget(LovyanGFX* target, int t) { out = target; top = t; }
void viewsClear() { shown = -1; }

static uint32_t dim(uint32_t color, int percent) {
  uint32_t out = 0;
  for (int shift = 0; shift < 24; shift += 8) out |= ((color >> shift & 255) * percent + 50) / 100 << shift;
  return out;
}

void viewsBrightness(uint8_t percent) {
  // Same colours as design/render_mocks.py
  BG = dim(0x0e0f12u, percent);
  INK = dim(0xf2f0eau, percent);
  MUTED = dim(0xa0a4adu, percent);
  // Bars and lines are dimmed less than text, or they would blend into each other.
  int less = percent + (100 - percent) / 5;
  GREY = dim(0x7d828du, less);
  FOCUS_COLOR = dim(0xe2632fu, less);
  BREAK_COLOR = dim(0x3987e5u, less);
  LINE = dim(0x2c3038u, less);
  TRACK = dim(0x343943u, less);
}

// Remembers what was drawn, so the same content is not drawn twice.
struct Memo {
  uint32_t key = 0;
  uint8_t g = 0;
  bool same(uint32_t k) const { return g == gen && key == k; }
  void set(uint32_t k) { key = k; g = gen; }
};

static uint32_t hash(const char* s, uint32_t h = 2166136261u) {
  while (*s) h = (h ^ (uint8_t)*s++) * 16777619u;
  return h;
}

enum Align : uint8_t { LEFT, CENTER, RIGHT };

// One line of text in a fixed box. Drawn off-screen first, so it never flickers.
struct Text {
  int16_t x, y, w, h, base;  // base: baseline, measured from y
  Align align;
  Memo memo;

  Text(int16_t x_, int16_t baseline, int16_t w_, int16_t up, int16_t down, Align a)
    : x(x_), y(baseline - up), w(w_), h(up + down), base(up), align(a) {}

  void show(const char* s, const lgfx::IFont& font, uint32_t fg = INK, uint32_t bg = BG) {
    uint32_t key = hash(s) ^ fg * 31 ^ bg * 131 ^ (uint32_t)(uintptr_t)&font;
    if (memo.same(key)) return;
    LGFX_Sprite box(out);
    box.setColorDepth(1);
    if (!box.createSprite(w, h)) return;  // out of memory: try again next time
    box.setPaletteColor(0, bg);
    box.setPaletteColor(1, fg);
    box.fillScreen(0);
    box.setFont(&font);
    box.setTextColor(1);
    box.setTextWrap(false);
    box.setTextDatum(textdatum_t::baseline_left);
    int tw = box.textWidth(s);
    box.drawString(s, align == LEFT ? 0 : align == CENTER ? w / 2 - tw / 2 : w - tw, base);
    box.pushSprite(x, y - top);
    memo.set(key);
  }
};

struct Bar {
  int16_t x, y, w, h, r;
  Memo memo;

  void show(int fill, uint32_t color) {
    uint32_t key = (color << 9) ^ fill ^ 0x80000000u;
    if (memo.same(key)) return;
    LGFX_Sprite box(out);
    box.setColorDepth(2);
    if (!box.createSprite(w, h)) return;
    box.setPaletteColor(0, BG);
    box.setPaletteColor(1, TRACK);
    box.setPaletteColor(2, color);
    box.fillScreen(0);
    box.fillRoundRect(0, 0, w, h, r, 1);
    if (fill > 0) box.fillRoundRect(0, 0, fill, h, r, 2);
    box.pushSprite(x, y - top);
    memo.set(key);
  }

  void progress(const Frame& f, uint32_t color) {
    uint32_t gone = f.total > f.left ? f.total - f.left : 0;
    int fill = f.total ? (uint64_t)gone * w / f.total : 0;
    show(f.run == READY ? 0 : max<int>(h, fill), color);
  }
};

// Focus sessions until the long break: filled = done, ring = now, dim = to come.
// Hidden in the long break, when the set is complete.
struct Dots {
  int16_t right, cy;
  Memo memo;

  void show(uint8_t done, Phase phase) {
    uint32_t key = done * 8 + phase + 1;
    if (memo.same(key)) return;
    LGFX_Sprite box(out);
    box.setColorDepth(2);
    if (!box.createSprite(59, 11)) return;
    box.setPaletteColor(0, BG);
    box.setPaletteColor(1, FOCUS_COLOR);
    box.setPaletteColor(2, TRACK);
    box.fillScreen(0);
    for (int i = 0; i < 4 && phase != LONG_BREAK; i++) {
      int cx = 5 + i * 16;
      bool now = i == done && phase == FOCUS;
      box.fillCircle(cx, 5, 5, i < done || now ? 1 : 2);
      if (now) box.fillCircle(cx, 5, 3, 0);
    }
    box.pushSprite(right - 58, cy - 5 - top);
    memo.set(key);
  }
};

static void vline(int x, int y0, int y1) { out->drawFastVLine(x, y0 - top, y1 - y0 + 1, LINE); }
static void hline(int x0, int x1, int y) { out->drawFastHLine(x0, y - top, x1 - x0 + 1, LINE); }

static void mmss(char s[8], uint32_t ms) {
  uint32_t sec = (ms + 999) / 1000;
  snprintf(s, 8, "%02u:%02u", (unsigned)(sec / 60 % 100), (unsigned)(sec % 60));
}

static void hhmm(char s[8], const Frame& f) {
  if (f.timeKnown) snprintf(s, 8, "%02d:%02d", f.now.tm_hour, f.now.tm_min);
  else strcpy(s, "--:--");
}

static void hm(char s[12], unsigned minutes) { snprintf(s, 12, "%uh%02u", minutes / 60, minutes % 60); }

static uint32_t accent(const Frame& f) { return f.phase == FOCUS ? FOCUS_COLOR : BREAK_COLOR; }

// Phase name with its colour mark, and the dots.
struct Header {
  int16_t x;
  Text name;
  Dots dots;
  Memo mark;

  Header(int16_t left, int16_t right)
    : x(left), name(left + 12, 30, 100, 14, 5, LEFT), dots{right, 24, {}} {}

  void show(const Frame& f) {
    if (!mark.same(f.phase + 1)) {
      out->fillRoundRect(x, 17 - top, 5, 15, 2, accent(f));
      mark.set(f.phase + 1);
      name.memo.g = dots.memo.g = 0;
    }
    // "Long break" needs the room of the first dot, so it goes on last.
    if (f.phase == LONG_BREAK) dots.show(f.done, f.phase);
    name.show(PHASE[f.phase], FreeSansBold9pt7b);
    if (f.phase != LONG_BREAK) dots.show(f.done, f.phase);
  }
};

static void dashboard(const Frame& f, bool fresh) {
  static Text clock(6, 90, 128, 35, 2, CENTER), date(6, 116, 128, 14, 5, CENTER);
  static Header header(156, 308);
  static Text timer(155, 95, 154, 45, 2, CENTER);
  static Bar bar{156, 114, 152, 8, 4, {}};
  static Text state(156, 144, 74, 14, 5, LEFT), total(230, 144, 78, 14, 5, RIGHT);
  static Memo weekMemo;
  char s[24];

  if (fresh) {
    vline(140, 16, 148);
    hline(12, 307, 164);
  }
  hhmm(s, f);
  clock.show(s, FreeSansBold24pt7b);
  s[0] = 0;
  int today = weekday(f.now);
  if (f.timeKnown) snprintf(s, sizeof s, "%s %d %.3s", DAY3[today], f.now.tm_mday, MONTH[f.now.tm_mon]);
  date.show(s, FreeSans9pt7b, MUTED);

  bool paused = f.run == PAUSED;
  header.show(f);
  mmss(s, f.left);
  timer.show(s, Digits60, paused ? MUTED : INK);
  bar.progress(f, paused ? GREY : accent(f));
  if (paused) state.show("Paused", FreeSansBold9pt7b);
  else state.show(f.run == RUNNING ? "Running" : "Ready", FreeSans9pt7b, MUTED);
  char t[8];
  mmss(t, f.total);
  snprintf(s, sizeof s, "of %s", t);
  total.show(s, FreeSans9pt7b, MUTED);

  uint32_t key = f.timeKnown ? f.now.tm_year * 400 + f.now.tm_yday + 1 : 1;
  if (weekMemo.same(key)) return;
  for (int i = 0; i < 7; i++) {
    int cx = 34 + 42 * i;
    bool now = f.timeKnown && i == today;
    out->fillRoundRect(cx - 19, 173 - top, 38, 58, 8, now ? INK : BG);
    Text(cx - 17, 194, 34, 14, 2, CENTER).show(DAY2[i], FreeSans9pt7b, now ? BG : MUTED, now ? INK : BG);
    if (!f.timeKnown) continue;
    snprintf(s, sizeof s, "%d", addDays(f.now, i - today).tm_mday);
    Text(cx - 17, 221, 34, 18, 2, CENTER)
      .show(s, FreeSansBold12pt7b, now ? BG : i > 4 ? MUTED : INK, now ? INK : BG);
  }
  weekMemo.set(key);
}

// Shortens to `width`, cutting between letters even when a letter is several bytes.
static String fit(const char* text, const lgfx::IFont& font, int width) {
  String s = text;
  if (lcd.textWidth(s, &font) <= width) return s;
  while (s.length()) {
    size_t n = s.length() - 1;
    while (n && ((uint8_t)s[n] & 0xC0) == 0x80) n--;
    s.remove(n);
    s.trim();
    if (lcd.textWidth(s + "...", &font) <= width) break;
  }
  return s + "...";
}

static void focusView(const Frame& f) {
  static Header header(16, 304);
  static Text timer(14, 140, 292, 82, 2, CENTER);
  static Bar bar{16, 168, 288, 12, 6, {}};
  static Text task(16, 216, 290, 22, 7, LEFT);
  char s[8];
  bool paused = f.run == PAUSED;
  header.show(f);
  mmss(s, f.left);
  timer.show(s, Digits112, paused ? MUTED : INK);
  bar.progress(f, paused ? GREY : accent(f));
  if (paused) task.show("Paused", Task);
  else task.show(fit(f.task, Task, 288).c_str(), Task);
}

static void statsView(const Frame& f, bool fresh) {
  static Memo memo;
  uint32_t key = 7 + weekday(f.now) + f.timeKnown * 8;
  for (int i = 0; i < 7; i++) key = key * 31 + f.week.minutes[i] * 64 + f.week.sessions[i];
  if (memo.same(key)) return;
  if (!fresh) out->fillScreen(BG);
  gen++;  // redraw every part below
  int today = f.timeKnown ? weekday(f.now) : -1;
  unsigned sum = 0, most = 60;
  for (uint16_t m : f.week.minutes) {
    sum += m;
    most = max<unsigned>(most, m);
  }
  char s[24];
  vline(140, 16, 223);
  Text(16, 30, 116, 14, 5, LEFT).show("Today", FreeSans9pt7b, MUTED);
  hm(s, today < 0 ? 0 : f.week.minutes[today]);
  Text(16, 66, 116, 26, 2, LEFT).show(s, FreeSansBold18pt7b);
  int n = today < 0 ? 0 : f.week.sessions[today];
  snprintf(s, sizeof s, "%d session%s", n, n == 1 ? "" : "s");
  Text(16, 90, 116, 14, 5, LEFT).show(s, FreeSans9pt7b, MUTED);
  Text(16, 172, 116, 14, 5, LEFT).show("This week", FreeSans9pt7b, MUTED);
  hm(s, sum);
  Text(16, 198, 116, 18, 2, LEFT).show(s, FreeSansBold12pt7b);
  for (int i = 0; i < 7; i++) {
    int y = 34 + 30 * i;
    bool now = i == today, past = i <= today;
    const lgfx::IFont& font = now ? (const lgfx::IFont&)FreeSansBold9pt7b : FreeSans9pt7b;
    Text(154, y, 30, 14, 5, LEFT).show(DAY2[i], font, past ? INK : MUTED);
    if (!past) continue;
    int w = (68 * f.week.minutes[i] + most / 2) / most;
    if (w) out->fillRoundRect(186, y - 12 - top, w, 12, min(3, w / 2), now ? FOCUS_COLOR : GREY);
    hm(s, f.week.minutes[i]);
    Text(256, y, 52, 14, 2, RIGHT).show(s, font);
  }
  memo.set(key);
}

static void idleClock(const Frame& f) {
  static Text clock(14, 146, 292, 82, 2, CENTER), date(8, 190, 304, 19, 6, CENTER);
  char s[40];
  hhmm(s, f);
  clock.show(s, Digits112);
  s[0] = 0;
  if (f.timeKnown)
    snprintf(s, sizeof s, "%s %d %s", DAY[weekday(f.now)], f.now.tm_mday, MONTH[f.now.tm_mon]);
  date.show(s, FreeSans12pt7b, MUTED);
}

void viewsDraw(View view, const Frame& f) {
  out->startWrite();
  bool fresh = shown != view;
  if (fresh) {
    out->fillScreen(BG);
    gen++;
    shown = view;
  }
  switch (view) {
    case DASHBOARD: dashboard(f, fresh); break;
    case FOCUS_VIEW: focusView(f); break;
    case STATS: statsView(f, fresh); break;
    case IDLE_CLOCK: idleClock(f); break;
  }
  out->endWrite();
}

void viewsMessage(const char* title, const char* line1, const char* line2) {
  viewsClear();
  gen++;
  out->fillScreen(BG);
  Text(16, 100, 296, 22, 7, LEFT).show(title, Task);
  Text(16, 134, 296, 19, 6, LEFT).show(line1, FreeSans12pt7b, MUTED);
  Text(16, 164, 296, 19, 6, LEFT).show(line2, FreeSans12pt7b, MUTED);
}

void viewsWifiSetup(const char* network, const char* password) {
  viewsClear();
  gen++;
  out->fillScreen(BG);
  Text(16, 34, 296, 22, 7, LEFT).show("Connect to Wi-Fi", Task);
  String code = String("WIFI:T:WPA;S:") + network + ";P:" + password + ";;";
  out->fillRect(16, 56 - top, 136, 136, 0xffffffu);
  out->qrcode(code.c_str(), 22, 62 - top, 124, 4);
  Text(168, 76, 144, 14, 5, LEFT).show("Scan, or join", FreeSans9pt7b, MUTED);
  Text(168, 100, 144, 14, 5, LEFT).show(network, FreeSansBold9pt7b);
  Text(168, 132, 144, 14, 5, LEFT).show("Password", FreeSans9pt7b, MUTED);
  Text(168, 156, 144, 14, 5, LEFT).show(password, FreeSansBold9pt7b);
  Text(16, 220, 296, 14, 5, LEFT).show("Then open 192.168.4.1", FreeSans9pt7b, MUTED);
}
