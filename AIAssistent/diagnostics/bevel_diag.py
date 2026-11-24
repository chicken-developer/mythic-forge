"""hython bevel_diag.py <preset>: which hard edges are left after the game-ready bevel (no tiles)?"""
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
node.parm("roof_tiles").set(0)
src = geo.createNode("null", "h")
src.setInput(0, node, 2)
w = geo.createNode("attribwrangle", "d")
w.setInput(0, src)
w.parm("class").set(1)
w.parm("snippet").set(r'''
vector n = prim_normal(0, @primnum, 0.5, 0.5);
int h0 = primhedge(0, @primnum), h = h0;
do {
    if (hedge_isprimary(0, h) && hedge_equivcount(0, h) == 2) {
        int pr2 = hedge_prim(0, hedge_nextequiv(0, h));
        vector n2 = prim_normal(0, pr2, 0.5, 0.5);
        float ang = degrees(acos(clamp(dot(n, n2), -1, 1)));
        if (ang > 50) {
            vector a = point(0, "P", hedge_srcpoint(0, h)), b = point(0, "P", hedge_dstpoint(0, h));
            // convex if the other face's centroid lies behind this face's plane
            vector q = 0; int pp[] = primpoints(0, pr2); foreach (int x; pp) { vector px = point(0, "P", x); q += px; } q /= len(pp);
            int convex = dot(q - a, n) < 0;
            int ptn = addpoint(0, (a + b) * 0.5);
            setpointattrib(0, "ang", ptn, ang);
            float dl = distance(a, b); setpointattrib(0, "len", ptn, dl);
            setpointattrib(0, "convex", ptn, convex);
            string spa = s@part; setpointattrib(0, "pa", ptn, spa);
            string spb = prim(0, "part", pr2); setpointattrib(0, "pb", ptn, spb);
            int bv = inprimgroup(0, "bevel_faces", @primnum) + 2 * inprimgroup(0, "bevel_faces", pr2); setpointattrib(0, "bev", ptn, bv);
        }
    }
    h = hedge_next(0, h);
} while (h != h0);
removeprim(0, @primnum, 1);
''')
try:
    w.cook(force=True)
except Exception as e:
    print(w.errors())
g = w.geometry()
pts = g.points()
print("hard edges left:", len(pts))
ang = g.pointFloatAttribValues("ang"); ln = g.pointFloatAttribValues("len"); cv = g.pointIntAttribValues("convex")
pa = g.pointStringAttribValues("pa"); pb = g.pointStringAttribValues("pb"); bev = g.pointIntAttribValues("bev")
print("convex/concave:", collections.Counter(cv))
print("angle bins:", collections.Counter(int(a // 20) * 20 for a in ang))
print("length bins (cm):", sorted(collections.Counter(min(int(l * 100) // 5 * 5, 50) for l in ln).items()))
print("bevel-face involvement (0 none,1,2 one,3 both):", collections.Counter(bev))
print("part pairs:", collections.Counter(" x ".join(sorted((a, b))) for a, b in zip(pa, pb)).most_common(14))
print("concave part pairs:", collections.Counter(" x ".join(sorted((a, b))) for a, b, c in zip(pa, pb, cv) if not c).most_common(8))
