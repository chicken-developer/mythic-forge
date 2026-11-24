"""hython qa_diag.py <preset> [parm=value ...]: QA groups of the game-ready output broken down by s@part."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys, collections
sys.path.insert(0, _T)
import hou
from hbuild import presets as PR

hou.hda.installFile(_A + "/hda/bldg_building_generator.hda")
geo = hou.node("/obj").createNode("geo", "t")
node = geo.createNode("bldg::building_generator::2.0", "generator")
PR.apply_values(node, PR.load_file(_A + "/presets/%s.json" % sys.argv[1])["parms"])
for kv in sys.argv[2:]:
    k, v = kv.split("=")
    node.parm(k).set(float(v) if "." in v else int(v))
qa = node.node("OUT_QA")
qa.cook(force=True)
g = qa.geometry()
names = ["qa_open", "qa_nonmanifold", "qa_zero_area", "qa_concave", "qa_zfight", "qa_backtoback", "qa_unbevelled", "qa_buried"]
print({n[3:]: int(g.attribValue(n)) for n in names}, "faces", len(g.prims()))
parts = g.primStringAttribValues("part")
for n in names:
    G = g.findPrimGroup(n)
    if G:
        c = collections.Counter(parts[p.number()] for p in G.prims())
        print("  %-14s %s" % (n[3:], dict(c.most_common(9))))
for nn in ("OUT_OUTPUT", "high_bevel_all", "roof_tiles_tile_copy", "output_weld_union", "output_weld_split"):
    x = node.node(nn)
    gg = x.geometry()
    eg = [e.name() + ":" + str(len(e.edges())) for e in gg.edgeGroups()] if nn == "high_bevel_all" else ""
    print(nn, "prims", len(gg.prims()), "warn", [w[:120] for w in x.warnings()][:2], eg)
be = node.node("high_bevel_edges").geometry()
print("bevel_edges:", [(e.name(), len(e.edges())) for e in be.edgeGroups()])
