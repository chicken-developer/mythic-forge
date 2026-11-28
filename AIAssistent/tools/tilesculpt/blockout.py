"""Blockout of a tileable material sculpt (hython).

  hython tools/tilesculpt/blockout.py <project_root> <tile> [--out <obj>]

Reads tools/tilesculpt/tiles.json. Writes sculpt/<tile>/<tile>_blockout.obj: separate closed blocks (one connected
piece each, even quads of about `cell` metres) laid out so that the pattern repeats over the tile size. The tile
lies in the XY plane (X = U, Y = V, height = +Z), origin at the lower left corner. Blocks that cross the tile
border are NOT duplicated: the bake (bake_tile.py) wraps them, so whatever is sculpted on a block tiles.
"""
import argparse
import json
import os
import sys

import hou

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
from hbuild import polite, paths as HP        # noqa: E402

polite.apply()

COMMON = r'''
// one closed block made of 6 point grids (fused per block afterwards). size = full extents, o = centre,
// m = rotation; round > 0 narrows the lower end (-Y) into a rounded tip (shingles); rr = edge radius;
// wob = amplitude of the low-frequency unevenness of the faces.
void gridbox(vector o; vector size; matrix3 m; float cell; int id; float round; float rr; float wob) {
    vector hs = size * 0.5;
    float r = min(rr, min(hs.x, min(hs.y, hs.z)) * 0.9);
    for (int ax = 0; ax < 3; ax++) {
        int a1 = (ax + 1) % 3, a2 = (ax + 2) % 3;
        int n1 = max(1, int(ceil(size[a1] / cell))), n2 = max(1, int(ceil(size[a2] / cell)));
        for (int side = -1; side <= 1; side += 2) {
            int pts[];
            for (int j = 0; j <= n2; j++) for (int i = 0; i <= n1; i++) {
                vector p = 0;
                p[ax] = side * size[ax] * 0.5;
                p[a1] = (float(i) / n1 - 0.5) * size[a1];
                p[a2] = (float(j) / n2 - 0.5) * size[a2];
                if (round > 0) {
                    float rt = round * size.x * 0.5;
                    float v = p.y + size.y * 0.5;                  // distance from the lower end
                    if (v < rt) p.x *= sqrt(max(1.0 - 0.72 * pow((rt - v) / rt, 2), 0.05));
                }
                if (r > 0) {                                       // rounded box: edges and corners of radius r
                    vector q = clamp(p, -(hs - r), hs - r);
                    vector dq = p - q;
                    if (length(dq) > 1e-6) p = q + normalize(dq) * r;
                }
                if (wob > 0) {                                     // uneven, hand-cut faces (low frequency)
                    vector nn = normalize(p / max(hs, 1e-4));
                    p += nn * wob * (noise(p * 7.0 + id * 3.71) - 0.5) * 2.0;
                    p += nn * wob * 0.5 * (noise(p * 19.0 + id * 9.13) - 0.5) * 2.0;
                }
                int pt = addpoint(0, o + p * m);
                setpointattrib(0, "block", pt, id);
                append(pts, pt);
            }
            for (int j = 0; j < n2; j++) for (int i = 0; i < n1; i++) {
                int a = pts[j * (n1 + 1) + i], b = pts[j * (n1 + 1) + i + 1];
                int c = pts[(j + 1) * (n1 + 1) + i + 1], d = pts[(j + 1) * (n1 + 1) + i];
                int pr = side > 0 ? addprim(0, "poly", a, d, c, b) : addprim(0, "poly", a, b, c, d);
                setprimattrib(0, "block", pr, id);
            }
        }
    }
}
matrix3 tilt(float ax; float ay; float az) {
    matrix3 m = ident();
    rotate(m, radians(ax), {1, 0, 0});
    rotate(m, radians(ay), {0, 1, 0});
    rotate(m, radians(az), {0, 0, 1});
    return m;
}
'''

BLOCKS = COMMON + r'''
// coursed rubble: rows of different heights fill the tile height exactly, blocks of different widths fill
// each row exactly around the tile width (the last block of a row runs over the right border)
float W = chf("w"), H = chf("h"), cell = chf("cell"), gap = chf("gap"), depth = chf("depth");
float dj = chf("depth_jitter"), tj = chf("tilt"), split = chf("split_row");
vector2 rh = chu("row_h"), bw = chu("block_w");
int seed = chi("seed");
float hs[]; float sum = 0;
for (int i = 0; sum < H; i++) { float h = fit01(rand(set(i, seed, 1)), rh.x, rh.y); append(hs, h); sum += h; }
foreach (int i; float h; hs) hs[i] = h * H / sum;
float y = 0; int id = 0;
foreach (int r; float h; hs) {
    float ws[]; float wsum = 0;
    for (int i = 0; wsum < W; i++) { float w = fit01(rand(set(i, r, seed + 2)), bw.x, bw.y); append(ws, w); wsum += w; }
    foreach (int i; float w; ws) ws[i] = w * W / wsum;
    float x = rand(set(r, seed, 3)) * W;
    foreach (int i; float w; ws) {
        int parts = (rand(set(i, r, seed + 4)) < split && h > 0.2) ? 2 : 1;       // a tall block as two thin ones
        for (int k = 0; k < parts; k++) {
            float hh = h / parts;
            vector rr = rand(set(id, seed, 5));
            float d = depth + (rr.x - 0.5) * 2 * dj;
            vector size = set(w - gap, hh - gap, d);
            vector o = set(x + w * 0.5, y + hh * (k + 0.5), d * 0.5 - depth * 0.5);
            vector t = (vector(rand(set(id, seed, 6))) - 0.5) * 2 * tj;
            vector2 er = chu("edge_r");
            gridbox(o, size, tilt(t.x, t.y, t.z * 0.6), cell, id, 0, fit01(rr.y, er.x, er.y), chf("wobble"));
            id++;
        }
        x += w;
    }
    y += h;
}
'''

SHINGLES = COMMON + r'''
// rows of round-ended shingles, running bond; each lies on the row below (lower end up)
float W = chf("w"), H = chf("h"), cell = chf("cell"), len = chf("length"), t = chf("thickness");
float wj = chf("width_jitter"), lj = chf("lift_jitter"), yaw = chf("yaw"), round = chf("round");
int rows = chi("rows"), per = chi("per_row"), seed = chi("seed");
float step = H / rows, w0 = W / per, gap = 0.004;
float ang = degrees(atan(t / step));
int id = 0;
for (int j = 0; j < rows; j++) {
    float off = (j % 2) * w0 * 0.5 + (rand(set(j, seed, 1)) - 0.5) * w0 * 0.2;
    float edges[];
    for (int i = 0; i <= per; i++) append(edges, (i + (i > 0 && i < per ? (rand(set(i, j, seed)) - 0.5) * 2 * wj : 0.0)) * w0);
    for (int i = 0; i < per; i++) {
        float w = edges[i + 1] - edges[i];
        float yb = j * step;                                          // exposed lower end
        vector rr = rand(set(id, seed, 2));
        float ll = len * fit01(rr.x, 0.94, 1.04);
        // the slab is tilted about X: upper end down on the deck, lower end resting on the row below
        matrix3 m = tilt(-ang, 0, (rr.y - 0.5) * 2 * yaw);
        vector o = set(off + edges[i] + w * 0.5, yb + ll * 0.5, t * 0.5 + ll * 0.5 * t / step + (rr.z - 0.5) * 2 * lj);
        gridbox(o, set(w - gap, ll, t), m, cell, id, round, chf("edge_r"), chf("wobble"));
        id++;
    }
}
'''


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("root")
    ap.add_argument("tile")
    ap.add_argument("--out")
    a = ap.parse_args()
    root = os.path.abspath(a.root)
    with open(os.path.join(HERE, "tiles.json"), encoding="utf-8") as f:
        cfg = json.load(f)
    t = cfg["tiles"][a.tile]
    out = a.out or os.path.join(HP.sculpt_dir(root), a.tile, a.tile + "_blockout.obj")   # <workspace>/ZBrush
    os.makedirs(os.path.dirname(out), exist_ok=True)

    hou.hipFile.clear(suppress_save_prompt=True)
    geo = hou.node("/obj").createNode("geo", "blockout")
    w = geo.createNode("attribwrangle", "layout")
    w.parm("class").set(0)
    w.parm("snippet").set(BLOCKS if t["kind"] == "blocks" else SHINGLES)
    # spare parameters for every ch*() in the snippet, then the values from tiles.json
    ptg = w.parmTemplateGroup()
    vals = {"w": t["size"][0], "h": t["size"][1], "cell": cfg["cell"], "seed": t["seed"]}
    if t["kind"] == "blocks":
        vals.update(gap=t["gap"], depth=t["depth"], depth_jitter=t["depth_jitter"], tilt=t["tilt_deg"],
                    split_row=t["split_row"], row_h=tuple(t["row_h"]), block_w=tuple(t["block_w"]),
                    edge_r=tuple(t["edge_r"]), wobble=t["wobble"])
    else:
        vals.update(length=t["length"], thickness=t["thickness"], width_jitter=t["width_jitter"],
                    lift_jitter=t["lift_jitter"], yaw=t["yaw_deg"], round=t["round"], rows=t["rows"], per_row=t["per_row"],
                    edge_r=t["edge_r"], wobble=t["wobble"])
    for k, v in vals.items():
        if isinstance(v, tuple):
            ptg.append(hou.FloatParmTemplate(k, k, len(v), default_value=v))
        elif isinstance(v, int):
            ptg.append(hou.IntParmTemplate(k, k, 1, default_value=(v,)))
        else:
            ptg.append(hou.FloatParmTemplate(k, k, 1, default_value=(float(v),)))
    w.setParmTemplateGroup(ptg)
    fu = geo.createNode("fuse::2.0", "fuse_per_block")
    fu.setInput(0, w)
    fu.parm("tol3d").set(1e-5)
    fu.parm("usematchattrib").set(1)
    fu.parm("matchattrib").set("block")
    nrm = fu
    g = nrm.geometry()
    if g is None or len(g.prims()) == 0:
        raise SystemExit("blockout failed: %s %s" % (w.errors(), fu.errors()))
    blocks = len(set(g.primIntAttribValues("block")))
    clean = geo.createNode("attribdelete", "obj_attribs")
    clean.setInput(0, nrm)
    clean.parm("ptdel").set("block")
    clean.parm("primdel").set("block")
    clean.geometry().saveToFile(out)
    bb = g.boundingBox()
    rep = {"ok": True, "tile": a.tile, "obj": out.replace("\\", "/"), "blocks": blocks, "quads": len(g.prims()),
           "points": len(g.points()), "min": [round(v, 3) for v in bb.minvec()], "max": [round(v, 3) for v in bb.maxvec()],
           "tile_size": t["size"]}
    with open(os.path.join(os.path.dirname(out), "blockout.json"), "w", encoding="utf-8") as f:
        json.dump(rep, f, indent=1)
    print(json.dumps(rep))


main()
