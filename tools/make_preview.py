"""Genera res/preview.png: el panel con mandos (en las posiciones del patch
Iterum Basic), jacks, tornillos y luces encendidas. Uso: python3 tools/make_preview.py"""
import os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
from positions import P, LED_R_PX, SX

def inner(path):
    s = open(path).read()
    vb = re.search(r'viewBox="([^"]+)"', s).group(1).split()
    body = re.sub(r'^.*?<svg[^>]*>', '', s, flags=re.S).rsplit('</svg>', 1)[0]
    return float(vb[2]), body

# knobs: (valor, mínimo, máximo) como en patches/Iterum Basic.vcv
KNOBS = {"PITCH_PARAM": (1, -2, 5), "ENV_PARAM": (0.708, 0, 1), "LPF_PARAM": (1, 0, 1), "BASH_PARAM": (0.33, -1, 1),
         "SAWMOD_PARAM": (0.2, 0, 1), "SMASH_PARAM": (0.25, 0, 1), "DEEP_PARAM": (0, 0, 1)}
LEDS = {"TRIG_LIGHT_L": ("#ff0000", 1), "TRIG_LIGHT_R": ("#ff0000", 0.8), "HIT_LIGHT_L": ("#ff7500", 1),
        "HIT_LIGHT_R": ("#ff7500", 1), "SLM_LIGHT": ("#8fff41", 1), "BAT_LIGHT": ("#8fff41", 1)}
_, panel = inner(os.path.join(ROOT, 'res/MetchaIterum.svg'))
C = lambda n: inner(os.path.join(ROOT, 'res/components', n + '.svg'))
out = [panel]
r = LED_R_PX / SX
for k, (x, y) in P.items():
    if k in LEDS:
        col, a = LEDS[k]
        out.append('<circle cx="%.3f" cy="%.3f" r="%.3f" fill="%s" fill-opacity="%.2f"/>' % (x, y, r, col, a))
    elif k in KNOBS:
        v, lo, hi = KNOBS[k]
        ang = -135 + 270 * (v - lo) / (hi - lo)
        sz, kb = C('IterumKnob')
        out.append('<g transform="translate(%.3f,%.3f) rotate(%.2f %.3f %.3f)">%s</g>' % (x - sz / 2, y - sz / 2, ang, sz / 2, sz / 2, kb))
    elif k in ("SLM_PARAM", "BAT_PARAM"):
        sz, b = C('IterumButton_0')
        out.append('<g transform="translate(%.3f,%.3f)">%s</g>' % (x - sz / 2, y - sz / 2, b))
    elif k.endswith(("_INPUT", "_OUTPUT")):
        sz, j = C('IterumJack')
        out.append('<g transform="translate(%.3f,%.3f)">%s</g>' % (x - sz / 2, y - sz / 2, j))
for x, y in ((7.62, 3.0), (43.18, 3.0), (7.62, 125.5), (43.18, 125.5)):
    out.append('<circle cx="%s" cy="%s" r="1.6" fill="#2a2a2a"/><circle cx="%s" cy="%s" r="1.3" fill="#3c3c3c"/>'
               '<path d="M%s,%s h1.6 M%s,%s v1.6" stroke="#111" stroke-width="0.35"/>' % (x, y, x, y, x - 0.8, y, x, y - 0.8))
svg = ('<svg xmlns="http://www.w3.org/2000/svg" width="50.8mm" height="128.5mm" viewBox="0 0 50.8 128.5">%s</svg>' % "".join(out))
tmp = os.path.join(HERE, '_preview.svg')
open(tmp, 'w').write(svg)
subprocess.check_call(['node', os.path.join(HERE, 'render.js'), tmp, os.path.join(ROOT, 'res/preview.png'), '12'])
os.remove(tmp)
print('res/preview.png')
