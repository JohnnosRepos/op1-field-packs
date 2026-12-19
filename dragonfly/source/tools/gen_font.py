#!/usr/bin/env python3
"""Writes font.h: Inter (SIL Open Font Licence 1.1) as anti-aliased glyph covers for op1f_paint_mask, at the sizes the
page uses. Run from the pack folder:  python3 tools/gen_font.py /path/to/Inter-Regular.otf"""
import os, sys
from PIL import Image, ImageDraw, ImageFont

SIZES = [10, 13, 14, 18, 24]
FONT = sys.argv[1] if len(sys.argv) > 1 else "/usr/share/fonts/opentype/inter/Inter-Regular.otf"
out = ["// Written by tools/gen_font.py from Inter Regular (rsms.me/inter, SIL Open Font Licence 1.1); do not edit by hand.",
       "// Each size: printable ASCII 32..126; a glyph's cover rows (0..255), its box from the baseline, and its advance in",
       "// sixteenths of a pixel.", "#pragma once", "namespace aa {",
       "struct Glyph { unsigned short at; unsigned char w, h; signed char x, y; unsigned char adv16; };",
       "struct Font { const Glyph* glyphs; const unsigned char* data; int size, ascent; };"]
names = []
for size in SIZES:
    f = ImageFont.truetype(FONT, size)
    data, glyphs = [], []
    asc, _ = f.getmetrics()
    for code in range(32, 127):
        ch = chr(code)
        adv = f.getlength(ch)
        l, t, r, b = f.getbbox(ch, anchor="ls")
        w, h = max(0, r - l), max(0, b - t)
        at = len(data)
        if w and h:
            img = Image.new("L", (w, h), 0)
            ImageDraw.Draw(img).text((-l, -t), ch, font=f, fill=255, anchor="ls")
            data.extend(img.tobytes())
        glyphs.append((at, w, h, l, t, min(255, round(adv * 16))))
    n = f"kInter{size}"
    names.append(n)
    out.append(f"const unsigned char {n}Data[{max(1,len(data))}] = {{")
    for i in range(0, len(data), 24):
        out.append("    " + ", ".join(str(v) for v in data[i:i + 24]) + ",")
    out.append("};")
    out.append(f"const Glyph {n}Glyphs[95] = {{")
    for g in glyphs:
        out.append("    {%d, %d, %d, %d, %d, %d}," % g)
    out.append("};")
    out.append(f"const Font {n} = {{{n}Glyphs, {n}Data, {size}, {asc}}};")
out.append("}  // namespace aa")
open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "font.h"), "w").write("\n".join(out) + "\n")
print("font.h:", ", ".join(names))
