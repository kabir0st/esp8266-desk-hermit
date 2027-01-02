#include "views.h"
#include "fonts.h"
#include "util.h"
#include <memory>
#include <new>

using namespace lgfx::v1::fonts;

// Set by viewsBrightness()
static uint32_t BG, INK, MUTED, LINE, TRACK, GREY, FOCUS_COLOR, BREAK_COLOR, ACTIVITY_COLOR[4];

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
static uint32_t gen = 1;   // goes up when everything must be redrawn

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
  // Green, yellow, purple and pink, as on the web page. Any two can be told apart, also when
  // colour blind. Purple is close to the blue of a break then, but the timer has its own arcs.
  static const uint32_t ACTIVITIES[] = {0x199e70u, 0xd6b52bu, 0x9085e9u, 0xf09cc0u};
  for (int i = 0; i < 4; i++) ACTIVITY_COLOR[i] = dim(ACTIVITIES[i], less);
}

// Remembers what was drawn, so the same content is not drawn twice.
struct Memo {
  uint32_t key = 0, g = 0;
  bool same(uint32_t k) const { return g == gen && key == k; }
  void set(uint32_t k) { key = k; g = gen; }
};

// DATE is centred above the date on the analog clock. Long text runs from the right edge instead.
enum Align : uint8_t { LEFT, CENTER, RIGHT, DATE };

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
    box.drawString(s, align == LEFT ? 0 : align == CENTER ? w / 2 - tw / 2 :
      align == DATE ? min(w - 38 - tw / 2, w - tw) : w - tw, base);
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

// The current or next activity, to show by name. All empty if there is none.
struct Upcoming {
  String name;
  char time[12] = "";  // when it starts, or when it ends once it has started
  uint32_t color = 0;

  Upcoming(const Frame& f, const lgfx::IFont& font, int width) {
    const Slot* s = scheduleShown(f.slots, f.slotCount, f.minute());
    if (!s) return;
    name = fit(s->what->name, font, width);
    color = ACTIVITY_COLOR[s->what->color];
    bool now = s->start <= f.minute();
    int t = now ? s->what->end : s->what->start;
    snprintf(time, sizeof time, "%s%02d:%02d", now ? "to " : "", t / 60 % 24, t % 60);
  }
};

static void dashboard(const Frame& f, bool fresh) {
  // The clock moves up to make room for an activity.
  static Text clocks[] = {{6, 90, 128, 35, 2, CENTER}, {6, 69, 128, 35, 2, CENTER}};
  static Text dates[] = {{6, 116, 128, 14, 5, CENTER}, {6, 94, 128, 14, 5, CENTER}};
  static Text name(6, 123, 128, 17, 5, CENTER), time(6, 144, 128, 14, 5, CENTER);
  static Memo layout;
  static Header header(156, 308);
  static Text timer(155, 95, 154, 45, 2, CENTER);
  static Bar bar{156, 114, 152, 8, 4, {}};
  static Text state(156, 144, 74, 14, 5, LEFT), total(230, 144, 78, 14, 5, RIGHT);
  static Memo weekMemo;
  char s[24];

  const Upcoming next(f, TaskSmall, 128);
  const int up = f.slotCount ? 1 : 0;
  Text &clock = clocks[up], &date = dates[up];
  if (!layout.same(1 + up)) {
    if (!fresh) out->fillScreen(BG);
    fresh = true;
    gen++;
    layout.set(1 + up);
  }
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
  if (up) {
    name.show(next.name.c_str(), TaskSmall, next.color);
    time.show(next.time, FreeSans9pt7b, MUTED);
  }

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
  static Text clock(14, 122, 292, 82, 2, CENTER), seconds(222, 192, 77, 45, 2, RIGHT);
  static Text day(22, 168, 196, 19, 6, LEFT), date(22, 192, 196, 18, 6, LEFT);
  static Text name(22, 30, 170, 22, 7, LEFT), time(196, 30, 103, 18, 6, RIGHT);
  char s[24];
  hhmm(s, f);
  clock.show(s, Digits112);
  s[0] = 0;
  if (f.timeKnown) snprintf(s, sizeof s, "%02d", f.now.tm_sec);
  seconds.show(s, Digits60, MUTED);
  day.show(f.timeKnown ? DAY[weekday(f.now)] : "", FreeSans12pt7b, MUTED);
  if (f.timeKnown) snprintf(s, sizeof s, "%d %s", f.now.tm_mday, MONTH[f.now.tm_mon]);
  date.show(s, FreeSans12pt7b, MUTED);
  const Upcoming next(f, Task, 170);
  name.show(next.name.c_str(), Task, next.color);
  time.show(next.time, FreeSans12pt7b, MUTED);
}

// ---- Analog clock

// This part draws up to 20 times a second, so it is built for speed instead of size.
#pragma GCC push_options
#pragma GCC optimize("O2")

// Everything on a dial lies on a line from its centre, so a direction and a distance place it.
struct Dir { int32_t x, y; };  // 16384 long

// Clockwise from the top. `turn` is 0 to 1.
static Dir direction(float turn) {
  float a = turn * 2 * (float)PI;
  return {(int32_t)lroundf(sinf(a) * 16384), (int32_t)lroundf(cosf(a) * -16384)};
}

// Same for minute marks 0 to 59. A table, because this is needed often and division is slow here.
static Dir markDirection(int i) {
  static const int16_t SINE[] = {
    0, 1713, 3406, 5063, 6664, 8192, 9630, 10963, 12176, 13255, 14189, 14968, 15582, 16026, 16294, 16384, 16294,
    16026, 15582, 14968, 14189, 13255, 12176, 10963, 9630, 8192, 6664, 5063, 3406, 1713, 0, -1713, -3406, -5063,
    -6664, -8192, -9630, -10963, -12176, -13255, -14189, -14968, -15582, -16026, -16294, -16384, -16294, -16026,
    -15582, -14968, -14189, -13255, -12176, -10963, -9630, -8192, -6664, -5063, -3406, -1713, 0, 1713, 3406,
    5063, 6664, 8192, 9630, 10963, 12176, 13255, 14189, 14968, 15582, 16026, 16294};
  return {SINE[i], -SINE[i + 15]};
}

// Distances are in pixels, `half` (half the width) in 1/16 pixel. From == to makes a dot.
struct Hand { int16_t from, to; uint8_t half; bool round; };

// Clockwise from `a` to `b`. `length` is 3600 for all the way round, and below 1 for nothing.
struct Arc { Dir a, b; int length; uint32_t color; };

static const int TILE_W = 128, TILE_H = 16;

// A small part of the dial, put together in memory and then sent to the screen, so nothing flickers.
// Edges are smooth. LovyanGFX can do that too, but only between whole pixels, which makes a
// slow hand wobble, and with a square root for each pixel.
struct Tile {
  int x, y, w, h;
  int cx, cy;  // centre of the dial
  uint16_t* px;

  // `cover` is 0 to 32
  static void blend(uint16_t& p, uint32_t color, int cover) {
    const uint32_t SPLIT = 0x07E0F81F;  // green apart from red and blue, so all can be mixed at once
    uint32_t c = (color >> 8 & 0xF800) | (color >> 5 & 0x07E0) | (color >> 3 & 0x1F);
    if (cover < 32) {
      uint32_t b = __builtin_bswap16(p);
      b = (b | b << 16) & SPLIT;
      c = (c | c << 16) & SPLIT;
      c = (b + ((c - b) * cover >> 5)) & SPLIT;
      c |= c >> 16;
    }
    p = __builtin_bswap16(c);
  }

  // Narrows lo..hi to about where a < k * i < b.
  static bool narrow(int32_t k, int32_t a, int32_t b, int& lo, int& hi) {
    if (k < 0) {
      k = -k;
      std::swap(a, b);
      a = -a;
      b = -b;
    }
    if (k == 0) return a < 0 && b > 0;
    lo = max<int>(lo, a / k - 1);
    hi = min<int>(hi, b / k + 2);
    return lo < hi;
  }

  void line(const Dir& d, const Hand& l, uint32_t color) const {
    // Along and across the line, 16384 per pixel
    int32_t start = l.from * 16384 - 8192, end = l.to * 16384 + 8192, side = l.half * 1024 + 8192;
    int32_t most = min(16384, l.half * 2048);
    for (int j = 0; j < h; j++) {
      int32_t dy = y + j - cy;
      int lo = x - cx, hi = lo + w;
      if (!narrow(d.y, dy * d.x - side, dy * d.x + side, lo, hi)) continue;
      if (!narrow(d.x, start - dy * d.y, end - dy * d.y, lo, hi)) continue;
      int32_t along = lo * d.x + dy * d.y, across = lo * d.y - dy * d.x;
      uint16_t* p = px + j * w + lo + cx - x;
      for (int i = lo; i < hi; i++, p++, along += d.x, across += d.y) {
        int32_t cover = min(min(along - start, end - along), min(side - abs(across), most));
        if (cover >= 512) blend(*p, color, cover >> 9);
      }
    }
  }

  // `r` is in 1/16 pixel
  void dot(const Dir& d, int distance, int r, uint32_t color) const {
    int ox = d.x * distance >> 10, oy = d.y * distance >> 10;
    for (int j = 0; j < h; j++) {
      int dy = (y + j - cy) * 16 - oy;
      if (abs(dy) > r + 16) continue;
      int lo = max(x, cx + (ox - r) / 16 - 2), hi = min(x + w, cx + (ox + r) / 16 + 3);
      for (int i = lo; i < hi; i++) {
        int dx = (i - cx) * 16 - ox;
        int cover = 16 + (r * r - dx * dx - dy * dy) / r;
        if (cover > 0) blend(px[j * w + i - x], color, min(cover, 32));
      }
    }
  }

  // Arcs on the same circle, the last on top. `across` is its diameter, or 0 to follow the edges
  // of the screen. `half` is half the width of the line, which is always 2 along the edges.
  void arcs(const Arc* list, int n, int across, int half) const {
    int farX = max(abs(x - cx), abs(x + w - cx)), farY = max(abs(y - cy), abs(y + h - cy));
    int nearX = max(0, max(x - cx, cx - x - w)), nearY = max(0, max(y - cy, cy - y - h));
    int inner = across / 2 - half - 1, outer = across / 2 + half + 2;
    if (n == 0) return;
    if (across ? farX * farX + farY * farY < inner * inner || nearX * nearX + nearY * nearY > outer * outer
               : farX < 156 && farY < 116) return;
    // Close to the band, squares are near enough to distances.
    const int square = across * across / 4, widest = across * (2 * half + 1) / 2, scale = across ? 16384 / across : 0;
    const int32_t full = half * 16384 + 8192;
    for (int j = 0; j < h; j++) {
      int dy = y + j - cy;
      if (across && (farX * farX + dy * dy < inner * inner || nearX * nearX + dy * dy > outer * outer)) continue;
      for (int i = 0; i < w; i++) {
        int dx = x + i - cx;
        int32_t band = 16384;
        if (across) {
          int off = abs(dx * dx + dy * dy - square);
          if (off > widest) continue;
          band = min<int32_t>(band, full - off * scale);
        } else if (abs(2 * dx + 1) < 313 && abs(2 * dy + 1) < 233) continue;
        for (const Arc* l = list; l < list + n; l++) {
          const Dir &a = l->a, &b = l->b;
          const int length = l->length;
          int32_t cover = band;
          if (length <= 0) continue;
          if (length < 3600) {
            int32_t afterA = a.x * dy - a.y * dx, beforeB = b.y * dx - b.x * dy;
            bool behind = a.x * dx + a.y * dy < 0;  // on the other half of the dial from `a`
            if (length < 450 && behind) continue;
            // Close to half a turn, both ends are on the same line, so each half looks at its own end.
            if (length <= 3150 || !behind)
              cover = min(cover, (length <= 1350 ? min(afterA, beforeB) : length > 2250 ? max(afterA, beforeB) :
                behind ? beforeB : afterA) + 8192);
          }
          if (cover >= 512) blend(px[j * w + i], l->color, cover >> 9);
        }
      }
    }
  }

  void hand(const Dir& d, const Hand& l, uint32_t color) const {
    if (l.from != l.to) line(d, l, color);
    if (!l.round) return;
    dot(d, l.from, l.half, color);
    if (l.from != l.to) dot(d, l.to, l.half, color);
  }
};

// Parts of a row of tiles that must be drawn again. Close ones are joined.
struct Spans {
  static const int MOST = 8;
  int lo[MOST], hi[MOST], n = 0;

  void add(int a, int b) {
    for (int i = 0; i < n;) {
      bool close = a <= hi[i] + 12 && b >= lo[i] - 12;
      if (!close && (n < MOST || i < MOST - 1)) {
        i++;
        continue;
      }
      a = min(a, lo[i]);
      b = max(b, hi[i]);
      n--;
      lo[i] = lo[n];
      hi[i] = hi[n];
      i = 0;
    }
    lo[n] = a;
    hi[n++] = b;
  }

  // Adds where a hand is between the rows y0 and y1.
  void add(const Dir& d, const Hand& l, int cx, int cy, int y0, int y1) {
    int pad = l.half / 16 + 3;
    int ax = cx + d.x * l.from / 16384, ay = cy + d.y * l.from / 16384;
    int bx = cx + d.x * l.to / 16384, by = cy + d.y * l.to / 16384;
    if (ay > by) {
      std::swap(ax, bx);
      std::swap(ay, by);
    }
    y0 -= pad;
    y1 += pad;
    if (by < y0 || ay > y1) return;
    int x0 = ay < y0 ? ax + (bx - ax) * (y0 - ay) / (by - ay) : ax;
    int x1 = by > y1 ? ax + (bx - ax) * (y1 - ay) / (by - ay) : bx;
    add(min(x0, x1) - pad, max(x0, x1) + pad + 1);
  }
};

// Distance from the centre to a rectangle around it.
static int toEdge(const Dir& d, int halfW, int halfH) {
  int across = d.x ? halfW * 16384 / abs(d.x) : 9999, down = d.y ? halfH * 16384 / abs(d.y) : 9999;
  return min(across, down);
}

enum { HOUR_HAND, MINUTE_HAND, SECOND_HAND };

static Hand handOf(Face face, int i, const Dir& d) {
  static const Hand HANDS[][3] = {
    {{-16, 60, 56, false}, {-16, 94, 40, false}, {-24, 102, 12, false}},
    {{0, 50, 44, true}, {0, 82, 28, true}, {-18, 98, 10, false}},
    {{0, 52, 88, true}, {0, 82, 64, true}, {102, 102, 104, true}},
    {{0, 62, 72, true}, {0, 92, 48, true}, {-24, 0, 14, false}},
  };
  Hand h = HANDS[face][i];
  if (face == FULL && i == SECOND_HAND) h.to = toEdge(d, 138, 98);
  return h;
}

static void drawMarks(const Tile& t, Face face) {
  // Most tiles are too far from the rim to have any.
  int farX = max(abs(t.x - t.cx), abs(t.x + t.w - t.cx)), farY = max(abs(t.y - t.cy), abs(t.y + t.h - t.cy));
  if (face == FULL ? farX < 138 && farY < 98 : farX * farX + farY * farY < 95 * 95) return;
  for (int i = 0, minute = 0; i < 60; i++, minute = minute == 4 ? 0 : minute + 1) {
    bool hour = minute == 0;
    if (face == MINIMAL && !hour) continue;
    Dir d = markDirection(i);
    int rim = face == FULL ? toEdge(d, 154, 114) : face == MINIMAL ? 102 : 111;
    int x = t.cx + d.x * rim / 16384, y = t.cy + d.y * rim / 16384;
    if (x < t.x - 24 || x > t.x + t.w + 24 || y < t.y - 24 || y > t.y + t.h + 24) continue;
    if (face == MINIMAL) {
      t.dot(d, rim, i % 15 ? 40 : 64, i % 15 ? GREY : INK);
      continue;
    }
    int from = face == FULL ? toEdge(d, hour ? 140 : 148, hour ? 100 : 108) :
      face == NUMBERS ? (hour ? 105 : 107) : (hour ? 97 : 105);
    int half = !hour ? 10 : face == FULL ? 32 : face == NUMBERS ? 20 : 36;
    t.line(d, {(int16_t)from, (int16_t)rim, (uint8_t)half, false}, hour ? INK : GREY);
  }
}

// The time the timer covers, for the minute hand on the rim and for the hour hand further in.
struct TimerArc {
  static const int32_t HOUR = 3600000, TURN = 12 * HOUR;  // ms
  int32_t at[3];              // start, now and end, on a 12-hour dial
  Dir minute[3], hour[3];     // the same as directions
  int minutesLong, minutesLeft, hoursLong, hoursLeft;  // in 1/3600 of a turn

  // `now` is where the hands are, which can be a little behind the time.
  void set(const Frame& f, int32_t now) {
    int32_t exact = ((f.now.tm_hour % 12 * 60 + f.now.tm_min) * 60 + f.now.tm_sec) * 1000 + f.ms;
    int32_t end = (f.run == PAUSED ? now : exact) + f.left;  // moves on during a pause
    int32_t start = max(exact - (int32_t)min<uint32_t>(f.since, TURN), end - TURN);
    // The rim holds one hour. A longer timer fills it until its last hour.
    int32_t rim = max(start, end - HOUR);
    minutesLong = (end - rim) / 1000;
    minutesLeft = min<int>((end - now) / 1000, 3600);
    hoursLong = (end - start) / 12000;
    hoursLeft = (end - now) / 12000;
    const int32_t times[] = {start, now, end};
    for (int i = 0; i < 3; i++) {
      at[i] = (times[i] + TURN) % TURN;
      hour[i] = direction(at[i] / (float)TURN);
      minute[i] = direction((i ? at[i] : rim + TURN) % HOUR / (float)HOUR);
    }
  }

  // More than the few seconds that pass between two updates
  bool jumped(const TimerArc& before) const {
    for (int i = 0; i < 3; i++) {
      int32_t by = abs(at[i] - before.at[i]);
      if (min(by, TURN - by) > 6000) return true;
    }
    return false;
  }
};

// The schedule on the dial: the next 12 hours, and what has passed of the current activity.
struct Plan {
  Arc arcs[2 * Schedule::MOST];
  int n = 0;

  // `now` is where the hour hand is, in seconds after midnight.
  void set(const Frame& f, int now) {
    const int HALF_DAY = 43200;
    auto onDial = [](int s) { return direction((s + 86400) % 43200 / 43200.f); };
    n = 0;
    // The passed parts go first. What starts in almost 12 hours can lie over them.
    for (bool passed : {true, false}) {
      for (int i = 0; i < f.slotCount; i++) {
        const Slot& s = f.slots[i];
        int from = s.start * 60, to = s.end * 60 - 150;  // stops early, to leave a gap before the next one
        uint32_t color = ACTIVITY_COLOR[s.what->color];
        if (passed) {
          to = min(to, now);
          color = dim(color, 40);
        } else {
          from = max(from, now);
          to = min(to, now + HALF_DAY - 300);  // a gap here too, or it would touch the current one
        }
        if (from < to) arcs[n++] = {onDial(from), onDial(to), (to - from) / 12, color};
      }
    }
  }
};

// Diameters of the arcs: 0 for along the edges of the screen, just past the hour hand, and
// between that one and the marks or numbers.
static const uint8_t RIM_ARC[] = {231, 231, 231, 0}, HOUR_ARC[] = {135, 123, 131, 161}, PLAN_ARC[] = {175, 141, 175, 181};

static void drawDial(const Tile& t, LGFX_Sprite& box, const Frame& f, const TimerArc& arc, const char* countdown,
                     const Plan& plan, const Upcoming& next) {
  t.arcs(plan.arcs, plan.n, PLAN_ARC[f.face], 3);
  if (*countdown) {
    uint32_t color = f.run == PAUSED ? GREY : accent(f), passed = dim(color, 40);
    const Arc rim[] = {{arc.minute[0], arc.minute[2], arc.minutesLong, passed}, {arc.minute[1], arc.minute[2], arc.minutesLeft, color}};
    const Arc inside[] = {{arc.hour[0], arc.hour[2], arc.hoursLong, passed}, {arc.hour[1], arc.hour[2], arc.hoursLeft, color}};
    t.arcs(rim, 2, RIM_ARC[f.face], 2);
    t.arcs(inside, 2, HOUR_ARC[f.face], 2);
  }
  drawMarks(t, f.face);
  box.setTextDatum(textdatum_t::baseline_center);
  if (f.face == NUMBERS) {
    box.setFont(&FreeSansBold12pt7b);
    box.setTextColor(INK);
    for (int i = 1; i <= 12; i++) {
      Dir d = markDirection(i % 12 * 5);
      int x = t.cx + d.x * 89 / 16384, y = t.cy + d.y * 89 / 16384 + 8;
      if (x + 16 < t.x || x - 16 > t.x + t.w || y + 2 < t.y || y - 19 > t.y + t.h) continue;
      char s[4];
      snprintf(s, sizeof s, "%d", i);
      box.drawString(s, x - t.x, y - t.y);
    }
  }
  if (f.face != FULL || t.x >= t.cx + 60 || t.x + t.w <= t.cx - 60) return;
  if (*countdown && t.y < 80 && t.y + t.h > 56) {
    box.setFont(&FreeSansBold12pt7b);
    box.setTextColor(f.run == PAUSED ? MUTED : accent(f));
    box.drawString(countdown, t.cx - t.x, 76 - t.y);
  }
  // The countdown takes the place of the activity.
  if (!*countdown && *next.time && t.y < 96 && t.y + t.h > 48) {
    box.setFont(&TaskSmall);
    box.setTextColor(next.color);
    box.drawString(next.name.c_str(), t.cx - t.x, 68 - t.y);
    box.setFont(&FreeSans9pt7b);
    box.setTextColor(MUTED);
    box.drawString(next.time, t.cx - t.x, 88 - t.y);
  }
  if (f.timeKnown && t.y < 184 && t.y + t.h > 160) {
    char s[24];
    snprintf(s, sizeof s, "%s %d %.3s", DAY3[weekday(f.now)], f.now.tm_mday, MONTH[f.now.tm_mon]);
    box.setFont(&FreeSans9pt7b);
    box.setTextColor(MUTED);
    box.drawString(s, t.cx - t.x, 178 - t.y);
  }
}

static void analogClock(const Frame& f, bool fresh) {
  static Text day(238, 92, 76, 19, 6, CENTER), number(238, 137, 76, 35, 2, CENTER), month(238, 166, 76, 19, 6, CENTER);
  static Text countdown(238, 214, 76, 18, 2, CENTER);
  // The name reaches into the empty corner of the dial.
  static Text name(208, 26, 106, 17, 5, DATE), time(238, 46, 76, 14, 5, CENTER);
  static Memo layout, dial;
  static Dir drawn[3];
  static TimerArc drawnArc;
  static Plan plan;
  static int drawnStep;
  static uint32_t drawnLeft;
  const bool full = f.face == FULL, timing = f.timeKnown && f.run != READY;

  uint32_t key = 1 + f.face * 2 + f.timeKnown + (timing ? 1 + f.phase * 2 + (f.run == PAUSED) : 0) * 16 +
    (full && f.timeKnown ? f.now.tm_yday * 128 : 0);
  const Upcoming next(f, TaskSmall, 106);
  for (int i = 0; i < f.slotCount; i++) {
    const Slot& s = f.slots[i];
    key = (key ^ ((uint32_t)(uint16_t)s.start << 16 | (uint16_t)s.end)) * 16777619u + s.what->color;
  }
  if (f.slotCount) key = hash(next.time, hash(next.name.c_str(), key));
  bool all = !dial.same(key);
  if (!all && !f.timeKnown) return;

  // The hour and minute hands move too little to redraw them every time.
  int second = (f.now.tm_hour % 12 * 60 + f.now.tm_min) * 60 + f.now.tm_sec, step = second / 2;
  bool moved = all || step != drawnStep;
  Dir dirs[3] = {drawn[0], drawn[1], direction((f.now.tm_sec + f.ms / 1000.f) / 60)};
  TimerArc arc = drawnArc;
  if (moved) {
    // The current activity is redrawn only around the hour hand, which is too little after a jump.
    if (f.slotCount && abs(step - drawnStep) > 30) all = true;
    plan.set(f, (f.now.tm_hour * 3600 + f.now.tm_min * 60 + f.now.tm_sec) / 2 * 2);
    if (timing) {
      arc.set(f, step * 2000);
      if (arc.jumped(drawnArc)) all = true;
    }
    dirs[HOUR_HAND] = direction(step * 2 / 43200.f);
    dirs[MINUTE_HAND] = direction(step * 2 % 3600 / 3600.f);
  }

  std::unique_ptr<uint16_t[]> px(new (std::nothrow) uint16_t[TILE_W * TILE_H]);
  if (!px) return;  // out of memory: try again next time
  if (!layout.same(1 + full)) {
    if (!fresh) out->fillScreen(BG);
    gen++;
    layout.set(1 + full);
  }
  if (all) {
    dial.set(key);
    name.memo.g = 0;
  }

  char s[8] = "";
  if (timing) mmss(s, f.left);
  uint32_t leftNow = (f.left + 999) / 1000;
  bool newLeft = full && timing && leftNow != drawnLeft;
  // Everything that moved, where it was and where it is now
  struct { Dir d; Hand h; } changes[20];
  int changed = 0;
  auto change = [&](const Dir& d, const Hand& h) { changes[changed++] = {d, h}; };
  Hand hands[3];
  for (int i = HOUR_HAND; i <= SECOND_HAND; i++) {
    hands[i] = handOf(f.face, i, dirs[i]);
    if (!moved && i != SECOND_HAND) continue;
    change(drawn[i], handOf(f.face, i, drawn[i]));
    change(dirs[i], hands[i]);
  }
  if (timing && moved) {
    // The ends of the arcs, as short hands across them
    const int16_t inside = HOUR_ARC[f.face] / 2;
    for (const TimerArc* t : {&drawnArc, &arc}) {
      for (int i = 0; i < 3; i++) {
        const Dir& d = t->minute[i];
        if (full) change(d, {(int16_t)toEdge(d, 154, 114), (int16_t)toEdge(d, 160, 120), 16, false});
        else change(d, {112, 119, 16, false});
        change(t->hour[i], {(int16_t)(inside - 3), (int16_t)(inside + 4), 16, false});
      }
    }
  }

  if (f.slotCount && moved) {
    // The schedule changes at the hour hand. Wide enough for the gap behind it.
    const int16_t ring = PLAN_ARC[f.face] / 2;
    for (const Dir& d : {drawn[HOUR_HAND], dirs[HOUR_HAND]}) change(d, {(int16_t)(ring - 4), (int16_t)(ring + 5), 48, false});
  }

  LGFX_Sprite box(out);
  const int left = 0, right = full ? 320 : 237, cx = full ? 160 : 118, cy = 120;
  for (int y = 0; y < 240; y += TILE_H) {
    if (y + TILE_H <= top || y >= top + out->height()) continue;
    Spans spans, at[3];
    for (int i = HOUR_HAND; i <= SECOND_HAND; i++) at[i].add(dirs[i], hands[i], cx, cy, y, y + TILE_H);
    if (all) spans.add(left, right);
    for (int i = 0; i < changed && !all; i++) spans.add(changes[i].d, changes[i].h, cx, cy, y, y + TILE_H);
    if (newLeft && y < 80 && y + TILE_H > 56) spans.add(cx - 38, cx + 38);
    for (int n = 0; n < spans.n; n++) {
      int hi = min(spans.hi[n], right);
      for (int x = max(spans.lo[n], left); x < hi; x += TILE_W) {
        Tile t{x, y, min(TILE_W, hi - x), TILE_H, cx, cy, px.get()};
        box.setBuffer(px.get(), t.w, t.h, 16);
        box.fillScreen(BG);
        drawDial(t, box, f, arc, s, plan, next);
        if (f.timeKnown) {
          for (int i = HOUR_HAND; i <= SECOND_HAND; i++) {
            if (at[i].n && at[i].lo[0] < x + t.w && at[i].hi[0] > x)
              t.hand(dirs[i], hands[i], i == SECOND_HAND ? FOCUS_COLOR : INK);
          }
          if (f.face != MINIMAL) t.dot(dirs[0], 0, f.face == NUMBERS ? 64 : 88, FOCUS_COLOR);
        }
        box.pushSprite(x, y - top);
      }
    }
  }
  memcpy(drawn, dirs, sizeof drawn);
  drawnArc = arc;
  drawnStep = step;
  drawnLeft = leftNow;

  if (full) return;
  countdown.show(s, FreeSansBold12pt7b, f.run == PAUSED ? MUTED : accent(f));
  name.show(next.name.c_str(), TaskSmall, next.color);
  time.show(next.time, FreeSans9pt7b, MUTED);
  s[0] = 0;
  day.show(f.timeKnown ? DAY3[weekday(f.now)] : "", FreeSans12pt7b, MUTED);
  if (f.timeKnown) snprintf(s, sizeof s, "%d", f.now.tm_mday);
  number.show(s, FreeSansBold24pt7b);
  if (f.timeKnown) snprintf(s, sizeof s, "%.3s", MONTH[f.now.tm_mon]);
  month.show(s, FreeSans12pt7b, MUTED);
}

#pragma GCC pop_options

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
    case ANALOG: analogClock(f, fresh); break;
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
