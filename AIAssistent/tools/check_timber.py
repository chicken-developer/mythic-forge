"""Find basic construction defects of the facade overlays (hython, read-only).

  hython tools/check_timber.py <project_root> [asset ...]

For every asset hip (hip/<asset>.hip) the LOW output is split into its connected parts (point i@piece). Every
part that lies flat on a wall plane (thin along one of the wall normals) is projected onto that plane; two
parts collide when their outlines overlap there. Reported per asset:
  overlap   two timber members (or a timber member and a header / sill / sign / pilaster) occupy the same
            volume: doubled geometry, z-fighting faces, crossed bevels
  cover     a timber member lies in front of a window or door (glass / frame / mullion / door)
  eave      glass on an eave wall that reaches above the visible roof edge (hidden behind the eave)
  verge     a verge board whose top is above the roof surface at its rake
Prints one JSON line: {asset: {"overlap": {"a x b": [count, cm2]}, "cover": {...}, "eave": n, "verge": n}}.
Set CHECK_TIMBER_SAMPLES=1 to add the wall direction and the two outlines of the first hits of every kind.
"""
import json
import math
import os
import sys

import hou
import numpy as np

TIMBER = ("timber_post", "timber_plate", "timber_rail", "timber_brace", "timber_gable")
SOLID = ("header", "sill", "sign", "pilaster")           # must not share volume with timber
OPENING = ("glass", "frame", "mullion", "door", "arch_frame")
MIN_CM2 = 4.0


def hull(pts):
    pts = sorted(set((round(float(x), 4), round(float(y), 4)) for x, y in pts))
    if len(pts) < 3:
        return pts

    def half(seq):
        h = []
        for p in seq:
            while len(h) >= 2 and (h[-1][0] - h[-2][0]) * (p[1] - h[-2][1]) - (h[-1][1] - h[-2][1]) * (p[0] - h[-2][0]) <= 0:
                h.pop()
            h.append(p)
        return h
    lo, up = half(pts), half(reversed(pts))
    return lo[:-1] + up[:-1]                              # counter-clockwise


def clip(subject, clipper):
    """Sutherland-Hodgman: convex `subject` clipped by convex CCW `clipper`."""
    out = list(subject)
    n = len(clipper)
    for i in range(n):
        a, b = clipper[i], clipper[(i + 1) % n]
        inp, out = out, []
        if not inp:
            break
        for j in range(len(inp)):
            p, q = inp[j], inp[(j + 1) % len(inp)]
            sp = (b[0] - a[0]) * (p[1] - a[1]) - (b[1] - a[1]) * (p[0] - a[0])
            sq = (b[0] - a[0]) * (q[1] - a[1]) - (b[1] - a[1]) * (q[0] - a[0])
            if sp >= 0:
                out.append(p)
            if (sp > 0 > sq) or (sp < 0 < sq):
                t = sp / (sp - sq)
                out.append((p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t))
    return out


def area(poly):
    return 0.5 * abs(sum(poly[i][0] * poly[(i + 1) % len(poly)][1] - poly[(i + 1) % len(poly)][0] * poly[i][1]
                         for i in range(len(poly)))) if len(poly) >= 3 else 0.0


def check(root, asset):
    hou.hipFile.load(os.path.join(root, "hip", asset + ".hip").replace("\\", "/"), suppress_save_prompt=True,
                     ignore_load_warnings=True)
    geo = hou.node("/obj/" + asset)
    gen = geo.node("generator")
    if geo.node("generator").parm("gameready"):       # per-piece check: needs the unwelded output
        geo.node("generator").parm("gameready").set(0)
    sel = geo.createNode("null", "_ct_low")
    sel.setInput(0, gen, 1)
    pro = geo.createNode("attribpromote", "_ct_promote")
    pro.setInput(0, sel)
    for k, v in (("inname", "part"), ("inclass", "primitive"), ("outclass", "point"), ("method", "first"), ("deletein", 0)):
        pro.parm(k).set(v)
    g = pro.geometry()
    P = np.array(g.pointFloatAttribValues("P")).reshape(-1, 3)
    piece = np.array(g.pointIntAttribValues("piece"))
    part = np.array(g.pointStringAttribValues("part"))
    # wall directions: horizontal normals of the wall prims (4 on a rectangle)
    dirs = []
    for pr, s in zip(sel.geometry().prims(), sel.geometry().primStringAttribValues("part")):
        if s != "wall":
            continue
        n = pr.normal()
        if abs(n[1]) > 0.05:
            continue
        v = np.array([n[0], 0.0, n[2]])
        v /= np.linalg.norm(v)
        if not any(abs(float(v @ d)) > 0.999 for d in dirs):
            dirs.append(v)
    want = set(TIMBER + SOLID + OPENING)
    frame_depth = gen.parm("frame_d").eval() + gen.parm("wall_t").eval() * 0.5
    order = np.argsort(piece, kind="stable")
    ps = piece[order]
    cuts = np.flatnonzero(np.diff(ps)) + 1
    items = []                                           # (part, dir index, offset lo, hi, hull, bbox)
    for s, e in zip(np.concatenate(([0], cuts)), np.concatenate((cuts, [len(ps)]))):
        idx = order[s:e]
        name = part[idx[0]]
        if name not in want:
            continue
        q = P[idx]
        best = None
        for k, d in enumerate(dirs):
            z = q @ d
            th = float(z.max() - z.min())
            # frame members are deeper (out of the wall) than wide, so "thinnest" would pick the wrong wall:
            # for them the depth must match frame_d + half the wall
            score = abs(th - frame_depth) if name in ("frame", "arch_frame") else th
            if th <= 0.45 and (best is None or score < best[0]):
                best = (score, k, float(z.min()), float(z.max()))
        if best is None:
            continue
        d = dirs[best[1]]
        t = np.array([d[2], 0.0, -d[0]])                  # horizontal tangent of that wall
        h = hull(np.stack([q @ t, q[:, 1]], 1))
        if len(h) < 3:
            continue
        xs, ys = [p[0] for p in h], [p[1] for p in h]
        items.append((name, best[1], best[2], best[3], h, (min(xs), min(ys), max(xs), max(ys))))
    res = {"overlap": {}, "cover": {}}
    for i in range(len(items)):
        a = items[i]
        for j in range(i + 1, len(items)):
            b = items[j]
            if a[1] != b[1] or abs(a[2] - b[2]) > 0.35:
                continue
            ta, tb = a[0] in TIMBER, b[0] in TIMBER
            if not (ta or tb):
                continue
            if a[5][2] <= b[5][0] or b[5][2] <= a[5][0] or a[5][3] <= b[5][1] or b[5][3] <= a[5][1]:
                continue
            kind = None
            if (ta and tb) or (ta and b[0] in SOLID) or (tb and a[0] in SOLID):
                if min(a[3], b[3]) - max(a[2], b[2]) > 0.002:          # they also share depth: same volume
                    kind = "overlap"
            elif (ta and b[0] in OPENING) or (tb and a[0] in OPENING):
                kind = "cover"
            if kind is None:
                continue
            cm2 = area(clip(a[4], b[4])) * 1e4
            if cm2 < MIN_CM2:
                continue
            key = " x ".join(sorted((a[0], b[0])))
            r = res[kind].setdefault(key, [0, 0.0])
            r[0] += 1
            r[1] = round(r[1] + cm2, 1)
            if os.environ.get("CHECK_TIMBER_SAMPLES") and r[0] <= 2:      # where: wall direction, outlines (u0 v0 u1 v1)
                res.setdefault("samples", []).append([key, [round(float(x), 2) for x in dirs[a[1]]],
                                                      [round(x, 2) for x in a[5]], [round(x, 2) for x in b[5]]])
    # roof: visible eave edge and verge boards of the main roof
    ev = lambda n: gen.parm(n).eval()                                   # noqa: E731
    H = ev("ground_h") + ev("floor_n") * ev("floor_h")
    tp = math.tan(math.radians(ev("roof_pitch")))
    edge = H - ev("roof_overhang") * tp - ev("roof_t") * math.sqrt(1 + tp * tp)
    w, dpt, jet = ev("width"), ev("depth"), (ev("jetty") if ev("floor_n") > 0 else 0.0)
    axis = ev("roof_axis")
    along_front = (w >= dpt) if axis == 0 else axis == 1
    nrm = np.array([0.0, 0.0, 1.0]) if along_front else np.array([1.0, 0.0, 0.0])    # eave walls face +-nrm
    half = (dpt if along_front else w) * 0.5 + jet
    eave = 0
    if ev("roof_type") != 0:
        for name, k, lo, hi, h, bb in items:
            if name != "glass" or abs(abs(float(dirs[k] @ nrm)) - 1) > 1e-3:
                continue
            if abs(abs(0.5 * (lo + hi)) - half) < 0.3 and bb[3] > edge + 0.01:
                eave += 1
    res["eave"] = eave
    res["eave_edge_m"] = round(edge, 2)
    # verge boards: no point of a board may be above the top surface of the roof slab it follows
    verge = 0
    g0 = sel.geometry()
    vp = {}
    for pr, s in zip(g0.prims(), g0.primStringAttribValues("part")):
        if s == "verge":
            for v in pr.vertices():
                p = v.point()
                vp.setdefault(p.attribValue("piece"), []).append(p.position())
    span = np.array([nrm[0], 0.0, nrm[2]])
    ridge = np.array([span[2], 0.0, -span[0]])
    rlen = (w if along_front else dpt) * 0.5 + jet
    for pts in vp.values():
        if min(abs(float(np.array(p) @ ridge)) for p in pts) < rlen - 0.05:
            continue                                  # a wing's or dormer's board, not on a main gable end
        top = max(p[1] - (H + tp * (half - abs(float(np.array(p) @ span)))) for p in pts)
        if top > 0.02:
            verge += 1
    res["verge"] = verge
    return res


def main():
    root = sys.argv[1]
    names = sys.argv[2:] or sorted(f[:-4] for f in os.listdir(os.path.join(root, "hip"))
                                   if f.endswith(".hip") and not f.startswith("_"))
    out = {}
    for n in names:
        try:
            out[n] = check(root, n)
        except Exception as e:
            import traceback
            out[n] = {"error": traceback.format_exc()[-400:]}
    print(json.dumps(out))


if __name__ == "__main__":
    main()
