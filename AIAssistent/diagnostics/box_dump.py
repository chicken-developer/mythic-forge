"""hython box_dump.py <asset> <node> xmin,ymin,zmin,xmax,ymax,zmax [solid]: faces whose points all lie in a box."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys
sys.path.insert(0, _T)
from hbuild import polite
polite.apply()
import hou, numpy as np, collections
asset, node = sys.argv[1], sys.argv[2]
b = [float(v) for v in sys.argv[3].split(",")]
solid = sys.argv[4] if len(sys.argv) > 4 else None
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
g = hou.node("/obj/%s/generator/%s" % (asset, node)).geometry()
mn, mx = np.array(b[:3]) - 1e-3, np.array(b[3:]) + 1e-3
use = collections.Counter()
rows = []
for pr in g.prims():
    if solid and pr.attribValue("solid") != solid:
        continue
    P = np.array([v.point().position() for v in pr.vertices()])
    if (P >= mn).all() and (P <= mx).all():
        ids = [v.point().number() for v in pr.vertices()]
        rows.append((pr, ids, P))
        for i in ids:
            use[i] += 1
print(node, "faces in box:", len(rows))
for pr, ids, P in rows:
    print("  #%d piece %s nv %d area %.5f n %s  %s" % (pr.number(), pr.attribValue("piece"), len(ids), pr.intrinsicValue("measuredarea"), np.round(np.array(pr.normal()), 1).tolist(), [(i, np.round(p, 3).tolist()) for i, p in zip(ids, P)]))
print("valence:", dict(collections.Counter(use.values())), "pts with 6:", [i for i, v in use.items() if v == 6], "with 2:", [i for i, v in use.items() if v == 2])
