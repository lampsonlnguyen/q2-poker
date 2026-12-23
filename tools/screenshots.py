#!/usr/bin/env python3
"""The README's pictures from build/shots. usage: screenshots.py PPMDIR OUTDIR"""
import pathlib, sys
from PIL import Image
src, out = map(pathlib.Path, sys.argv[1:3])
for name, ppm in dict(title="title", venues="venue-4", garage="v1-player-you", riverboat="v3-player-think", paris="v4-player-award", beach="v5-player-you",
                      tokyo="v6-player-you", macau="v7-player-show", vegas="v8-player-size", table="v5-table-you", showdown="v3-table-show", stats="stats", ranks="help-5").items():
    Image.open(src / f"{ppm}.ppm").save(out / f"{name}.png", optimize=True)
