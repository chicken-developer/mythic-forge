"""hython bevel_variants.py <asset>: the per-part solids of the generator (before the bevel) bevelled in
several ways; counts the hard edges left inside the solids (not creases between solids)."""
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
SUB = (('chs("../qa_nobevel_parts")', '"%s"' % NOBEV), ('ch("../bevel_min_angle")', "40"), ('ch("../qa_eps")', "0.001"),
       ('ch("../bevel_w")', repr(BW)), ('ch("../bevel_fit")', repr(gen.parm("bevel_fit").eval())),
       ('ch("../bevel_min_w")', repr(gen.parm("bevel_min_w").eval())))


def vex(name):
    s = open(V + name, encoding="utf-8").read()
    for k, v in SUB:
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
int h0 = primhedge(0, @primnum), h = h0;
do {
    if (hedge_isprimary(0, h)) {
        int k = hedge_equivcount(0, h);
        if (k != 2) setdetailattrib(0, "n_bad", 1, "add");
        else {
            int pr2 = hedge_prim(0, hedge_nextequiv(0, h));
            string p2 = prim(0, "part", pr2);
            float ang = degrees(acos(clamp(dot(n, prim_normal(0, pr2, 0.5, 0.5)), -1, 1)));
            float a2 = primintrinsic(0, "measuredarea", pr2);
            if (!listed(skip, s@part) && !listed(skip, p2) && ang > 60) {
                vector a = point(0, "P", hedge_srcpoint(0, h)); vector b = point(0, "P", hedge_dstpoint(0, h));
                float ln = distance(a, b);
                setdetailattrib(0, "n_hard", 1, "add");
                if (ln > 0.1 && min(area, a2) > 1e-4) setdetailattrib(0, "n_hard_long", 1, "add");
                if (ln > 0.1) setdetailattrib(0, "m_hard_long", ln, "add");
            }
        }
    }
    h = hedge_next(0, h);
} while (h != h0);
''' % NOBEV


def run(tag, pre=None, **kw):
    om = geo.createNode("object_merge", "om_" + tag)
    om.parm("objpath1").set(gen.path() + "/bevel_part_inline2")
    src = pre(om, tag) if pre else om
    ini = wr("ini_" + tag, "f@bevel_scale = 1; i@bevel_thin = 0;", 2, src)
    be = wr("be_" + tag, vex("bevel_edges.vfl"), 1, ini)
    bv = geo.createNode("polybevel::3.0", "bv_" + tag)
    bv.setInput(0, be)
    bv.parm("group").set("bevel_edges")
    bv.parm("grouptype").set("edges")
    bv.parm("offset").set(BW)
    bv.parm("divisions").set(DIV)
    bv.parm("ignoreflatedges").set(1)
    bv.parm("useoffsetscale").set("byattrib")
    bv.parm("pointscaleattr").set("bevel_scale")
    for k, v in kw.items():
        bv.parm(k).set(v)
    st = wr("st_" + tag, STAT, 1, bv)
    d = st.geometry()
    g = bv.geometry()
    if d is None or g is None:
        print(tag, "ERR", be.errors(), bv.errors(), st.errors())
        return
    P = np.array(g.pointFloatAttribValues("P")).reshape(-1, 3)
    bad = int((~np.isfinite(P).all(1)).sum())
    bg = be.geometry()
    val = lambda n: d.attribValue(n) if d.findGlobalAttrib(n) else 0      # noqa: E731
    print("%-26s in prims %5d sel %5d thin %4d | out prims %6d nonfinite %3d | hard %5d  long clean %4d (%.0f m)  zero %4d  bad edges %d" % (
        tag, len(bg.prims()), int(bg.attribValue("bevel_n")) if bg.findGlobalAttrib("bevel_n") else 0,
        int(bg.attribValue("bevel_skip_thin")) if bg.findGlobalAttrib("bevel_skip_thin") else 0, len(g.prims()), bad,
        int(val("n_hard")), int(val("n_hard_long")), float(val("m_hard_long")), int(val("n_zero")), int(val("n_bad"))), flush=True)


def merge_flat(om, tag, inline=1):
    fl = wr("fl_" + tag, vex("bevel_flat.vfl"), 1, om)
    ds = geo.createNode("dissolve::2.0", "ds_" + tag)
    ds.setInput(0, fl)
    ds.parm("group").set("flat_edges")
    ds.parm("reminlinepts").set(inline)
    ds.parm("coltol").set(1.0)
    g = ds.geometry()
    eg = fl.geometry().findEdgeGroup("flat_edges")
    print("   merge coplanar: flat edges %d, prims %d -> %d, pts %d -> %d %s" % (len(eg.edges()) if eg else 0, len(om.geometry().prims()), len(g.prims()) if g else -1, len(om.geometry().points()), len(g.points()) if g else -1, ds.errors()))
    return ds


def merge_flat_keep(om, tag):
    return merge_flat(om, tag, 0)


run("current")
run("merge_coplanar", pre=merge_flat)
run("merge_keep_inline", pre=merge_flat_keep)
run("merge_coplanar_never", pre=merge_flat, limit="never")
