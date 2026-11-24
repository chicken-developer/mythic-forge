"""hython weld_test.py <asset>: compare ways to weld the pieces of the LOW output into one solid.
  V0 current: fuse across pieces -> Boolean union -> fuse
  V1 fuse per piece -> union -> fuse
  V2 fuse per piece -> inflate each piece by d (faces move out along their normals) -> union -> fuse
Counts open / non-manifold edges, folds (~180 deg), back-to-back coplanar faces, zero-area faces."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import collections
import sys

sys.path.insert(0, _T)
from hbuild import polite

print("limits:", polite.apply(), flush=True)
import hou
import numpy as np

V = _T + "/hbuild/generators/building/vex/"
asset = sys.argv[1]
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
geo = hou.node("/obj/" + asset)
gen = geo.node("generator")
C = collections.Counter

# pieces before any fuse: are they closed?
g = gen.node("output_piece_prim").geometry()
piece = g.primIntAttribValues("piece")
parts = g.primStringAttribValues("part")
edges = collections.defaultdict(C)
for pr in g.prims():
    ids = [v.point().number() for v in pr.vertices()]
    for a, b in zip(ids, ids[1:] + ids[:1]):
        edges[piece[pr.number()]][(min(a, b), max(a, b))] += 1
open_pieces = {k for k, e in edges.items() if any(v == 1 for v in e.values())}
part_of = {}
for i, k in enumerate(piece):
    part_of.setdefault(k, parts[i])
print("pieces %d, with open edges %d: %s" % (len(edges), len(open_pieces), C(part_of[k] for k in open_pieces).most_common(12)))

STAT = r'''
vector n = prim_normal(0, @primnum, 0.5, 0.5);
float area = primintrinsic(0, "measuredarea", @primnum);
if (area < 1e-6) setdetailattrib(0, "n_zero", 1, "add");
int h0 = primhedge(0, @primnum), h = h0;
do {
    if (hedge_isprimary(0, h)) {
        int k = hedge_equivcount(0, h);
        if (k == 1) setdetailattrib(0, "n_open", 1, "add");
        else if (k > 2) setdetailattrib(0, "n_nonman", 1, "add");
        else {
            int pr2 = hedge_prim(0, hedge_nextequiv(0, h));
            float ang = degrees(acos(clamp(dot(n, prim_normal(0, pr2, 0.5, 0.5)), -1, 1)));
            if (ang > 175) setdetailattrib(0, "n_fold", 1, "add");
            else if (ang > 40) setdetailattrib(0, "n_hard", 1, "add");
        }
    }
    h = hedge_next(0, h);
} while (h != h0);
if (area >= 1e-6) {
    float eps = 0.001;
    vector c = v@P;
    vector hp[]; int hpr[]; vector huvw[];
    intersect_all(0, "", c + n * eps, -n * (2 * eps), hp, hpr, huvw, eps * 0.1, eps * 0.1);
    int zf = 0, bb = 0;
    foreach (int p; hpr) {
        if (p == @primnum) continue;
        float dn = dot(prim_normal(0, p, 0.5, 0.5), n);
        if (dn > 0.99) zf = 1; else if (dn < -0.99) bb = 1;
    }
    if (zf) setdetailattrib(0, "n_zfight", 1, "add");
    if (bb) setdetailattrib(0, "n_b2b", 1, "add");
}
'''

INFLATE = open(V + "weld_inflate.vfl", encoding="utf-8").read()


def stat(tag, node):
    import re
    w = geo.createNode("attribwrangle", "st_" + re.sub(r"[^A-Za-z0-9_]", "_", tag))
    w.setInput(0, node)
    w.parm("class").set(1)
    w.parm("snippet").set(STAT)
    d = w.geometry()
    g = node.geometry()
    if d is None or g is None:
        print(tag, "ERR", node.errors(), w.errors())
        return
    val = lambda n: int(d.attribValue(n)) if d.findGlobalAttrib(n) else 0      # noqa: E731
    bb = g.boundingBox()
    print("%-22s prims %5d pts %5d | open %4d nonman %4d fold %4d b2b %4d zfight %4d zero %4d hard %5d | size %s" % (
        tag, len(g.prims()), len(g.points()), val("n_open"), val("n_nonman"), val("n_fold"), val("n_b2b"),
        val("n_zfight"), val("n_zero"), val("n_hard"), np.round(np.array(bb.sizevec()), 3).tolist()), flush=True)


def union(tag, src):
    bo = geo.createNode("boolean::2.0", "bo_" + tag)
    bo.setInput(0, src)
    bo.parm("booleanop").set("union")
    fu = geo.createNode("fuse::2.0", "fu_" + tag)
    fu.setInput(0, bo)
    fu.parm("tol3d").set(0.001)
    print("   boolean warnings:", [w[:100] for w in bo.warnings()][:2])
    return fu


om = geo.createNode("object_merge", "om")
om.parm("objpath1").set(gen.path() + "/output_piece_prim")
stat("pieces", om)
om0 = geo.createNode("object_merge", "om0")
om0.parm("objpath1").set(gen.path() + "/output_weld_fuse")
stat("V0 current", om0)

pf = geo.createNode("fuse::2.0", "piecefuse")
pf.setInput(0, om)
pf.parm("tol3d").set(0.0001)
pf.parm("usematchattrib").set(1)
pf.parm("matchattrib").set("piece")
stat("piece fuse", pf)
stat("V1 piecefuse+union", union("v1", pf))
for d in (0.0003, 0.0005, 0.001):
    inf = geo.createNode("attribwrangle", "inf_%d" % round(d * 1e4))
    inf.setInput(0, pf)
    inf.parm("class").set(2)
    inf.parm("snippet").set(INFLATE.replace('ch("../weld_inflate")', repr(d)))
    stat("V2 inflate %.1f mm" % (d * 1000), union("v2_%d" % round(d * 1e4), inf))
