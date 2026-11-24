"""hython part_union.py <asset> <solid> [n]: the per-part union of one solid outside the loop: where are the open /
non-manifold edges that make part_check send the part on as pieces? Prints the edges and the pieces around them."""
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
asset, solid = sys.argv[1], sys.argv[2]
n = int(sys.argv[3]) if len(sys.argv) > 3 and sys.argv[3].isdigit() else 12
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
gen = hou.node("/obj/%s/generator" % asset)
gen.allowEditingOfContents()
winf = gen.node("output_weld_inflate")
bl = gen.createNode("blast", "t_blast")
bl.setInput(0, winf)
bl.parm("group").set("@solid=%s" % solid)
bl.parm("negate").set(1)
u = hou.copyNodesTo([gen.node("bevel_part_union")], gen)[0]
u.setInput(0, bl)
vary = [a for a in sys.argv if a.startswith("vary=")]
if vary:                                            # extra growth per piece: 0 .. vary x weld_inflate
    vsrc = open(_T + "/hbuild/generators/building/vex/weld_inflate.vfl", encoding="utf-8").read()
    w = gen.createNode("attribwrangle", "t_vary")
    w.parm("class").set(2)
    w.parm("snippet").set(vsrc.replace("/*vary*/", '{ int pps[] = pointprims(0, @ptnum); if (len(pps) == 0) return; int pc = prim(0, "piece", pps[0]); d *= %s * rand(pc * 7.13 + 1.7); }' % vary[0][5:]))
    w.setInput(0, bl)
    u.setInput(0, w)
f = hou.copyNodesTo([gen.node("bevel_part_fuse")], gen)[0]
f.setInput(0, u)
f.cook(force=True)
g = f.geometry()
src = bl.geometry()
print("pieces", len(set(p.attribValue("piece") for p in src.prims())), "prims in", len(src.prims()), "out", len(g.prims()))
cnt = defaultdict(int)
ends = {}
for pr in g.prims():
    pts = [v.point() for v in pr.vertices()]
    for i in range(len(pts)):
        a, b = pts[i].number(), pts[(i + 1) % len(pts)].number()
        k = (min(a, b), max(a, b))
        cnt[k] += 1
        ends[k] = (pts[i].position(), pts[(i + 1) % len(pts)].position())
bad = [(k, c) for k, c in cnt.items() if c != 2]
print("bad edges", len(bad), "open", sum(1 for k, c in bad if c == 1), "non-manifold", sum(1 for k, c in bad if c > 2))
box = defaultdict(list)
for p in src.prims():
    box[p.attribValue("piece")].extend(v.point().position() for v in p.vertices())
boxes = {k: (np.array(v).min(0), np.array(v).max(0)) for k, v in box.items()}
for k, c in sorted(bad, key=lambda kc: -(ends[kc[0]][0] - ends[kc[0]][1]).length())[:n]:
    a, b = np.array(ends[k][0]), np.array(ends[k][1])
    m = (a + b) * 0.5
    near = [pc for pc, (lo, hi) in boxes.items() if np.linalg.norm(np.maximum(np.maximum(lo - m, m - hi), 0)) < 0.003]
    print("  x%d len %.4f a %s b %s pieces %s" % (c, np.linalg.norm(a - b), np.round(a, 4).tolist(), np.round(b, 4).tolist(), near[:6]))
shown = set()
for k, c in sorted(bad, key=lambda kc: -(ends[kc[0]][0] - ends[kc[0]][1]).length())[:4]:
    m = (np.array(ends[k][0]) + np.array(ends[k][1])) * 0.5
    for pc, (lo, hi) in boxes.items():
        if pc not in shown and np.linalg.norm(np.maximum(np.maximum(lo - m, m - hi), 0)) < 0.003:
            shown.add(pc)
            print("  piece %s min %s max %s prims %d" % (pc, np.round(lo, 4).tolist(), np.round(hi, 4).tolist(), sum(1 for p in src.prims() if p.attribValue("piece") == pc)))
