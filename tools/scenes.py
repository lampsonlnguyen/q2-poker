#!/usr/bin/env python3
"""The eight venues (art/venue/N-room.png 375x232, N-table.png 375x320), the
title (art/title.png), cards (art/cards/*.png) and app icons. Needs rsvg-convert.
All original artwork; the build only reads the PNGs."""
import pathlib, random, subprocess, sys

ART = pathlib.Path(__file__).resolve().parent.parent / "art"
W, H = 375, 320


def render(svg, path, w, h):
    path.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(["rsvg-convert", "-w", str(w), "-h", str(h), "-o", str(path)], input=svg.encode(), check=True)


def grad(i, a, b, x2=0, y2=1): return f'<linearGradient id="{i}" x1="0" y1="0" x2="{x2}" y2="{y2}"><stop offset="0" stop-color="{a}"/><stop offset="1" stop-color="{b}"/></linearGradient>'
def glow(i, c, o=.8): return f'<radialGradient id="{i}"><stop offset="0" stop-color="{c}" stop-opacity="{o}"/><stop offset="1" stop-color="{c}" stop-opacity="0"/></radialGradient>'
def R(x, y, w, h, f, rx=0, extra=""): return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{f}" {extra}/>'
def C(x, y, r, f, extra=""): return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{f}" {extra}/>'
def L(d, s, w=1.5, extra=""): return f'<path d="{d}" stroke="{s}" stroke-width="{w}" fill="none" stroke-linecap="round" {extra}/>'
def D(d, f, extra=""): return f'<path d="{d}" fill="{f}" {extra}/>'


SUIT = {"s": "M0-10C4-4 11-1 11 4.5C11 9 6 10.5 2.2 7.5L4 12.5H-4L-2.2 7.5C-6 10.5-11 9-11 4.5C-11-1-4-4 0-10Z",
        "h": "M0 11C-5 5-11 1-11-4.5C-11-10-4-11.5 0-6C4-11.5 11-10 11-4.5C11 1 5 5 0 11Z",
        "d": "M0-12C3-6 6-3.5 9.5 0C6 3.5 3 6 0 12C-3 6-6 3.5-9.5 0C-6-3.5-3-6 0-12Z",
        "c": "M-2 7C-4 10-10.5 9-10.5 3.5C-10.5-1-6-2.5-3.6-1.4C-7-5-4-10.5 0-10.5C4-10.5 7-5 3.6-1.4C6-2.5 10.5-1 10.5 3.5C10.5 9 4 10 2 7L4 12H-4Z"}


def garage():
    r = random.Random(1)
    o = [R(0, 0, W, 232, "url(#a)")]
    for y in range(8, 200, 26):                                       # block wall
        for x in range(-30 + (y // 26 % 2) * 26, W, 52): o.append(R(x + 1, y + 1, 50, 24, "#fff", 1, f'opacity="{r.uniform(.015,.05):.3f}"'))
    o += [R(18, 22, 108, 92, "#8a6844", 4), R(22, 26, 100, 84, "#a98457", 3)]      # peg board
    o += [C(28 + i % 9 * 11, 32 + i // 9 * 11, 1, "#6d5033") for i in range(63)]
    o += [D("M38 44h8v34h-8z M34 38h20v9h-20z", "#b8bec7"), D("M66 38l22 0 0 5-22 0z M68 43l18 26 -5 3 -17 -27z", "#d95a3c"),
          L("M104 40v32", "#e9c14c", 5), L("M104 72v14", "#c7ccd4", 2.4), L("M40 92h40", "#c7ccd4", 4), C(84, 92, 6, "none", 'stroke="#c7ccd4" stroke-width="4"')]
    o += [R(248, 40, 112, 6, "#6d5033"), R(248, 84, 112, 6, "#6d5033")]              # shelves
    for i, (x, h, c) in enumerate(((254, 22, "#c9493a"), (272, 28, "#3f7fae"), (292, 18, "#e0b23a"), (314, 25, "#5d9b63"), (336, 20, "#d9d2c4"))): o.append(R(x, 40 - h, 15, h, c, 2) + R(x, 40 - h * .6, 15, h * .28, "#fff8", 0))
    for x, w, h, c in ((252, 34, 26, "#a87c4f"), (290, 26, 20, "#8f6640"), (320, 34, 30, "#b98d5e")): o.append(R(x, 84 - h, w, h, c, 1) + R(x + w / 2 - 3, 84 - h, 6, h, "#e7d3ae88"))
    o += [R(242, 112, 132, 120, "#c23f34", 6), "".join(R(250, 120 + i * 25, 116, 21, "#d9574a", 3) + R(292, 128 + i * 25, 32, 5, "#e8e8ec", 2) for i in range(4))]   # tool chest
    o += [C(48, 188, 40, "#23232a"), C(48, 188, 24, "#8e939c"), C(48, 188, 8, "#4a4d55"), "".join(L(f"M48 188 L{48+22*x} {188+22*y}", "#5c6068", 3) for x, y in ((1, 0), (.31, .95), (-.81, .59), (-.81, -.59), (.31, -.95)))]
    o += [L("M187 0V22", "#222", 2), D("M162 34Q187 8 212 34Z", "#2f5f4d"), C(187, 36, 7, "#fff3c4"), C(187, 60, 130, "url(#g)")]
    return grad("a", "#6e6a72", "#3f3b47") + glow("g", "#ffd98a", .55), "".join(o)


def bar():
    o = [R(0, 0, W, 232, "url(#a)")]
    for x in range(0, W, 25): o.append(R(x, 0, 1.5, 232, "#1d0f0b", 0, 'opacity=".5"'))
    o.append(R(24, 26, 327, 124, "#2b1710", 6) + R(30, 32, 315, 112, "url(#m)", 4))
    r = random.Random(4)
    cols = ["#7cc48f", "#d98a3c", "#b8402f", "#e9d08a", "#6fa6c9", "#8d5bb0", "#c7d6d0"]
    for sy in (84, 138):
        o.append(R(30, sy, 315, 6, "#6b3a22"))
        x = 40
        while x < 330:
            w, h, c = r.choice((11, 13, 15)), r.randint(26, 36), r.choice(cols)
            o.append(R(x, sy - h, w, h, c, 3) + R(x + w / 2 - 2.5, sy - h - 9, 5, 11, c, 1) + R(x, sy - h * .62, w, h * .34, "#fff6e0", 0, 'opacity=".75"') + R(x + 2, sy - h + 3, 2, h - 6, "#fff", 1, 'opacity=".35"'))
            x += w + r.choice((4, 6, 9))
    o += [f'<text x="187.5" y="27" text-anchor="middle" font-family="Pacifico,Lobster,Inter" font-size="25" fill="#ffd2c4" stroke="#ff4a3c" stroke-width=".8">Corner Bar</text>', f'<ellipse cx="187" cy="18" rx="130" ry="50" fill="url(#g)"/>']
    for x in (52, 322): o += [L(f"M{x} 0V14", "#111", 1.6), D(f"M{x-15} 28Q{x} 4 {x+15} 28Z", "#d9862e"), C(x, 30, 60, "url(#y)")]
    o += [R(0, 160, W, 16, "#8a4d2c"), R(0, 176, W, 60, "#4e2818"), R(0, 160, W, 3, "#d08a56")]
    for x in (60, 92, 296): o.append(D(f"M{x-7} 138h15l-2 22h-11z", "#f0b83a") + R(x - 7, 133, 15, 7, "#fffaf0", 3))
    return grad("a", "#5a2f20", "#2d1611") + grad("m", "#5d7f86", "#2f4247") + glow("g", "#ff5a4a", .35) + glow("y", "#ffc46a", .5), "".join(o)


def river():
    o = [R(0, 0, W, 232, "url(#a)"), C(262, 74, 25, "#ffe9b8"), C(262, 74, 95, "url(#g)")]
    o += [D("M0 116Q40 98 78 112T160 108T250 114T375 102V140H0Z", "#3b2f55"), R(0, 134, W, 100, "url(#w)")]
    r = random.Random(3)
    for i in range(46):
        y = r.uniform(138, 200); x = r.uniform(170, 350) if i < 30 else r.uniform(0, 375)
        o.append(L(f"M{x:.0f} {y:.0f}h{r.uniform(8,26):.0f}", "#ffd79a" if i < 30 else "#8f7fb5", 1.6, 'opacity=".6"'))
    o += [D("M24 128h104l-8 16H34z", "#efe6dc"), R(36, 106, 78, 22, "#fbf5ec"), R(44, 90, 56, 16, "#efe6dc"), "".join(R(42 + i * 12, 111, 7, 9, "#ffc55c") for i in range(6)), "".join(R(49 + i * 12, 94, 6, 7, "#ffc55c") for i in range(4)), R(56, 66, 6, 25, "#2b2536"), R(80, 66, 6, 25, "#2b2536"), C(140, 124, 14, "none", 'stroke="#c9493a" stroke-width="4"')]
    for x in (0, 122, 246, 361): o += [R(x, 0, 14, 232, "#f1e7dd"), R(x + 10, 0, 4, 232, "#b9a7ad")]
    for a, b in ((14, 122), (136, 246), (260, 361)):
        m = (a + b) / 2
        o += [D(f"M{a} 0H{b}V26Q{b-6} 14 {m+18} 17Q{m} 8 {m-18} 17Q{a+6} 14 {a} 26Z", "#f1e7dd"), "".join(C(a + (b - a) * k / 6, 24 + (3.5 - abs(k - 3)) * -2, 2.5, "#c9a96a") for k in range(1, 6))]
        o += [R(a, 168, b - a, 6, "#f1e7dd"), "".join(R(x, 174, 5, 50, "#e2d5cc") for x in range(int(a) + 6, int(b) - 4, 13))]
        o += [L(f"M{m} 15V34", "#4a3a3a", 1.4), R(m - 6, 34, 12, 15, "#ffd27a", 3, 'stroke="#4a3426" stroke-width="2"'), C(m, 42, 40, "url(#y)")]
    return grad("a", "#51437f", "#f0906a") + grad("w", "#8a5a80", "#33284f") + glow("g", "#ffd79a", .6) + glow("y", "#ffcf73", .5), "".join(o)


def paris():
    o = [R(0, 0, W, 232, "url(#a)")]
    for x in range(8, W, 30):
        for y in range(6, 170, 34): o.append(f'<g transform="translate({x + (y//34%2)*15} {y}) scale(.7)" fill="none" stroke="#d9a44a" stroke-width="1.4" opacity=".28"><path d="M0-12C8-6 8 4 0 12C-8 4-8-6 0-12Z M-9 6Q0-2 9 6"/></g>')
    o += [R(128, 14, 119, 158, "#c79a43", 5), D("M136 172V72Q136 22 187.5 22Q239 22 239 72V172Z", "url(#n)")]
    r = random.Random(8)
    o += [C(r.uniform(142, 232), r.uniform(40, 100), r.choice((.7, 1, 1.2)), "#fff") for _ in range(26)]
    o += [D("M187.5 44L190.5 74L196 104L206 140H198Q187.5 118 177 140H169L179 104L184.5 74Z", "#e7b95c"), L("M180 104h15M175.5 122h24M184 80h7", "#8a5f22", 2), C(187.5, 98, 60, "url(#y)"), D("M136 146Q160 134 187 142T239 140V172H136Z", "#181a38"), "".join(R(140 + i * 9, 150 + (i * 5) % 9, 3, 3, "#ffd27a") for i in range(11))]
    o += [L("M187.5 22V172M136 92H239", "#c79a43", 3)]
    for s in (1, -1):
        g = f'<g transform="translate({187.5} 0) scale({s} 1)">'
        o.append(g + D("M62 0H118Q112 80 124 172H92Q66 110 62 0Z", "url(#v)") + L("M76 0Q80 90 102 172M92 0Q92 90 113 172", "#4d0d1c", 2.4) + R(78, 118, 30, 5, "#e7b95c", 2) + '</g>')
        x = 187.5 + s * 152
        o += [L(f"M{x} 96v14M{x} 104q{-s*14} 2 {-s*14}-10M{x} 104q{s*14} 2 {s*14}-10", "#e7b95c", 3)] + [R(x + d - 3, 80, 6, 14, "#fff4d8", 1) + D(f"M{x+d} 68q5 7 0 11q-5 -4 0 -11z", "#ffb63f") + C(x + d, 74, 26, "url(#y)") for d in (-14, 14)]
    o += [R(0, 172, W, 60, "#5b1626"), R(0, 172, W, 5, "#c79a43"), "".join(R(x, 184, 78, 60, "none", 3, 'stroke="#c79a43" stroke-width="2"') for x in range(10, W, 92))]
    o += [L("M187.5 0V6", "#e7b95c", 3), "".join(C(187.5 + x, 8 + abs(x) * .12, 3.4, "#fff4d8") for x in range(-40, 41, 10)), f'<ellipse cx="187" cy="10" rx="90" ry="40" fill="url(#y)"/>']
    return grad("a", "#8a2238", "#4d1021") + grad("n", "#141a45", "#54407a") + grad("v", "#b32640", "#6d1226", 1, 0) + glow("y", "#ffd27a", .5), "".join(o)


def beach():
    o = [R(0, 0, W, 232, "url(#a)"), C(100, 62, 21, "#fffbe0"), C(100, 62, 80, "url(#g)")]
    for x, y, s in ((210, 40, 1), (300, 64, .8), (30, 88, .6)): o.append(f'<g transform="translate({x} {y}) scale({s})" fill="#fff" opacity=".9"><ellipse rx="30" ry="9"/><circle cx="-10" cy="-7" r="11"/><circle cx="8" cy="-9" r="14"/></g>')
    o += [R(0, 112, W, 60, "url(#w)"), "".join(L(f"M{x} {y}q8 -4 16 0t16 0", "#dffaf6", 1.6, 'opacity=".7"') for x, y in ((40, 126), (150, 134), (250, 124), (310, 146), (90, 150), (200, 154)))]
    o += [D("M0 172Q90 156 190 168T375 160V232H0Z", "#f6dfa6"), D("M0 180Q90 166 190 176T375 170V232H0Z", "#e9c987"), D("M236 108l22 -34 v34z M262 108v-44l26 44z", "#ff6f61"), D("M228 111h66l-10 11h-46z", "#fff")]
    for bx, by, tx, ty, s in ((352, 214, 318, 40, 1), (20, 214, 44, 62, .85)):
        o.append(L(f"M{bx} {by}Q{bx-6} {(by+ty)/2} {tx} {ty}", "#9a6a3c", 9 * s) + L(f"M{bx} {by}Q{bx-6} {(by+ty)/2} {tx} {ty}", "#7a4f2a", 9 * s, 'stroke-dasharray="1.5 8"'))
        for a in (-155, -115, -65, -20, 20, 165): o.append(f'<g transform="translate({tx} {ty}) rotate({a}) scale({s})"><path d="M0 0Q30 -20 66 6Q34 -4 0 6Z" fill="{"#2f9a5a" if a<0 else "#227a48"}"/></g>')
        o.append(C(tx - 3, ty + 5, 5, "#6d4422") + C(tx + 6, ty + 5, 5, "#7d5029"))
    o += [D("M130 178h2v-78h-2z", "#eee"), D("M84 112Q131 66 178 112Q166 105 154 112Q142 105 131 112Q119 105 108 112Q96 105 84 112Z", "#ff6f61"), D("M108 112Q112 82 131 88Q150 82 154 112Q142 105 131 112Q119 105 108 112Z", "#fff6e8")]
    o += [L("M0 14Q187 44 375 10", "#4a3a2a", 1.4), "".join(C(x, 14 + 28 * (1 - ((x - 187) / 187) ** 2) * .55 + 4, 4, c) for x, c in zip(range(20, 370, 30), ["#ffd24a", "#ff6f61", "#5ad1c4", "#fff"] * 4))]
    return grad("a", "#4fb7e8", "#d8f3ee") + grad("w", "#1f9fc0", "#6fded0") + glow("g", "#fff7c8", .8), "".join(o)


def tokyo():
    r = random.Random(12)
    o = [R(0, 0, W, 232, "url(#a)")]
    x = 0
    while x < W:
        w, h = r.randint(22, 44), r.randint(60, 150)
        o.append(R(x, 190 - h, w, h + 50, r.choice(("#1b1440", "#231a52", "#170f36"))))
        for yy in range(190 - h + 7, 186, 9):
            for xx in range(int(x) + 4, int(x + w) - 4, 7):
                if r.random() < .45: o.append(R(xx, yy, 3.4, 4.4, r.choice(("#ffd98a", "#7fe7ff", "#ff9ad5", "#fff2cf")), 0, f'opacity="{r.uniform(.4,.95):.2f}"'))
        x += w + 1
    o += [D("M300 190L311 92L313 58H315L317 92L328 190H321Q314 150 307 190Z", "#ff5a4a"), L("M308 120h12M305 146h18M310 98h8", "#fff", 2.4), C(314, 56, 16, "url(#p)")]
    def sign(x, y, w, h, c, t, s, v=False):
        q = [R(x, y, w, h, "#0c0824", 5, f'stroke="{c}" stroke-width="2.4"'), R(x-3, y-3, w+6, h+6, "none", 8, f'stroke="{c}" stroke-width="4" stroke-opacity=".22"')]
        if v: q += [f'<text x="{x+w/2}" y="{y+s*1.05+i*s*1.12}" text-anchor="middle" font-family="Noto Sans CJK JP" font-weight="900" font-size="{s}" fill="{c}">{ch}</text>' for i, ch in enumerate(t)]
        else: q.append(f'<text x="{x+w/2}" y="{y+h/2+s*.36}" text-anchor="middle" font-family="Noto Sans CJK JP,Inter" font-weight="900" font-size="{s}" fill="{c}">{t}</text>')
        return "".join(q)
    o += [sign(22, 26, 30, 96, "#ff4fa8", "ポーカー", 20, True), sign(262, 24, 86, 28, "#4fe3ff", "ネオン室", 18), sign(66, 58, 28, 66, "#ffe14f", "勝負", 22, True)]
    o += [R(0, 172, W, 60, "#120b2e"), R(0, 172, W, 3, "#ff4fa8"), R(0, 178, W, 1.6, "#4fe3ff")]
    for x in (124, 187, 250): o += [R(x - 1, 0, 2, 10, "#111"), f'<ellipse cx="{x}" cy="24" rx="16" ry="15" fill="#e8402f"/>', "".join(f'<ellipse cx="{x}" cy="24" rx="{k}" ry="15" fill="none" stroke="#8f1d18" stroke-width="1"/>' for k in (5, 11)), R(x - 7, 7, 14, 4, "#22151a"), R(x - 7, 37, 14, 4, "#22151a"), C(x, 26, 38, "url(#y)")]
    return grad("a", "#2a1458", "#7a2a8a") + glow("p", "#ff8a7a", .9) + glow("y", "#ff9a5a", .4), "".join(o)


def macau():
    o = [R(0, 0, W, 232, "url(#a)")]
    for x in range(0, W + 30, 30):
        for y in range(0, 180, 18): o.append(f'<path d="M{x-15+(y//18%2)*15} {y+18}a15 15 0 0 1 30 0a10 10 0 0 0 -20 0" fill="none" stroke="#e5c069" stroke-width="1.1" opacity=".3"/>')
    o += [C(187.5, 92, 76, "#0e3b38"), C(187.5, 92, 76, "none", 'stroke="#e5c069" stroke-width="7"'), C(187.5, 92, 66, "none", 'stroke="#e5c069" stroke-width="1.6"')]
    o += [D("M121 112Q150 84 176 104T232 96L254 108A70 70 0 0 1 121 112Z", "#14524c"), C(218, 60, 15, "#fff3cf"), C(218, 60, 40, "url(#y)")]
    for y, w in ((112, 58), (92, 44), (74, 30)): o.append(D(f"M{160-w/2-8} {y+4}Q{160-w/2} {y} {160-w/2+6} {y-8}H{160+w/2-6}Q{160+w/2} {y} {160+w/2+8} {y+4}Z", "#c9402f") + R(160 - w / 2 + 6, y + 4, w - 12, 12, "#f0d08a") + "".join(R(160 - w / 2 + 10 + i * 9, y + 6, 4, 9, "#7a2418") for i in range(int((w - 14) // 9))))
    o.append(D("M160 50l3 16h-6z", "#e5c069"))
    for x in (30, 78, 297, 345):
        o += [L(f"M{x} 0V24", "#7a1c14", 2), f'<ellipse cx="{x}" cy="42" rx="19" ry="17" fill="#d9362a"/>', "".join(f'<ellipse cx="{x}" cy="42" rx="{k}" ry="17" fill="none" stroke="#f2b84a" stroke-width="1.1"/>' for k in (6, 13)), R(x - 9, 23, 18, 5, "#e5c069", 2), R(x - 9, 56, 18, 5, "#e5c069", 2), L(f"M{x} 61v16M{x-4} 61v12M{x+4} 61v12", "#f2b84a", 1.6), C(x, 44, 46, "url(#r)")]
    for x in (0, 104 - 6, 265, 361): o += [R(x, 0, 14, 232, "#8f1f1a") if x in (0, 361) else "", ]
    o += [R(0, 172, W, 60, "#5a120f"), R(0, 172, W, 5, "#e5c069"), "".join(L(f"M{x} 188h18v18h-12v-10h6", "#e5c069", 2.2, 'opacity=".75"') for x in range(18, W - 16, 32))]
    for x in (52, 322): o += [D(f"M{x-13} 172Q{x-19} 146 {x-8} 134H{x+8}Q{x+19} 146 {x+13} 172Z", "#e9f0f2"), L(f"M{x-11} 154q6 -9 11 0t11 0", "#2f6f9f", 2.2)] + [L(f"M{x} 134Q{x+a} 116 {x+a*1.8} {112-abs(12-abs(a))}", "#3f7a4a", 2) + C(x + a * 1.8, 110 - abs(12 - abs(a)), 5.5, "#ff9ab8") for a in (-12, -3, 6, 13)]
    return grad("a", "#a8281f", "#5f100e") + glow("y", "#fff0b8", .5) + glow("r", "#ff7a4a", .35), "".join(o)


def vegas():
    r = random.Random(21)
    o = [R(0, 0, W, 232, "url(#a)")]
    for x in (40, 110, 187, 265, 335): o.append(D(f"M{x-5} 0H{x+5}L{x+(x-187)*.35+44} 200H{x+(x-187)*.35-44}Z", "#cfe0ff", 'opacity=".10"') + C(x, 3, 9, "#fff") + C(x, 4, 34, "url(#w)"))
    for row, y in enumerate((112, 128, 146)):                          # the crowd
        for x in range(-6 + row * 7, W + 10, 19): o.append(D(f"M{x-10} {y+26}q0 -14 10 -14t10 14z", ("#26305c", "#1d2549", "#141a36")[row]) + C(x + r.uniform(-1, 1), y + 5 + r.uniform(-2, 2), 6.6, ("#26305c", "#1d2549", "#141a36")[row]))
    o += [R(76, 28, 223, 66, "#0b0f26", 8, 'stroke="#f3c24b" stroke-width="4"')]
    for i in range(32): o.append(C(84 + i * 6.7, 22.5, 2.3, "#fff3c0" if i % 2 else "#ff9a3c") + C(84 + i * 6.7, 99.5, 2.3, "#ff9a3c" if i % 2 else "#fff3c0"))
    o += [f'<text x="187.5" y="56" text-anchor="middle" font-family="Inter" font-weight="800" font-size="15" letter-spacing="5" fill="#8fc4ff">THE</text><text x="187.5" y="83" text-anchor="middle" font-family="Inter" font-weight="900" font-size="25" letter-spacing="1" fill="#ffd45e">MAIN EVENT</text>', f'<ellipse cx="187" cy="60" rx="170" ry="70" fill="url(#y)"/>']
    for x, s in ((38, "s"), (337, "h")): o.append(f'<g transform="translate({x} 66) scale(2)"><path d="{SUIT[s]}" fill="none" stroke="{"#5ab4ff" if s=="s" else "#ff4a5e"}" stroke-width="1.7"/><path d="{SUIT[s]}" fill="{"#5ab4ff" if s=="s" else "#ff4a5e"}" opacity=".18"/></g>')
    o += [R(0, 172, W, 60, "#0d122c"), R(0, 172, W, 4, "#f3c24b")]
    for _ in range(46): o.append(f'<rect x="{r.uniform(0,W):.0f}" y="{r.uniform(0,150):.0f}" width="4" height="2.4" fill="{r.choice(("#ffd45e","#ff5e7a","#5ad1ff","#9af27a"))}" transform="rotate({r.randint(0,90)} {r.uniform(0,W):.0f} 80)" opacity=".55"/>')
    return grad("a", "#141a45", "#2b2f73") + glow("w", "#fff", .8) + glow("y", "#ffd45e", .16), "".join(o)


ROOMS = [garage, bar, river, paris, beach, tokyo, macau, vegas]
# floor (centre, edge), rail, felt (light, dark), line
TABLES = [("#57525c", "#2b2830", "#7a5230", "#3f8f63", "#1f5a3d"), ("#4a2a1f", "#1f110d", "#3a1f16", "#2f7f6f", "#154a42"), ("#5a4668", "#231a35", "#e6d8cc", "#3a6aa5", "#1e3c6b"), ("#5c1c2c", "#240911", "#b98c3c", "#a02a44", "#5b1023"),
          ("#e5c889", "#a88550", "#a8743f", "#2fa3a8", "#14666e"), ("#2c1a5c", "#0f0828", "#15112b", "#6a35b8", "#321566"), ("#6e1a14", "#2a0806", "#1f1210", "#1f8a72", "#0c4a3e"), ("#1f2860", "#090c22", "#17171d", "#2456b8", "#102a66")]


def table(i):
    f1, f2, rail, a, b = TABLES[i]
    s = f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}"><defs><radialGradient id="f" cx=".5" cy=".42"><stop offset="0" stop-color="{f1}"/><stop offset="1" stop-color="{f2}"/></radialGradient>
<radialGradient id="t" cx=".5" cy=".35" r=".75"><stop offset="0" stop-color="{a}"/><stop offset="1" stop-color="{b}"/></radialGradient>{grad("r", "#fff", "#000")}</defs>{R(0,0,W,H,"url(#f)")}'''
    x, y, w, h = 44, 40, 287, 206
    s += R(x - 2, y + 7, w + 4, h + 4, "#000", 98, 'opacity=".35"') + R(x, y, w, h, rail, 98) + R(x, y, w, h, "url(#r)", 98, 'opacity=".22"')
    s += R(x + 13, y + 13, w - 26, h - 26, "#0006", 88) + R(x + 15, y + 15, w - 30, h - 30, "url(#t)", 86)
    s += R(x + 31, y + 31, w - 62, h - 62, "none", 72, 'stroke="#fff" stroke-opacity=".16" stroke-width="1.6"')
    return s + "</svg>"


def title():
    """Poker's title: the regulars waiting for you, with room for the menu on the felt"""
    import base64, random
    r = random.Random(9)
    o = [R(0, 0, W, H, "url(#a)")]
    o += [C(r.uniform(0, W), r.uniform(60, 180), r.uniform(5, 17), r.choice(("#ff9d5c", "#ffd45e", "#c86bff", "#5ab4ff")), f'opacity="{r.uniform(.07,.2):.2f}"') for _ in range(34)]
    o.append(f'<ellipse cx="187" cy="120" rx="200" ry="95" fill="url(#g)"/>')
    # back row first; the middle one sits closest
    for name, face, x, y, k in (("viktor", "neutral", 38, 84, .62), ("zara", "smirk", 337, 84, .62), ("kenji", "smirk", 106, 76, .72), ("rosa", "look", 269, 76, .72), ("pearl", "neutral", 187.5, 66, .84)):
        d = base64.b64encode((ART / f"people/{name}-{face}.png").read_bytes()).decode()
        o.append(f'<image x="{x-80*k}" y="{y}" width="{160*k}" height="{170*k}" href="data:image/png;base64,{d}"/>')
    edge = "M-10 197Q187.5 165 385 197V340H-10Z"
    o += [D(edge, "#0008", 'transform="translate(0 -4)"'), D(edge, "#8a5a34"), D(edge, "#b57c4c", 'transform="translate(0 2)"'), D(edge, "#5a3820", 'transform="translate(0 7)"'), D(edge, "url(#f)", 'transform="translate(0 10)"')]
    def chip(x, y, rad, c, face=True):
        q = C(x, y + rad * .1, rad, "#0006") + C(x, y, rad, c) + "".join(f'<path d="M{x-rad*.17} {y-rad} h{rad*.34} v{rad*.3} h{-rad*.34}z" fill="#fff" transform="rotate({k*60} {x} {y})"/>' for k in range(6))
        q += C(x, y, rad, "none", f'stroke="#0005" stroke-width="{rad*.06}"') + C(x, y, rad * .66, "#fffaf0") + C(x, y, rad * .66, "none", f'stroke="{c}" stroke-width="{rad*.07}"')
        return q + (f'<g transform="translate({x} {y}) scale({rad*.036})"><path d="{SUIT["s"]}" fill="#16181f"/></g>' if face else "")
    for x, n, c in ((46, 4, "#d8423a"), (66, 2, "#2b6fd0"), (330, 3, "#e0a83a"), (308, 5, "#7a45c8")):          # stacks on the felt
        for i in range(n): o.append(f'<ellipse cx="{x}" cy="{226-i*4.4+2}" rx="11" ry="5" fill="#0005"/><ellipse cx="{x}" cy="{226-i*4.4}" rx="11" ry="5" fill="{c}"/><path d="M{x-10} {226-i*4.4+1.6}a11 5 0 0 0 20 0" stroke="#fff" stroke-width="2" stroke-dasharray="4 4" fill="none"/>')
        o.append(f'<ellipse cx="{x}" cy="{226-(n-1)*4.4}" rx="6.5" ry="2.8" fill="#fffaf0"/>')
    # the name, with a chip for the O
    t = 'font-family="Inter Display,Inter" font-weight="900" font-size="50"'
    o.append('<g transform="translate(187.5 41) scale(1.14) translate(-230 -41)">')
    for dy, f in ((3, "#000a"), (0, "url(#t)")):
        o.append(f'<g {t} fill="{f}" transform="translate(0 {dy})"><text x="137" y="59">P</text><text x="219" y="59" letter-spacing="1">KER</text></g>')
    o.append(chip(194.5, 41, 20, "#d8323c") + "</g>")
    return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}"><defs>{grad("a","#1b1233","#4a1f45")}{grad("f","#1f8a5f","#0a3d2b")}{grad("t","#ffffff","#f0dfc0")}{glow("g","#ff9d5c",.4)}</defs>{"".join(o)}</svg>'


RANKS = ["2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A"]


def card(c, w, h, big):
    k, rk = "cdhs"[c % 4], RANKS[c // 4]
    col = ["#15181f", "#c8202f"][k in "hd"]
    fs = w * .5
    s = f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}">' + R(.5, .5, w - 1, h - 1, "#fffdf8", w * .11, 'stroke="#2a2430" stroke-opacity=".55" stroke-width="1"')
    ls = -1.6 if rk == "10" else 0
    s += f'<text x="{w*.09}" y="{fs*.92}" font-family="Inter" font-weight="800" font-size="{fs}" letter-spacing="{ls}" fill="{col}">{rk}</text>'
    s += f'<g transform="translate({w*.8} {fs*.56}) scale({w*.0125})"><path d="{SUIT[k]}" fill="{col}"/></g>' if rk != "10" else ""
    s += f'<g transform="translate({w*.52} {h*.69}) scale({w*.029})"><path d="{SUIT[k]}" fill="{col}"/></g>'
    return s + "</svg>"


def back(w, h):
    s = f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}">' + R(.5, .5, w - 1, h - 1, "#fffdf8", w * .11, 'stroke="#2a2430" stroke-opacity=".55"')
    m = max(2, w * .08)
    s += f'<clipPath id="k"><rect x="{m}" y="{m}" width="{w-2*m}" height="{h-2*m}" rx="{w*.07}"/></clipPath><g clip-path="url(#k)">' + R(0, 0, w, h, "#b3202f")
    st = max(5, w / 5)
    n = int((w + h) / st) + 2
    s += "".join(L(f"M{i*st-h} 0l{h} {h}M{i*st} 0l{-h} {h}", "#f0a3a0", max(.7, w * .022), 'opacity=".75"') for i in range(n * 2))
    if w > 30: s += C(w / 2, h / 2, w * .2, "#b3202f", 'stroke="#f7d7c8" stroke-width="1.3"') + f'<g transform="translate({w/2} {h/2}) scale({w*.012})"><path d="{SUIT["s"]}" fill="#f7d7c8"/></g>'
    return s + "</g></svg>"


def icon(size, pane):
    s = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">'
    if pane:
        s += f'<g transform="rotate(-10 40 52)"><rect x="14" y="16" width="46" height="66" rx="7" fill="none" stroke="#fff" stroke-width="5"/></g><g transform="rotate(12 60 52)"><rect x="40" y="18" width="46" height="66" rx="7" fill="#fff"/></g>'
        s = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100"><defs><mask id="m"><rect width="100" height="100" fill="#fff"/><g transform="translate(62 52) rotate(12) scale(1.5)"><path d="' + SUIT["s"] + '" fill="#000"/></g></mask></defs><g transform="rotate(-10 40 52)"><path d="M46 16H21a7 7 0 0 0-7 7V75a7 7 0 0 0 7 7H36" fill="none" stroke="#fff" stroke-width="5" stroke-linecap="round"/></g><g mask="url(#m)"><rect x="39" y="18" width="46" height="66" rx="7" fill="#fff" transform="rotate(12 62 51)"/></g>'
    else:
        s += f'<defs>{grad("a","#1f8a5f","#0a4a34")}</defs>' + R(3, 3, 94, 94, "url(#a)", 22)
        for x, y, r, k, t in ((38, 52, -13, "h", "A"), (61, 53, 11, "s", "A")):
            c = "#c8202f" if k == "h" else "#16181f"
            s += f'<g transform="translate({x} {y}) rotate({r})"><rect x="-20" y="-29" width="42" height="60" rx="5.5" fill="#0005"/><rect x="-21" y="-30" width="42" height="60" rx="5.5" fill="#fffdf7"/><text x="-17" y="-10" font-family="Inter" font-weight="900" font-size="20" fill="{c}">{t}</text><g transform="translate(3 11) scale(1.15)"><path d="{SUIT[k]}" fill="{c}"/></g></g>'
    return s + "</svg>"


SIZES = {"l": (50, 70), "m": (40, 56), "s": (33, 46), "t": (16, 22)}

if __name__ == "__main__":
    what = sys.argv[1:] or ["rooms", "title", "cards", "icons"]
    if "rooms" in what:
        for i, f in enumerate(ROOMS):
            d, b = f()
            render(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} 232"><defs>{d}</defs>{b}</svg>', ART / f"venue/{i+1}-room.png", W, 232)
            render(table(i), ART / f"venue/{i+1}-table.png", W, H)
    if "title" in what: render(title(), ART / "title.png", W, H)
    if "cards" in what:
        for z, (w, h) in SIZES.items():
            render(back(w, h), ART / f"cards/back-{z}.png", w, h)
            if z != "t":
                for c in range(52): render(card(c, w, h, z == "l"), ART / f"cards/{RANKS[c//4]}{'cdhs'[c%4]}-{z}.png", w, h)
        for k in SUIT:
            c = "#c8202f" if k in "hd" else "#16181f"
            render(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="-13 -13 26 26"><path d="{SUIT[k]}" fill="{c}"/></svg>', ART / f"cards/suit-{k}.png", 14, 14)
    if "icons" in what:
        root = ART.parent
        render(icon(52, 0), root / "icon.png", 52, 52); render(icon(52, 0), root / "card/icon.png", 52, 52); render(icon(40, 0), root / "icon-40.png", 40, 40); render(icon(96, 1), root / "pane.png", 96, 96)
