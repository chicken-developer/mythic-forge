"""hython chain_stat.py <asset>: open / non-manifold / zero-area / concave / no-material counts after each node of
the weld and bevel chains inside the generator (which node introduces a defect?)."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys

sys.path.insert(0, _T)
from hbuild import polite

print("limits:", polite.apply(), flush=True)
import hou

asset = sys.argv[1]
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
geo = hou.node("/obj/" + asset)
gen = geo.node("generator")
STAT = r'''
vector n = prim_normal(0, @primnum, 0.5, 0.5);
float area = primintrinsic(0, "measuredarea", @primnum);
if (area < 1e-6) setdetailattrib(0, "n_zero", 1, "add");
if (s@mat_id == "") setdetailattrib(0, "n_nomat", 1, "add");
int nv = primvertexcount(0, @primnum);
if (nv < 3) setdetailattrib(0, "n_lt3", 1, "add");
if (nv > 4) {
    for (int i = 0; i < nv; i++) {
        vector a = point(0, "P", primpoint(0, @primnum, i));
        vector b = point(0, "P", primpoint(0, @primnum, (i + 1) % nv));
        vector d = point(0, "P", primpoint(0, @primnum, (i + 2) % nv));
        if (dot(cross(b - a, d - b), n) > 1e-6) { setdetailattrib(0, "n_concave", 1, "add"); break; }
    }
}
int h0 = primhedge(0, @primnum), h = h0;
do {
    if (hedge_isprimary(0, h)) {
        int k = hedge_equivcount(0, h);
        if (k == 1) {
            setdetailattrib(0, "n_open", 1, "add");
            vector ea = point(0, "P", hedge_srcpoint(0, h)); vector eb = point(0, "P", hedge_dstpoint(0, h));
            int pt = addpoint(0, (ea + eb) * 0.5);
            float el = distance(ea, eb);
            setpointattrib(0, "open_len", pt, el);
            string sp = s@part; setpointattrib(0, "open_part", pt, sp);
            setpointattrib(0, "open_nv", pt, nv);
        }
        else if (k > 2) setdetailattrib(0, "n_nonman", 1, "add");
    }
    h = hedge_next(0, h);
} while (h != h0 && h >= 0);
removeprim(0, @primnum, 0);
'''
names = sys.argv[2:] or ["output_weld_inflate", "bevel_part_end", "bevel_part_inline2", "bevel_bevel", "bevel_finite",
                         "bevel_inflate", "bevel_weld_union", "bevel_weld_fuse", "bevel_weld_membrane",
                         "bevel_weld_inline1", "bevel_weld_inline2", "bevel_weld_split", "bevel_weld_inline3",
                         "output_weld_union", "output_weld_fuse", "output_weld_inline2", "output_weld_split",
                         "output_weld_inline3"]
for name in names:
    src = gen.node(name)
    if src is None:
        print(name, "missing")
        continue
    om = geo.createNode("object_merge", "om_" + name)
    om.parm("objpath1").set(src.path())
    w = geo.createNode("attribwrangle", "st_" + name)
    w.setInput(0, om)
    w.parm("class").set(1)
    w.parm("snippet").set(STAT)
    d = w.geometry()
    g = om.geometry()
    if d is None:
        print(name, "ERR", w.errors(), src.errors())
        continue
    val = lambda n: int(d.attribValue(n)) if d.findGlobalAttrib(n) else 0      # noqa: E731
    print("%-22s prims %6d pts %6d | open %4d nonman %4d zero %4d concave %4d lt3 %3d nomat %3d | warn %s" % (
        name, len(g.prims()), len(g.points()), val("n_open"), val("n_nonman"), val("n_zero"), val("n_concave"),
        val("n_lt3"), val("n_nomat"), [x[:70] for x in src.warnings()][:1]), flush=True)
    if val("n_open") and d.findPointAttrib("open_len"):
        ol = d.pointFloatAttribValues("open_len")
        op = d.pointStringAttribValues("open_part")
        on = d.pointIntAttribValues("open_nv")
        rows = [(ol[i], op[i], on[i], [round(x, 4) for x in p.position()]) for i, p in enumerate(d.points()) if on[i] > 0]
        for r in sorted(rows, key=lambda r: -r[0])[:6]:
            print("      open edge len %.4f part %-12s nv %d at %s" % r)
