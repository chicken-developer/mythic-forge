"""hython div_test.py <asset> <part>: the bevel of the solids of one part outside the loop, bevel_div 1 and 2,
limit never / individually: polygon counts and how many faces are 40-50 degrees off their n0."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys
sys.path.insert(0, _T)
from hbuild import polite
polite.apply()
import hou, numpy as np
asset, part = sys.argv[1], sys.argv[2]
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
gen = hou.node("/obj/%s/generator" % asset)
gen.allowEditingOfContents()
names = [n.name() for n in gen.children()]
edges = gen.node([x for x in names if x.endswith("_edges") and "bevel" in x][0])
ba = gen.node([x for x in names if x.endswith("bevel_a")][0])
bl = gen.createNode("blast", "t_blast")
bl.setInput(0, edges)
bl.parm("group").set("@part=%s" % part)
bl.parm("negate").set(1)
bl.cook(force=True)
print("input prims", len(bl.geometry().prims()), "edge group", len(bl.geometry().findEdgeGroup("bevel_edges").edges()))
t = hou.copyNodesTo([ba], gen)[0]
t.setInput(0, bl)
print("parms", {p.name(): p.eval() for p in t.parms() if p.name() in ("group", "grouptype", "offset", "divisions", "limit", "useoffsetscale", "pointscaleattr", "ignoreflatedges", "shape", "filletshape", "convexity")})
for div in (1, 2):
    gen.parm("bevel_div").set(div)
    for lim in ("never", "individually"):
        t.parm("limit").set(lim)
        t.cook(force=True)
        g = t.geometry()
        off = 0; short = 0; both = 0
        for p in g.prims():
            n0 = np.array(p.attribValue("n0")); l = np.linalg.norm(n0)
            if l < 0.5 or np.dot(np.array(p.normal()), n0 / l) < 0.9986:
                off += 1
            if l < 0.999:
                short += 1
            if l < 0.999 or np.dot(np.array(p.normal()), n0 / max(l, 1e-9)) < 0.9986:
                both += 1
        print("div", div, "limit", lim, "prims", len(g.prims()), "strip faces", off, "n0 shorter than 1:", short, "either:", both, "warnings", t.warnings()[:1])
