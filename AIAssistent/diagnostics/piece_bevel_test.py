"""hython piece_bevel_test.py <asset>: bevel every piece on its own, then inflate + union (vex from the source tree).
Prints what is left after the bevel (per piece) and after the weld (QA-like classes)."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import collections
import os
import sys
import time

sys.path.insert(0, _T)
from hbuild import polite

print("limits:", polite.apply(), flush=True)
import hou
import numpy as np

V = _T + "/hbuild/generators/building/vex/"
asset = sys.argv[1]
FIT = float(os.environ.get("FIT", "0.33"))
WMIN = os.environ.get("WMIN", "0.004")
INFL = os.environ.get("INFLATE", "0.0003")
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
geo = hou.node("/obj/" + asset)
gen = geo.node("generator")
NOBEV = gen.parm("qa_nobevel_parts").eval()
BW, DIV = gen.parm("bevel_w").eval(), gen.parm("bevel_div").eval()
C = collections.Counter


def vex(name):
    s = open(V + name, encoding="utf-8").read()
    for k, v in (('chs("../qa_nobevel_parts")', '"%s"' % NOBEV), ('ch("../bevel_min_angle")', "40"),
                 ('ch("../qa_eps")', "0.001"), ('ch("../bevel_w")', repr(BW)), ('ch("../bevel_fit")', repr(FIT)),
                 ('ch("../bevel_min_w")', WMIN), ('ch("../weld_inflate")', INFL)):
        s = s.replace(k, v)
    return s


def wr(name, snippet, cls, inp):
    w = geo.createNode("attribwrangle", name)
    w.setInput(0, inp)
    w.parm("class").set(cls)
    w.parm("snippet").set(snippet)
    return w


STAT = r'''
int listed(string pats; string part) { foreach (string pat; split(pats)) if (match(pat, part)) return 1; return 0; }
string skip = "%s";
vector n = prim_normal(0, @primnum, 0.5, 0.5);
float area = primintrinsic(0, "measuredarea", @primnum);
if (area < 1e-6) setdetailattrib(0, "n_zero", 1, "add");
int nv = primvertexcount(0, @primnum);
if (nv > 4) {
    for (int i = 0; i < nv; i++) {
        vector a = point(0, "P", primpoint(0, @primnum, i));
        vector b = point(0, "P", primpoint(0, @primnum, (i + 1) %% nv));
        vector d = point(0, "P", primpoint(0, @primnum, (i + 2) %% nv));
        if (dot(cross(b - a, d - b), n) > 1e-6) { setdetailattrib(0, "n_concave", 1, "add"); break; }
    }
}
int h0 = primhedge(0, @primnum), h = h0;
do {
    if (hedge_isprimary(0, h)) {
        int k = hedge_equivcount(0, h);
        if (k == 1) setdetailattrib(0, "n_open", 1, "add");
        else if (k > 2) setdetailattrib(0, "n_nonman", 1, "add");
        else {
            int pr2 = hedge_prim(0, hedge_nextequiv(0, h));
            string p2 = prim(0, "part", pr2);
            float ang = degrees(acos(clamp(dot(n, prim_normal(0, pr2, 0.5, 0.5)), -1, 1)));
            if (!listed(skip, s@part) && !listed(skip, p2)) {
                if (ang > 175) setdetailattrib(0, "n_fold", 1, "add");
                else if (ang > 60) {
                    string so2 = prim(0, "solid", pr2); int same = so2 == s@solid;
                    vector a = point(0, "P", hedge_srcpoint(0, h));
                    vector q = 0; int pp[] = primpoints(0, pr2);
                    foreach (int x; pp) { vector px = point(0, "P", x); q += px; }
                    q /= len(pp);
                    int convex = dot(q - a, n) < 0;
                    string cls = same ? "n_hard_same" : convex ? "n_hard_convex" : "n_crease";
                    setdetailattrib(0, cls, 1, "add");
                    if (cls != "n_crease") {
                        int pt = addpoint(0, (a + point(0, "P", hedge_dstpoint(0, h))) * 0.5);
                        string spa = s@part; setpointattrib(0, "pa", pt, spa + " x " + p2);
                        setpointattrib(0, "ang", pt, ang);
                        float ln = distance(a, point(0, "P", hedge_dstpoint(0, h))); setpointattrib(0, "len", pt, ln);
                        setpointattrib(0, "kind", pt, cls);
                        float a2 = primintrinsic(0, "measuredarea", pr2); setpointattrib(0, "amin", pt, min(area, a2));
                    }
                }
            }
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
removeprim(0, @primnum, 0);
''' % NOBEV


def stat(tag, node, detail=False):
    t = time.time()
    g = node.geometry()
    if g is None:
        print(tag, "ERR", node.errors())
        return
    w = wr("st_" + tag.replace(" ", "_"), STAT, 1, node)
    d = w.geometry()
    if d is None:
        print(tag, "STAT ERR", w.errors())
        return
    val = lambda n: int(d.attribValue(n)) if d.findGlobalAttrib(n) else 0      # noqa: E731
    P = np.array(g.pointFloatAttribValues("P")).reshape(-1, 3)
    bad = int((~np.isfinite(P).all(1)).sum())
    bb = g.boundingBox()
    print("%-12s prims %6d pts %6d nonfinite %d | hard same-piece %4d  hard convex x-piece %4d  crease %5d  fold %4d | "
          "zero %4d concave %4d open %4d nonman %4d b2b %4d zfight %4d | size %s (%.0fs)" % (
              tag, len(g.prims()), len(P), bad, val("n_hard_same"), val("n_hard_convex"), val("n_crease"), val("n_fold"),
              val("n_zero"), val("n_concave"), val("n_open"), val("n_nonman"), val("n_b2b"), val("n_zfight"),
              np.round(np.array(bb.sizevec()), 3).tolist(), time.time() - t), flush=True)
    if detail and len(d.points()):
        pa = d.pointStringAttribValues("pa")
        ang = d.pointFloatAttribValues("ang")
        ln = d.pointFloatAttribValues("len")
        am = d.pointFloatAttribValues("amin")
        print("    part pairs:", C(pa).most_common(12))
        print("    angle bins:", sorted(C(int(a // 15) * 15 for a in ang).items()))
        print("    length bins (mm):", sorted(C(min(int(x * 1000) // 10 * 10, 100) for x in ln).items()))
        print("    with a face < 1 mm2: %d, < 1 cm2: %d" % (sum(1 for a in am if a < 1e-6), sum(1 for a in am if a < 1e-4)))
        pts = d.points()
        order = sorted(range(len(pts)), key=lambda i: -ln[i])[:10]
        for i in order:
            print("      %-30s len %.3f ang %5.1f at %s" % (pa[i], ln[i], ang[i], [round(x, 3) for x in pts[i].position()]))


om = geo.createNode("object_merge", "om")
om.parm("objpath1").set(gen.path() + "/output_piece_prim")
pf = geo.createNode("fuse::2.0", "piecefuse")
pf.setInput(0, om)
pf.parm("tol3d").set(0.0001)
pf.parm("usematchattrib").set(1)
pf.parm("matchattrib").set("piece")
sol = wr("solid", vex("weld_solid.vfl"), 0, pf)
inf0 = wr("inflate0", vex("weld_inflate.vfl"), 2, sol)
bb = geo.createNode("block_begin", "part_begin")
bb.setInput(0, inf0)
bo0 = geo.createNode("boolean::2.0", "part_union")
bo0.setInput(0, bb)
bo0.parm("booleanop").set("union")
fu0 = geo.createNode("fuse::2.0", "part_fuse")
fu0.setInput(0, bo0)
fu0.parm("tol3d").set(0.001)
en = geo.createNode("block_end", "part_end")
en.setInput(0, fu0)
en.parm("itermethod").set(1)
en.parm("method").set(1)
en.parm("class").set(0)
en.parm("useattrib").set(1)
en.parm("attrib").set("solid")
en.parm("blockpath").set("../part_begin")
en.parm("templatepath").set("../part_begin")
bb.parm("method").set(1)
bb.parm("blockpath").set("../part_end")
print("foreach parms:", {p_.name(): p_.evalAsString() for p_ in en.parms() if p_.name() in ("itermethod", "method", "class", "useattrib", "attrib")}, {p_.name(): p_.evalAsString() for p_ in bb.parms() if p_.name() in ("method",)})
t = time.time()
en.cook(force=True)
print("per-part union: %.0fs  prims %d  errors %s" % (time.time() - t, len(en.geometry().prims()), en.errors()))
mb0 = wr("membrane0", vex("weld_membrane.vfl"), 1, en)
j1 = wr("inl_a", vex("weld_inline.vfl"), 0, mb0)
j2 = wr("inl_b", vex("weld_inline.vfl"), 0, j1)
stat("part solids", j2)
ini = wr("ini", "f@bevel_scale = 1;", 2, j2)
be = wr("be", vex("bevel_edges.vfl"), 1, ini)
bg = be.geometry()
if bg is None:
    print("bevel_edges ERR", be.errors())
    sys.exit(1)
eg = bg.findEdgeGroup("bevel_edges")
sc = np.array(bg.pointFloatAttribValues("bevel_scale"))
print("pieces: prims %d, bevel edges %d, points with scale < 1: %d (min %.3f)" % (
    len(bg.prims()), len(eg.edges()) if eg else 0, int((sc < 0.999).sum()), float(sc.min())))
print("  skipped: flush %s, too thin %s, selected %s" % tuple(bg.attribValue(n) if bg.findGlobalAttrib(n) else 0 for n in ("bevel_skip_thin", "bevel_skip_thin", "bevel_n")))
stat("pieces", be)
bv = geo.createNode("polybevel::3.0", "bv")
bv.setInput(0, be)
bv.parm("group").set("bevel_edges")
bv.parm("grouptype").set("edges")
bv.parm("offset").set(BW)
bv.parm("divisions").set(DIV)
bv.parm("ignoreflatedges").set(1)
bv.parm("useoffsetscale").set("byattrib")
bv.parm("pointscaleattr").set("bevel_scale")
stat("bevelled", bv, detail=True)
if os.environ.get("PROBE"):
    cx, cy, cz, rad = [float(v) for v in os.environ["PROBE"].split(",")]
    c = np.array([cx, cy, cz])
    for label, node in (("PRE", be), ("POST", bv)):
        g = node.geometry()
        P = np.array(g.pointFloatAttribValues("P")).reshape(-1, 3)
        scv = np.array(g.pointFloatAttribValues("bevel_scale"))
        near = set(np.nonzero(np.linalg.norm(P - c, axis=1) < rad)[0].tolist())
        sel = set()
        egp = g.findEdgeGroup("bevel_edges")
        if egp and label == "PRE":
            for e in egp.edges():
                a, b = [q.number() for q in e.points()]
                sel.add((min(a, b), max(a, b)))
        pcs = set(pr.attribValue("piece") for pr in g.prims() if near.intersection(v.point().number() for v in pr.vertices()))
        print("%s pieces %s near %s" % (label, sorted(pcs), c.tolist()))
        for pr in g.prims():
            if pr.attribValue("piece") not in pcs:
                continue
            ids = [v.point().number() for v in pr.vertices()]
            es = "".join("S" if (min(a, b), max(a, b)) in sel else "-" for a, b in zip(ids, ids[1:] + ids[:1]))
            print("  pc %d %-12s nv %d area %.6f n %s sel %s" % (pr.attribValue("piece"), pr.attribValue("part"), len(ids), pr.intrinsicValue("measuredarea"), np.round(np.array(pr.normal()), 2).tolist(), es))
            for i in ids:
                print("      %5d %s s=%.2f" % (i, np.round(P[i], 4).tolist(), scv[i]))
    sys.exit(0)
inf = wr("inflate", vex("weld_inflate.vfl"), 2, bv)
bo = geo.createNode("boolean::2.0", "bo")
bo.setInput(0, inf)
bo.parm("booleanop").set("union")
fu = geo.createNode("fuse::2.0", "fu")
fu.setInput(0, bo)
fu.parm("tol3d").set(0.001)
t = time.time()
fu.cook(force=True)
print("union + fuse: %.0fs, warnings %s" % (time.time() - t, [w[:100] for w in bo.warnings()][:2]))
stat("union", fu)
mb = wr("membrane", vex("weld_membrane.vfl"), 1, fu)
i1 = wr("inline1", vex("weld_inline.vfl"), 0, mb)
i2 = wr("inline2", vex("weld_inline.vfl"), 0, i1)
stat("inline", i2)
sp = wr("split", vex("weld_split.vfl"), 1, i2)
i3 = wr("inline3", vex("weld_inline.vfl"), 0, sp)
stat("split", i3, detail=True)
print("inline removed:", [n.geometry().attribValue("weld_inline_n") if n.geometry().findGlobalAttrib("weld_inline_n") else 0 for n in (i1, i2, i3)])
