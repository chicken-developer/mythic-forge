"""hython blocking_dump.py <asset> [n]: visible faces of every blocking QA group on OUT_QA
(part, solid, vertex count, area, normal, centre, size, bevel face?)."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys
sys.path.insert(0, _T)
from hbuild import polite
polite.apply()
import hou, numpy as np
asset = sys.argv[1]
n = int(sys.argv[2]) if len(sys.argv) > 2 else 8
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
qa = hou.node("/obj/%s/generator/OUT_QA" % asset)
qa.cook(force=True)
g = qa.geometry()
bev = g.findPrimGroup("bevel_faces")
bevset = set(p.number() for p in bev.prims()) if bev else set()
polys = [p for p in g.prims() if p.type() == hou.primType.Polygon]
CEN = np.array([np.mean([v.point().position() for v in p.vertices()], axis=0) for p in polys])
NRM = np.array([p.normal() for p in polys])
BB = [np.array([v.point().position() for v in p.vertices()]) for p in polys]
def partners(pr):
    P = np.array([v.point().position() for v in pr.vertices()]); c = P.mean(0); n = np.array(pr.normal())
    out = []
    d = np.abs(NRM @ n); off = np.abs((CEN - c) @ n)
    for i in np.where((d > 0.99) & (off < 0.0025))[0]:
        q = polys[i]
        if q.number() == pr.number():
            continue
        lo, hi = BB[i].min(0) - 0.001, BB[i].max(0) + 0.001
        if np.all(c >= lo) and np.all(c <= hi):
            out.append("%s/%s%s a%.4f seen%d" % (q.attribValue("part"), q.attribValue("solid"), "+" if NRM[i] @ n > 0 else "-", q.intrinsicValue("measuredarea"), q.attribValue("seen")))
    return out[:4]
for grp in ("qa_nonmanifold", "qa_zero_area", "qa_concave", "qa_zfight", "qa_backtoback", "qa_open", "qa_far"):
    G = g.findPrimGroup(grp)
    prims = [p for p in G.prims() if p.attribValue("seen")] if G else []
    if not prims:
        continue
    print(asset, grp, "visible faces:", len(prims))
    for pr in sorted(prims, key=lambda p: -p.intrinsicValue("measuredarea"))[:n]:
        P = np.array([v.point().position() for v in pr.vertices()])
        print("  %-14s solid %-20s nv %2d area %.6f n %s centre %s size %s%s" % (
            pr.attribValue("part"), pr.attribValue("solid"), len(P), pr.intrinsicValue("measuredarea"),
            np.round(np.array(pr.normal()), 2).tolist(), np.round(P.mean(0), 3).tolist(),
            np.round(P.max(0) - P.min(0), 4).tolist(), " BEVEL" if pr.number() in bevset else ""))
        if grp in ("qa_concave", "qa_nonmanifold", "qa_open") and "-nb" in sys.argv:
            pts = [v.point() for v in pr.vertices()]
            for i in range(len(pts)):
                a, b = pts[i], pts[(i + 1) % len(pts)]
                nb = [q for q in a.prims() if q.number() != pr.number() and b in [v.point() for v in q.vertices()]]
                print("      edge %.4f m:" % (a.position() - b.position()).length(), ["%s/%s n%s a%.4f%s" % (q.attribValue("part"), q.attribValue("solid"), np.round(np.array(q.normal()), 2).tolist(), q.intrinsicValue("measuredarea"), " B" if q.number() in bevset else "") for q in nb])
        if grp in ("qa_zfight", "qa_backtoback"):
            print("      partners:", partners(pr))
