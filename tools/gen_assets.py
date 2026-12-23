#!/usr/bin/env python3
"""Pack art/ into build/assets.bin and the C tables that point into it.
usage: gen_assets.py OUT.c OUT.bin     needs Pillow only

Pictures become 8-bit indexed with their own 256 colours, plus an alpha plane
where they need one. A person's faces are stored as patches over the neutral one."""
import json, pathlib, sys
from PIL import Image, ImageChops, ImageFilter
ROOT = pathlib.Path(__file__).resolve().parent.parent
ART = ROOT / "art"
sys.path.insert(0, str(ROOT / "tools"))
NAMES = "walt rosa duke mei otis ingrid sal priya buck odette kenji marge felix anya gus lola hank zara teo bea rocco nadia clyde june viktor pearl dex simone ravi gloria ace tilly".split()
FACES = ["neutral", "blink", "look", "smirk", "frown", "joy", "sad"]
RANKS = ["2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A"]
blob, memo = bytearray(), {}


def put(data, align=1):
    data = bytes(data)
    if data in memo and memo[data] % align == 0: return memo[data]
    while len(blob) % align: blob.append(0)
    at = len(blob); blob.extend(data); memo[data] = at
    return at


def solid(im):
    """RGB with the colour of see-through pixels bled outward, so they don't use up the palette"""
    im = im.convert("RGBA")
    rgb, a = im.convert("RGB"), im.getchannel("A")
    near = rgb.filter(ImageFilter.MedianFilter(3))
    flat = Image.new("RGB", im.size, rgb.getpixel((im.width // 2, im.height // 2)))
    hard = a.point(lambda v: 255 if v > 8 else 0)
    return Image.composite(rgb, flat if a.getbbox() else near, hard), a


def palette(im): 
    p = im.getpalette()[:768]; p += [0] * (768 - len(p))
    return put(b"".join(bytes((p[i + 2], p[i + 1], p[i], 255)) for i in range(0, 768, 3)), 4)


def image(w, h, px, pal, alpha=None): return "{%d,%d,blob+%d,%s,(const u32*)(const void*)(blob+%d)}" % (w, h, px, "blob+%d" % alpha if alpha is not None else "0", pal)


def picture(im, dither=True):
    rgb, a = solid(im)
    q = rgb.quantize(256, Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG if dither else Image.Dither.NONE)
    if dither: q = rgb.quantize(palette=q, dither=Image.Dither.FLOYDSTEINBERG)
    return image(im.width, im.height, put(q.tobytes()), palette(q), None if a.getextrema()[0] == 255 else put(a.tobytes()))


def load(p): return Image.open(ART / p).convert("RGBA")


out = ['#include "assets.h"', "extern const u8 blob[];"]
rooms = [picture(load(f"venue/{i}-room.png")) for i in range(1, 9)]
tables = [picture(load(f"venue/{i}-table.png")) for i in range(1, 9)]
out.append("const struct image img_room[8]={%s};" % ",".join(rooms))
out.append("const struct image img_table[8]={%s};" % ",".join(tables))
title = load("title.png")                              # in strips, each with its own 256 colours
out.append("const struct image img_title[8]={%s};" % ",".join(picture(title.crop((0, y, 375, y + 40))) for y in range(0, 320, 40)))

for z in "lms":                                       # cards: one palette and one outline per size
    ims = [load(f"cards/{RANKS[c//4]}{'cdhs'[c%4]}-{z}.png") for c in range(52)] + [load(f"cards/back-{z}.png")]
    w, h = ims[0].size
    sheet = Image.new("RGB", (w, h * 53))
    for i, im in enumerate(ims): sheet.paste(solid(im)[0], (0, i * h))
    q = sheet.quantize(256, Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    pal, al = palette(q), put(ims[0].getchannel("A").tobytes())
    out.append("const struct image img_card_%s[53]={%s};" % (z, ",".join(image(w, h, put(q.crop((0, i * h, w, i * h + h)).tobytes()), pal, al) for i in range(53))))
out.append("const struct image img_back_t=%s;" % picture(load("cards/back-t.png"), False))

people, thumbs, faces = [], [], []
SS = 4
from PIL import ImageDraw
mask = Image.new("L", (40 * SS, 40 * SS)); ImageDraw.Draw(mask).ellipse((0, 0, 40 * SS - 1, 40 * SS - 1), fill=255); mask = mask.resize((40, 40), Image.LANCZOS)
mini = Image.new("L", (26 * SS, 26 * SS)); ImageDraw.Draw(mini).ellipse((0, 0, 26 * SS - 1, 26 * SS - 1), fill=255); mini = mini.resize((26, 26), Image.LANCZOS)
minis = []
for n in NAMES:
    ims = [load(f"people/{n}-{f}.png") for f in FACES]
    base, a = solid(ims[0])
    patch = []
    for im in ims[1:]:
        box = ImageChops.difference(im.convert("RGB"), ims[0].convert("RGB")).getbbox() or (0, 0, 1, 1)
        patch.append((box, solid(im)[0].crop(box)))
    sheet = Image.new("RGB", (160, 170 + sum(p.height for _, p in patch)))
    sheet.paste(base, (0, 0)); y = 170
    for _, p in patch: sheet.paste(p, (0, y)); y += p.height
    q = sheet.quantize(256, Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    pal = palette(q)
    people.append(image(160, 170, put(q.crop((0, 0, 160, 170)).tobytes()), pal, put(a.tobytes())))
    y, row = 170, ["{0,0,{0,0,0,0,0}}"]
    for box, p in patch:
        row.append("{%d,%d,%s}" % (box[0], box[1], image(p.width, p.height, put(q.crop((0, y, p.width, y + p.height)).tobytes()), pal))); y += p.height
    faces.append("{%s}" % ",".join(row))
    for size, m, dst in ((40, mask, thumbs), (26, mini, minis)):
        t = Image.new("RGBA", (112, 112), (54, 62, 78, 255)); t.alpha_composite(ims[0].crop((24, 14, 136, 126)))
        t = t.resize((size, size), Image.LANCZOS); t.putalpha(m)
        dst.append(picture(t, False))
out.append("const struct image img_person[32]={%s};" % ",".join(people))
out.append("const struct patch img_face[32][7]={%s};" % ",".join(faces))
out.append("const struct image img_thumb[32]={%s};" % ",".join(thumbs))
out.append("const struct image img_mini[32]={%s};" % ",".join(minis))

meta = json.loads((ART / "fonts/fonts.json").read_text())
for n in ("small", "mid", "bold", "big"):
    m, sheet = meta[n], Image.open(ART / f"fonts/{n}.png").convert("L")
    g = ["{%d,%d,%d,%d,%d,%d}" % (put(sheet.crop((x, 0, x + w, h)).tobytes()), w, h, l, t, adv) for x, w, h, l, t, adv in m["glyphs"]]
    out.append("static const struct glyph g_%s[]={%s};\nconst struct font font_%s={%d,%d,%d,g_%s};" % (n, ",".join(g), n, m["height"], m["ascent"], m["cap"], n))
pathlib.Path(sys.argv[2]).write_bytes(blob)
pathlib.Path(sys.argv[1]).write_text("\n".join(out) + "\n")
print(f"assets: {len(blob)/1e6:.2f} MB")
