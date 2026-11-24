import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys
sys.path.insert(0, _T)
from hbuild import polite
polite.apply()
import hou, numpy as np
asset, node, a, b = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
g = hou.node("/obj/%s/generator/%s" % (asset, node)).geometry()
pa, pb = g.point(a), g.point(b)
print("points", a, np.round(pa.position(), 4).tolist(), b, np.round(pb.position(), 4).tolist())
for pr in g.prims():
    ids = [v.point().number() for v in pr.vertices()]
    if a in ids or b in ids:
        print("  prim %d part %s solid %s nv %d area %.6f n %s both %s" % (pr.number(), pr.attribValue("part"), pr.attribValue("solid"), len(ids), pr.intrinsicValue("measuredarea"), np.round(np.array(pr.normal()), 2).tolist(), a in ids and b in ids))
        print("      ", [(i, np.round(g.point(i).position(), 4).tolist()) for i in ids][:8])
