"""hython pieces_near.py <asset> <part> x y z [r]: the pieces of a part (before any union, node output_weld_inflate)
whose bounding box comes within r of a point: piece id, solid, box min / max, prims."""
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
asset, part = sys.argv[1], sys.argv[2]
c = np.array([float(v) for v in sys.argv[3:6]])
r = float(sys.argv[6]) if len(sys.argv) > 6 else 0.05
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
gen = hou.node("/obj/%s/generator" % asset)
gen.allowEditingOfContents()
node = gen.node("output_weld_inflate")
node.cook(force=True)
g = node.geometry()
box = defaultdict(list)
for p in g.prims():
    if part != "*" and p.attribValue("part") != part:
        continue
    box[(p.attribValue("part"), p.attribValue("solid"), p.attribValue("piece"))].extend(v.point().position() for v in p.vertices())
for k, pts in sorted(box.items()):
    P = np.array(pts)
    lo, hi = P.min(0), P.max(0)
    d = np.maximum(np.maximum(lo - c, c - hi), 0)
    if np.linalg.norm(d) <= r:
        print("  %-14s %-18s piece %-5s min %s max %s size %s" % (k[0], k[1], k[2], np.round(lo, 4).tolist(), np.round(hi, 4).tolist(), np.round(hi - lo, 3).tolist()))
