"""hython solid_bevel.py <asset> <solid>: PolyBevel variants on one solid of the generator (from bevel_edges)."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys
sys.path.insert(0, _T)
from hbuild import polite
polite.apply()
import hou, numpy as np
asset, solid = sys.argv[1], sys.argv[2]
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
geo = hou.node("/obj/" + asset)
gen = geo.node("generator")
om = geo.createNode("object_merge", "om"); om.parm("objpath1").set(gen.path() + "/bevel_edges")
bl = geo.createNode("blast", "one"); bl.setInput(0, om); bl.parm("group").set("@solid=%s" % solid); bl.parm("negate").set(1)
bl.parm("grouptype").set(4)
g0 = bl.geometry()
eg = g0.findEdgeGroup("bevel_edges")
sc = np.array(g0.pointFloatAttribValues("bevel_scale"))
print("solid %s: prims %d pts %d bevel edges %d scale min %.3f, <1: %d, ==0: %d" % (solid, len(g0.prims()), len(g0.points()), len(eg.edges()) if eg else -1, sc.min(), int((sc < 0.999).sum()), int((sc <= 1e-6).sum())))
hard_all = 0
for tag, kw in (("never+scale", dict(limit="never")), ("indiv+scale", dict(limit="individually")), ("never noscale", dict(limit="never", useoffsetscale="unscaled")),
                ("never+scale clamp0.05", dict(limit="never", _clamp=0.05))):
    src = bl
    if "_clamp" in kw:
        w = geo.createNode("attribwrangle", "cl"); w.setInput(0, bl); w.parm("snippet").set("f@bevel_scale = max(f@bevel_scale, %g);" % kw.pop("_clamp")); src = w
    bv = geo.createNode("polybevel::3.0", "bv_" + tag.replace(" ", "_").replace("+", "_").replace(".", "_"))
    bv.setInput(0, src)
    bv.parm("group").set("bevel_edges"); bv.parm("grouptype").set("edges")
    bv.parm("offset").set(gen.parm("bevel_w").eval()); bv.parm("divisions").set(gen.parm("bevel_div").eval()); bv.parm("ignoreflatedges").set(1)
    bv.parm("useoffsetscale").set("byattrib"); bv.parm("pointscaleattr").set("bevel_scale")
    for k, v in kw.items():
        bv.parm(k).set(v)
    g = bv.geometry()
    P = np.array(g.pointFloatAttribValues("P")).reshape(-1, 3)
    nan = int((~np.isfinite(P).all(1)).sum())
    zero = sum(1 for p in g.prims() if not (p.intrinsicValue("measuredarea") > 1e-7))
    print("  %-24s prims %5d  non-finite pts %3d  zero/NaN-area faces %4d  warnings %s" % (tag, len(g.prims()), nan, zero, [w[:70] for w in bv.warnings()][:1]))

# ---- what is unusual about the input?
P0 = np.array(g0.pointFloatAttribValues("P")).reshape(-1, 3)
uniq = {tuple(np.round(p, 4)) for p in P0}
print("input: points %d, unique positions %d" % (len(P0), len(uniq)))
import collections
faces = collections.Counter()
edges = collections.Counter()
for pr in g0.prims():
    ids = [v.point().number() for v in pr.vertices()]
    faces[tuple(sorted(tuple(np.round(P0[i], 4)) for i in ids))] += 1
    for a, b in zip(ids, ids[1:] + ids[:1]):
        edges[(min(a, b), max(a, b))] += 1
print("duplicate faces (same corner positions):", sum(1 for v in faces.values() if v > 1), " edge use:", dict(collections.Counter(edges.values())))
ptuse = collections.Counter()
for pr in g0.prims():
    for v in pr.vertices():
        ptuse[v.point().number()] += 1
print("faces per point:", dict(collections.Counter(ptuse.values())))
sel = set()
for e in eg.edges():
    a, b = [q.number() for q in e.points()]
    sel.add((min(a, b), max(a, b)))
print("edges %d selected %d" % (len(edges), len(sel)))
for pr in list(g0.prims())[:14]:
    ids = [v.point().number() for v in pr.vertices()]
    es = "".join("S" if (min(a, b), max(a, b)) in sel else "-" for a, b in zip(ids, ids[1:] + ids[:1]))
    print("  prim %d nv %d n %s sel %s  %s" % (pr.number(), len(ids), np.round(np.array(pr.normal()), 1).tolist(), es, [np.round(P0[i], 3).tolist() for i in ids][:4]))

# ---- every hard edge selected (no thin skip): is the partial selection the problem?
w = geo.createNode("attribwrangle", "all_edges"); w.setInput(0, bl); w.parm("class").set(1)
w.parm("snippet").set(r'''
vector n = prim_normal(0, @primnum, 0.5, 0.5);
int h0 = primhedge(0, @primnum), h = h0;
do {
    if (hedge_isprimary(0, h) && hedge_equivcount(0, h) == 2) {
        int pr2 = hedge_prim(0, hedge_nextequiv(0, h));
        if (degrees(acos(clamp(dot(n, prim_normal(0, pr2, 0.5, 0.5)), -1, 1))) > 40)
            setedgegroup(0, "all_hard", hedge_srcpoint(0, h), hedge_dstpoint(0, h), 1);
    }
    h = hedge_next(0, h);
} while (h != h0);
''')
for tag, lim in (("ALL never", "never"), ("ALL individually", "individually")):
    bv = geo.createNode("polybevel::3.0", "bvall_" + lim)
    bv.setInput(0, w)
    bv.parm("group").set("all_hard"); bv.parm("grouptype").set("edges")
    bv.parm("offset").set(gen.parm("bevel_w").eval()); bv.parm("divisions").set(gen.parm("bevel_div").eval()); bv.parm("ignoreflatedges").set(1)
    bv.parm("limit").set(lim)
    g = bv.geometry()
    P = np.array(g.pointFloatAttribValues("P")).reshape(-1, 3)
    nan = int((~np.isfinite(P).all(1)).sum())
    zero = sum(1 for p in g.prims() if not (p.intrinsicValue("measuredarea") > 1e-7))
    ne = len(w.geometry().findEdgeGroup("all_hard").edges())
    print("  %-24s edges %d prims %5d  non-finite pts %3d  zero/NaN-area faces %4d" % (tag, ne, len(g.prims()), nan, zero))

# ---- per connected component
con = geo.createNode("connectivity", "comp"); con.setInput(0, bl); con.parm("connecttype").set(1)
cg = con.geometry()
classes = sorted(set(cg.primIntAttribValues("class")))
print("components:", len(classes))
for c in classes:
    b2 = geo.createNode("blast", "c%d" % c); b2.setInput(0, con); b2.parm("group").set("@class=%d" % c); b2.parm("negate").set(1); b2.parm("grouptype").set(4)
    bv = geo.createNode("polybevel::3.0", "bvc%d" % c); bv.setInput(0, b2)
    bv.parm("group").set("bevel_edges"); bv.parm("grouptype").set("edges")
    bv.parm("offset").set(gen.parm("bevel_w").eval()); bv.parm("divisions").set(gen.parm("bevel_div").eval()); bv.parm("ignoreflatedges").set(1)
    bv.parm("limit").set("never")
    g = bv.geometry(); gi = b2.geometry()
    P = np.array(g.pointFloatAttribValues("P")).reshape(-1, 3)
    nan = int((~np.isfinite(P).all(1)).sum())
    Pi = np.array(gi.pointFloatAttribValues("P")).reshape(-1, 3)
    use = collections.Counter()
    for pr in gi.prims():
        for v in pr.vertices():
            use[v.point().number()] += 1
    egi = gi.findEdgeGroup("bevel_edges")
    print("  comp %2d prims %3d pts %3d sel edges %3d valence %s bbox %s..%s  NaN %d" % (c, len(gi.prims()), len(Pi), len(egi.edges()) if egi else 0, dict(collections.Counter(use.values())), np.round(Pi.min(0), 2).tolist(), np.round(Pi.max(0), 2).tolist(), nan))
