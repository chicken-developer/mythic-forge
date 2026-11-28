"""Bake a sculpted tile to height + block-id maps (hython; numpy and Pillow come with Houdini).

  hython tools/tilesculpt/bake_tile.py <project_root> <tile> [--res 2048] [--src high|blockout]

Reads  sculpt/<tile>/<tile>_high.obj (ZBrush export; --src blockout bakes the unsculpted blocks instead)
Writes sculpt/<tile>/<tile>_height.png   16-bit grey, 0 = floor (mortar / deck), 1 = highest point
       sculpt/<tile>/<tile>_id.png       8-bit grey, one random value per block (colour variation per stone)
       sculpt/<tile>/<tile>_preview.png  8-bit lit preview of the height map (for a quick look)
       sculpt/<tile>/bake.json           tile size, height range in metres, hit ratio, bounds check
The tile is the rectangle [0, W] x [0, H] in XY, height along +Z. Blocks that cross the border are wrapped: every
pixel also looks at its position shifted by whole tiles, so the maps repeat exactly whatever was sculpted.
"""
import argparse
import json
import os
import sys

import hou
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
from hbuild import polite, paths as HP        # noqa: E402

polite.apply()

RAYS = r'''
// one point per pixel: highest hit over all whole-tile shifts of the pixel
float W = chf("w"), H = chf("h");
int i0 = chi("i0"), i1 = chi("i1"), j0 = chi("j0"), j1 = chi("j1");
float ztop = chf("ztop"), zbot = chf("zbot");
float best = zbot - 1; int bp = -1;
for (int i = i0; i <= i1; i++) for (int j = j0; j <= j1; j++) {
    vector o = set(@P.x + i * W, @P.y + j * H, ztop + 0.01);
    vector hp, uvw;
    int pr = intersect(1, o, set(0, 0, zbot - ztop - 0.02), hp, uvw);
    if (pr >= 0 && hp.z > best) { best = hp.z; bp = pr; }
}
f@z = best;
i@piece = bp >= 0 ? prim(1, "class", bp) : -1;
'''


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("root")
    ap.add_argument("tile")
    ap.add_argument("--res", type=int)
    ap.add_argument("--src", default="high", choices=("high", "blockout"))
    a = ap.parse_args()
    root = os.path.abspath(a.root)
    with open(os.path.join(HERE, "tiles.json"), encoding="utf-8") as f:
        cfg = json.load(f)
    t = cfg["tiles"][a.tile]
    res = a.res or cfg["bake_resolution"]
    W, H = t["size"]
    d = os.path.join(HP.sculpt_dir(root), a.tile)             # <workspace>/ZBrush/<tile>
    src = os.path.join(d, "%s_%s.obj" % (a.tile, a.src))
    block = json.load(open(os.path.join(d, "blockout.json"), encoding="utf-8"))

    hou.hipFile.clear(suppress_save_prompt=True)
    geo = hou.node("/obj").createNode("geo", "bake")
    f = geo.createNode("file", "sculpt")
    f.parm("file").set(src.replace("\\", "/"))
    con = geo.createNode("connectivity", "pieces")
    con.setInput(0, f)
    con.parm("connecttype").set(1) if con.parm("connecttype") else None      # primitives
    g = con.geometry()
    bb = g.boundingBox()
    mn, mx = np.array(bb.minvec()), np.array(bb.maxvec())
    # ZBrush must hand the mesh back where the blockout was (it stores scale / offset with the tool)
    drift = float(max(np.abs(mn - np.array(block["min"])).max(), np.abs(mx - np.array(block["max"])).max()))
    grid = geo.createNode("grid", "pixels")
    for k, v in (("orient", "xy"), ("sizex", W * (res - 1.0) / res), ("sizey", H * (res - 1.0) / res),
                 ("tx", W * 0.5), ("ty", H * 0.5), ("rows", res), ("cols", res), ("type", "points")):
        grid.parm(k).set(v)
    w = geo.createNode("attribwrangle", "rays")
    w.setInput(0, grid)
    w.setInput(1, con)
    w.parm("class").set(2)
    w.parm("snippet").set(RAYS)
    ptg = w.parmTemplateGroup()
    vals = {"w": W, "h": H, "ztop": float(mx[2]), "zbot": float(mn[2]),
            # a pixel at x also sees x + i W for every i that can land inside the mesh bounds
            "i0": int(np.floor(mn[0] / W)), "i1": int(np.ceil(mx[0] / W)) - 1,
            "j0": int(np.floor(mn[1] / H)), "j1": int(np.ceil(mx[1] / H)) - 1}
    for k, v in vals.items():
        ptg.append(hou.IntParmTemplate(k, k, 1, default_value=(v,)) if isinstance(v, int)
                   else hou.FloatParmTemplate(k, k, 1, default_value=(float(v),)))
    w.setParmTemplateGroup(ptg)
    out = w.geometry()
    if out is None:
        raise SystemExit("bake failed: %s" % (w.errors(),))
    P = np.array(out.pointFloatAttribValues("P")).reshape(-1, 3)
    z = np.array(out.pointFloatAttribValues("z"))
    pc = np.array(out.pointIntAttribValues("piece"))
    # pixel (row 0 = top of the image = V 1)
    ix = np.clip((P[:, 0] / W * res).astype(int), 0, res - 1)
    iy = np.clip(((1.0 - P[:, 1] / H) * res).astype(int), 0, res - 1)
    hit = pc >= 0
    ztop = float(z[hit].max())
    rng = float(t.get("height_range") or (t.get("depth_jitter", 0.0) * 2 + t["mortar_depth"] + 0.02))
    zfloor = ztop - rng
    h01 = np.clip((np.where(hit, z, zfloor) - zfloor) / rng, 0.0, 1.0)
    hm = np.zeros((res, res), np.float32)
    hm[iy, ix] = h01
    rnd = np.random.default_rng(t["seed"]).random(int(pc.max()) + 2)
    idm = np.zeros((res, res), np.float32)
    idm[iy, ix] = np.where(hit, rnd[np.clip(pc, 0, None)], 0.0)
    Image.fromarray((hm * 65535.0 + 0.5).astype(np.uint16)).save(os.path.join(d, a.tile + "_height.png"))
    Image.fromarray((idm * 255.0 + 0.5).astype(np.uint8)).save(os.path.join(d, a.tile + "_id.png"))
    # preview: slope lighting from the upper left, tiled 2 x 2 so the seams can be judged
    px = W / res
    hz = hm * rng
    gx = (np.roll(hz, -1, 1) - np.roll(hz, 1, 1)) / (2 * px)
    gy = (np.roll(hz, 1, 0) - np.roll(hz, -1, 0)) / (2 * px)
    n = np.dstack((-gx, -gy, np.ones_like(hz)))
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    L = np.array([-0.5, 0.6, 0.62])
    lit = np.clip((n @ (L / np.linalg.norm(L))) * 0.85 + 0.1, 0, 1) * (0.55 + 0.45 * hm)
    prev = np.tile((lit * 255).astype(np.uint8), (2, 2))
    Image.fromarray(prev).resize((1024, 1024), Image.LANCZOS).save(os.path.join(d, a.tile + "_preview.png"))
    rep = {"ok": True, "tile": a.tile, "source": os.path.basename(src), "resolution": res, "tile_size_m": [W, H],
           "height_range_m": round(rng, 4), "floor_z": round(zfloor, 4), "top_z": round(ztop, 4),
           "hit_ratio": round(float(hit.mean()), 4), "pieces": int(len(set(pc[hit].tolist()))), "polys": len(g.prims()),
           "bounds_drift_m": round(drift, 4), "shifts": {k: v for k, v in vals.items() if k[0] in "ij"},
           "height_mean": round(float(hm.mean()), 4)}
    with open(os.path.join(d, "bake.json"), "w", encoding="utf-8") as fj:
        json.dump(rep, fj, indent=1)
    print(json.dumps(rep))


main()
