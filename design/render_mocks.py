"""Renders the design mocks as PNGs. Nothing here runs on the device.

Usage: LGFX_FONTS=<.../lgfx/Fonts> python3 design/render_mocks.py
LGFX_FONTS can be left out once PlatformIO has downloaded LovyanGFX into .pio/.
"""
import os
import subprocess
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

from gfxfont import GFXFont

HERE = Path(__file__).resolve().parent
W, H, ZOOM = 320, 240, 3


def rgb(h):
    """Colour as the panel shows it: 16-bit, so the low bits are lost."""
    r, g, b = (int(h[i:i + 2], 16) for i in (0, 2, 4))
    r, g, b = r >> 3, g >> 2, b >> 3
    return (r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2)


BG, INK, MUTED = rgb("0e0f12"), rgb("f2f0ea"), rgb("a0a4ad")
LINE, TRACK, BAR = rgb("2c3038"), rgb("343943"), rgb("7d828d")
FOCUS, BREAK = rgb("e2632f"), rgb("3987e5")


def font_dir():
    if os.environ.get("LGFX_FONTS"):
        return Path(os.environ["LGFX_FONTS"])
    found = sorted((HERE.parent / ".pio/libdeps").glob("*/LovyanGFX/src/lgfx/Fonts"))
    if not found:
        raise SystemExit("Set LGFX_FONTS to the display library's src/lgfx/Fonts folder.")
    return found[0]


class Digits:
    """Large 1-bit digits made from a TTF, with the same interface as GFXFont."""

    def __init__(self, ttf, px):
        self.ttf = ImageFont.truetype(ttf, px)

    def width(self, text):
        return sum(round(self.ttf.getlength(c)) for c in text)

    def ink(self, text):
        b = self.ttf.getbbox("0", anchor="ls")
        return (0, b[1], self.width(text), b[3])

    def draw(self, px, size, x, y, text, color):
        for c in text:
            adv = round(self.ttf.getlength(c))
            m = Image.new("1", (adv + 8, self.ttf.size * 2))
            d = ImageDraw.Draw(m)
            d.fontmode = "1"
            d.text((4, self.ttf.size), c, font=self.ttf, fill=1, anchor="ls")
            mp = m.load()
            for j in range(m.height):
                for i in range(m.width):
                    X, Y = x + i - 4, y + j - self.ttf.size
                    if mp[i, j] and 0 <= X < size[0] and 0 <= Y < size[1]:
                        px[X, Y] = color
            x += adv
        return x


FONTS = font_dir()
LIB = os.environ.get("BIG_TTF", "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf")
B24, B18, B12, B9 = (GFXFont(FONTS / f"GFXFF/FreeSansBold{n}pt7b.h") for n in (24, 18, 12, 9))
R12, R9 = (GFXFont(FONTS / f"GFXFF/FreeSans{n}pt7b.h") for n in (12, 9))
D60, D112 = Digits(LIB, 60), Digits(LIB, 112)


class Screen:
    def __init__(self):
        self.im = Image.new("RGB", (W, H), BG)
        self.d = ImageDraw.Draw(self.im)

    def text(self, font, x, y, s, color=INK, align="l", lo=0, hi=W):
        """y is the baseline. Fails if the text would leave its panel (lo..hi)."""
        w = font.width(s)
        x = {"l": x, "c": x - w // 2, "r": x - w}[align]
        assert x >= lo and x + w <= hi, f"{s!r} does not fit: {x}..{x + w}"
        font.draw(self.im.load(), (W, H), x, y, s, color)
        return w

    def box(self, x, y, w, h, color, r=0):
        if w > 0 and h > 0:
            self.d.rounded_rectangle((x, y, x + w - 1, y + h - 1), min(r, w // 2, h // 2), fill=color)

    def bar(self, x, y, w, h, frac, color):
        self.box(x, y, w, h, TRACK, h // 2)
        self.box(x, y, max(h, round(w * frac)) if frac > 0 else 0, h, color, h // 2)

    def pips(self, right, cy, done, phase, total=4):
        """Focus sessions until the long break: filled = done, ring = now, dim = to come.
        Hidden in the long break, when the set is complete."""
        if phase == "Long break":
            return
        for i in range(total):
            cx = right - 5 - (total - 1 - i) * 16
            b = (cx - 5, cy - 5, cx + 5, cy + 5)
            if i < done:
                self.d.ellipse(b, fill=FOCUS)
            elif i == done and phase == "Focus":
                self.d.ellipse(b, outline=FOCUS, width=2)
            else:
                self.d.ellipse(b, fill=TRACK)

    def save(self, name):
        self.im.resize((W * ZOOM, H * ZOOM), Image.NEAREST).save(HERE / name)
        return self.im


def fit(font, s, width):
    if font.width(s) <= width:
        return s
    while s and font.width(s.rstrip() + "...") > width:
        s = s[:-1]
    return s.rstrip() + "..."


def dashboard(clock, date, phase, color, left, total, frac, done, days, today, paused=False):
    s = Screen()
    # Clock
    s.text(B24, 70, 90, clock, align="c", hi=132)
    s.text(R9, 70, 116, date, MUTED, "c")
    s.d.line((140, 16, 140, 148), fill=LINE)
    # Timer
    x0, x1 = 156, 308
    s.box(x0, 17, 5, 15, color, 2)
    s.text(B9, x0 + 12, 30, phase)
    s.pips(x1, 24, done, phase)
    s.text(D60, (x0 + x1) // 2, 95, left, MUTED if paused else INK, "c", x0 - 1, x1 + 1)
    s.bar(x0, 114, x1 - x0, 8, frac, BAR if paused else color)
    s.text(B9 if paused else R9, x0, 144, "Paused" if paused else "Running", INK if paused else MUTED)
    s.text(R9, x1, 144, "of " + total, MUTED, "r")
    # Week
    s.d.line((12, 164, 307, 164), fill=LINE)
    for i, (name, num) in enumerate(zip(("Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"), days)):
        cx = 12 + 42 * i + 22
        now = i == today
        if now:
            s.box(cx - 19, 173, 38, 58, INK, 8)
        s.text(R9, cx, 194, name, BG if now else MUTED, "c")
        s.text(B12, cx, 221, str(num), BG if now else (MUTED if i > 4 else INK), "c")
    return s


def focus(phase, color, left, frac, done, task):
    s = Screen()
    s.box(16, 17, 5, 15, color, 2)
    s.text(B9, 28, 30, phase)
    s.pips(304, 24, done, phase)
    s.text(D112, 160, 140, left, align="c")
    s.bar(16, 168, 288, 12, frac, color)
    s.text(B12, 16, 216, fit(B12, task, 288))
    return s


def hm(minutes):
    return f"{minutes // 60}h{minutes % 60:02d}"


def stats(minutes, today, sessions):
    s = Screen()
    s.text(R9, 16, 30, "Today", MUTED)
    s.text(B18, 16, 66, hm(minutes[today]), hi=132)
    s.text(R9, 16, 90, f"{sessions} sessions", MUTED)
    s.text(R9, 16, 172, "This week", MUTED)
    s.text(B12, 16, 198, hm(sum(m or 0 for m in minutes)), hi=132)
    s.d.line((140, 16, 140, 223), fill=LINE)
    x0, x1, top = 186, 254, max(max(m or 0 for m in minutes), 60)
    for i, (name, m) in enumerate(zip(("Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"), minutes)):
        y = 34 + 30 * i
        now = i == today
        s.text(B9 if now else R9, 154, y, name, INK if now or m is not None else MUTED)
        if m is None:
            continue
        s.box(x0, y - 12, round((x1 - x0) * m / top), 12, FOCUS if now else BAR, 3)
        s.text(B9 if now else R9, 308, y, hm(m), INK, "r", x1)
    return s


def idle(clock, seconds, day, date):
    s = Screen()
    s.text(D112, 160, 122, clock, align="c")
    s.text(D60, 299, 192, seconds, MUTED, "r", 222)
    s.text(R12, 22, 168, day, MUTED, hi=218)
    s.text(R12, 22, 192, date, MUTED, hi=218)
    return s


def web():
    shells = sorted(Path.home().glob(".cache/ms-playwright/chromium_headless_shell-*/*/*headless*shell"))
    browser = os.environ.get("BROWSER_BIN") or (str(shells[-1]) if shells else None)
    if not browser:
        raise SystemExit("Set BROWSER_BIN to a Chromium-based browser to render web.png.")
    subprocess.run([browser, "--headless", "--no-sandbox", "--hide-scrollbars",
                    "--force-device-scale-factor=2", "--window-size=390,844",
                    f"--screenshot={HERE / 'web.png'}", (HERE / "web.html").as_uri()],
                   check=True, capture_output=True)
    return Image.open(HERE / "web.png").convert("RGB")


def overview(screens, page):
    pad, gap, cap, w, h = 48, 36, 40, W * 2, H * 2
    rows = (len(screens) + 1) // 2
    height = pad * 2 + rows * (h + cap) + (rows - 1) * gap
    page_h = height - pad * 2 - cap
    page = page.resize((round(page.width * page_h / page.height), page_h), Image.LANCZOS)
    sheet = Image.new("RGB", (pad * 2 + 2 * w + 2 * gap + page.width, height), (216, 217, 214))
    d = ImageDraw.Draw(sheet)
    f = ImageFont.truetype(LIB, 22)
    for i, (label, im) in enumerate(screens):
        x, y = pad + (i % 2) * (w + gap), pad + (i // 2) * (h + cap + gap)
        d.text((x, y), label, font=f, fill=(30, 32, 36))
        sheet.paste(im.resize((w, h), Image.NEAREST), (x, y + cap))
    x = pad + 2 * (w + gap)
    d.text((x, pad), "Web page on a phone", font=f, fill=(30, 32, 36))
    sheet.paste(page, (x, pad + cap))
    sheet.save(HERE / "overview.png")


def main():
    days, thu = (28, 29, 30, 31, 1, 2, 3), 3
    week = [125, 175, 100, 150, None, None, None]
    screens = [
        ("Dashboard, focus", dashboard("14:32", "Thu 31 Dec", "Focus", FOCUS, "12:30", "25:00", .5, 2, days, thu)
         .save("dashboard.png")),
        ("Dashboard, break", dashboard("14:46", "Thu 31 Dec", "Break", BREAK, "03:45", "05:00", .25, 3, days, thu)
         .save("dashboard-break.png")),
        ("Dashboard, paused", dashboard("14:32", "Thu 31 Dec", "Focus", FOCUS, "12:30", "25:00", .5, 2, days, thu,
                                        paused=True).save("dashboard-paused.png")),
        ("Focus", focus("Focus", FOCUS, "12:30", .5, 2, "Write report").save("focus.png")),
        ("Stats", stats(week, thu, 6).save("stats.png")),
        ("Idle clock", idle("14:32", "48", "Thursday", "31 December").save("idle.png")),
    ]
    # Widest cases. Screen.text() fails if anything runs off the screen.
    worst = Path(os.environ["WORST_DIR"]) if os.environ.get("WORST_DIR") else None
    cases = [
        dashboard("00:00", "Wed 30 Sep", "Long break", BREAK, "00:00", "60:00", 1, 3, (24, 25, 26, 27, 28, 29, 30), 6),
        focus("Long break", BREAK, "00:00", .01, 0, "Prepare the quarterly planning workshop"),
        stats([600] * 7, 6, 24), stats([0] + [None] * 6, 0, 0), idle("00:00", "00", "Wednesday", "30 September"),
    ]
    if worst:
        for i, c in enumerate(cases):
            c.im.resize((W * 2, H * 2), Image.NEAREST).save(worst / f"worst{i}.png")
    overview(screens, web())


if __name__ == "__main__":
    main()
