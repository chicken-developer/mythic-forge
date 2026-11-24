"""hython bevel_left.py <asset> [fit] [limit]: which hard edges survive the bevel, and why?
Each hard edge left after PolyBevel is matched to the hard edges before it:
  skipped   = lies on an edge that was in bevel_edges (PolyBevel did nothing there)
  unselected= lies on a hard edge that was not selected (reason printed)
  new       = an edge PolyBevel made
"""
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
FIT = float(sys.argv[2]) if len(sys.argv) > 2 else 0.33
LIMIT = sys.argv[3] if len(sys.argv) > 3 else "individually"
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
geo = hou.node("/obj/" + asset)
gen = geo.node("generator")
NOBEV = gen.parm("qa_nobevel_parts").eval()
BW, DIV = gen.parm("bevel_w").eval(), gen.parm("bevel_div").eval()


def vex(name):
    s = open(V + name, encoding="utf-8").read()
    for k, v in (('chs("../qa_nobevel_parts")', '"%s"' % NOBEV), ('ch("../bevel_min_angle")', "40"),
                 ('ch("../qa_eps")', "0.001"), ('ch("../bevel_w")', repr(BW)), ('ch("../bevel_fit")', repr(FIT)),
                 ('ch("../bevel_min_w")', "0.002")):
        s = s.replace(k, v)
    return s


EDGES = r'''
int listed(string pats; string part) { foreach (string pat; split(pats)) if (match(pat, part)) return 1; return 0; }
string skip = "%s";
float lim = %g;
vector n = prim_normal(0, @primnum, 0.5, 0.5);
int h0 = primhedge(0, @primnum), h = h0;
float area = primintrinsic(0, "measuredarea", @primnum);
do {
    if (hedge_isprimary(0, h)) {
        int k = hedge_equivcount(0, h);
        int a = hedge_srcpoint(0, h), b = hedge_dstpoint(0, h);
        vector pa = point(0, "P", a); vector pb = point(0, "P", b);
        int pr2 = k == 2 ? hedge_prim(0, hedge_nextequiv(0, h)) : -1;
        string p2 = pr2 >= 0 ? prim(0, "part", pr2) : "";
        float ang = pr2 >= 0 ? degrees(acos(clamp(dot(n, prim_normal(0, pr2, 0.5, 0.5)), -1, 1))) : 0;
        float a2 = pr2 >= 0 ? primintrinsic(0, "measuredarea", pr2) : 0;
        if ((k != 2 || ang > lim) && !listed(skip, s@part) && !listed(skip, p2)) {
            int pt = addpoint(0, pa);
            setpointattrib(0, "is_edge", pt, 1);
            setpointattrib(0, "pb", pt, pb);
            setpointattrib(0, "ang", pt, ang);
            setpointattrib(0, "k", pt, k);
            setpointattrib(0, "amin", pt, min(area, a2));
            setpointattrib(0, "sel", pt, inedgegroup(0, "bevel_edges", a, b));
            float sa = point(0, "bevel_scale", a); float sb = point(0, "bevel_scale", b);
            setpointattrib(0, "smin", pt, min(sa, sb));
            string spa = s@part; setpointattrib(0, "pa", pt, spa);
            setpointattrib(0, "pp", pt, p2);
            int nv1 = primvertexcount(0, @primnum); int nv2 = pr2 >= 0 ? primvertexcount(0, pr2) : 0;
            setpointattrib(0, "nv", pt, max(nv1, nv2));
        }
    }
    h = hedge_next(0, h);
} while (h != h0);
removeprim(0, @primnum, 0);
'''

import os
om = geo.createNode("object_merge", "om")
src = om
if os.environ.get("NEWWELD"):
    om.parm("objpath1").set(gen.path() + "/output_weld_membrane")
    if os.environ["NEWWELD"] == "2":
        om.parm("objpath1").set(gen.path() + "/output_piece_prim")
        pf = geo.createNode("fuse::2.0", "piecefuse")
        pf.setInput(0, om)
        pf.parm("tol3d").set(0.0001)
        pf.parm("usematchattrib").set(1)
        pf.parm("matchattrib").set("piece")
        inf = geo.createNode("attribwrangle", "inflate")
        inf.setInput(0, pf)
        inf.parm("class").set(2)
        inf.parm("snippet").set(vex("weld_inflate.vfl").replace('ch("../weld_inflate")', os.environ.get("INFLATE", "0.0003")))
        bo = geo.createNode("boolean::2.0", "bo")
        bo.setInput(0, inf)
        bo.parm("booleanop").set("union")
        fu = geo.createNode("fuse::2.0", "fu")
        fu.setInput(0, bo)
        fu.parm("tol3d").set(0.001)
        mb = geo.createNode("attribwrangle", "membrane")
        mb.setInput(0, fu)
        mb.parm("class").set(1)
        mb.parm("snippet").set(vex("weld_membrane.vfl"))
        om = mb

    def wr(name, file, cls, inp):
        w = geo.createNode("attribwrangle", name)
        w.setInput(0, inp)
        w.parm("class").set(cls)
        w.parm("snippet").set(vex(file))
        return w
    i1 = wr("inline1", "weld_inline.vfl", 0, om)
    i2 = wr("inline2", "weld_inline.vfl", 0, i1)
    sp = wr("split", "weld_split.vfl", 1, i2)
    src = wr("inline3", "weld_inline.vfl", 0, sp)
    if os.environ.get("NGON"):
        src = i2
    for nd in (i1, i2, sp, src):
        gg = nd.geometry()
        if gg is None:
            print(nd.name(), "ERR", nd.errors())
        else:
            print(nd.name(), "prims", len(gg.prims()), "removed", gg.attribValue("weld_inline_n") if gg.findGlobalAttrib("weld_inline_n") else "-")
else:
    om.parm("objpath1").set(gen.path() + "/output_weld_split")
ini = geo.createNode("attribwrangle", "ini")
ini.setInput(0, src)
ini.parm("snippet").set("f@bevel_scale = 1;")
be = geo.createNode("attribwrangle", "be")
be.setInput(0, ini)
be.parm("class").set(1)
be.parm("snippet").set(vex("bevel_edges.vfl"))
bv = geo.createNode("polybevel::3.0", "bv")
bv.setInput(0, be)
bv.parm("group").set("bevel_edges")
bv.parm("grouptype").set("edges")
bv.parm("offset").set(BW)
bv.parm("divisions").set(DIV)
bv.parm("ignoreflatedges").set(1)
bv.parm("useoffsetscale").set("byattrib")
bv.parm("pointscaleattr").set("bevel_scale")
bv.parm("limit").set(LIMIT)


def edges(src, lim):
    w = geo.createNode("attribwrangle", "e_" + src.name())
    w.setInput(0, src)
    w.parm("class").set(1)
    w.parm("snippet").set(EDGES % (NOBEV, lim))
    g = w.geometry()
    if g is None:
        print(w.errors())
    m = np.array(g.pointIntAttribValues("is_edge")) == 1
    f = lambda n, w=3: np.array(g.pointFloatAttribValues(n)).reshape(-1, w)[m]            # noqa: E731
    d = {"a": f("P"), "b": f("pb"), "ang": f("ang", 1)[:, 0], "amin": f("amin", 1)[:, 0], "smin": f("smin", 1)[:, 0],
         "k": np.array(g.pointIntAttribValues("k"))[m], "sel": np.array(g.pointIntAttribValues("sel"))[m],
         "nv": np.array(g.pointIntAttribValues("nv"))[m],
         "pa": np.array(g.pointStringAttribValues("pa"))[m], "pp": np.array(g.pointStringAttribValues("pp"))[m]}
    return d


pre = edges(be, 40.0)
post = edges(bv, 60.0)
fin = np.isfinite(post["a"]).all(1) & np.isfinite(post["b"]).all(1)
print("pre hard edges (>40 or non-manifold): %d, selected %d" % (len(pre["a"]), int(pre["sel"].sum())))
uns = pre["sel"] == 0
why = collections.Counter()
for i in np.nonzero(uns)[0]:
    ln = np.linalg.norm(pre["a"][i] - pre["b"][i])
    r = ("k=%d" % pre["k"][i]) if pre["k"][i] != 2 else "fold>175" if pre["ang"][i] >= 175 else \
        "zero-area face" if pre["amin"][i] < 1e-6 else "short<2mm" if ln <= 0.002 else "too thin"
    why[r] += 1
print("  unselected:", dict(why))
print("post hard edges (>60): %d (non-finite %d)" % (len(post["a"]), int((~fin).sum())))

A, B = pre["a"], pre["b"]
AB = B - A
L2 = (AB * AB).sum(1) + 1e-12


def seg_dist(p):
    t = np.clip(((p - A) * AB).sum(1) / L2, 0, 1)
    return np.linalg.norm(A + AB * t[:, None] - p, axis=1)


C = collections.Counter
cls, rows = C(), []
for i in np.nonzero(fin)[0]:
    a, b = post["a"][i], post["b"][i]
    d = np.maximum(seg_dist(a), seg_dist(b))
    j = int(d.argmin())
    ln = float(np.linalg.norm(a - b))
    if d[j] < 2e-4:
        c = "skipped" if pre["sel"][j] else "unselected"
    else:
        c = "new"
    fold = post["ang"][i] > 175
    tiny = post["amin"][i] < 1e-4
    key = c + ("/fold" if fold else "") + ("/tiny" if tiny and not fold else "")
    cls[key] += 1
    rows.append((key, " x ".join(sorted((post["pa"][i], post["pp"][i]))), ln, float(post["ang"][i]),
                 float(pre["smin"][j]) if c != "new" else -1.0, float(pre["ang"][j]) if c != "new" else -1.0, a, b,
                 int(post["nv"][i])))
print("classes:", dict(cls.most_common()))
for key in [k for k, _ in cls.most_common(6)]:
    R = [r for r in rows if r[0] == key]
    print("\n[%s] %d" % (key, len(R)))
    print("  part pairs:", C(r[1] for r in R).most_common(10))
    print("  length bins (mm):", sorted(C(min(int(r[2] * 1000) // 10 * 10, 100) for r in R).items()))
    print("  angle bins:", sorted(C(int(r[3] // 15) * 15 for r in R).items()))
    print("  max verts of the two faces:", sorted(C(min(r[8], 8) for r in R).items()))
    if not key.startswith("new"):
        print("  pre scale bins:", sorted(C(round(r[4], 1) for r in R).items()), " pre angle bins:", sorted(C(int(r[5] // 15) * 15 for r in R).items()))
    for r in sorted(R, key=lambda r: -r[2])[:8]:
        print("    %-28s len %.3f ang %5.1f scale %.2f  a %s b %s" % (r[1], r[2], r[3], r[4], np.round(r[6], 3).tolist(), np.round(r[7], 3).tolist()))


# --- probe: faces around a point, before and after the bevel ---------------------------------------------
import os
if os.environ.get("PROBE"):
    cx, cy, cz, rad = [float(v) for v in os.environ["PROBE"].split(",")]
    c = np.array([cx, cy, cz])
    for label, node in (("PRE", be), ("POST", bv)):
        g = node.geometry()
        P = np.array(g.pointFloatAttribValues("P")).reshape(-1, 3)
        sc = np.array(g.pointFloatAttribValues("bevel_scale")) if g.findPointAttrib("bevel_scale") else None
        near = set(np.nonzero(np.linalg.norm(P - c, axis=1) < rad)[0].tolist())
        print("\n%s faces with a point within %.3f of %s" % (label, rad, c.tolist()))
        eg = g.findEdgeGroup("bevel_edges")
        sel = set()
        if eg and label == "PRE":
            for e in eg.edges():
                a, b = [q.number() for q in e.points()]
                sel.add((min(a, b), max(a, b)))
        for pr in g.prims():
            ids = [v.point().number() for v in pr.vertices()]
            if not near.intersection(ids):
                continue
            nrm = pr.normal()
            es = "".join("S" if (min(a, b), max(a, b)) in sel else "-" for a, b in zip(ids, ids[1:] + ids[:1]))
            print("  %-12s nv %d area %.6f n %s sel %s" % (pr.attribValue("part"), len(ids), pr.intrinsicValue("measuredarea"),
                                                      np.round(np.array(nrm), 2).tolist(), es))
            for i in ids:
                print("      %5d %s%s" % (i, np.round(P[i], 4).tolist(), (" s=%.2f" % sc[i]) if sc is not None else ""))

if os.environ.get("RAYS"):
    g = ini.geometry()
    for spec in os.environ["RAYS"].split(";"):
        v = [float(x) for x in spec.split(",")]
        o, d = hou.Vector3(v[:3]), hou.Vector3(v[3:6])
        pos, nrm, uvw = hou.Vector3(), hou.Vector3(), hou.Vector3()
        pr = g.intersect(o, d, pos, nrm, uvw)
        if pr >= 0:
            q = g.prim(pr)
            print("ray %s -> prim %d part %s at %s dist %.4f n %s" % (spec, pr, q.attribValue("part"), [round(x, 4) for x in pos], (pos - o).length(), [round(x, 2) for x in q.normal()]))
        else:
            print("ray %s -> miss" % spec)
