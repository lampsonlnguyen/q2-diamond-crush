#!/usr/bin/env python3
"""Compile the verified CC0 fallback atlas into the native renderer."""
import hashlib
import pathlib
import sys

source, output = map(pathlib.Path, sys.argv[1:])
data = source.read_bytes()
if (len(data) != 8 + 7 * 28 * 28 * 4 or data[:8] != b"DCGEMS01"
        or hashlib.sha256(data).hexdigest() !=
        "463e240b503429c55e38422a730ac7c1bde21f3e59786fcff48139e24efb9fdd"):
    raise ValueError("Invalid or unverified CC0 gem atlas")
lines = ["/* Generated from card/gems-cc0.dct; Bondoki, CC0-1.0. */",
         "static const uint32_t builtin_gems[GEM_COUNT][GEM_PIXELS] = {"]
for gem in range(7):
    tile = data[8 + gem * 3136:8 + (gem + 1) * 3136]
    values = [f"0x{a:02x}{r:02x}{g:02x}{b:02x}u"
              for r, g, b, a in zip(tile[0::4], tile[1::4], tile[2::4], tile[3::4])]
    lines.append(" {")
    for i in range(0, len(values), 8):
        lines.append("  " + ", ".join(values[i:i + 8]) + ",")
    lines.append(" },")
lines.append("};")
output.parent.mkdir(parents=True, exist_ok=True)
output.write_text("\n".join(lines) + "\n", encoding="ascii")
