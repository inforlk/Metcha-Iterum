#!/usr/bin/env python3
"""Panel de Metcha Iterum: calco (traced.json) + título ITERUM con las letras de
Vitra + componentes dibujados como en el panel original. Genera en OUT:
  MetchaIterum.svg, components/*.svg, preview.svg (y preview-lit.svg con luces)."""
import json, math, os, sys
import metcha_letters as ML
from positions import P, SX, KNOB_R_PX, JACK_R_PX, BTN_R_PX, LED_R_PX

W, H = 50.8, 128.5
BG, WHITE = "#000000", "#eef0ef"
T = json.load(open(sys.argv[1])); OUT = sys.argv[2]
os.makedirs(OUT + "/components", exist_ok=True)
doc = ML.svg_doc
mm = lambda px: px / SX

def panel():
    o = [f'<rect width="{W}" height="{H}" fill="{BG}"/>',
         f'<path fill="{WHITE}" fill-rule="evenodd" d="{" ".join(T["white"])}"/>']
    ML.out.clear()
    ML.text("ITERUM", W / 2, 7.6, 6.0, track=0.73, weight=1.25, fill=WHITE)
    return "".join(o + ML.out)

def hexpts(c, R):
    return " ".join(f"{c+R*math.cos(math.radians(90+60*i)):.3f},{c+R*math.sin(math.radians(90+60*i)):.3f}" for i in range(6))

# knob: disco negro con aro blanco y puntero blanco (como el dibujo original)
KD = round(2 * mm(KNOB_R_PX), 2); kc = KD / 2; ring = mm(6.2)
knob_fg = (f'<circle cx="{kc}" cy="{kc}" r="{kc-ring/2:.3f}" fill="#000" stroke="{WHITE}" stroke-width="{ring:.3f}"/>'
           f'<line x1="{kc}" y1="{kc}" x2="{kc}" y2="{ring*1.1:.3f}" stroke="{WHITE}" stroke-width="{mm(7.5):.3f}"/>')
# jack: tuerca hexagonal gris, anillo gris oscuro, agujero negro
JD = round(2 * mm(JACK_R_PX), 2); jc = JD / 2
jack = (f'<polygon points="{hexpts(jc, jc)}" fill="#b3b3b3"/>'
        f'<circle cx="{jc}" cy="{jc}" r="{mm(43):.3f}" fill="#a4a4a4"/>'
        f'<circle cx="{jc}" cy="{jc}" r="{mm(41.5):.3f}" fill="#818182"/>'
        f'<circle cx="{jc}" cy="{jc}" r="{mm(31):.3f}" fill="#000"/>')
# botón: hexágono gris con borde claro y punto blanco
BD = round(2 * mm(BTN_R_PX), 2); bc = BD / 2
def button(p):
    return (f'<polygon points="{hexpts(bc, bc)}" fill="#ffffff"/>'
            f'<polygon points="{hexpts(bc, bc - mm(4))}" fill="#d9d9d9"/>'
            f'<polygon points="{hexpts(bc, bc - mm(7))}" fill="{"#505050" if p else "#666666"}"/>'
            f'<circle cx="{bc}" cy="{bc}" r="{mm(13.5):.3f}" fill="#fff"/>')
comp = {"IterumKnob.svg": doc(knob_fg, KD, KD), "IterumJack.svg": doc(jack, JD, JD),
        "IterumButton_0.svg": doc(button(0), BD, BD), "IterumButton_1.svg": doc(button(1), BD, BD)}
for k, v in comp.items(): open(f"{OUT}/components/{k}", "w").write(v)

pan = panel()
open(f"{OUT}/MetchaIterum.svg", "w").write(doc(pan, W, H))

def inner(s): return s.split(">", 2)[2].rsplit("</svg>", 1)[0]
def place(name, x, y, D, rot=0):
    return f'<g transform="translate({x-D/2:.3f},{y-D/2:.3f}) rotate({rot},{D/2},{D/2})">{inner(comp[name])}</g>'
LIT = len(sys.argv) > 3
LED = {"TRIG": "#ff0000", "HIT": "#ff7500", "SLM": "#8fff41", "BAT": "#8fff41"}
pv = [pan]
# tornillos
for x, y in ((7.66, 2.8), (43.4, 2.8), (7.66, 125.5), (43.4, 125.5)):
    pv.append(f'<circle cx="{x}" cy="{y}" r="1.6" fill="#9a9a9a"/><circle cx="{x}" cy="{y}" r="1.25" fill="#c4c4c4"/>'
              f'<path d="M{x-0.8},{y} h1.6 M{x},{y-0.8} v1.6" stroke="#555" stroke-width="0.35"/>')
for k, (x, y) in P.items():
    if "_LIGHT" in k:
        col = LED[k.split("_")[0]]
        pv.append(f'<circle cx="{x}" cy="{y}" r="{mm(LED_R_PX):.3f}" fill="{col}" fill-opacity="{1 if LIT else 0.22}"/>')
    elif k.endswith(("_INPUT", "_OUTPUT")): pv.append(place("IterumJack.svg", x, y, JD))
    elif k in ("SLM_PARAM", "BAT_PARAM"): pv.append(place("IterumButton_0.svg", x, y, BD))
    else: pv.append(place("IterumKnob.svg", x, y, KD, -135))
open(f"{OUT}/preview{'-lit' if LIT else ''}.svg", "w").write(doc("".join(pv), W, H))
print("ok", KD, JD, BD)
