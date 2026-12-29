"""Before each build: packs web/index.html into src/page.h, so the page ships with the firmware."""
import gzip
from pathlib import Path

Import("env")  # noqa: F821

root = Path(env["PROJECT_DIR"])  # noqa: F821
data = gzip.compress((root / "web/index.html").read_bytes(), 9, mtime=0)
text = ("// Made by tools/embed_page.py from web/index.html. Do not edit.\n#pragma once\n#include <Arduino.h>\n"
        "static const uint8_t PAGE[] PROGMEM = {" + ",".join(map(str, data)) + "};\n")
out = root / "src/page.h"
if not out.exists() or out.read_text() != text:
    out.write_text(text)
