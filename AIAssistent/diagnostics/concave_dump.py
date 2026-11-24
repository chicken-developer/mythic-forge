"""hython concave_dump.py <asset> [node]: polygons that are still concave after the split (points, part)."""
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
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
gen = hou.node("/obj/%s/generator" % asset)
g = gen.node(sys.argv[2] if len(sys.argv) > 2 else "bevel_weld_inline3").geometry()
n = 0
for pr in g.prims():
    vs = pr.vertices()
    if len(vs) <= 4:
        continue
    P = np.array([v.point().position() for v in vs])
    nrm = np.array(pr.normal())
    conc = False
    for i in range(len(P)):
        a, b, d = P[i], P[(i + 1) % len(P)], P[(i + 2) % len(P)]
        if np.dot(np.cross(b - a, d - b), nrm) > 1e-6:
            conc = True
            break
    if not conc:
        continue
    n += 1
    if n <= 4:
        ids = [v.point().number() for v in vs]
        # 2D coordinates in the face plane
        t = np.cross(nrm, [0, 1, 0] if abs(nrm[1]) < 0.9 else [1, 0, 0]); t /= np.linalg.norm(t); b2 = np.cross(nrm, t)
        print("prim %d part %s nv %d area %.5f n %s dup-points %d" % (pr.number(), pr.attribValue("part"), len(vs), pr.intrinsicValue("measuredarea"), np.round(nrm, 2).tolist(), len(ids) - len(set(ids))))
        print("   2D:", [(round(float(np.dot(p - P[0], t)), 4), round(float(np.dot(p - P[0], b2)), 4)) for p in P])
        print("   ids:", ids)
print("concave polygons:", n)
