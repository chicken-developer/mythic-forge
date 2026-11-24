"""hython tag_debug.py <asset> <part> [parm=value ...]: angle between face normal and n0 per face of a part at a
few nodes of the bevel chain (how many faces look like bevel strips)."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys
from collections import Counter
sys.path.insert(0, _T)
from hbuild import polite
polite.apply()
import hou, numpy as np
asset, part = sys.argv[1], sys.argv[2]
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
gen = hou.node("/obj/%s/generator" % asset)
for kv in sys.argv[3:]:
    k, v = kv.split("=")
    gen.parm(k).set(float(v) if "." in v else int(v))
gen.allowEditingOfContents()
names = [n.name() for n in gen.children()]
for nm in ("edges", "solid_end", "inflate", "weld_tinyfuse", "OUT_BEVEL", "bevel_tag", "OUT_QA"):
    cand = [x for x in names if x == nm or x.endswith("_" + nm)]
    if not cand:
        print(nm, "missing", [x for x in names if nm in x][:5])
        continue
    node = gen.node(cand[0])
    node.cook(force=True)
    g = node.geometry()
    prims = [p for p in g.prims() if p.type() == hou.primType.Polygon and p.attribValue("part") == part]
    h = Counter()
    hasn0 = g.findPrimAttrib("n0") is not None
    grp = g.findPrimGroup("bevel_faces")
    ingrp = 0
    for p in prims:
        n = np.array(p.normal())
        if hasn0:
            n0 = np.array(p.attribValue("n0"))
            l = np.linalg.norm(n0)
            a = -1 if l < 0.5 else int(round(np.degrees(np.arccos(np.clip(np.dot(n, n0 / l), -1, 1))) / 5.0) * 5)
            h[a] += 1
        if grp is not None and grp.contains(p):
            ingrp += 1
    print(cand[0], "prims of", part, len(prims), "in bevel_faces", ingrp, "angle to n0 (deg: count)", dict(sorted(h.items())))
