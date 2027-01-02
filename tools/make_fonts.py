"""Makes src/fonts.h from Liberation Sans Bold (SIL Open Font License).

Needs Pillow. Only run this again to change a size: python3 tools/make_fonts.py
"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

TTF = "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf"
OUT = Path(__file__).resolve().parent.parent / "src/fonts.h"


def font(name, px, first, last, only=None):
    ttf = ImageFont.truetype(TTF, px)
    bits, glyphs = bytearray(), []
    for code in range(first, last + 1):
        ch = chr(code)
        if (only and ch not in only) or 0x7F <= code < 0xA0:
            glyphs.append((0, 0, 0, 0, 0, 0))
            continue
        im = Image.new("1", (px * 2, px * 2))
        d = ImageDraw.Draw(im)
        d.fontmode = "1"
        d.text((px // 2, px + px // 4), ch, font=ttf, fill=1, anchor="ls")
        adv, box = round(ttf.getlength(ch)), im.getbbox()
        if not box:
            glyphs.append((len(bits), 0, 0, adv, 0, 0))
            continue
        x0, y0, x1, y1 = box
        px_on = im.load()
        flat = [px_on[x, y] for y in range(y0, y1) for x in range(x0, x1)]
        flat += [0] * (-len(flat) % 8)
        glyphs.append((len(bits), x1 - x0, y1 - y0, adv, x0 - px // 2, y0 - px - px // 4))
        for i in range(0, len(flat), 8):
            bits.append(sum(0x80 >> k for k in range(8) if flat[i + k]))
    rows = [", ".join(f"0x{b:02X}" for b in bits[i:i + 16]) for i in range(0, len(bits), 16)]
    return (f"static const uint8_t {name}Bits[] PROGMEM = {{\n  " + ",\n  ".join(rows) + "};\n"
            f"static const lgfx::GFXglyph {name}Glyphs[] PROGMEM = {{\n  "
            + ",\n  ".join("{%d, %d, %d, %d, %d, %d}" % g for g in glyphs) + "};\n"
            f"static const lgfx::GFXfont {name}(\n  (uint8_t*){name}Bits, (lgfx::GFXglyph*){name}Glyphs, "
            f"0x{first:02X}, 0x{last:02X}, {round(px * 1.2)});\n\n")


OUT.write_text(
    "// Made by tools/make_fonts.py from Liberation Sans Bold, SIL Open Font License 1.1.\n"
    "#pragma once\n#include <LovyanGFX.hpp>\n\n"
    + font("Digits60", 60, 0x2D, 0x3A, "0123456789:-")
    + font("Digits112", 112, 0x2D, 0x3A, "0123456789:-")
    # Same size as FreeSansBold12, but with accented letters for task names.
    + font("Task", 24, 0x20, 0xFF)
    # The same for FreeSansBold9, for the names of activities.
    + font("TaskSmall", 18, 0x20, 0xFF))
print(f"{OUT}: {OUT.stat().st_size} bytes")
