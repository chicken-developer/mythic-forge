"""hython group_dump.py <asset> <group> [n]: faces of a QA group on OUT_QA (part, solid, area, normal, centre)."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys
sys.path.insert(0, _T)
from hbuild import polite
polite.apply()
import hou, numpy as np
asset, grp = sys.argv[1], sys.argv[2]
n = int(sys.argv[3]) if len(sys.argv) > 3 else 12
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
qa = hou.node("/obj/%s/generator/OUT_QA" % asset)
qa.cook(force=True)
g = qa.geometry()
G = g.findPrimGroup(grp)
prims = [p for p in G.prims() if p.attribValue("seen")] if G else []
print(grp, "visible faces:", len(prims))
for pr in sorted(prims, key=lambda p: -p.intrinsicValue("measuredarea"))[:n]:
    P = np.array([v.point().position() for v in pr.vertices()])
    print("  %-14s solid %-18s nv %d area %.5f n %s centre %s size %s" % (pr.attribValue("part"), pr.attribValue("solid"), len(P), pr.intrinsicValue("measuredarea"), np.round(np.array(pr.normal()), 2).tolist(), np.round(P.mean(0), 3).tolist(), np.round(P.max(0) - P.min(0), 3).tolist()))
