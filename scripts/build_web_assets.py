import gzip
import pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "web" / "index.html"
DST = ROOT / "include" / "WebAssets.h"

html = SRC.read_text(encoding="utf-8")
lines = [line.strip() for line in html.splitlines() if line.strip()]
minified = "\n".join(lines)
gz = gzip.compress(minified.encode("utf-8"), compresslevel=9)

rows = []
for i in range(0, len(gz), 16):
    rows.append("    " + ", ".join(f"0x{b:02X}" for b in gz[i : i + 16]))
arr = ",\n".join(rows)

header = f"""#pragma once

#include <Arduino.h>

// Auto-generated gzipped MIKO Studio SPA from web/index.html
// Raw size: {len(minified)} bytes -> Gzipped: {len(gz)} bytes ({len(gz) * 100 // len(minified)}%)
static const size_t INDEX_HTML_GZ_LEN = {len(gz)};
static const uint8_t INDEX_HTML_GZ[] PROGMEM = {{
{arr}
}};

// Minimalist 2x2 Red LED inline SVG favicon (sharp edges)
static const char FAVICON_SVG[] PROGMEM = R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 32"><rect width="32" height="32" fill="#08080a"/><circle cx="10" cy="10" r="4.5" fill="#ff2424"/><circle cx="22" cy="10" r="4.5" fill="#3a1215"/><circle cx="10" cy="22" r="4.5" fill="#ff2424"/><circle cx="22" cy="22" r="4.5" fill="#ff2424"/></svg>)svg";
"""

DST.write_text(header, encoding="utf-8")
print(f"Generated {DST.name}: {len(minified)} B raw -> {len(gz)} B gzipped")
