#!/usr/bin/env python3
"""Calca la imagen del panel original a trazados SVG (mm). Quita knobs, jacks,
botones, LEDs, tornillos, el título y el logotipo del fabricante."""
import json, sys, math
import numpy as np
from PIL import Image, ImageDraw
import potrace
from positions import PX, SX, SY, KNOB_R_PX, JACK_R_PX, BTN_R_PX, LED_R_PX, SCREWS_PX

SRC, OUTJ = sys.argv[1], sys.argv[2]
UP = 4
im = Image.open(SRC).convert('L')
big = im.resize((im.width * UP, im.height * UP), Image.LANCZOS)
ink = np.asarray(big) > 128
mask = Image.new('L', big.size, 0); d = ImageDraw.Draw(mask)
def circ(x, y, r): d.ellipse([(x - r) * UP, (y - r) * UP, (x + r) * UP, (y + r) * UP], fill=255)
def hexa(x, y, R): d.polygon([((x + R * math.cos(math.radians(90 + 60 * i))) * UP, (y + R * math.sin(math.radians(90 + 60 * i))) * UP) for i in range(6)], fill=255)
for k, (x, y) in PX.items():
    if k.endswith("_LIGHT_L") or k.endswith("_LIGHT_R") or k.endswith("_LIGHT"): circ(x, y, LED_R_PX + 3)
    elif k in ("SLM_PARAM", "BAT_PARAM"): hexa(x, y, BTN_R_PX + 2)
    elif k.endswith("_PARAM"): circ(x, y, KNOB_R_PX + 2.5)
    else: hexa(x, y, JACK_R_PX + 2)
for x, y in SCREWS_PX: circ(x, y, 27)
d.rectangle([195 * UP, 0, 410 * UP, 122 * UP], fill=255)        # título original
d.rectangle([185 * UP, 1416 * UP, 415 * UP, 1510 * UP], fill=255)  # logotipo del fabricante
ink &= ~(np.asarray(mask) > 0)

bmp = potrace.Bitmap(~ink)
pl = bmp.trace(turdsize=20, alphamax=0.9, opttolerance=0.3)
sx, sy = SX * UP, SY * UP
ds = []
for c in pl:
    s = c.start_point; seg = [f"M{s.x/sx:.3f},{s.y/sy:.3f}"]
    for t in c.segments:
        if t.is_corner:
            seg.append(f"L{t.c.x/sx:.3f},{t.c.y/sy:.3f} L{t.end_point.x/sx:.3f},{t.end_point.y/sy:.3f}")
        else:
            seg.append(f"C{t.c1.x/sx:.3f},{t.c1.y/sy:.3f} {t.c2.x/sx:.3f},{t.c2.y/sy:.3f} {t.end_point.x/sx:.3f},{t.end_point.y/sy:.3f}")
    ds.append(" ".join(seg) + "Z")
json.dump({"white": ds}, open(OUTJ, "w"))
print(len(ds), "trazos")
