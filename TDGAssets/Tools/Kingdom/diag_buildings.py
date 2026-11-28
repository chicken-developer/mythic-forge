"""Read-only geometry diagnostics for the hbuild buildings (never saves a hip).
  hython diag_buildings.py <Assets root> <out dir> [asset ...]
Per asset (generator output 1 = LOW): dormer primitives, points that stand above a roof surface, roof / wing-roof
points below the main ceiling inside the main body, coplanar overlapping faces of different parts."""
import json
import os
import sys
import glob
import hou
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))), "AIAssistent", "tools"))
from hbuild import master as MASTER   # noqa: E402  (<repo>/Assets/Houdini/hip/building_master.hip)

ROOFISH = ("slope", "hip", "soffit", "dormer_roof")
SKIP_ABOVE = ("slope", "hip", "soffit", "verge", "ridge_beam", "chimney", "chimney_cap", "canopy", "awning",
              "awning_under", "beam", "post", "bracket", "rail", "baluster", "balcony_deck")


def run(root, asset, out):
    _geo, gen = MASTER.load(root, asset)             # the master hip, this building chosen
    geo = gen.geometry(1)
    parts = geo.primStringAttribValues("part")
    mats = geo.primStringAttribValues("mat_id")
    rep = {"asset": asset, "prims": len(parts), "parts": {}}
    for p in parts:
        rep["parts"][p] = rep["parts"].get(p, 0) + 1
    # dormers
    dorm = []
    for pr in geo.prims():
        p = parts[pr.number()]
        if p.startswith("dormer") or (p == "gable"):
            pts = [[round(c, 3) for c in v.point().position()] for v in pr.vertices()]
            if p == "gable" and len(dorm) > 400:
                continue
            dorm.append({"part": p, "mat": mats[pr.number()], "n": [round(c, 3) for c in pr.normal()], "pts": pts})
    rep["dormer_prims"] = dorm[:400]
    # roof-only geometry
    roof = hou.Geometry()
    roof.merge(geo)
    rparts = roof.primStringAttribValues("part")
    roof.deletePrims([pr for pr in roof.prims() if rparts[pr.number()] not in ROOFISH])
    up = hou.Vector3(0, 1, 0)
    above = {}
    pos, nrm, uvw = hou.Vector3(), hou.Vector3(), hou.Vector3()
    for pr in geo.prims():
        p = parts[pr.number()]
        if p in SKIP_ABOVE or p.startswith(("tower", "pinnacle", "dormer")):
            continue
        for v in pr.vertices():
            P = v.point().position()
            if roof.intersect(P + up * 0.002, up, pos, nrm, uvw) >= 0:
                continue                                           # something of the roof is above: fine
            h = roof.intersect(P - up * 0.002, -up, pos, nrm, uvw)
            if h < 0:
                continue
            d = P[1] - pos[1]
            if d < 0.002 or d > 4.0 or nrm[1] < 0.05:
                continue
            a = above.setdefault(p, {"count": 0, "max_above": 0.0, "min_above": 9.0, "sample": None})
            a["count"] += 1
            a["max_above"] = round(max(a["max_above"], d), 3)
            if d < a["min_above"]:
                a["min_above"] = round(d, 3)
                a["sample"] = [round(c, 3) for c in P]
    rep["points_above_roof"] = above
    # roof / canopy geometry inside a room: rooms = upward floor faces (part "floor"); a point counts when it is
    # inside the floor rectangle (5 cm margin) and between that floor and the ceiling height of its storey
    H = gen.parm("ground_h").eval() + gen.parm("floor_n").eval() * gen.parm("floor_h").eval()
    gh, fh = gen.parm("ground_h").eval(), gen.parm("floor_h").eval()
    rooms = []
    for pr in geo.prims():
        if parts[pr.number()] == "floor" and pr.normal()[1] > 0.9:
            ps = [v.point().position() for v in pr.vertices()]
            y = ps[0][1]
            top = gh if y < 0.1 else y + fh
            rooms.append((min(p[0] for p in ps), max(p[0] for p in ps), min(p[2] for p in ps), max(p[2] for p in ps), y, top))
    rep["rooms"] = [[round(c, 3) for c in r] for r in rooms]
    inside = {}
    INTR = ROOFISH + ("canopy", "awning", "awning_under", "beam", "post", "bracket", "verge", "ridge_beam")
    for pr in geo.prims():
        p = parts[pr.number()]
        if p not in INTR:
            continue
        for v in pr.vertices():
            P = v.point().position()
            for (x0, x1, z0, z1, y, top) in rooms:
                if x0 + 0.05 < P[0] < x1 - 0.05 and z0 + 0.05 < P[2] < z1 - 0.05 and y + 0.05 < P[1] < top - 0.13:
                    a = inside.setdefault(p, {"count": 0, "max_below_ceiling": 0.0, "sample": None, "room": None})
                    a["count"] += 1
                    if top - P[1] > a["max_below_ceiling"]:
                        a["max_below_ceiling"] = round(top - P[1], 3)
                        a["sample"] = [round(c, 3) for c in P]
                        a["room"] = [round(c, 2) for c in (x0, x1, z0, z1, y, top)]
                    break
    rep["roof_points_inside_rooms"] = inside
    rep["H"] = H
    with open("%s/%s.json" % (out, asset), "w") as f:
        json.dump(rep, f)
    print("DIAG", asset, json.dumps({"above": above, "inside": inside}))


def main():
    root = os.path.abspath(sys.argv[1]).replace("\\", "/")
    out = os.path.abspath(sys.argv[2]).replace("\\", "/")
    os.makedirs(out, exist_ok=True)
    assets = sys.argv[3:] or MASTER.names(root)
    for a in assets:
        try:
            run(root, a, out)
        except Exception as e:
            print("DIAG_FAILED", a, repr(e))


if __name__ == "__main__":
    main()
