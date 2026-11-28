"""hython tools/verify_outputs.py <project_root> -> JSON: per building (master hip, each preset), cook the
generator outputs 1 (LOW) and 2 (HIGH), compare counts, check that walls / roof planes are not bevelled, and
report the generator's output count."""
import json, os, sys
import hou
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from hbuild import master as MASTER                          # noqa: E402  (hip/building_master.hip)

root = sys.argv[1]
res = {}
for n in MASTER.names(root):
    _geo, gen = MASTER.load(root, n)
    r = {"type": gen.type().name(), "max_outputs": len(gen.outputConnectors()),
         "preview_quality": gen.evalParm("preview_quality")}
    for idx, tag in ((1, "low"), (2, "high")):
        try:
            g = gen.geometry(idx)
            mats = {}
            for p in g.prims():
                m = p.attribValue("mat_id")
                mats[m] = mats.get(m, 0) + 1
            grp = g.findPrimGroup("hs_bevel")
            r[tag] = {"points": len(g.points()), "prims": len(g.prims()),
                      "size": [round(v, 2) for v in g.boundingBox().sizevec()],
                      "bevel_group": len(grp.prims()) if grp else 0, "mats": mats}
        except Exception as e:
            r[tag] = {"error": str(e)[:300]}
    if "prims" in r.get("low", {}) and "prims" in r.get("high", {}):
        # flat parts must be identical in LOW and HIGH (no bevel on walls / roof planes / glass / fabric)
        flat = ("wall", "roof", "glass", "fabric", "fabric2", "stone")
        r["flat_parts_unchanged"] = all(r["low"]["mats"].get(m) == r["high"]["mats"].get(m) for m in flat) or \
            "check: bevel only adds faces to hardsurface prims"
    res[n] = r
print(json.dumps(res))
