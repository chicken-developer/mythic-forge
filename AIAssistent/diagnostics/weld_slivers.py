"""hython weld_slivers.py <asset>: where do sliver faces come from? Counts per weld stage of the LOW output."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import collections
import sys

sys.path.insert(0, _T)
from hbuild import polite

print("limits:", polite.apply(), flush=True)
import hou
import numpy as np

asset = sys.argv[1]
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
geo = hou.node("/obj/" + asset)
gen = geo.node("generator")
C = collections.Counter
for name in ("output_piece_prim", "output_weld_prefuse", "output_weld_union", "output_weld_fuse",
             "output_weld_membrane", "output_weld_split"):
    g = gen.node(name).geometry()
    P = np.array(g.pointFloatAttribValues("P")).reshape(-1, 3)
    parts = g.primStringAttribValues("part")
    zero, thin, rows = 0, 0, []
    edges = C()
    for pr in g.prims():
        ids = [v.point().number() for v in pr.vertices()]
        for a, b in zip(ids, ids[1:] + ids[:1]):
            edges[(min(a, b), max(a, b))] += 1
        pts = P[ids]
        area = pr.intrinsicValue("measuredarea")
        ln = np.linalg.norm(pts - np.roll(pts, -1, axis=0), axis=1)
        lmax = float(ln.max())
        width = area / lmax if lmax > 0 else 0.0
        if area < 1e-6:
            zero += 1
        if width < 5e-4:
            thin += 1
            rows.append((parts[pr.number()], len(ids), lmax, width, float(ln.min()), pts))
    ec = C(edges.values())
    print("\n%-22s prims %5d  pts %5d  zero-area %4d  thin(<0.5mm wide) %4d  edges open %d nonman %d" % (
        name, len(g.prims()), len(P), zero, thin, ec.get(1, 0), sum(v for k, v in ec.items() if k > 2)))
    if rows:
        print("   thin by part:", C(r[0] for r in rows).most_common(10))
        print("   thin by vertex count:", sorted(C(min(r[1], 8) for r in rows).items()),
              " shortest edge < 0.2 mm:", sum(1 for r in rows if r[4] < 2e-4),
              " collinear (width < 1e-5):", sum(1 for r in rows if r[3] < 1e-5))
        if name in ("output_weld_union", "output_weld_split"):
            for r in sorted(rows, key=lambda r: -r[2])[:10]:
                print("     %-14s nv %d len %.3f width %.6f  %s" % (r[0], r[1], r[2], r[3], np.round(r[5], 4).tolist()[:5]))
