"""Export the game mesh of one asset as FBX (hython).

  hython tools/game_export.py <project_root> <asset> [--dest <dir>]

The game mesh is output 2 of the generator (the bevelled, welded shell of the BEVEL module) cooked with the
overrides in tools/game_export.json: roof as one slab (no instanced tiles), one chamfer per edge, vertex-colour
masks; faces that cannot be seen from outside (rooms, stairs, floors) are dropped ("remove_hidden"). The overrides are set in memory only; the hip and the preset are not changed.

Output (default <repo>/TDGAssets/SourceAssets/HBuildGame/<asset>/, see hbuild/paths.py):
  SM_<asset>.fbx   triangulated, cm. UV0 = metric tiling UVs (1 UV = uv_tile metres; grain along timber),
                   authored vertex normals, vertex colour R edge / G recess / B ground dirt / A random per piece,
                   one material slot per s@mat_id named M_<mat_id>
  game.json        triangles (total, per material), bounds, uv_tile, preset colours (linear), mesh QA counters,
                   overrides used, sha256 of the FBX
"""
import argparse
import collections
import json
import os
import sys

import hou

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from hbuild import polite, meshqa, paths as HP        # noqa: E402
import bake_asset as BA                               # noqa: E402  (node / cook / export_fbx / materials / sha)

polite.apply()

DEGEN = r'''if (primintrinsic(0, "measuredarea", @primnum) < 1e-10) removeprim(0, @primnum, 1);'''
MATPATH = r'''s@shop_materialpath = "/mat/M_" + s@mat_id;'''
# Unreal 5.8 Interchange asserts on a non-finite UV or normal: zero / replace them and count
FINITE = r'''int bad = 0;
vector t = v@uv;
if (isnan(t.x) || isnan(t.y) || abs(t.x) > 1e8 || abs(t.y) > 1e8) { v@uv = 0; bad = 1; }
vector n = v@N;
if (isnan(n.x) || isnan(n.y) || isnan(n.z) || length(n) < 0.5) { v@N = prim_normal(0, @primnum, 0.5, 0.5); bad = 1; }
i@fixed_vtx = bad;'''
KEEP_PRIM = "mat_id part shop_materialpath"
# a face is seen from outside when a ray from it leaves the building (glass and doors are geometry: they block)
VISIBLE = r'''int nr = chi("rays");
float md = chf("maxdist");
vector n = prim_normal(0, @primnum, 0.5, 0.5);
int pts[] = primpoints(0, @primnum);
vector c = 0;
foreach (int p; pts) { vector q = point(0, "P", p); c += q; }
c /= len(pts);
vector smp[] = array(c);
foreach (int p; pts) { vector q = point(0, "P", p); append(smp, lerp(c, q, 0.75)); }
vector t = normalize(cross(n, abs(n.y) < 0.9 ? {0, 1, 0} : {1, 0, 0}));
vector b = cross(n, t);
int seen = 0;
foreach (vector o; smp) {
    for (int k = 0; k < nr && !seen; k++) {
        float z = (k + 0.5) / nr;                      // cosine of the angle to the normal, 0 .. 1
        float r = sqrt(max(1.0 - z * z, 0.0)), phi = k * 2.39996323;
        vector d = normalize(t * (r * cos(phi)) + b * (r * sin(phi)) + n * max(z, 0.05));
        vector hp, uvw;
        if (intersect(0, o + n * 0.002, d * md, hp, uvw) < 0) seen = 1;
    }
    if (seen) break;
}
i@seen = seen;'''
GROW = r'''if (i@seen) return;
foreach (int p; primpoints(0, @primnum))
    foreach (int q; pointprims(0, p))
        if (prim(0, "seen", q) == 1) { i@keep = 1; return; }'''
DROP = r'''if (!i@seen && !i@keep) { removeprim(0, @primnum, 1); setdetailattrib(0, "hidden_tris", 1, "add"); }'''


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("root")
    ap.add_argument("asset")
    ap.add_argument("--dest")
    a = ap.parse_args()
    root = os.path.abspath(a.root)
    with open(os.path.join(HERE, "game_export.json"), encoding="utf-8") as f:
        cfg = json.load(f)
    dest = a.dest or os.path.join(HP.unreal_project(), cfg["dest"], a.asset)       # under <repo>/TDGAssets
    os.makedirs(dest, exist_ok=True)

    hou.hipFile.load(os.path.join(root, "hip", a.asset + ".hip"), suppress_save_prompt=True, ignore_load_warnings=True)
    geo = hou.node("/obj/" + a.asset)
    gen = geo.node("generator")
    used = {}
    for k, v in cfg["overrides"].items():
        p = gen.parm(k)
        if p is None:
            raise SystemExit("generator has no parm %r (tools/game_export.json)" % k)
        used[k] = [p.eval(), v]
        p.set(v)

    qa = meshqa.check(gen)                             # QA of exactly what is exported
    src = BA.node(geo, "null", "_game_src", (gen, 2))
    tri = BA.node(geo, "divide", "_game_tri", src, usemaxsides=1, numsides=3)
    cl = BA.node(geo, "attribwrangle", "_game_clean", tri, **{"class": 1, "snippet": DEGEN})
    hid = cfg.get("remove_hidden")
    if hid:
        vis = BA.node(geo, "attribwrangle", "_game_seen", cl, **{"class": 1, "snippet": VISIBLE})
        ptg = vis.parmTemplateGroup()
        ptg.append(hou.IntParmTemplate("rays", "rays", 1, default_value=(int(hid["rays"]),)))
        ptg.append(hou.FloatParmTemplate("maxdist", "maxdist", 1, default_value=(float(hid["max_dist_m"]),)))
        vis.setParmTemplateGroup(ptg)
        cl = vis
        for k in range(int(hid.get("grow", 1))):
            cl = BA.node(geo, "attribwrangle", "_game_grow%d" % k, cl, **{"class": 1, "snippet": GROW})
            if k + 1 < int(hid.get("grow", 1)):          # the next ring starts from what is kept so far
                cl = BA.node(geo, "attribwrangle", "_game_merge%d" % k, cl, **{"class": 1, "snippet": "if (i@keep) i@seen = 1;"})
        cl = BA.node(geo, "attribwrangle", "_game_drop", cl, **{"class": 1, "snippet": DROP})
    mp = BA.node(geo, "attribwrangle", "_game_mat", cl, **{"class": 1, "snippet": MATPATH})
    fin = BA.node(geo, "attribwrangle", "_game_finite", mp, **{"class": 3, "snippet": FINITE})
    g = BA.cook(fin)
    if g.findVertexAttrib("N") is None or g.findVertexAttrib("uv") is None:
        raise SystemExit("game mesh has no vertex N / uv")
    mats = g.primStringAttribValues("mat_id")
    per_mat = collections.Counter(mats)
    BA.materials(sorted(per_mat))
    # only what the engine reads goes into the file
    drop_prim = " ".join(x.name() for x in g.primAttribs() if x.name() not in KEEP_PRIM.split())
    drop_pt = " ".join(x.name() for x in g.pointAttribs() if x.name() != "P")
    out = BA.node(geo, "attribdelete", "_game_attribs", fin, primdel=drop_prim, ptdel=drop_pt)
    og = BA.cook(out)
    fbx = os.path.join(dest, "SM_%s.fbx" % a.asset).replace("\\", "/")
    BA.export_fbx(out, fbx)

    bb = og.boundingBox()
    colours = {m: [round(c, 4) for c in gen.parmTuple("col_" + m).eval()] for m in sorted(per_mat) if gen.parmTuple("col_" + m)}
    rep = {
        "asset": a.asset, "fbx": fbx, "sha256": BA.sha(fbx),
        "triangles": len(og.prims()), "points": len(og.points()), "triangle_budget": cfg["triangle_budget"],
        "triangles_per_material": dict(per_mat.most_common()),
        "size_m": [round(v, 3) for v in bb.sizevec()], "min_m": [round(v, 3) for v in bb.minvec()],
        "uv_tile_m": gen.parm("uv_tile").eval(), "uv_tile_wood_m": gen.parm("uv_tile_wood").eval(),
        "vertex_colour": {"R": "edge (bevel strips)", "G": "recess", "B": "ground dirt", "A": "random per piece"},
        "has_vertex_colour": og.findVertexAttrib("Cd") is not None, "has_alpha": og.findVertexAttrib("Alpha") is not None,
        "fixed_vertices": int(sum(g.vertexIntAttribValues("fixed_vtx"))) if g.findVertexAttrib("fixed_vtx") else 0,
        "colours_linear": colours, "overrides": used,
        "hidden_triangles_removed": int(g.attribValue("hidden_tris")) if g.findGlobalAttrib("hidden_tris") else 0,
        "mesh_qa": {k: v for k, v in qa["stats"].items() if k.startswith("qa_")},
    }
    with open(os.path.join(dest, "game.json"), "w", encoding="utf-8") as f:
        json.dump(rep, f, indent=1)
    print(json.dumps({"ok": True, "fbx": fbx, "triangles": rep["triangles"], "budget": cfg["triangle_budget"],
                      "per_material": rep["triangles_per_material"], "size_m": rep["size_m"],
                      "vertex_colour": rep["has_vertex_colour"], "alpha": rep["has_alpha"],
                      "hidden_removed": rep["hidden_triangles_removed"],
                      "qa": {k[3:]: v for k, v in rep["mesh_qa"].items() if v and k not in ("qa_buried", "qa_ngon", "qa_crease")}}))


main()
