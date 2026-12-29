"""Compares what the device draws with the approved mocks in design/.

  pio run -e screens -t upload
  python3 tools/compare_screens.py /dev/ttyUSB0 <folder for the results>

Needs Pillow and pyserial.
"""
import sys
import time
from pathlib import Path

import serial
from PIL import Image, ImageChops

DESIGN = Path(__file__).resolve().parent.parent / "design"


def capture(port, limit=40):
    shots, name, rows = {}, None, []
    # Both control lines off, or the board is held in reset.
    s = serial.Serial(baudrate=460800, timeout=2)
    s.port, s.dtr, s.rts = port, False, False
    with s:
        s.rts = True  # restart the board, so the first screen is complete
        time.sleep(0.1)
        s.rts = False
        end = time.time() + limit
        while time.time() < end:
            line = s.readline().decode("ascii", "replace").strip()
            if line.startswith("#SHOT"):
                name, rows = line.split()[1], []
            elif line.startswith("R ") and name:
                rows.append(rows[-1] if line == "R =" else line)
            elif line == "#NOMEM":
                raise SystemExit("The device ran out of memory")
            elif line == "#END" and name:
                if len(rows) == 240:
                    shots[name] = rows
                name = None
            elif line == "#DONE":
                break
    return shots


def image(rows):
    im = Image.new("RGB", (320, 240))
    for y, row in enumerate(rows):
        x = 0
        for run in row.split()[1:]:
            c, n = run.split(":")
            c, n = int(c, 16), int(n)
            r, g, b = c >> 11, c >> 5 & 63, c & 31
            im.paste((r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2), (x, y, x + n, y + 1))
            x += n
        assert x == 320, f"row {y} has {x} pixels"
    return im


out = Path(sys.argv[2])
shots = capture(sys.argv[1])
if not shots:
    raise SystemExit("Nothing received. Is the screens build on the device?")
for name, rows in shots.items():
    real = image(rows)
    real.resize((640, 480), Image.NEAREST).save(out / f"shot-{name}.png")
    if not (DESIGN / f"{name}.png").exists():
        print(f"{name:22} no mock to compare with")
        continue
    mock = Image.open(DESIGN / f"{name}.png").convert("RGB").resize((320, 240), Image.NEAREST)
    diff = ImageChops.difference(real, mock).convert("L").point(lambda v: 255 if v > 24 else 0)
    n = sum(1 for v in diff.tobytes() if v)
    print(f"{name:22} {n:5} of 76800 pixels differ ({n / 768:.2f}%), area {diff.getbbox()}")
    sheet = Image.new("RGB", (970, 240), (200, 200, 200))
    for i, im in enumerate((mock, real, diff.convert("RGB"))):
        sheet.paste(im, (i * 325, 0))
    sheet.save(out / f"cmp-{name}.png")
