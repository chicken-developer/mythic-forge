"""hython bevel_test.py <asset>: PolyBevel on the welded LOW shells with and without the per-point bevel scale
(bevel_edges.vfl from the source tree, not from the HDA). Counts what is left. Saves nothing; memory capped."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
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
NOBEV = gen.parm("qa_nobevel_parts").eval()
BW, DIV = gen.parm("bevel_w").eval(), gen.parm("bevel_div").eval()


def vex(name, fit, wmin):
    s = open(V + name, encoding="utf-8").read()
    for k, v in (('chs("../qa_nobevel_parts")', '"%s"' % NOBEV), ('ch("../bevel_min_angle")', "40"),
                 ('ch("../qa_eps")', "0.001"), ('ch("../bevel_w")', repr(BW)), ('ch("../bevel_fit")', repr(fit)),
                 ('ch("../bevel_min_w")', repr(wmin))):
        s = s.replace(k, v)
    return s


HARD = r'''
int listed(string pats; string part) { foreach (string pat; split(pats)) if (match(pat, part)) return 1; return 0; }
string skip = "%s";
vector n = prim_normal(0, @primnum, 0.5, 0.5);
int h0 = primhedge(0, @primnum), h = h0;
float area = primintrinsic(0, "measuredarea", @primnum);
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
                float a2 = primintrinsic(0, "measuredarea", pr2);
                if (ang > 175) setdetailattrib(0, "n_fold", 1, "add");
                else if (ang > 60) {
                    setdetailattrib(0, "n_hard", 1, "add");
                    if (min(area, a2) >= 1e-4) setdetailattrib(0, "n_clean", 1, "add");
                }
            }
        }
    }
    h = hedge_next(0, h);
} while (h != h0);
if (area < 1e-6) setdetailattrib(0, "n_zero", 1, "add");
''' % NOBEV


def run(tag, fit, wmin, scaled, **kw):
    om = geo.createNode("object_merge", "om_" + tag)
    om.parm("objpath1").set(gen.path() + "/output_weld_split")
    ini = geo.createNode("attribwrangle", "ini_" + tag)
    ini.setInput(0, om)
    ini.parm("snippet").set("f@bevel_scale = 1;")
    be = geo.createNode("attribwrangle", "be_" + tag)
    be.setInput(0, ini)
    be.parm("class").set(1)
    be.parm("snippet").set(vex("bevel_edges.vfl", fit, wmin))
    bv = geo.createNode("polybevel::3.0", "bv_" + tag)
    bv.setInput(0, be)
    bv.parm("group").set("bevel_edges")
    bv.parm("grouptype").set("edges")
    bv.parm("offset").set(BW)
    bv.parm("divisions").set(DIV)
    bv.parm("ignoreflatedges").set(1)
    if scaled:
        bv.parm("useoffsetscale").set("byattrib")
        bv.parm("pointscaleattr").set("bevel_scale")
    for k, v in kw.items():
        bv.parm(k).set(v)
    g = bv.geometry()
    if g is None:
        print(tag, "ERR", be.errors(), bv.errors())
        return
    P = np.array(g.pointFloatAttribValues("P")).reshape(-1, 3)
    fin = np.isfinite(P).all(1)
    bb = be.geometry().boundingBox()
    mn, mx = np.array(bb.minvec()) - 0.2, np.array(bb.maxvec()) + 0.2
    far = fin & ((P < mn).any(1) | (P > mx).any(1))
    sc = np.array(be.geometry().pointFloatAttribValues("bevel_scale"))
    w = geo.createNode("attribwrangle", "hd_" + tag)
    w.setInput(0, bv)
    w.parm("class").set(1)
    w.parm("snippet").set(HARD)
    d = w.geometry()
    val = lambda n: int(d.attribValue(n)) if d.findGlobalAttrib(n) else 0      # noqa: E731
    eg = be.geometry().findEdgeGroup("bevel_edges")
    print("%-18s sel %5d  scale<1 %5d pts (min %.3f) | prims %6d  nonfinite %4d  far %3d  hard %5d (clean %5d)  fold %4d  "
          "zero %4d  open %3d  nonman %3d" % (
              tag, len(eg.edges()) if eg else 0, int((sc < 0.999).sum()), float(sc.min()), len(g.prims()),
              int((~fin).sum()), int(far.sum()), val("n_hard"), val("n_clean"), val("n_fold"), val("n_zero"),
              val("n_open"), val("n_nonman")), flush=True)


run("fit0.33", 0.33, 0.002, True)
run("limit_never", 0.33, 0.002, True, limit="never")
run("limit_simul", 0.33, 0.002, True, limit="simultaneously")
run("nocollide", 0.33, 0.002, True, detectcollisions=0)
run("no_stop_coll", 0.33, 0.002, True, stopatcollisions=0)
run("no_stop_pinch", 0.33, 0.002, True, stopatpinches=0)
run("no_stop_slide", 0.33, 0.002, True, stopatslideend=0)
run("slide_never", 0.33, 0.002, True, sliding="never")
run("slide_always", 0.33, 0.002, True, sliding="always")
run("norestrict", 0.33, 0.002, True, restrictslides=0)
run("flat_off", 0.33, 0.002, True, ignoreflatedges=0)
