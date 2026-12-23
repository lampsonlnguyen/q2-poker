#!/usr/bin/env python3
"""Make the effects in sound/ (44.1 kHz mono WAV). Overwrites them; name some to
remake only those. Needs numpy and scipy; the build only copies the files."""
import pathlib, sys, wave
import numpy as np
from scipy.signal import butter, sosfilt
SR = 44100
OUT = pathlib.Path(__file__).resolve().parent.parent / "sound"
rng = np.random.default_rng(7)
def T(s): return np.arange(int(s * SR)) / SR
def noise(s, lo, hi): return sosfilt(butter(2, [lo, hi], "band", fs=SR, output="sos"), rng.standard_normal(int(s * SR)))
def env(n, a, d): t = np.arange(n) / SR; return np.minimum(t / a, 1) * np.exp(-t / d)
def mix(*parts):
    n = max(int(at * SR) + len(x) for at, x in parts); o = np.zeros(n)
    for at, x in parts: i = int(at * SR); o[i:i + len(x)] += x
    return o
def clay(f=1.0):                                     # one chip landing on another
    t = T(.09); return sum(a * np.sin(2 * np.pi * h * f * t) * np.exp(-t / d) for h, a, d in ((3150, .5, .012), (4720, .35, .009), (6480, .2, .006), (1480, .3, .008))) + .25 * noise(.09, 2500, 9000) * env(len(t), .0005, .004)
def stack(n, gap, spread=.08): return mix(*[(i * gap * (1 + .25 * rng.uniform(-1, 1)), clay(1 + spread * rng.uniform(-1, 1)) * (.65 + .35 * rng.random())) for i in range(n)])
def swish(s, lo, hi, d): x = noise(s, lo, hi); return x * env(len(x), s * .25, d)
def bell(f, s, v=1.0): t = T(s); return v * (np.sin(2 * np.pi * f * t) + .35 * np.sin(2 * np.pi * 2.01 * f * t) * np.exp(-t / .12) + .15 * np.sin(2 * np.pi * 3.98 * f * t) * np.exp(-t / .05)) * env(len(t), .004, s / 4)
def knock(): t = T(.12); return np.sin(2 * np.pi * (165 * t + 6 * np.exp(-t / .01))) * env(len(t), .001, .022) + .3 * noise(.12, 300, 1800) * env(len(t), .001, .008)
SOUNDS = {
 "deal": lambda: mix((0, swish(.11, 1800, 8000, .03)), (.085, .6 * swish(.11, 1600, 7000, .03)), (.17, .8 * swish(.11, 1800, 8000, .03))),
 "flip": lambda: mix((0, .7 * swish(.09, 1500, 6500, .02)), (.055, noise(.05, 900, 5000) * env(int(.05 * SR), .0008, .009))),
 "check": lambda: mix((0, knock()), (.12, .85 * knock())), "chips": lambda: stack(4, .035), "raise": lambda: stack(9, .028),
 "allin": lambda: mix((0, stack(26, .021, .12)), (.05, .25 * swish(.5, 700, 4000, .2))), "fold": lambda: .8 * swish(.2, 900, 4200, .06),
 "pot": lambda: mix((0, .35 * swish(.35, 800, 4500, .12)), (.05, stack(12, .024, .1))), "your-turn": lambda: mix((0, bell(880, .35, .7)), (.09, bell(1318.5, .45, .8))),
 "tick": lambda: .5 * noise(.02, 2500, 7000) * env(int(.02 * SR), .0004, .0025), "select": lambda: bell(1046.5, .16, .7), "back": lambda: bell(698.5, .16, .6),
 "win": lambda: mix(*[(i * .085, bell(f, .6, .8)) for i, f in enumerate((783.99, 987.77, 1174.66, 1567.98))]), "lose": lambda: mix((0, bell(440, .4, .7)), (.15, bell(349.23, .6, .7))),
 "knockout": lambda: mix(*[(i * .13, bell(f, .6, .7)) for i, f in enumerate((587.33, 466.16, 369.99, 293.66))]),
 "trophy": lambda: mix(*[(at, bell(f, s, .7)) for at, f, s in ((0, 523.25, .4), (.13, 659.25, .4), (.26, 783.99, .4), (.39, 1046.5, 1.5), (.39, 659.25, 1.5), (.39, 783.99, 1.5), (.75, 1318.51, 1.4))]) }
LEVEL = dict(tick=.18, select=.32, back=.3, deal=.4, flip=.42, fold=.36, check=.6)
for n, f in SOUNDS.items():
    if sys.argv[1:] and n not in sys.argv[1:]: continue
    x = f(); x = x / np.abs(x).max() * LEVEL.get(n, .55); k = min(400, len(x)); x[-k:] *= np.linspace(1, 0, k)
    OUT.mkdir(exist_ok=True)
    with wave.open(str(OUT / f"{n}.wav"), "wb") as w: w.setparams((1, 2, SR, 0, "NONE", "")); w.writeframes((x * 32767).astype("<i2").tobytes())
