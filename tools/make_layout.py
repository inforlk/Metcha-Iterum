#!/usr/bin/env python3
"""Genera src/IterumLayout.hpp con las posiciones (mm) de positions.py."""
import sys
from positions import P
o = ["// Generado por tools/make_layout.py: no editar a mano", "#pragma once", "", "namespace iterum_layout {"]
for k, (x, y) in P.items():
    o.append(f"static const float {k}[2] = {{{x:.3f}f, {y:.3f}f}};")
o.append("}")
open(sys.argv[1], "w").write("\n".join(o) + "\n")
