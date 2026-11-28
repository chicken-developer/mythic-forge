"""Building placement for the Kingdom blockout (pure Python, no Unreal import, so it can be tested outside the editor).

Frame: Unreal axes in metres (X north, Y east). A building is a rectangle `w` (along the street) x `d` (depth).
Buildings are walked along each plot ring (plot outline, then outlines inset 26 m and 52 m) and kept when the
rectangle lies inside the plot and does not touch a building placed before.
"""
import math
import random

ZONE_MESHES = {
    "commercial": ["med_food_shop", "med_general_store", "med_mixed_shop", "med_herbal_store", "med_tavern",
                   "med_merchant_house", "med_weapon_guild"],
    "residential": ["med_normal_house_b", "med_normal_house_c", "med_merchant_house", "med_artisan_house"],
    "craft": ["med_forgehouse", "med_toolmaker_workshop", "med_material_storage", "med_artisan_house",
              "med_craft_guild_hall", "med_weapon_guild"],
    "park_edge": ["med_normal_house_b", "med_normal_house_c", "med_general_store"],
}
# Plot 22 (palace): fixed landmark buildings, facade to the south (towards the stairs and the south gate).
# east_m = offset from the plot centre along the east axis, north_m along the north axis.
# Empty since 2026-11-29: game design dropped the gothic buildings of Fey (cathedral, academy, chapel), so
# the plot shows the basic-shape palace stand-in of the layout (props marked only_if_missing).
# An entry looks like {"mesh": "<building>", "east_m": 0.0, "north_m": 0.0}.
PALACE = []
ALL_MESHES = sorted({m for z in ZONE_MESHES.values() for m in z} | {p["mesh"] for p in PALACE})
MAX_COUNT = {"med_craft_guild_hall": 2, "med_weapon_guild": 2, "med_tavern": 4, "med_forgehouse": 5}
PARK_PLOTS_WITH_HOUSES = (5, 6)          # the two parks beside the north gate carry a row of houses (Map_Overview)
SETBACK = 2.0                            # metres between the plot edge and the facade
EDGE = 1.5                               # metres of plot kept free around a building (must be < SETBACK)
GAP = 2.5                                # minimum metres between two buildings


def _inside(poly, x, y):
    n = len(poly)
    c = False
    j = n - 1
    for i in range(n):
        xi, yi = poly[i]
        xj, yj = poly[j]
        if (yi > y) != (yj > y) and x < (xj - xi) * (y - yi) / (yj - yi) + xi:
            c = not c
        j = i
    return c


def _corners(cx, cy, w, d, tx, ty):
    nx, ny = -ty, tx
    return [(cx + sx * w / 2 * tx + sy * d / 2 * nx, cy + sx * w / 2 * ty + sy * d / 2 * ny)
            for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))]


def _overlap(a, b):
    """Separating-axis test for two convex quads."""
    for quad in (a, b):
        for i in range(4):
            x0, y0 = quad[i]
            x1, y1 = quad[(i + 1) % 4]
            ax, ay = y0 - y1, x1 - x0
            pa = [ax * x + ay * y for x, y in a]
            pb = [ax * x + ay * y for x, y in b]
            if max(pa) < min(pb) or max(pb) < min(pa):
                return False
    return True


def _signed_area(poly):
    return 0.5 * sum(poly[i][0] * poly[(i + 1) % len(poly)][1] - poly[(i + 1) % len(poly)][0] * poly[i][1]
                     for i in range(len(poly)))


def place_buildings(layout, sizes, seed=11):
    """layout: kingdom_layout.json dict. sizes: {mesh_key: (width_along_facade_m, depth_m)} (full bounds).
    Returns [{plot, zone, mesh, x, y, z, tx, ty, fx, fy, w, d, quad}]: (x, y) is the centre of the bounds,
    (tx, ty) the street direction of the facade and (fx, fy) the way the facade looks (out of the plot)."""
    rnd = random.Random(seed)
    out = []
    used = {}
    for pid in sorted(layout["plots"], key=int):
        plot = layout["plots"][pid]
        zone = plot["zone"]
        if zone == "park":
            if int(pid) not in PARK_PLOTS_WITH_HOUSES:
                continue
            zone = "park_edge"
        if zone not in ZONE_MESHES:
            continue
        outer = [tuple(p) for p in plot["rings"][0]["poly"]]
        placed = []
        order = [m for m in ZONE_MESHES[zone] if m in sizes]
        if not order:
            continue
        k = rnd.randrange(len(order))
        for ring in plot["rings"]:
            if zone == "park_edge" and ring["inset_m"] > 0:
                continue
            poly = [tuple(p) for p in ring["poly"]]
            if len(poly) < 3:
                continue
            ccw = _signed_area(poly) > 0
            # walk the ring; `s` is the distance already consumed on the current edge
            carry = 0.0
            for i in range(len(poly)):
                x0, y0 = poly[i]
                x1, y1 = poly[(i + 1) % len(poly)]
                L = math.hypot(x1 - x0, y1 - y0)
                if L < 1e-6:
                    continue
                tx, ty = (x1 - x0) / L, (y1 - y0) / L
                ox, oy = (ty, -tx) if ccw else (-ty, tx)          # outward normal of the ring
                s = carry
                while s < L:
                    mesh = None
                    for attempt in range(len(order)):
                        cand = order[(k + attempt) % len(order)]
                        if used.get(cand, 0) >= MAX_COUNT.get(cand, 10 ** 6):
                            continue
                        w, d = sizes[cand]
                        if s + w > L + 0.35 * w:
                            continue
                        cx = x0 + tx * (s + w / 2) - ox * (SETBACK + d / 2)
                        cy = y0 + ty * (s + w / 2) - oy * (SETBACK + d / 2)
                        quad = _corners(cx, cy, w, d, tx, ty)
                        # EDGE metres of flat plot around the building: the terrain starts to slope at the plot edge
                        if not all(_inside(outer, x, y) for x, y in _corners(cx, cy, w + 2 * EDGE, d + 2 * EDGE, tx, ty) + [(cx, cy)]):
                            continue
                        big = _corners(cx, cy, w + GAP, d + GAP, tx, ty)
                        if any(_overlap(big, q) for q in placed):
                            continue
                        mesh = cand
                        break
                    if mesh is None:
                        s += 3.0
                        continue
                    placed.append(quad)
                    used[mesh] = used.get(mesh, 0) + 1
                    out.append({"plot": int(pid), "zone": plot["zone"], "mesh": mesh, "x": round(cx, 2),
                                "y": round(cy, 2), "z": plot["z"], "tx": round(tx, 4), "ty": round(ty, 4),
                                "fx": round(ox, 4), "fy": round(oy, 4), "w": w, "d": d,
                                "quad": [[round(x, 2), round(y, 2)] for x, y in quad]})
                    k += 1
                    s += w + GAP
                carry = 0.0
    # palace plot: fixed landmark buildings
    for pid, plot in layout["plots"].items():
        if plot["zone"] != "palace":
            continue
        outer = [tuple(p) for p in plot["rings"][0]["poly"]]
        cx0, cy0 = plot["center"][0], plot["center"][1]
        for item in PALACE:
            if item["mesh"] not in sizes:
                continue
            w, d = sizes[item["mesh"]]
            cx, cy = cx0 + item["north_m"], cy0 + item["east_m"]
            quad = _corners(cx, cy, w, d, 0.0, 1.0)             # facade runs east-west, looks south (-X)
            out.append({"plot": int(pid), "zone": "palace", "mesh": item["mesh"], "x": round(cx, 2), "y": round(cy, 2),
                        "z": plot["z"], "tx": 0.0, "ty": 1.0, "fx": -1.0, "fy": 0.0, "w": w, "d": d,
                        "fits_plot": all(_inside(outer, x, y) for x, y in quad),
                        "quad": [[round(x, 2), round(y, 2)] for x, y in quad]})
    return out


def blocked(buildings, x, y, margin=1.5):
    """True when the point lies inside (or within `margin` of) a placed building."""
    for b in buildings:
        q = b["quad"]
        cx = sum(p[0] for p in q) / 4.0
        cy = sum(p[1] for p in q) / 4.0
        grown = []
        for px, py in q:
            dx, dy = px - cx, py - cy
            n = math.hypot(dx, dy) or 1.0
            grown.append((px + dx / n * margin * 1.42, py + dy / n * margin * 1.42))
        if _inside(grown, x, y):
            return True
    return False
