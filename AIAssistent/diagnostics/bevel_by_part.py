"""hython bevel_by_part.py <asset>: metres of visible bevel strip and of visible hard edge per part on OUT_QA."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys
from collections import defaultdict
sys.path.insert(0, _T)
from hbuild import polite
polite.apply()
import hou, numpy as np
asset = sys.argv[1]
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
gen = hou.node("/obj/%s/generator" % asset)
for kv in sys.argv[2:]:
    k, v = kv.split("=")
    gen.parm(k).set(float(v) if "." in v else int(v))
qa = gen.node("OUT_QA")
qa.cook(force=True)
g = qa.geometry()
div = max(gen.parm("bevel_div").eval(), 1)
print("detail", {k: round(g.attribValue(k), 2) for k in ("qa_bevel_m", "qa_unbev_m", "qa_thin_m", "qa_coarse_m")})
bev = g.findPrimGroup("bevel_faces")
m = defaultdict(float); cnt = defaultdict(int)
for pr in bev.prims():
    if not pr.attribValue("seen"):
        continue
    P = np.array([v.point().position() for v in pr.vertices()])
    L = max(np.linalg.norm(P - np.roll(P, -1, 0), axis=1))
    m[pr.attribValue("part")] += L / div
    cnt[pr.attribValue("part")] += 1
for k in sorted(m, key=lambda k: -m[k]):
    print("  bevel %-16s %8.2f m  %6d faces" % (k, m[k], cnt[k]))
print("  total", round(sum(m.values()), 2))
for grp in ("qa_unbevelled", "qa_thin", "qa_coarse"):
    G = g.findPrimGroup(grp)
    c = defaultdict(int)
    if G:
        for pr in G.prims():
            c[pr.attribValue("part")] += 1
    print(grp, dict(sorted(c.items(), key=lambda kv: -kv[1])))
G = g.findPrimGroup("qa_unbevelled")
import math
if G:
    for pr in list(G.prims())[:14]:
        P = np.array([v.point().position() for v in pr.vertices()])
        print("  unbev %-14s nv %d area %.5f n %s centre %s size %s bevel %d" % (pr.attribValue("part"), len(P), pr.intrinsicValue("measuredarea"), np.round(np.array(pr.normal()), 2).tolist(), np.round(P.mean(0), 2).tolist(), np.round(P.max(0) - P.min(0), 3).tolist(), bev.contains(pr)))
