"""Read-only measurement of the hbuild medieval assets (hython).

  hython measure_models.py <Assets root> <out.json>

Loads the master hip with each med_* preset (never saves), takes generator output 1 (LOW) and reports the bounding box per s@part and
the box dimensions per i@piece for the structural / opening parts.
"""
import glob
import json
import os
import sys

import hou
import numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "tools"))
from hbuild import master as MASTER                          # noqa: E402  (hip/building_master.hip)

root, out_path = sys.argv[1], sys.argv[2]
res = {}
for asset in (n for n in MASTER.names(root) if n.startswith("med_")):
    geo_node, _gen = MASTER.load(root, asset)        # the master hip, this building chosen
    gen = geo_node.node("generator")
    sel = geo_node.createNode("null", "_m_low")
    sel.setInput(0, gen, 1)
    pro = geo_node.createNode("attribpromote", "_m_promote")
    pro.setInput(0, sel)
    pro.parm("inname").set("part")
    pro.parm("inclass").set("primitive")
    pro.parm("outclass").set("point")
    pro.parm("method").set("first")
    pro.parm("deletein").set(0)
    g = pro.geometry()
    P = np.array(g.pointFloatAttribValues("P")).reshape(-1, 3)
    piece = np.array(g.pointIntAttribValues("piece"))
    part = np.array(g.pointStringAttribValues("part"))
    parms = {p.name(): p.eval() for p in gen.parms() if p.parmTemplate().type() != hou.parmTemplateType.Button}
    # preset comparison
    pj = json.load(open(os.path.join(root, "presets", asset + ".json"), encoding="utf-8"))["parms"]
    stale = {}
    for k, v in pj.items():
        if isinstance(v, list):
            continue
        if k in parms and isinstance(v, (int, float)) and abs(float(parms[k]) - float(v)) > 1e-5:
            stale[k] = [parms[k], v]
        elif k in parms and isinstance(v, str) and parms[k] != v:
            stale[k] = [parms[k], v]
    parts = {}
    for name in sorted(set(part.tolist())):
        m = part == name
        q = P[m]
        parts[name] = {"n": int(m.sum()), "min": [round(float(x), 3) for x in q.min(0)],
                       "max": [round(float(x), 3) for x in q.max(0)]}
    pieces = {}
    order = np.argsort(piece, kind="stable")
    ps, pp, pn = piece[order], P[order], part[order]
    bounds = np.flatnonzero(np.diff(ps)) + 1
    starts = np.concatenate(([0], bounds))
    ends = np.concatenate((bounds, [len(ps)]))
    for s, e in zip(starts, ends):
        name = pn[s]
        q = pp[s:e]
        size = q.max(0) - q.min(0)
        pieces.setdefault(name, []).append([round(float(x), 3) for x in size] +
                                           [round(float(x), 3) for x in q.min(0)])
    summ = {}
    for name, lst in pieces.items():
        a = np.array(lst)
        # distinct (sx, sy, sz) rounded to cm with counts, largest groups first
        key = np.round(a[:, :3], 2)
        uniq, cnt = np.unique(key, axis=0, return_counts=True)
        o = np.argsort(-cnt)[:6]
        summ[name] = {"pieces": len(lst), "sizes": [[uniq[i].tolist(), int(cnt[i])] for i in o],
                      "ymin_range": [float(a[:, 4].min()), float(a[:, 4].max())]}
    bb = g.boundingBox()
    res[asset] = {"bbox_min": [round(x, 3) for x in bb.minvec()], "bbox_max": [round(x, 3) for x in bb.maxvec()],
                  "parts": parts, "pieces": summ, "stale_vs_preset": stale,
                  "errors": list(gen.errors()), "prims": len(g.prims())}
    print(asset, "ok", len(g.prims()), flush=True)

json.dump(res, open(out_path, "w", encoding="utf-8"), indent=1)
print("written", out_path)
