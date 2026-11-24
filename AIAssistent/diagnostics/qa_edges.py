"""hython qa_edges.py <asset> [parm=value ...]: what is left in the QA groups of the game-ready output?
Per group: faces by part. For the hard edges: angle / length / convexity / part pairs / bevel-face involvement.
For zero-area faces: vertex count, longest edge, part. Memory capped (hbuild.polite)."""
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

asset = sys.argv[1]
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
geo = hou.node("/obj/" + asset)
gen = geo.node("generator")
for kv in sys.argv[2:]:
    k, v = kv.split("=")
    gen.parm(k).set(float(v) if "." in v else int(v))
NOBEV = gen.parm("qa_nobevel_parts").eval()
HARD = gen.parm("qa_hard_angle").eval()
qa = gen.node("OUT_QA")
qa.cook(force=True)
g = qa.geometry()
names = ["qa_crease", "qa_runaway", "qa_open", "qa_nonmanifold", "qa_zero_area", "qa_concave", "qa_zfight", "qa_backtoback",
         "qa_unbevelled", "qa_buried"]
print({n[3:]: int(g.attribValue(n)) if g.findGlobalAttrib(n) else 0 for n in names}, "faces", len(g.prims()))
parts = g.primStringAttribValues("part")
for n in names:
    G = g.findPrimGroup(n)
    if G:
        c = collections.Counter(parts[p.number()] for p in G.prims())
        print("  %-12s faces %5d  %s" % (n[3:], len(G.prims()), dict(c.most_common(10))))

om = geo.createNode("object_merge", "om_qa")
om.parm("objpath1").set(qa.path())
w = geo.createNode("attribwrangle", "edges")
w.setInput(0, om)
w.parm("class").set(1)
w.parm("snippet").set(r'''
int listed(string pats; string part) { foreach (string pat; split(pats)) if (match(pat, part)) return 1; return 0; }
string skip = "%s";
vector n = prim_normal(0, @primnum, 0.5, 0.5);
int h0 = primhedge(0, @primnum), h = h0;
float area = primintrinsic(0, "measuredarea", @primnum);
if (area < 1e-6) {
    int pp[] = primpoints(0, @primnum);
    float lmax = 0, lmin = 1e9;
    for (int i = 0; i < len(pp); i++) {
        vector a = point(0, "P", pp[i]); vector b = point(0, "P", pp[(i + 1) %% len(pp)]);
        float d = distance(a, b); lmax = max(lmax, d); lmin = min(lmin, d);
    }
    int pt = addpoint(0, v@P);
    setpointattrib(0, "kind", pt, 1);
    setpointattrib(0, "nv", pt, len(pp));
    setpointattrib(0, "len", pt, lmax);
    setpointattrib(0, "lmin", pt, lmin);
    string spa = s@part; setpointattrib(0, "pa", pt, spa);
    int bv = inprimgroup(0, "bevel_faces", @primnum); setpointattrib(0, "bev", pt, bv);
}
do {
    if (hedge_isprimary(0, h) && hedge_equivcount(0, h) == 2) {
        int pr2 = hedge_prim(0, hedge_nextequiv(0, h));
        string p2 = prim(0, "part", pr2);
        vector n2 = prim_normal(0, pr2, 0.5, 0.5);
        float ang = degrees(acos(clamp(dot(n, n2), -1, 1)));
        int seen2 = prim(0, "seen", pr2);
        int inq = inprimgroup(0, "qa_unbevelled", @primnum);
        if (ang > %g && !listed(skip, s@part) && !listed(skip, p2) && i@seen && seen2 && inq) {
            vector a = point(0, "P", hedge_srcpoint(0, h)); vector b = point(0, "P", hedge_dstpoint(0, h));
            vector q = 0; int pp[] = primpoints(0, pr2);
            foreach (int x; pp) { vector px = point(0, "P", x); q += px; }
            q /= len(pp);
            int convex = dot(q - a, n) < 0;
            string so2 = prim(0, "solid", pr2);
            if (!convex && s@solid != "" && so2 != "" && so2 != s@solid) { h = hedge_next(0, h); continue; }
            int pt = addpoint(0, (a + b) * 0.5);
            setpointattrib(0, "kind", pt, 0);
            setpointattrib(0, "ang", pt, ang);
            float dl = distance(a, b); setpointattrib(0, "len", pt, dl);
            setpointattrib(0, "convex", pt, convex);
            string spa = s@part; setpointattrib(0, "pa", pt, spa);
            setpointattrib(0, "pb", pt, p2);
            float a2 = primintrinsic(0, "measuredarea", pr2);
            setpointattrib(0, "amin", pt, min(area, a2));
            int bv = inprimgroup(0, "bevel_faces", @primnum) + 2 * inprimgroup(0, "bevel_faces", pr2);
            setpointattrib(0, "bev", pt, bv);
        }
    }
    h = hedge_next(0, h);
} while (h != h0);
removeprim(0, @primnum, 1);
''' % (NOBEV, HARD))
w.cook(force=True)
d = w.geometry()
kind = d.pointIntAttribValues("kind")
ang = d.pointFloatAttribValues("ang")
ln = d.pointFloatAttribValues("len")
cv = d.pointIntAttribValues("convex")
pa = d.pointStringAttribValues("pa")
pb = d.pointStringAttribValues("pb")
bev = d.pointIntAttribValues("bev")
amin = d.pointFloatAttribValues("amin")
E = [i for i, k in enumerate(kind) if k == 0]
Z = [i for i, k in enumerate(kind) if k == 1]
C = collections.Counter
print("\nhard edges > %g deg: %d" % (HARD, len(E)))
print("  tiles (roof_tile x roof_tile):", sum(1 for i in E if pa[i].startswith("roof_tile") and pb[i].startswith("roof_tile")))
E = [i for i in E if not (pa[i].startswith("roof_tile") and pb[i].startswith("roof_tile"))]
print("  shell edges:", len(E))
print("  angle bins:", sorted(C(int(ang[i] // 15) * 15 for i in E).items()))
print("  length bins (mm):", sorted(C(min(int(ln[i] * 1000) // 10 * 10, 100) for i in E).items()))
print("  with a zero-area face:", sum(1 for i in E if amin[i] < 1e-6), " min-area < 1 cm2:", sum(1 for i in E if amin[i] < 1e-4))
print("  convex/concave:", dict(C(cv[i] for i in E)))
print("  bevel-face involvement (0 none, 1/2 one, 3 both):", dict(C(bev[i] for i in E)))
clean = [i for i in E if amin[i] >= 1e-4 and ang[i] < 175]
print("  clean hard edges (both faces >= 1 cm2, angle < 175):", len(clean))
print("    angle bins:", sorted(C(int(ang[i] // 15) * 15 for i in clean).items()))
print("    length bins (mm):", sorted(C(min(int(ln[i] * 1000) // 10 * 10, 100) for i in clean).items()))
print("    bevel involvement:", dict(C(bev[i] for i in clean)), "convex:", dict(C(cv[i] for i in clean)))
print("    part pairs:", C(" x ".join(sorted((pa[i], pb[i]))) for i in clean).most_common(16))
P_ = d.points()
import os
import random
random.seed(1)
show = sorted(clean, key=lambda i: -ln[i])[:16] + random.sample(clean, min(len(clean), int(os.environ.get("NSAMP", "14"))))
for i in show:
    print("      %-30s len %.3f ang %5.1f convex %d bev %d at %s" % (pa[i] + " x " + pb[i], ln[i], ang[i], cv[i], bev[i], [round(x, 3) for x in P_[i].position()]))
nvv = d.pointIntAttribValues("nv")
lmin = d.pointFloatAttribValues("lmin")
print("\nzero-area faces (< 1 mm2):", len(Z))
print("  vertex count:", dict(C(nvv[i] for i in Z)))
print("  longest edge bins (mm):", sorted(C(min(int(ln[i] * 1000) // 10 * 10, 200) for i in Z).items()))
print("  shortest edge < 0.1 mm:", sum(1 for i in Z if lmin[i] < 1e-4), " in bevel_faces:", sum(1 for i in Z if bev[i]))
print("  parts:", C(pa[i] for i in Z).most_common(10))
