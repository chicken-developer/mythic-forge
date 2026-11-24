"""hython probe_nodes.py <asset> x,y,z,radius node [node ...]: faces with a point near a position, per node."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys

sys.path.insert(0, _T)
from hbuild import polite

polite.apply()
import hou
import numpy as np

asset = sys.argv[1]
cx, cy, cz, rad = [float(v) for v in sys.argv[2].split(",")]
c = np.array([cx, cy, cz])
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
gen = hou.node("/obj/%s/generator" % asset)
for name in sys.argv[3:]:
    g = gen.node(name).geometry()
    P = np.array(g.pointFloatAttribValues("P")).reshape(-1, 3)
    near = set(np.nonzero(np.linalg.norm(P - c, axis=1) < rad)[0].tolist())
    edges = {}
    for pr in g.prims():
        ids = [v.point().number() for v in pr.vertices()]
        for a, b in zip(ids, ids[1:] + ids[:1]):
            edges[(min(a, b), max(a, b))] = edges.get((min(a, b), max(a, b)), 0) + 1
    print("\n== %s: faces with a point within %.3f of %s" % (name, rad, c.tolist()))
    for pr in g.prims():
        ids = [v.point().number() for v in pr.vertices()]
        if not near.intersection(ids):
            continue
        ec = "".join(str(min(edges[(min(a, b), max(a, b))], 9)) for a, b in zip(ids, ids[1:] + ids[:1]))
        print("  #%d %-12s solid %-12s nv %d area %.7f n %s edge-use %s" % (
            pr.number(), pr.attribValue("part"), pr.attribValue("solid"), len(ids), pr.intrinsicValue("measuredarea"),
            np.round(np.array(pr.normal()), 2).tolist(), ec))
        for i in ids:
            print("      %5d %s" % (i, np.round(P[i], 5).tolist()))
