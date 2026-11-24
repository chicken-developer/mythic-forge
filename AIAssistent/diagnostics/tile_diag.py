import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys, collections, math
sys.path.insert(0, _T)
import hou
hou.hda.installFile(_A + "/hda/bldg_building_generator.hda")
geo = hou.node("/obj").createNode("geo", "t")
node = geo.createNode("bldg::building_generator::2.0", "generator")
for nm in ("roof_tiles_tile_proto", "roof_tiles_tile_bevel"):
    g = node.node(nm).geometry()
    print(nm, "prims", len(g.prims()), "points", len(g.points()))
bv = node.node("roof_tiles_tile_bevel")
print({p.name(): p.eval() for p in bv.parms() if p.name() in ("group", "grouptype", "offset", "divisions", "filletshape", "ignoreflatedges", "limit", "stopatpinches", "stopatcollisions", "detectcollisions", "restrictslides")})
print("fillet menu", list(zip(bv.parm("filletshape").menuItems(), bv.parm("filletshape").menuLabels())))
g = bv.geometry()
# dihedral angles
edges = collections.defaultdict(list)
for pr in g.prims():
    pts = [v.point().number() for v in pr.vertices()]
    n = pr.normal()
    for i in range(len(pts)):
        e = tuple(sorted((pts[i], pts[(i + 1) % len(pts)])))
        edges[e].append(n)
h = collections.Counter()
for e, ns in edges.items():
    if len(ns) == 2:
        h[int(math.degrees(math.acos(max(-1, min(1, ns[0].dot(ns[1]))))) // 10 * 10)] += 1
    else:
        h["nm%d" % len(ns)] += 1
print("dihedral bins:", sorted(h.items(), key=str))
