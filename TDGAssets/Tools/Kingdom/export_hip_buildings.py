"""Export the hbuild buildings (master hip, one preset per building) for the Kingdom map: HIGH geometry, flat base colours.

  hython export_hip_buildings.py <Assets root> [--assets med_tavern,med_food_shop] [--quality high|low] [--dest <dir>]

Since 2026-11-28 the buildings are ONE hip, <Assets root>/hip/building_master.hip, with the network as plain
nodes (no HDA); a building is a file in <Assets root>/presets (AIAssistent/tools/hbuild/master.py).
Source: /obj/building/generator with the building chosen, output 2 (HIGH = LOW + bevels) or 1 (LOW).
The hip is only read, never saved.
Output (default <this project>/SourceAssets/KingdomBlockout/<asset>/):
  SM_<asset>_BLK.fbx   triangulated, cm, one material slot per s@mat_id (M_<mat_id>)
  blockout.json        triangles, bounds, material slots, base colours (linear, col_<mat_id> of the preset), hashes
Coplanar overlapping faces of different parts (z-fighting in Unreal) are separated by 4 mm (kd_zfight.py).
No textures and no normal-map bake: the map uses one flat base colour per material slot.
Node recipe and FBX export verified on Houdini 22.0.368.
"""
import argparse
import glob
import hashlib
import json
import math
import os
import sys
import time

import hou

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
# <repo>/AIAssistent/tools (hbuild, game_export.json), from this file: <repo>/TDGAssets/Tools/Kingdom
TOOLS = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(HERE))), "AIAssistent", "tools").replace("\\", "/")
import kd_zfight                                    # noqa: E402

EXPORT_VERSION = 5                 # 5: game-ready presets are exported as their game mesh (light)
ZFIX = '''import hou
import kd_zfight
kd_zfight.LAST = kd_zfight.apply_to_houdini(hou.pwd().geometry())
'''

DEGEN = r'''if (primintrinsic(0, "measuredarea", @primnum) < 1e-10) removeprim(0, @primnum, 1);'''
MATPATH = r'''s@shop_materialpath = "/mat/M_" + s@mat_id;'''
FINITE = r'''vector n = v@N;
if (isnan(n.x) || isnan(n.y) || isnan(n.z) || length(n) < 0.5) v@N = prim_normal(0, @primnum, 0.5, 0.5);
if (hasvertexattrib(0, "uv")) {
    vector t = v@uv;
    if (isnan(t.x) || isnan(t.y) || abs(t.x) > 1e8 || abs(t.y) > 1e8) v@uv = {0, 0, 0};
}'''


def node(parent, typ, name, inp=None, **parms):
    n = parent.createNode(typ, name)
    if inp is not None:
        if isinstance(inp, tuple):
            n.setInput(0, inp[0], inp[1])
        else:
            n.setInput(0, inp)
    for k, v in parms.items():
        p = n.parm(k)
        if p is None:
            raise ValueError((typ, k))
        p.set(v)
    return n


def cook(n):
    n.cook(force=True)
    if n.errors():
        raise RuntimeError((n.path(), n.errors()))
    return n.geometry()


def sha(path):
    with open(path, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()


def export_fbx(sop, path):
    obj = hou.node("/obj").createNode("geo", "_FBX_EXPORT", run_init_scripts=False)
    om = node(obj, "object_merge", "mesh", objpath1=sop.path())
    cl = node(obj, "attribdelete", "export_attribs", om, ptdel="piece high_fixed")
    sc = node(obj, "xform", "metres_to_cm", cl, scale=100.0)
    sc.setDisplayFlag(True)
    sc.setRenderFlag(True)
    rop = node(hou.node("/out"), "filmboxfbx", "_EXPORT_FBX", startnode=obj.path(), trange=0, sopoutput=path)
    try:
        rop.render()
    finally:
        rop.destroy()
        obj.destroy()


def export_one(root, asset, dest_root, quality):
    t0 = time.time()
    from hbuild import master as MASTER        # <repo>/AIAssistent/tools is on sys.path (main)
    hip = MASTER.path(root)
    hip_hash = sha(hip)
    geo, gen = MASTER.load(root, asset)        # the master hip, this building chosen; never saved
    # A game-ready preset is exported as its GAME mesh: the overrides of <repo>/AIAssistent/tools/game_export.json
    # (roof as one slab instead of ~1000 instanced tiles, one chamfer per edge), set in memory only. Its HIGH output
    # is 70 - 200 k triangles per building, too heavy for a map that repeats the buildings. The palette colours stay
    # (export_mode is not taken over): the blockout has flat colours per material slot.
    over = {}
    if gen.parm("gameready") is not None and gen.parm("gameready").eval():
        cfg = os.path.join(TOOLS, "game_export.json")
        for k, v in json.load(open(cfg, encoding="utf-8"))["overrides"].items():
            p = gen.parm(k)
            if k != "export_mode" and p is not None:
                over[k] = [p.eval(), v]
                p.set(v)
    out_idx = 2 if quality == "high" else 1
    src = node(geo, "null", "_blk_src", (gen, out_idx))
    tri = node(geo, "divide", "_blk_tri", src, usemaxsides=1, numsides=3)
    cl = node(geo, "attribwrangle", "_blk_clean", tri, **{"class": 1, "snippet": DEGEN})
    cook(cl)
    kd_zfight.LAST = None
    zf = node(geo, "python", "_blk_zfix", cl, python=ZFIX)
    mp = node(geo, "attribwrangle", "_blk_mat", zf, **{"class": 1, "snippet": MATPATH})
    nn = node(geo, "normal", "_blk_n", mp)
    low = node(geo, "attribwrangle", "_blk_finite", nn, **{"class": 3, "snippet": FINITE})
    g = cook(low)
    zstats = kd_zfight.LAST
    mat_ids = sorted(set(g.primStringAttribValues("mat_id")))
    mat = hou.node("/mat")
    for m in mat_ids:
        if mat.node("M_" + m) is None:
            mat.createNode("principledshader::2.0", "M_" + m)
    g = cook(low)
    bad = sum(1 for v in g.pointFloatAttribValues("P") if not math.isfinite(v))
    if bad:
        raise RuntimeError("%d non-finite position values" % bad)
    bb = g.boundingBox()
    counts = {}
    for m in g.primStringAttribValues("mat_id"):
        counts[m] = counts.get(m, 0) + 1
    dest = "%s/%s" % (dest_root, asset)
    os.makedirs(dest, exist_ok=True)
    fbx = "%s/SM_%s_BLK.fbx" % (dest, asset)
    export_fbx(low, fbx)
    preset = json.load(open("%s/presets/%s.json" % (root, asset)))["parms"]
    rep = {"asset": asset, "export_version": EXPORT_VERSION, "quality": quality,
           "hip": hip, "hip_sha256": hip_hash, "hip_sha256_after": sha(hip),
           "houdini": hou.applicationVersionString(), "type": gen.type().name(),
           "generator": MASTER.GEN + " of the master hip (plain nodes, no HDA)",
           "output": "generator output %d (%s)" % (out_idx, quality.upper()), "game_overrides": over,
           "triangles": len(g.prims()), "points": len(g.points()), "zfight_fix": zstats,
           "bounds_m": [round(x, 4) for x in bb.sizevec()], "bbox_min_m": [round(x, 4) for x in bb.minvec()],
           "houdini_axes": "x = width, y = up, z = depth; the facade (footprint edge 0) is on the +z side",
           "width_m": preset.get("width"), "depth_m": preset.get("depth"),
           "materials": counts, "material_slots": ["M_" + m for m in mat_ids],
           "colors_linear": {m: preset.get("col_" + m) for m in mat_ids},
           "fbx": fbx, "fbx_units": "cm (positions x100)", "fbx_sha256": sha(fbx), "seconds": round(time.time() - t0, 1)}
    with open(dest + "/blockout.json", "w") as f:
        json.dump(rep, f, indent=1)
    return rep


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("root")
    ap.add_argument("--assets", default="")
    ap.add_argument("--dest", default=None)
    ap.add_argument("--quality", default="high", choices=("high", "low"))
    a = ap.parse_args()
    root = os.path.abspath(a.root).replace("\\", "/")
    sys.path.insert(0, TOOLS)
    from hbuild import polite                      # memory cap and thread share for this Houdini process
    polite.apply()
    dest = (a.dest or os.path.join(os.path.dirname(os.path.dirname(HERE)), "SourceAssets", "KingdomBlockout")).replace("\\", "/")
    from hbuild import master as MASTER
    assets = [x for x in a.assets.split(",") if x] or MASTER.names(root)
    done, failed = [], {}
    for asset in assets:
        try:
            r = export_one(root, asset, dest, a.quality)
            done.append({"asset": asset, "triangles": r["triangles"], "seconds": r["seconds"]})
            print("BLOCKOUT_EXPORTED", asset, r["triangles"], flush=True)
        except Exception as e:                                  # keep going: one broken hip must not stop the rest
            import traceback
            failed[asset] = repr(e) + " | " + traceback.format_exc()[-800:]
            print("BLOCKOUT_FAILED", asset, failed[asset], flush=True)
    print(json.dumps({"ok": not failed, "dest": dest, "exported": done, "failed": failed}))


if __name__ == "__main__":
    main()
