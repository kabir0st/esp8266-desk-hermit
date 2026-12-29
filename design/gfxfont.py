"""Reads the display library's bitmap font headers so mocks use the device's real glyphs."""
import re
from pathlib import Path


class GFXFont:
    def __init__(self, path):
        src = Path(path).read_text(errors="ignore")
        src = re.sub(r"/\*.*?\*/", "", src, flags=re.S)
        src = re.sub(r"//[^\n]*", "", src)
        body = lambda kind: re.search(
            kind + r"\s+\w+\s*\[\s*\]\s*(?:PROGMEM)?\s*=\s*\{(.*?)\}\s*;", src, re.S
        ).group(1)
        num = r"-?(?:0[xX][0-9a-fA-F]+|\d+)"
        self.bitmap = bytes(int(n, 0) for n in re.findall(num, body(r"uint8_t")))
        self.glyphs = [
            tuple(int(n, 0) for n in re.findall(num, g))
            for g in re.findall(r"\{([^{}]*)\}", body(r"GFXglyph") + "}")
        ]
        tail = re.search(r"GFXfont\s+\w+\s*(?:PROGMEM)?\s*=\s*\{(.*?)\}\s*;", src, re.S).group(1)
        self.first, self.last, self.line = [int(n, 0) for n in re.findall(num, tail)[-3:]]

    def glyph(self, ch):
        return self.glyphs[ord(ch) - self.first]

    def width(self, text, track=0):
        return sum(self.glyph(c)[3] + track for c in text) - (track if text else 0)

    def ink(self, text, track=0):
        """Ink box (x0, y0, x1, y1) with the pen at 0,0 on the baseline."""
        x, box = 0, None
        for c in text:
            _, w, h, adv, dx, dy = self.glyph(c)
            if w and h:
                b = (x + dx, dy, x + dx + w, dy + h)
                box = b if box is None else (
                    min(box[0], b[0]), min(box[1], b[1]), max(box[2], b[2]), max(box[3], b[3]))
            x += adv + track
        return box or (0, 0, 0, 0)

    def draw(self, px, size, x, y, text, color, track=0):
        for c in text:
            off, w, h, adv, dx, dy = self.glyph(c)
            for i in range(w * h):
                if self.bitmap[off + (i >> 3)] & (0x80 >> (i & 7)):
                    X, Y = x + dx + i % w, y + dy + i // w
                    if 0 <= X < size[0] and 0 <= Y < size[1]:
                        px[X, Y] = color
            x += adv + track
        return x
