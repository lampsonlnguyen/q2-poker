#!/usr/bin/env python3
"""The 32 opponents, drawn as SVG and rendered to art/people/NAME-FACE.png (160x170).

    python3 tools/people.py [NAME...]        needs rsvg-convert

All original artwork. The build only reads the PNGs, so any of them can be
replaced by hand; keep the size and draw all seven faces of a person alike,
since tools/gen_assets.py stores the faces as patches over the neutral one."""
import pathlib, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

OUT = pathlib.Path(__file__).resolve().parent.parent / "art/people"
FACES = ["neutral", "blink", "look", "smirk", "frown", "joy", "sad"]


def mix(a, b, t):
    pa, pb = [[int(c[i:i + 2], 16) for i in (1, 3, 5)] for c in (a, b)]
    return "#" + "".join(f"{round(x + (y - x) * t):02x}" for x, y in zip(pa, pb))


def dark(c, t=.25): return mix(c, "#1a0f1e", t)
def light(c, t=.25): return mix(c, "#fff4e0", t)


SKIN = dict(pale="#f6d3bd", fair="#eebc98", tan="#d99a6c", olive="#c98f62", brown="#a5683f", deep="#74452b", dark="#573222")

# name: skin, face width, jaw, hair colour, hair style, beard, clothes style, clothes colours, extras, eyes, brow weight
P = {
 "Walt":   ("fair", 33, 30, "#e8e6e1", "short", "mustache", "shirt", ("#5a7d9a", "#c9d6df"), ["wrinkles", "cowboy:#b98a56"], "#4c7a94", 3),
 "Rosa":   ("olive", 30, 22, "#3a1c18", "wavy", "", "blouse", ("#c2334d", "#f0a4a4"), ["lips:#b3243c", "hoops", "flower:#ffb24a"], "#5b3a1f", 2.2),
 "Duke":   ("tan", 36, 36, "#2a1b15", "pompadour", "stubble", "leather", ("#2c2c33", "#e9e6df"), [], "#3f5b3a", 4.4),
 "Mei":    ("pale", 29, 20, "#17141f", "bob", "", "jacket", ("#1d2b4f", "#e8ecf5"), ["lips:#c6455d"], "#33221b", 2.2),
 "Otis":   ("deep", 37, 36, "#1c1412", "bald", "goatee", "hawaii", ("#e58a2e", "#ffe08a"), [], "#3a2417", 3.8),
 "Ingrid": ("pale", 30, 22, "#f0d58a", "bun", "", "turtleneck", ("#7d8ea3", "#a9b8c9"), ["glasses:#2f3b4c"], "#4f86a8", 2),
 "Sal":    ("olive", 36, 35, "#33241c", "slick", "", "suit", ("#4a2a3a", "#f2e6da"), ["tie:#c8a24a", "chain"], "#4a3018", 4.4),
 "Priya":  ("brown", 29, 21, "#1b1216", "long", "", "blouse", ("#1f8a7d", "#f5c451"), ["lips:#9c2f45", "studs"], "#2d1a10", 2.4),
 "Buck":   ("tan", 38, 38, "#a5562a", "short", "full", "plaid", ("#b23a2e", "#30241f"), ["trucker:#2f6b4a"], "#53733d", 4.2),
 "Odette": ("deep", 29, 21, "#241815", "afro", "", "gown", ("#7a3fa0", "#d6a5ee"), ["lips:#a02c50", "hoops"], "#2d1a10", 2.2),
 "Kenji":  ("fair", 32, 28, "#14121a", "spiky", "", "jacket", ("#15161d", "#d33b4e"), ["shades:#11131c"], "#2a1c16", 3.4),
 "Marge":  ("fair", 34, 31, "#c9c3da", "curly", "", "cardigan", ("#d97fa0", "#fbe9ee"), ["wrinkles", "glasses:#a8385e", "pearls", "lips:#c65370"], "#5a86a0", 2),
 "Felix":  ("tan", 30, 25, "#6b3d1f", "curly", "", "hoodie", ("#e0b23a", "#fff3cf"), ["headphones:#d3443c"], "#5b7a34", 3),
 "Anya":   ("pale", 29, 20, "#b03a26", "long", "", "jacket", ("#123d3a", "#e9f3ee"), ["lips:#b32d3f", "freckles"], "#3d8a63", 2.2),
 "Gus":    ("fair", 38, 38, "#b9b4ab", "sides", "walrus", "overalls", ("#3e5f8a", "#e6dcc6"), ["wrinkles"], "#5a7a94", 4),
 "Lola":   ("brown", 30, 22, "#ff7ab0", "wavy", "", "tank", ("#2c2a55", "#ffb84d"), ["lips:#d92b6a", "hoops", "heart"], "#4a2d1a", 2.6),
 "Hank":   ("tan", 35, 34, "#4d3a2c", "crew", "stubble", "military", ("#5b6b43", "#39452b"), ["scar"], "#4d6a7a", 4.4),
 "Zara":   ("brown", 30, 21, "#181018", "braids", "", "gown", ("#c9962e", "#fff0c2"), ["lips:#8f2440", "studs", "headband:#c9962e"], "#3a2210", 2.6),
 "Teo":    ("olive", 33, 28, "#2b1c14", "messy", "stubble", "tee", ("#3a9aa8", "#f2f7f5"), ["surfneck"], "#4a3018", 3.4),
 "Bea":    ("pale", 31, 27, "#8a7f78", "bun", "", "cardigan", ("#5c7a5a", "#f3ecd9"), ["wrinkles", "glasses:#6b4a2e"], "#6a7a52", 2),
 "Rocco":  ("olive", 39, 41, "#1b1413", "mohawk", "", "tank", ("#1f1f26", "#e23b2e"), ["scar", "neck", "earring"], "#3a2a1c", 5),
 "Nadia":  ("tan", 29, 21, "#7a4a34", "scarf", "", "blouse", ("#2f4d8a", "#9fc0ee"), ["scarf:#3f6fc0", "lips:#b04a58"], "#6a4a24", 2.4),
 "Clyde":  ("dark", 35, 33, "#d9d5cf", "short", "white", "suit", ("#6b4a2e", "#f0e2c8"), ["fedora:#5a3d27", "bow:#b8352f", "wrinkles"], "#2a180f", 3.6),
 "June":   ("fair", 31, 24, "#d98a3a", "pixie", "", "tee", ("#e96f4c", "#fff1e4"), ["freckles", "studs"], "#4f8a7a", 2.6),
 "Viktor": ("pale", 34, 32, "#c9ccd4", "slick", "goatee", "turtleneck", ("#20222b", "#343846"), ["scar2"], "#7fa6bd", 4),
 "Pearl":  ("deep", 34, 30, "#e9e6ea", "curly", "", "gown", ("#2d5f8c", "#cfe6f7"), ["pearls", "wrinkles", "lips:#a83a52", "hat:#2d5f8c"], "#2d1a10", 2.2),
 "Dex":    ("fair", 30, 26, "#3bc4d9", "spiky", "", "hoodie", ("#3a2a66", "#7ef0d0"), ["cap:#21183f", "earring"], "#6a55a8", 3.2),
 "Simone": ("dark", 29, 21, "#1a1112", "tight", "", "suit", ("#f0ede6", "#1f1f26"), ["lips:#7f1f3a", "hoops"], "#2a180f", 2.4),
 "Ravi":   ("brown", 33, 30, "#1c1315", "slick", "full", "suit", ("#24304f", "#e9edf5"), ["turban:#c9502e", "tie:#c9502e"], "#2d1a10", 4),
 "Gloria": ("tan", 36, 34, "#f2c24e", "beehive", "", "leopard", ("#d9a04a", "#5a3318"), ["lips:#e02f55", "hoops", "cateye:#d43c6a"], "#4f8a9a", 2.4),
 "Ace":    ("fair", 33, 30, "#2a2430", "side", "", "tux", ("#15151b", "#f7f5f0"), ["bow:#15151b", "visor:#1f9a5c"], "#4c7a94", 3.8),
 "Tilly":  ("fair", 31, 25, "#7a3f8a", "pigtails", "", "overalls", ("#4f7fb8", "#ffd9e6"), ["freckles", "star:#ffd24a"], "#5a8a4a", 2.4),
}

CX, EY = 80, 78          # face centre, eye line


def svg(name, face):
    skin, fw, jaw, hair, hs, beard, cloth, (c1, c2), ex, iris, bw = P[name]
    sk = SKIN[skin]
    sh, hi = dark(sk, .22), light(sk, .3)
    ext = dict((e.split(":") + [""])[:2] for e in ex)
    hd, hl = dark(hair, .35), light(hair, .22)
    o = []
    a = o.append
    a(f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 160 170" width="160" height="170"><defs>
<linearGradient id="s" x1="0" x2="1" y1="0" y2=".5"><stop offset="0" stop-color="{hi}"/><stop offset=".5" stop-color="{sk}"/><stop offset="1" stop-color="{sh}"/></linearGradient>
<linearGradient id="c" x1="0" x2="1"><stop offset="0" stop-color="{light(c1,.12)}"/><stop offset=".6" stop-color="{c1}"/><stop offset="1" stop-color="{dark(c1,.35)}"/></linearGradient>
<linearGradient id="h" x1="0" x2="1" y1="0" y2=".6"><stop offset="0" stop-color="{hl}"/><stop offset=".45" stop-color="{hair}"/><stop offset="1" stop-color="{hd}"/></linearGradient>
<clipPath id="body"><path d="M4 172 C4 140 22 131 54 124 L66 116 H94 L106 124 C138 131 156 140 156 172Z"/></clipPath></defs>''')
    top = EY - 40
    # ---- hair behind
    if hs in ("long", "wavy"):
        w = fw + 13
        if hs == "long":
            a(f'<path d="M{CX-w} {EY-4} C{CX-w} {top-14} {CX+w} {top-14} {CX+w} {EY-4} C{CX+w+2} {EY+40} {CX+w-2} {EY+62} {CX+w-8} {EY+70} H{CX-w+8} C{CX-w+2} {EY+62} {CX-w-2} {EY+40} {CX-w} {EY-4}Z" fill="{hd}"/>')
        else:
            a(f'<g fill="{hd}"><path d="M{CX-w} {EY} C{CX-w} {top-16} {CX+w} {top-16} {CX+w} {EY} L{CX+w} {EY+50} H{CX-w}Z"/>' + "".join(f'<circle cx="{CX+s*(w-2+d)}" cy="{EY+y}" r="{r}"/>' for s in (-1, 1) for d, y, r in ((0, 6, 11), (3, 24, 12), (1, 42, 12), (-4, 57, 10))) + "</g>")
    if hs == "bob":
        a(f'<path d="M{CX-fw-9} {EY+30} C{CX-fw-15} {top-12} {CX+fw+15} {top-12} {CX+fw+9} {EY+30} Q{CX} {EY+40} {CX-fw-9} {EY+30}Z" fill="{hd}"/>')
    if hs == "afro":
        a(f'<circle cx="{CX}" cy="{EY-20}" r="50" fill="{hd}"/>' + "".join(f'<circle cx="{CX+x}" cy="{EY+y}" r="13" fill="{hd}"/>' for x, y in ((-44, -4), (44, -4), (-46, -28), (46, -28), (-34, -52), (34, -52), (0, -64), (-20, -62), (20, -62), (-38, 12), (38, 12))))
    if hs == "pigtails":
        for s in (-1, 1):
            a(f'<path d="M{CX+s*(fw+4)} {EY-20} q{s*24} 0 {s*20} 34 q{-s*1} 22 {-s*10} 30 q{-s*12} -20 {-s*12} -40Z" fill="url(#h)"/><circle cx="{CX+s*(fw+7)}" cy="{EY-14}" r="5" fill="#ff8fb8"/>')
    if hs == "braids":
        for s in (-1, 1):
            for i in range(7):
                a(f'<ellipse cx="{CX+s*(fw+5+(i%2)*1.5)}" cy="{EY-4+i*11}" rx="6.5" ry="7.5" fill="{hair if i%2 else hd}"/>')
    if hs == "bun":
        a(f'<circle cx="{CX}" cy="{top-12}" r="15" fill="url(#h)"/>')
    if hs == "tight":
        a(f'<circle cx="{CX}" cy="{top-14}" r="17" fill="{hd}"/><circle cx="{CX-3}" cy="{top-17}" r="12" fill="{hair}"/>')
    if hs == "beehive":
        a(f'<ellipse cx="{CX}" cy="{top-8}" rx="38" ry="30" fill="url(#h)"/>' + "".join(f'<path d="M{CX-34+i*2} {top-2-i*9} Q{CX} {top-14-i*9} {CX+34-i*2} {top-2-i*9}" stroke="{hd}" stroke-width="1.6" fill="none"/>' for i in range(3)))
    if hs == "scarf":
        sc = ext["scarf"]
        a(f'<path d="M{CX-fw-11} {EY+4} C{CX-fw-14} {top-16} {CX+fw+14} {top-16} {CX+fw+11} {EY+4} L{CX+fw+8} {EY+46} L{CX+30} {EY+64} H{CX-30} L{CX-fw-8} {EY+46}Z" fill="{dark(sc,.25)}"/>')
    # ---- body
    a(f'<path d="M4 172 C4 140 22 131 54 124 L66 116 H94 L106 124 C138 131 156 140 156 172Z" fill="url(#c)"/><g clip-path="url(#body)">')
    if cloth == "plaid":
        a("".join(f'<path d="M{x} 110V172" stroke="{c2}" stroke-width="5" opacity=".55"/>' for x in range(8, 160, 18)) + "".join(f'<path d="M0 {y}H160" stroke="{c2}" stroke-width="5" opacity=".45"/>' for y in range(126, 172, 16)))
    if cloth == "hawaii":
        a("".join(f'<g transform="translate({x} {y})" fill="{c2}">' + "".join(f'<ellipse rx="3" ry="6" cy="-5" transform="rotate({r})"/>' for r in range(0, 360, 72)) + f'<circle r="2.4" fill="#d3443c"/></g>' for x, y in ((22, 156), (44, 140), (118, 138), (138, 158), (30, 172), (116, 164), (48, 164))))
    if cloth == "leopard":
        a("".join(f'<ellipse cx="{(x*23+y*11)%158}" cy="{122+y*9}" rx="4.4" ry="3.2" fill="none" stroke="{c2}" stroke-width="2.2" stroke-dasharray="7 3"/>' for x in range(7) for y in range(6)))
    if cloth == "military":
        a(f'<path d="M20 146 h30 v14 h-30z M110 146 h30 v14 h-30z" fill="{c2}"/><path d="M24 151h22M24 155h16M114 151h22" stroke="{light(c2,.4)}" stroke-width="1.6"/>')
    a("</g>")
    # ---- neck
    nw = jaw * .52 + (6 if "neck" in ext else 0)
    a(f'<path d="M{CX-nw} {EY+24} V{EY+44} Q{CX} {EY+60} {CX+nw} {EY+44} V{EY+24}Z" fill="{sh}"/>')
    # ---- collars
    if cloth in ("suit", "tux"):
        a(f'<path d="M{CX-18} 121 L{CX} 160 L{CX+18} 121 L{CX+12} 116 L{CX} 128 L{CX-12} 116Z" fill="{c2}"/><path d="M{CX-22} 119 L{CX-42} 138 L{CX-30} 142 L{CX-3} 172 L{CX} 160 L{CX-17} 120Z M{CX+22} 119 L{CX+42} 138 L{CX+30} 142 L{CX+3} 172 L{CX} 160 L{CX+17} 120Z" fill="{dark(c1,.3) if cloth=="suit" else "#2b2b35"}"/>')
    if cloth in ("shirt", "plaid", "hawaii", "military"):
        cc = c2 if cloth == "shirt" else (c1 if cloth != "military" else c2)
        a(f'<path d="M{CX-15} 116 L{CX-26} 126 L{CX-10} 138 L{CX} 127 L{CX+10} 138 L{CX+26} 126 L{CX+15} 116 L{CX} 128Z" fill="{light(cc,.12)}" stroke="{dark(cc,.4)}" stroke-width="1"/><path d="M{CX} 130V172" stroke="{dark(c1,.45)}" stroke-width="1.6"/><circle cx="{CX}" cy="146" r="1.8" fill="{light(c2,.5)}"/><circle cx="{CX}" cy="161" r="1.8" fill="{light(c2,.5)}"/>')
    if cloth in ("leather", "jacket"):
        a(f'<path d="M{CX-16} 118 L{CX} 150 L{CX+16} 118 L{CX+10} 172 H{CX-10}Z" fill="{c2}"/><path d="M{CX-16} 116 L{CX-36} 128 L{CX-20} 150 L{CX-7} 172 L{CX-6} 150Z M{CX+16} 116 L{CX+36} 128 L{CX+20} 150 L{CX+7} 172 L{CX+6} 150Z" fill="{light(c1,.13)}" stroke="{dark(c1,.5)}" stroke-width="1"/>')
    if cloth == "turtleneck":
        a(f'<path d="M{CX-19} 126 V108 Q{CX} 117 {CX+19} 108 V126 Q{CX} 136 {CX-19} 126Z" fill="{light(c1,.12)}"/><path d="M{CX-19} 116 Q{CX} 125 {CX+19} 116" stroke="{dark(c1,.35)}" stroke-width="1.4" fill="none"/>')
    if cloth == "cardigan":
        a(f'<path d="M{CX-20} 118 Q{CX} 132 {CX+20} 118 L{CX+8} 172 H{CX-8}Z" fill="{c2}"/><path d="M{CX-20} 118 L{CX-8} 172 M{CX+20} 118 L{CX+8} 172" stroke="{dark(c1,.3)}" stroke-width="3"/>')
    if cloth in ("tank", "gown"):
        a(f'<path d="M{CX-46} 128 Q{CX-28} 121 {CX-18} 119 Q{CX} 132 {CX+18} 119 Q{CX+28} 121 {CX+46} 128 L{CX+32} 146 Q{CX} {158 if cloth=="tank" else 152} {CX-32} 146Z" fill="url(#s)"/><path d="M{CX-34} 124 L{CX-26} 147 M{CX+34} 124 L{CX+26} 147" stroke="{c1}" stroke-width="{8 if cloth=="tank" else 4}"/><path d="M{CX-33} 146 Q{CX} {158 if cloth=="tank" else 152} {CX+33} 146" stroke="{c2}" stroke-width="2.4" fill="none"/>')
    if cloth == "blouse":
        a(f'<path d="M{CX-17} 117 L{CX} 146 L{CX+17} 117 Q{CX} 128 {CX-17} 117Z" fill="{sk}"/><path d="M{CX-18} 116 L{CX} 147 L{CX+18} 116" stroke="{c2}" stroke-width="3.4" fill="none" stroke-linejoin="round"/>')
    if cloth == "hoodie":
        a(f'<path d="M{CX-26} 124 Q{CX-30} 106 {CX-14} 110 Q{CX} 128 {CX+14} 110 Q{CX+30} 106 {CX+26} 124 Q{CX} 148 {CX-26} 124Z" fill="{dark(c1,.18)}"/><path d="M{CX-8} 134 v20 M{CX+8} 134 v17" stroke="{c2}" stroke-width="2.4" stroke-linecap="round"/>')
    if cloth == "tee":
        a(f'<path d="M{CX-19} 117 Q{CX} 137 {CX+19} 117" stroke="{c2}" stroke-width="4" fill="none"/>')
    if cloth == "overalls":
        a(f'<path d="M{CX-19} 117 Q{CX} 136 {CX+19} 117 L{CX+40} 124 V172 H{CX-40} V124Z" fill="{c2}"/><path d="M{CX-28} 146 H{CX+28} V172 H{CX-28}Z M{CX-34} 122 l10 0 l4 26 h-10z M{CX+34} 122 l-10 0 l-4 26 h10z" fill="{c1}"/><circle cx="{CX-23}" cy="149" r="3" fill="#f3c14b"/><circle cx="{CX+23}" cy="149" r="3" fill="#f3c14b"/>')
    if "tie" in ext: a(f'<path d="M{CX-5} 126 h10 l-2 8 l5 26 l-8 10 l-8 -10 l5 -26z" fill="{ext["tie"]}" stroke="{dark(ext["tie"],.4)}" stroke-width=".8"/>')
    if "bow" in ext: a(f'<path d="M{CX} 127 l-14 -7 v15z M{CX} 127 l14 -7 v15z" fill="{light(ext["bow"],.12)}" stroke="#0008" stroke-width=".6"/><circle cx="{CX}" cy="127" r="3.4" fill="{dark(ext["bow"],.2)}"/>')
    if "chain" in ext: a(f'<path d="M{CX-14} 121 Q{CX-10} 146 {CX} 148 Q{CX+10} 146 {CX+14} 121" stroke="#f0c34e" stroke-width="1.8" fill="none"/>')
    if "pearls" in ext: a("".join(f'<circle cx="{CX+x}" cy="{123+ (18*18-x*x)**.5*.5:.1f}" r="2.7" fill="#fbf6ee" stroke="#b9ab9a" stroke-width=".5"/>' for x in range(-17, 18, 5)))
    if "surfneck" in ext: a(f'<path d="M{CX-13} 119 Q{CX} 144 {CX+13} 119" stroke="#5a3318" stroke-width="1.8" fill="none"/><path d="M{CX-3} 132 l3 12 l3 -12z" fill="#fff8ea"/>')
    # ---- ears
    for s in (-1, 1):
        if hs not in ("bob", "long", "scarf", "wavy", "braids") :
            a(f'<ellipse cx="{CX+s*(fw+1)}" cy="{EY+5}" rx="6" ry="9" fill="{sk if s<0 else sh}"/><path d="M{CX+s*(fw+2)} {EY} q{s*3} 5 0 10" stroke="{dark(sk,.4)}" stroke-width="1.2" fill="none"/>')
    # ---- head
    chin = EY + 40
    a(f'<path d="M{CX-fw} {EY-8} C{CX-fw} {top-8} {CX+fw} {top-8} {CX+fw} {EY-8} C{CX+fw+1} {EY+12} {CX+jaw*.86:.0f} {EY+26} {CX+jaw*.5:.0f} {chin-3} Q{CX} {chin+5} {CX-jaw*.5:.0f} {chin-3} C{CX-jaw*.86:.0f} {EY+26} {CX-fw-1} {EY+12} {CX-fw} {EY-8}Z" fill="url(#s)"/>')
    a(f'<g fill="#e2574c" opacity="{.16 if skin in ("deep","dark","brown") else .2}"><ellipse cx="{CX-19}" cy="{EY+15}" rx="8" ry="5"/><ellipse cx="{CX+19}" cy="{EY+15}" rx="8" ry="5"/></g>')
    if "freckles" in ext: a("".join(f'<circle cx="{CX+x}" cy="{EY+y}" r="1" fill="{dark(sk,.35)}"/>' for x, y in ((-21, 11), (-16, 13), (-19, 16), (21, 11), (16, 13), (19, 16), (-12, 11), (12, 11))))
    if "wrinkles" in ext: a(f'<g stroke="{dark(sk,.3)}" stroke-width="1.1" fill="none" opacity=".75"><path d="M{CX-14} {EY-24} q14 -4 28 0 M{CX-11} {EY-29} q11 -3 22 0 M{CX-25} {EY+10} q7 4 13 1 M{CX+25} {EY+10} q-7 4 -13 1 M{CX-14} {EY+15} q-5 6 -4 12 M{CX+14} {EY+15} q5 6 4 12"/></g>')
    if "scar" in ext: a(f'<path d="M{CX+16} {EY-20} l6 28" stroke="{light(sk,.5)}" stroke-width="2"/>')
    if "scar2" in ext: a(f'<path d="M{CX-24} {EY+8} l9 15" stroke="{dark(sk,.35)}" stroke-width="1.8"/>')
    # ---- beard (under the mouth)
    mouth = EY + 25
    if beard in ("full", "white"):
        a(f'<path d="M{CX-fw} {EY+4} C{CX-fw+3} {EY+16} {CX-16} {EY+14} {CX-11} {EY+17} Q{CX} {EY+13} {CX+11} {EY+17} C{CX+16} {EY+14} {CX+fw-3} {EY+16} {CX+fw} {EY+4} C{CX+fw+2} {EY+30} {CX+20} {chin+13} {CX} {chin+13} C{CX-20} {chin+13} {CX-fw-2} {EY+30} {CX-fw} {EY+4}Z" fill="url(#h)"/>')
    if beard == "goatee": a(f'<path d="M{CX-12} {EY+19} Q{CX} {EY+14} {CX+12} {EY+19} L{CX+11} {chin-1} Q{CX} {chin+11} {CX-11} {chin-1}Z" fill="{hair if hs!="bald" else "#1c1412"}" opacity=".92"/><path d="M{CX-8} {EY+22} h16 v9 h-16z" fill="{sk}"/>')
    if beard == "stubble": a(f'<path d="M{CX-fw+2} {EY+8} C{CX-20} {EY+18} {CX-12} {EY+15} {CX} {EY+16} C{CX+12} {EY+15} {CX+20} {EY+18} {CX+fw-2} {EY+8} C{CX+jaw*.8:.0f} {EY+28} {CX+18} {chin+1} {CX} {chin+1} C{CX-18} {chin+1} {CX-jaw*.8:.0f} {EY+28} {CX-fw+2} {EY+8}Z" fill="{hair}" opacity=".28"/>')
    # ---- nose
    n = 5.5 + (jaw - 20) * .13
    a(f'<path d="M{CX+1} {EY+1} Q{CX+n+2:.1f} {EY+12} {CX+n:.1f} {EY+15} Q{CX} {EY+19} {CX-n:.1f} {EY+15}" stroke="{dark(sk,.38)}" stroke-width="1.8" fill="none" stroke-linecap="round" stroke-linejoin="round"/><ellipse cx="{CX-1}" cy="{EY+11}" rx="2.4" ry="3.4" fill="{hi}" opacity=".6"/>')
    # ---- the face itself: everything below changes with the expression
    fem = bw < 3
    look = {"look": 4.2}.get(face, 0)
    shut = face == "blink"
    lash = "#1d1218"
    for s in (-1, 1):
        x = CX + s * 14
        if face == "joy" or shut:
            up = -1 if face == "joy" else 1
            a(f'<path d="M{x-7} {EY+ (1 if up<0 else -1)} Q{x} {EY+up*6} {x+7} {EY+(1 if up<0 else -1)}" stroke="{lash}" stroke-width="2.6" fill="none" stroke-linecap="round"/>')
        else:
            eh = {"frown": 4.2, "smirk": 4.6, "sad": 5}.get(face, 6)
            a(f'<clipPath id="e{s+1}"><ellipse cx="{x}" cy="{EY}" rx="7.6" ry="{eh}"/></clipPath><ellipse cx="{x}" cy="{EY}" rx="7.6" ry="{eh}" fill="#fffdf8"/><g clip-path="url(#e{s+1})"><circle cx="{x+look}" cy="{EY+(1.5 if face=="sad" else 0)}" r="4.6" fill="{iris}"/><circle cx="{x+look}" cy="{EY+(1.5 if face=="sad" else 0)}" r="2.4" fill="#130d12"/><circle cx="{x+look-1.6}" cy="{EY-1.7}" r="1.3" fill="#fff"/></g>')
            a(f'<path d="M{x-8} {EY-.5} Q{x} {EY-eh*1.75:.1f} {x+8} {EY-.5}" stroke="{lash}" stroke-width="{2.4 if fem else 1.9}" fill="none" stroke-linecap="round"/>')
            if fem: a(f'<path d="M{x+s*7.4} {EY-1} l{s*4} -3.4" stroke="{lash}" stroke-width="1.9" stroke-linecap="round"/>')
        inner, outer = {"frown": (5, -2), "sad": (-5, 2), "joy": (-3, -3), "look": (-2, -3), "smirk": ((-4, -5) if s > 0 else (2, 0))}.get(face, (0, 0))
        by = EY - 13
        bc = hd if hs not in ("bald",) else "#1c1412"
        if hair in ("#ff7ab0", "#3bc4d9"): bc = "#4a2a2a"
        a(f'<path d="M{x-s*8} {by+inner} Q{x} {by-4+(inner+outer)/2} {x+s*9} {by+1+outer}" stroke="{bc}" stroke-width="{bw}" fill="none" stroke-linecap="round"/>')
    lip = ext.get("lips") or dark(sk, .5)
    lw = 2.8 if "lips" in ext else 2.3
    if face == "joy":
        a(f'<path d="M{CX-13} {mouth-3} Q{CX} {mouth-1} {CX+13} {mouth-3} Q{CX+10} {mouth+10} {CX} {mouth+10} Q{CX-10} {mouth+10} {CX-13} {mouth-3}Z" fill="#6b1a24" stroke="{lip}" stroke-width="1.8"/><path d="M{CX-10} {mouth-1.6} Q{CX} {mouth} {CX+10} {mouth-1.6} L{CX+9} {mouth+2} Q{CX} {mouth+3.4} {CX-9} {mouth+2}Z" fill="#fffdf8"/>')
    else:
        d = {"smirk": f"M{CX-9} {mouth+1} Q{CX+3} {mouth+4} {CX+12} {mouth-5}", "frown": f"M{CX-10} {mouth+3} Q{CX} {mouth-2} {CX+10} {mouth+3}",
             "sad": f"M{CX-10} {mouth+5} Q{CX} {mouth-5} {CX+10} {mouth+5}", "look": f"M{CX-6} {mouth+1} Q{CX} {mouth} {CX+7} {mouth+1}"}.get(face, f"M{CX-10} {mouth} Q{CX} {mouth+3} {CX+10} {mouth}")
        if "lips" in ext and face != "look":
            a(f'<path d="{d}" stroke="{lip}" stroke-width="5.4" fill="none" stroke-linecap="round"/><path d="{d}" stroke="{dark(lip,.5)}" stroke-width="1.3" fill="none"/>')
        else: a(f'<path d="{d}" stroke="{lip}" stroke-width="{lw}" fill="none" stroke-linecap="round"/>')
        if face == "smirk": a(f'<path d="M{CX+14} {mouth-8} q3 3 1 7" stroke="{dark(sk,.35)}" stroke-width="1.4" fill="none"/>')
    if face == "frown": a(f'<path d="M{CX-3} {EY-13} v5 M{CX+3} {EY-13} v5" stroke="{dark(sk,.38)}" stroke-width="1.5"/><path d="M{CX+fw-6} {EY-26} q-5 8 0 10 q5 -2 0 -10z" fill="#9fdcf5" stroke="#5aa9cc" stroke-width=".7"/>')
    # ---- moustaches (over the lip)
    hb = hair
    if beard == "mustache": a(f'<path d="M{CX} {EY+17} C{CX-8} {EY+14} {CX-17} {EY+20} {CX-19} {EY+25} C{CX-10} {EY+23} {CX-4} {EY+23} {CX} {EY+20} C{CX+4} {EY+23} {CX+10} {EY+23} {CX+19} {EY+25} C{CX+17} {EY+20} {CX+8} {EY+14} {CX} {EY+17}Z" fill="{hb}" stroke="{hd}" stroke-width=".7"/>')
    if beard == "walrus": a(f'<path d="M{CX} {EY+15} C{CX-12} {EY+12} {CX-21} {EY+22} {CX-20} {EY+36} C{CX-14} {EY+27} {CX-6} {EY+25} {CX} {EY+24} C{CX+6} {EY+25} {CX+14} {EY+27} {CX+20} {EY+36} C{CX+21} {EY+22} {CX+12} {EY+12} {CX} {EY+15}Z" fill="url(#h)" stroke="{hd}" stroke-width=".7"/>')
    if beard in ("full", "white"): a(f'<path d="M{CX-15} {EY+22} Q{CX-6} {EY+14} {CX} {EY+18} Q{CX+6} {EY+14} {CX+15} {EY+22} Q{CX+6} {EY+21} {CX} {EY+21.5} Q{CX-6} {EY+21} {CX-15} {EY+22}Z" fill="{hl}"/>')
    # ---- hair in front
    L, R = CX - fw - 2, CX + fw + 2
    cap = f"M{L} {EY-2} C{L-5} {top-16} {R+5} {top-16} {R} {EY-2}"
    front = {
        "short": cap + f" L{R-4} {EY-16} Q{CX+8} {top+6} {CX-6} {EY-26} Q{L+8} {EY-24} {L+4} {EY-14}Z",
        "crew": f"M{L} {EY-8} C{L-1} {top-8} {R+1} {top-8} {R} {EY-8} L{R-4} {EY-22} Q{CX} {EY-31} {L+4} {EY-22}Z",
        "sides": f"M{L-1} {EY+4} C{L-6} {EY-12} {L} {EY-24} {L+7} {EY-28} L{L+5} {EY-10}Z M{R+1} {EY+4} C{R+6} {EY-12} {R} {EY-24} {R-7} {EY-28} L{R-5} {EY-10}Z",
        "slick": cap + f" L{R-3} {EY-14} C{R-8} {EY-32} {CX} {EY-30} {CX-10} {EY-29} C{L+10} {EY-28} {L+4} {EY-20} {L+3} {EY-14}Z",
        "side": cap + f" L{R-3} {EY-12} Q{R-6} {EY-26} {CX+8} {EY-22} Q{CX-12} {EY-20} {CX-16} {EY-30} Q{L+6} {EY-24} {L+4} {EY-10}Z",
        "pompadour": f"M{L} {EY-4} C{L-4} {EY-26} {L-2} {top-10} {CX-14} {top-13} C{CX+6} {top-28} {R+10} {top-16} {R+2} {top+8} L{R} {EY-4} L{R-4} {EY-20} C{CX+14} {EY-28} {CX-10} {EY-22} {L+6} {EY-22}Z",
        "spiky": f"M{L} {EY-6} L{L-7} {EY-22} L{L+3} {EY-26} L{L-1} {top-12} L{CX-16} {top-6} L{CX-10} {top-22} L{CX+3} {top-9} L{CX+16} {top-20} L{CX+20} {top-4} L{R+6} {top-6} L{R} {EY-22} L{R+7} {EY-18} L{R} {EY-6} L{R-5} {EY-20} L{CX+12} {EY-27} L{CX+6} {EY-20} L{CX-4} {EY-28} L{CX-12} {EY-20} L{L+7} {EY-24}Z",
        "messy": f"M{L} {EY-2} C{L-8} {EY-22} {L-4} {top-6} {CX-18} {top-9} C{CX-8} {top-20} {CX+10} {top-16} {CX+16} {top-10} C{R+4} {top-10} {R+8} {EY-20} {R} {EY-2} L{R-4} {EY-18} Q{CX+18} {EY-20} {CX+10} {EY-28} Q{CX+4} {EY-17} {CX-8} {EY-25} Q{CX-14} {EY-16} {L+5} {EY-16}Z",
        "bob": cap.replace(f"{EY-2} C", f"{EY+24} C").replace(f"{R} {EY-2}", f"{R} {EY+24}") + f" L{R-7} {EY-12} H{L+7}Z",
        "long": cap + f" L{R-2} {EY-2} C{R-4} {EY-22} {CX+10} {EY-28} {CX-4} {top+3} C{CX-10} {EY-24} {L+4} {EY-22} {L+2} {EY-2}Z",
        "wavy": cap + f" C{R-3} {EY-20} {CX+16} {EY-26} {CX+6} {top+4} C{CX-4} {EY-20} {L+10} {EY-22} {L+2} {EY-2}Z",
        "bun": cap + f" C{R-4} {EY-22} {CX+12} {EY-31} {CX} {EY-31} C{CX-12} {EY-31} {L+4} {EY-22} {L} {EY-2}Z",
        "tight": f"M{L+1} {EY-10} C{L} {top-9} {R} {top-9} {R-1} {EY-10} C{R-5} {EY-26} {CX+12} {EY-32} {CX} {EY-32} C{CX-12} {EY-32} {L+5} {EY-26} {L+1} {EY-10}Z",
        "braids": cap + f" C{R-4} {EY-22} {CX+12} {EY-31} {CX} {EY-34} C{CX-12} {EY-31} {L+4} {EY-22} {L} {EY-2}Z",
        "pixie": cap + f" L{R-3} {EY-8} Q{R-4} {EY-20} {CX+14} {EY-26} Q{CX} {EY-14} {L+9} {EY-14} L{L+3} {EY+2}Z",
        "pigtails": cap + f" L{R-4} {EY-14} L{CX+18} {EY-22} L{CX+10} {EY-15} L{CX} {EY-22} L{CX-10} {EY-15} L{CX-18} {EY-22} L{L+4} {EY-14}Z",
        "beehive": cap + f" C{R-2} {EY-20} {CX+16} {EY-24} {CX+10} {EY-32} C{CX} {EY-20} {L+8} {EY-20} {L+2} {EY-2}Z",
    }.get(hs)
    if front: a(f'<path d="{front}" fill="url(#h)" fill-rule="nonzero"/>')
    if hs in ("short", "slick", "side", "long", "wavy", "bun", "tight"): a(f'<path d="M{CX-20} {top+9} Q{CX-6} {top+2} {CX+12} {top+4}" stroke="{light(hair,.45)}" stroke-width="2.4" fill="none" stroke-linecap="round" opacity=".55"/>')
    if hs == "bald": a(f'<ellipse cx="{CX-12}" cy="{top+11}" rx="9" ry="4.5" fill="#fff" opacity=".3" transform="rotate(-18 {CX-12} {top+11})"/>')
    if hs == "curly": a("".join(f'<circle cx="{CX+x}" cy="{EY+y}" r="{r}" fill="{c}"/>' for x, y, r, c in ((-33, -12, 9, hd), (33, -12, 9, hd), (-34, -26, 10, hair), (34, -26, 10, hd), (-25, -39, 11, hl), (25, -39, 11, hair), (-9, -46, 12, hl), (10, -46, 12, hair), (-15, -32, 8, hair), (3, -34, 8, hl), (19, -31, 8, hair), (-34, 0, 7, hd), (34, 0, 7, hd))))
    if hs == "mohawk": a(f'<path d="M{CX-9} {EY-24} Q{CX-13} {top-20} {CX} {top-26} Q{CX+13} {top-20} {CX+9} {EY-24} Q{CX} {EY-30} {CX-9} {EY-24}Z" fill="#c9302a"/><path d="M{CX-3} {EY-28} V{top-20}" stroke="#ff7b5a" stroke-width="2"/>')
    if hs == "afro": a(f'<path d="M{CX-fw-4} {EY-4} C{CX-fw-10} {top-16} {CX+fw+10} {top-16} {CX+fw+4} {EY-4} C{CX+fw-4} {EY-26} {CX+14} {EY-30} {CX} {EY-30} C{CX-14} {EY-30} {CX-fw+4} {EY-26} {CX-fw-4} {EY-4}Z" fill="{hair}"/><g fill="{light(hair,.12)}">' + "".join(f'<circle cx="{CX+x}" cy="{EY+y}" r="4"/>' for x, y in ((-30, -44), (-14, -54), (4, -57), (-40, -26), (20, -52), (-22, -38))) + "</g>")
    if hs == "scarf":
        sc = ext["scarf"]
        a(f'<path d="M{CX-fw-2} {EY+12} C{CX-fw-12} {top-20} {CX+fw+12} {top-20} {CX+fw+2} {EY+12} C{CX+fw-3} {EY-24} {CX+12} {EY-30} {CX} {EY-30} C{CX-12} {EY-30} {CX-fw+3} {EY-24} {CX-fw-2} {EY+12}Z" fill="{sc}"/><path d="M{CX-fw-3} {EY+10} C{CX-fw} {EY+34} {CX-12} {chin+3} {CX} {chin+4} C{CX+12} {chin+3} {CX+fw} {EY+34} {CX+fw+3} {EY+10} L{CX+fw+9} {EY+40} Q{CX} {chin+34} {CX-fw-9} {EY+40}Z" fill="{sc}"/><path d="M{CX-20} {chin+10} Q{CX} {chin+18} {CX+24} {chin+4} M{CX-24} {top+7} Q{CX} {top-6} {CX+22} {top+6}" stroke="{light(sc,.35)}" stroke-width="2" fill="none"/>')
    # ---- accessories
    if "headband" in ext: a(f'<path d="M{L+2} {EY-18} Q{CX} {EY-38} {R-2} {EY-18} L{R-3} {EY-25} Q{CX} {EY-45} {L+3} {EY-25}Z" fill="{ext["headband"]}"/><path d="M{L+5} {EY-22} Q{CX} {EY-41} {R-5} {EY-22}" stroke="#fff0c2" stroke-width="1.6" fill="none" stroke-dasharray="3 3"/>')
    if "turban" in ext:
        t = ext["turban"]
        a(f'<path d="M{L-4} {EY-14} C{L-12} {top-18} {CX-12} {top-30} {CX+2} {top-30} C{CX+22} {top-30} {R+13} {top-14} {R+4} {EY-14} C{CX+18} {EY-28} {CX+4} {EY-36} {CX} {EY-38} C{CX-4} {EY-36} {CX-18} {EY-28} {L-4} {EY-14}Z" fill="{t}"/><g stroke="{dark(t,.3)}" stroke-width="1.8" fill="none"><path d="M{L-2} {EY-22} Q{CX-8} {top-2} {CX+12} {top-28} M{L-1} {EY-32} Q{CX-10} {top-8} {CX} {top-29} M{R+2} {EY-22} Q{CX+18} {top} {CX-2} {top-12} M{R+5} {EY-34} Q{CX+22} {top-10} {CX+6} {top-18}"/></g>')
    if "glasses" in ext or "cateye" in ext:
        g = ext.get("glasses") or ext["cateye"]
        for s in (-1, 1):
            if "cateye" in ext: a(f'<path d="M{CX+s*4} {EY-6} L{CX+s*28} {EY-12} Q{CX+s*27} {EY+9} {CX+s*15} {EY+9} Q{CX+s*5} {EY+9} {CX+s*4} {EY-6}Z" fill="#fff" fill-opacity=".12" stroke="{g}" stroke-width="2.6" stroke-linejoin="round"/>')
            else: a(f'<rect x="{CX+s*14.5-11}" y="{EY-9}" width="22" height="19" rx="8.5" fill="#fff" fill-opacity=".14" stroke="{g}" stroke-width="2.4"/>')
        a(f'<path d="M{CX-4} {EY-2} Q{CX} {EY-5} {CX+4} {EY-2} M{CX-26} {EY-3} L{L} {EY-1} M{CX+26} {EY-3} L{R} {EY-1}" stroke="{g}" stroke-width="2.2" fill="none"/>')
    if "shades" in ext:
        dy = 5 if face in ("look", "smirk") else 0      # over the top of the glasses: his tell
        for s in (-1, 1): a(f'<path d="M{CX+s*3} {EY-7+dy} H{CX+s*28} Q{CX+s*28} {EY+9+dy} {CX+s*16} {EY+9+dy} Q{CX+s*5} {EY+9+dy} {CX+s*3} {EY-7+dy}Z" fill="{ext["shades"]}"/><path d="M{CX+s*15-7} {EY-4+dy} l7 0 l-5 8z" fill="#7a8db8" opacity=".55"/>')
        a(f'<path d="M{L} {EY-5+dy} H{R}" stroke="{ext["shades"]}" stroke-width="3"/>')
    for k, col in (("hoops", "#f3c24b"), ("studs", "#fff6da"), ("earring", "#f3c24b")):
        if k in ext:
            for s in ((-1, 1) if k != "earring" else (-1,)):
                x, y = CX + s * (fw + 3), EY + 15
                a(f'<circle cx="{x}" cy="{y+5}" r="6.4" fill="none" stroke="{col}" stroke-width="2"/>' if k == "hoops" else f'<circle cx="{x}" cy="{y}" r="2.8" fill="{col}" stroke="#a98a3a" stroke-width=".7"/>')
    if "flower" in ext: a(f'<g transform="translate({R-4} {EY-24})" fill="{ext["flower"]}">' + "".join(f'<ellipse rx="4.4" ry="7" cy="-6" transform="rotate({r})"/>' for r in range(0, 360, 72)) + '<circle r="3.6" fill="#7a2b1a"/></g>')
    if "star" in ext: a(f'<path transform="translate({L+8} {EY-28}) scale(.8)" d="M0-10 3-3 10-3 4 2 6 9 0 5-6 9-4 2-10-3-3-3Z" fill="{ext["star"]}" stroke="#b9862a" stroke-width="1"/>')
    if "heart" in ext: a(f'<path d="M{CX+33} 136 c-3 -5 -9 -1 -6 4 l6 7 l6 -7 c3 -5 -3 -9 -6 -4z" fill="#d92b6a" opacity=".85"/>')
    if "headphones" in ext:
        h = ext["headphones"]
        a(f'<path d="M{L-3} {EY} C{L-8} {top-26} {R+8} {top-26} {R+3} {EY}" stroke="#2a2a33" stroke-width="5.5" fill="none"/>' + "".join(f'<rect x="{CX+s*(fw+6)-6}" y="{EY-9}" width="12" height="25" rx="6" fill="{h}" stroke="{dark(h,.4)}"/>' for s in (-1, 1)))
    if "visor" in ext:
        v = ext["visor"]
        a(f'<path d="M{L-1} {EY-24} Q{CX} {EY-44} {R+1} {EY-24} L{R} {EY-31} Q{CX} {EY-51} {L} {EY-31}Z" fill="#20222b"/><path d="M{L-3} {EY-22} Q{CX} {EY-42} {R+3} {EY-22} Q{R+4} {EY-13} {CX} {EY-15} Q{L-4} {EY-13} {L-3} {EY-22}Z" fill="{v}" opacity=".78"/><path d="M{L+8} {EY-25} Q{CX-6} {EY-34} {CX+12} {EY-32}" stroke="#d9ffe9" stroke-width="2" fill="none" opacity=".7"/>')
    if "cowboy" in ext:
        c = ext["cowboy"]
        a(f'<path d="M{L} {EY-24} C{L-2} {top-26} {CX-14} {top-30} {CX} {top-22} C{CX+14} {top-30} {R+2} {top-26} {R} {EY-24}Z" fill="{c}"/><path d="M{L-1} {EY-30} Q{CX} {EY-40} {R+1} {EY-30} L{R+1} {EY-23} Q{CX} {EY-33} {L-1} {EY-23}Z" fill="{dark(c,.55)}"/><path d="M{L-30} {EY-34} Q{L-12} {EY-18} {CX} {EY-24} Q{R+12} {EY-18} {R+30} {EY-34} Q{R+22} {EY-12} {CX} {EY-16} Q{L-22} {EY-12} {L-30} {EY-34}Z" fill="{light(c,.12)}" stroke="{dark(c,.35)}" stroke-width="1"/>')
    if "fedora" in ext or "hat" in ext:
        c = ext.get("fedora") or ext["hat"]
        a(f'<path d="M{L+1} {EY-24} L{L+5} {top-16} Q{CX-10} {top-24} {CX} {top-17} Q{CX+10} {top-24} {R-5} {top-16} L{R-1} {EY-24}Z" fill="{c}"/><path d="M{L+1} {EY-33} H{R-1} V{EY-24} H{L+1}Z" fill="{dark(c,.55) if "fedora" in ext else light(c,.6)}"/><ellipse cx="{CX}" cy="{EY-23}" rx="{fw+17}" ry="6.5" fill="{light(c,.1)}" stroke="{dark(c,.4)}" stroke-width="1"/>')
        if "hat" in ext: a(f'<g transform="translate({R-9} {EY-31})" fill="#fbf6ee">' + "".join(f'<ellipse rx="3" ry="5.4" cy="-5" transform="rotate({r})"/>' for r in range(0, 360, 60)) + '<circle r="2.8" fill="#f3c24b"/></g>')
    if "trucker" in ext or "cap" in ext:
        c = ext.get("trucker") or ext["cap"]
        a(f'<path d="M{L-1} {EY-20} C{L-3} {top-22} {R+3} {top-22} {R+1} {EY-20} Q{CX} {EY-32} {L-1} {EY-20}Z" fill="{c}"/><path d="M{CX-17} {EY-28} Q{CX-17} {top-14} {CX} {top-15} Q{CX+17} {top-14} {CX+17} {EY-28} Q{CX} {EY-32} {CX-17} {EY-28}Z" fill="{"#f3ecd9" if "trucker" in ext else light(c,.14)}"/>' + (f'<path d="M{CX} {EY-44} c-4 -6 -11 -1 -7 5 l7 7 l7 -7 c4 -6 -3 -11 -7 -5z" fill="#c9302a"/>' if "trucker" in ext else f'<path d="M{CX} {EY-51} c-4 6 -11 9 -9 14 c1 4 6 4 7 1 l-2 6 h8 l-2 -6 c1 3 6 3 7 -1 c2 -5 -5 -8 -9 -14z" fill="#7ef0d0"/>') + f'<path d="M{L-4} {EY-19} Q{CX} {EY-36} {R+4} {EY-19} Q{R+6} {EY-12} {R-3} {EY-14} Q{CX} {EY-24} {L+3} {EY-14} Q{L-6} {EY-12} {L-4} {EY-19}Z" fill="{dark(c,.3)}"/>')
    a("</svg>")
    return "".join(o)


def render(job):
    name, face = job
    subprocess.run(["rsvg-convert", "-w", "160", "-h", "170", "-o", str(OUT / f"{name.lower()}-{face}.png")], input=svg(name, face).encode(), check=True)


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    who = [n for n in P if not sys.argv[1:] or n in sys.argv[1:]]
    with ThreadPoolExecutor(4) as ex:
        list(ex.map(render, [(n, f) for n in who for f in FACES]))
    print(len(who), "people,", len(FACES), "faces each")
