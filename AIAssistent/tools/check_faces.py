"""Find the geometric causes of shimmering / saw-tooth shading and shadows (hython, read-only).

  hython tools/check_faces.py <project_root> [asset ...]

On the LOW output of hip/<asset>.hip:
  zfight   two faces of different solids with DIFFERENT materials lie in the same plane, face the same way and
           overlap: the renderer cannot decide which one is in front (flicker, saw-tooth edges). Reported per
           pair of s@part with the number of face pairs and the overlapping area in cm2. Many of these are
           contact faces buried between two solids; the ones on an outer surface are the visible ones.
  same     the same for two solids of one material (doubled surface, invisible while both carry the same
           texture): number of face pairs only.
  sheets   faces that are not part of a closed solid (an edge used by one face only): flat cards. A card
           floating in front of a wall throws a hair-thin shadow that breaks up into teeth, lets light leak
           behind it, and gives a useless mesh distance field. Reported as faces per s@part.
Prints one JSON line: {asset: {"zfight": {"a x b": [pairs, cm2]}, "sheets": {part: faces}}}.
Set CHECK_FACES_SAMPLES=1 to add the centre of the first overlaps.
"""
import json
import os
import sys

import hou
import numpy as np

MIN_CM2 = 4.0


def clip(subject, clipper):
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


def area2(poly):
    return 0.5 * sum(poly[i][0] * poly[(i + 1) % len(poly)][1] - poly[(i + 1) % len(poly)][0] * poly[i][1]
                     for i in range(len(poly))) if len(poly) >= 3 else 0.0


def check(root, asset):
    hou.hipFile.load(os.path.join(root, "hip", asset + ".hip").replace("\\", "/"), suppress_save_prompt=True,
                     ignore_load_warnings=True)
    geo = hou.node("/obj/" + asset)
    if geo.node("generator").parm("gameready"):       # per-piece check: needs the unwelded output
        geo.node("generator").parm("gameready").set(0)
    sel = geo.createNode("null", "_cf_low")
    sel.setInput(0, geo.node("generator"), 1)
    g = sel.geometry()
    P = np.array(g.pointFloatAttribValues("P")).reshape(-1, 3)
    piece = g.pointIntAttribValues("piece")
    parts = g.primStringAttribValues("part")
    mats = g.primStringAttribValues("mat_id")
    faces, edges = [], {}
    for i, pr in enumerate(g.prims()):
        ids = [v.point().number() for v in pr.vertices()]
        if len(ids) < 3:
            continue
        q = P[ids]
        n = np.zeros(3)
        for k in range(len(ids)):
            a, b = q[k], q[(k + 1) % len(ids)]
            n += np.array([(a[1] - b[1]) * (a[2] + b[2]), (a[2] - b[2]) * (a[0] + b[0]), (a[0] - b[0]) * (a[1] + b[1])])
        ln = np.linalg.norm(n)
        if ln < 1e-8:
            continue
        n = -n / ln                                  # Houdini: face normal = negative right-handed normal
        for k in range(len(ids)):
            e = (min(ids[k], ids[(k + 1) % len(ids)]), max(ids[k], ids[(k + 1) % len(ids)]))
            edges.setdefault(e, []).append(len(faces))
        faces.append((ids, n, float(q[0] @ n), parts[i], piece[ids[0]], mats[i]))
    # open sheets
    sheets = {}
    openf = set()
    for e, fl in edges.items():
        if len(fl) == 1:
            openf.add(fl[0])
    for f in openf:
        sheets[faces[f][3]] = sheets.get(faces[f][3], 0) + 1
    # coplanar overlaps
    groups = {}
    for i, (ids, n, d, part, pc, mt) in enumerate(faces):
        key = (int(round(n[0] * 500)), int(round(n[1] * 500)), int(round(n[2] * 500)), int(round(d * 1000)))
        groups.setdefault(key, []).append(i)
    zf, samples, same = {}, [], 0
    for key, fl in groups.items():
        if len(fl) < 2:
            continue
        n = faces[fl[0]][1]
        ax = np.array([0.0, 1.0, 0.0]) if abs(n[1]) < 0.9 else np.array([1.0, 0.0, 0.0])
        u = np.cross(ax, n)
        u /= np.linalg.norm(u)
        v = np.cross(n, u)
        pol = []
        for f in fl:
            q = P[faces[f][0]]
            p2 = [(float(a @ u), float(a @ v)) for a in q]
            if area2(p2) < 0:
                p2.reverse()
            xs, ys = [a[0] for a in p2], [a[1] for a in p2]
            pol.append((p2, min(xs), min(ys), max(xs), max(ys)))
        for a in range(len(fl)):
            for b in range(a + 1, len(fl)):
                fa, fb = faces[fl[a]], faces[fl[b]]
                if fa[4] == fb[4]:
                    continue                          # same solid
                A, B = pol[a], pol[b]
                if A[3] <= B[1] + 1e-4 or B[3] <= A[1] + 1e-4 or A[4] <= B[2] + 1e-4 or B[4] <= A[2] + 1e-4:
                    continue
                inter = clip(A[0], B[0])
                cm2 = abs(area2(inter)) * 1e4
                if cm2 < MIN_CM2:
                    continue
                if fa[5] == fb[5]:
                    same += 1
                    continue
                k = " x ".join(sorted((fa[3], fb[3])))
                r = zf.setdefault(k, [0, 0.0])
                r[0] += 1
                r[1] = round(r[1] + cm2, 1)
                if os.environ.get("CHECK_FACES_SAMPLES") and r[0] <= 2:
                    c = np.mean([[p[0], p[1]] for p in inter], 0)
                    w = u * c[0] + v * c[1] + n * fa[2]
                    samples.append([k, [round(float(x), 2) for x in w], [round(float(x), 2) for x in n], round(cm2)])
    res = {"zfight": zf, "same": same, "sheets": sheets}
    if samples:
        res["samples"] = samples
    return res


def main():
    root = sys.argv[1]
    names = sys.argv[2:] or sorted(f[:-4] for f in os.listdir(os.path.join(root, "hip"))
                                   if f.endswith(".hip") and not f.startswith("_"))
    out = {}
    for n in names:
        try:
            out[n] = check(root, n)
        except Exception:
            import traceback
            out[n] = {"error": traceback.format_exc()[-400:]}
    print(json.dumps(out))


if __name__ == "__main__":
    main()
