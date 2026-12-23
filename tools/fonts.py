#!/usr/bin/env python3
"""Rasterise Inter (SIL Open Font License 1.1) into art/fonts/*.png + fonts.json.
Only needed to change a size or weight: the build reads the committed files."""
import json, pathlib
from PIL import Image, ImageDraw, ImageFont
OUT = pathlib.Path(__file__).resolve().parent.parent / "art/fonts"
DIR = "/usr/share/fonts/opentype/inter/"
CHARS = "".join(map(chr, range(32, 127))) + "\u2019\u2022\u2039\u203a"      # 127.. = right quote, bullet, < and > arrows
OUT.mkdir(parents=True, exist_ok=True)
meta = {}
for name, face, size in (("small", "Inter-SemiBold.otf", 11), ("mid", "Inter-SemiBold.otf", 14), ("bold", "Inter-Bold.otf", 17), ("big", "Inter-ExtraBold.otf", 25)):
    f = ImageFont.truetype(DIR + face, size)
    asc, desc = f.getmetrics()
    x, gl, parts = 0, [], []
    for c in CHARS:
        l, t, r, b = f.getbbox(c)
        im = Image.new("L", (max(1, r - l), max(1, b - t)))
        ImageDraw.Draw(im).text((-l, -t), c, 255, font=f)
        gl.append([x, im.width, im.height, l, t, round(f.getlength(c))]); parts.append((x, im)); x += im.width
    sheet = Image.new("L", (x, asc + desc))
    for px, im in parts: sheet.paste(im, (px, 0))
    sheet.save(OUT / f"{name}.png")
    meta[name] = dict(height=asc + desc, ascent=asc, cap=-f.getbbox("H", anchor="ls")[1], glyphs=gl)
(OUT / "fonts.json").write_text(json.dumps(meta, separators=(",", ":")))
