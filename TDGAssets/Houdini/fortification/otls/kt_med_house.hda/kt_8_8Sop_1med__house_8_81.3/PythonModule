"""kt::med_house: the preset, the project data, and the plan."""
import json
import os

_cache = {}


def data_root(node):
    """<repo>/Assets/data, found from where this HDA is installed (<repo>/Assets/Houdini/otls)."""
    lib = node.type().definition().libraryFilePath().replace(os.sep, "/")
    if lib.endswith("/houdini.hdalibrary"):
        lib = os.path.dirname(lib)
    return os.path.normpath(os.path.join(os.path.dirname(lib), "..", "..", "data")).replace(os.sep, "/")


def _json(path):
    stamp = os.path.getmtime(path)
    hit = _cache.get(path)
    if hit is None or hit[0] != stamp:
        with open(path, encoding="utf-8") as f:
            hit = (stamp, json.load(f))
        _cache[path] = hit
    return hit[1]


def default_preset(node):
    return data_root(node) + "/presets/med_tavern.json"


def preset(node):
    """The preset file as a dictionary (data/presets/<building_id>.json: the standard, 3.5)."""
    node.evalParm("data_tick")
    path = node.evalParm("preset_file")
    if not os.path.isabs(path):
        path = os.path.join(node.evalParm("data_root"), "presets", path)
    if not os.path.exists(path):
        raise ValueError("no preset at %s" % path)
    return _json(path)


def standards(node):
    return _json(os.path.join(node.evalParm("data_root"), "standards", "standards.json"))


def manifest(node):
    return _json(os.path.join(node.evalParm("data_root"), "kit", "kit_manifest.json"))


def palette_looks(node):
    """The looks of the preset's palette, with what it inherits."""
    palettes = _json(os.path.join(node.evalParm("data_root"), "standards", "palettes.json"))
    name = palette(node)
    if name not in palettes:
        raise ValueError("palette '%s' is not in standards/palettes.json" % name)
    looks = dict(palettes.get(palettes[name].get("inherits", ""), {}))
    for mat_id, look in palettes[name].items():
        if isinstance(look, dict):
            merged = dict(looks.get(mat_id, {}))
            merged.update(look)
            looks[mat_id] = merged
    return {k: v for k, v in looks.items() if isinstance(v, dict)}


def building_id(node):
    return preset(node)["building_id"]


def seed(node):
    return int(preset(node).get("seed", 0))


def palette(node):
    return preset(node).get("palette", "town")


def kit_overrides(node):
    return " ".join("%s=%s" % (k, v) for k, v in sorted(preset(node).get("kit_overrides", {}).items()))


def suppress(node):
    return " ".join(o["eid"] for o in preset(node).get("overrides", []) if o.get("suppress"))


def reload_data(node):
    node.parm("data_tick").set(node.evalParm("data_tick") + 1)


def the_plan(node):
    """plan() of the preset, kept until a file it reads changes."""
    node.evalParm("data_tick")
    pre, std, man = preset(node), standards(node), manifest(node)
    key = ("plan", id(pre), id(std), id(man))
    if key not in _cache:
        for old in [k for k in _cache if isinstance(k, tuple) and k[0] == "plan"]:
            del _cache[old]
        _cache[key] = plan(pre, std, man)
    return _cache[key]


def emit(node, geo, stream):
    """One stream of the plan as geometry (called by the Python SOPs plan_<stream> of the archetype)."""
    import hou
    data = the_plan(node)

    def attrib(owner, name, value):
        if owner == "prim":
            return geo.addAttrib(hou.attribType.Prim, name, value, create_local_variable=False)
        return geo.addAttrib(hou.attribType.Point, name, value, create_local_variable=False)

    def polygon(points, closed=True):
        prim = geo.createPolygon(is_closed=closed)
        for p in points:
            pt = geo.createPoint()
            pt.setPosition(hou.Vector3(p))
            prim.addVertex(pt)
        return prim

    if stream == "storeys":
        for name, value in (("eid", ""), ("height", 0.0), ("mat_id", ""), ("part", "")):
            attrib("prim", name, value)
        for s in data["storeys"]:
            prim = polygon(s["outline"])
            for name in ("eid", "height", "mat_id", "part"):
                prim.setAttribValue(name, s[name])
    elif stream in ("bays", "sockets"):
        for name, value in (("N", (0.0, 0.0, 1.0)), ("orient", (0.0, 0.0, 0.0, 1.0)), ("socket", ""), ("size_class", ""), ("socket_size", (0.0, 0.0, 0.0)), ("eid", ""),
                            ("storey", ""), ("open_w", 0.0), ("open_h", 0.0), ("token", ""), ("plan_kit_id", ""), ("variant_max", 0)):
            attrib("point", name, value)
        for b in data[stream]:
            pt = geo.createPoint()
            pt.setPosition(hou.Vector3(b["P"]))
            for name in ("orient", "socket", "size_class", "socket_size", "eid"):
                pt.setAttribValue(name, b[name])
            if stream == "bays":
                for name in ("N", "storey", "open_w", "open_h", "token"):
                    pt.setAttribValue(name, b[name])
                pt.setAttribValue("plan_kit_id", b["kit_id"])
                pt.setAttribValue("variant_max", int(b.get("variant_max", 0)))
    elif stream == "cuts":
        attrib("point", "N", (0.0, 1.0, 0.0))
        attrib("point", "storey", "")
        for c in data["cuts"]:
            pt = geo.createPoint()
            pt.setPosition(hou.Vector3(c["P"]))
            pt.setAttribValue("N", c["N"])
            pt.setAttribValue("storey", c["storey"])
    elif stream == "slabs":
        for name, value in (("thickness", 0.0), ("dir", (0.0, -1.0, 0.0)), ("mat_id", ""), ("part", ""), ("eid", "")):
            attrib("prim", name, value)
        for s in data["slabs"]:
            if "strip" in s:                                   # quads that share their points: one solid
                rows = [[geo.createPoint() for _ in pair] for pair in s["strip"]]
                for pair, pts in zip(s["strip"], rows):
                    for p, pt in zip(pair, pts):
                        pt.setPosition(hou.Vector3(p))
                prims = []
                for k in range(len(rows) - 1):
                    prim = geo.createPolygon()
                    for pt in (rows[k][0], rows[k + 1][0], rows[k + 1][1], rows[k][1]):
                        prim.addVertex(pt)
                    prim.setAttribValue("mat_id", s["mats"][k])
                    prims.append(prim)
            else:
                prims = [polygon(s["points"])]
                prims[0].setAttribValue("mat_id", s["mat_id"])
            for prim in prims:
                prim.setAttribValue("thickness", float(s["thickness"]))
                prim.setAttribValue("dir", s["dir"])
                prim.setAttribValue("part", s["part"])
                prim.setAttribValue("eid", s["eid"])
    elif stream == "roofs":
        for name, value in (("eid", ""), ("roof_type", ""), ("pitch", 0.0), ("overhang", 0.0), ("ext_front", 0.0), ("ext_back", 0.0), ("thickness", 0.0),
                            ("ridge_dir", (0.0, 0.0, 0.0)), ("fall_dir", (0.0, 0.0, 0.0))):
            attrib("prim", name, value)
        for r in data["roofs"]:
            prim = polygon(r["outline"])
            for name in ("eid", "roof_type", "pitch", "overhang", "ext_front", "ext_back", "thickness", "ridge_dir", "fall_dir"):
                prim.setAttribValue(name, r[name])
    elif stream == "caps":
        for name, value in (("cap_kind", 0), ("slab", 0.0), ("height", 0.0), ("inset", 0.0), ("mat_id", ""), ("eid", ""), ("part", "")):
            attrib("prim", name, value)
        for c in data["caps"]:
            prim = polygon(c["outline"])
            for name in ("cap_kind", "slab", "height", "inset", "mat_id", "eid"):
                prim.setAttribValue(name, c[name])
    elif stream == "paths":
        attrib("point", "scale", (1.0, 1.0, 1.0))
        attrib("prim", "up", (0.0, 1.0, 0.0))
        attrib("prim", "uv_m", 1.0)
        uv = standards(node)["uv"]
        for name in ("part", "mat_id", "eid"):
            attrib("prim", name, "")
        for m in data["paths"]:
            if m["N"] is not None:                             # on a wall face: the section's Y looks out of the wall
                up, scale = m["N"], (m["width"], m["depth"], 1.0)
            elif m.get("band") or m["part"] in ("timber_plate", "plinth"):      # a band round a body: Y is up, X out of the wall
                up, scale = m["up"], (m["depth"], m["width"], 1.0)
            else:
                up, scale = m["up"], (m["width"], m["depth"], 1.0)
            prim = polygon(m["points"], closed=bool(m["closed"]))
            prim.setAttribValue("up", up)
            prim.setAttribValue("uv_m", float(uv["grain_m_per_uv"] if m["mat_id"] in ("timber", "frame", "door") else uv["tiling_m_per_uv"]))
            for v in prim.vertices():
                v.point().setAttribValue("scale", scale)
            for name in ("part", "mat_id", "eid"):
                prim.setAttribValue(name, m[name])
    else:
        raise ValueError("no stream " + stream)
    if stream == "storeys":                                    # the notes of the plan travel with the first stream
        geo.addAttrib(hou.attribType.Global, "plan_notes", "", create_local_variable=False)
        geo.setGlobalAttribValue("plan_notes", " | ".join(data["notes"]))


# ---------------------------------------------------------------------------------------------------------------------
# the plan
# ---------------------------------------------------------------------------------------------------------------------
"""kt::med_house: THE PLAN. One rule, no shape: from a preset it works out where everything of a medieval house is and
hands it to the components as plain elements:

  storeys    one closed outline per storey of the body and of each wing        -> kt::wall_storeys (walls with pockets)
  bays       one point per facade bay that carries an opening (a socket)       -> kt::wall_storeys (pockets), kt::kit_place
  cuts       the planes that divide a storey's walls round its pockets         -> kt::wall_storeys
  slabs      flat outlines with a thickness (gables, awnings, valances)        -> kt::slabs
  roofs      one outline per roof volume (gable, shed)                         -> kt::roof (then kt::ridge, kt::roof_tiles)
  paths      centre lines of swept members (timber, plinth, boards, posts,     -> kt::members
             quoins, cornice, balcony, tower bands)
  caps       one outline per tower top (pyramid, flat slab, slab with a flue)  -> kt::tower_cap
  sockets    points for the kits that are not bays (chimney, dormer, ridge boss, -> kt::kit_place
             balusters)

The parameter names and their meaning are those of the master hip's generator (AIAssistent/docs/building_generator.md).
Frame: the body is a rectangle `width` (X) by `depth` (Z) round the origin, +Y up, the front looks along +Z. Side k of a
rectangle: 0 front (+Z), 1 right (+X), 2 back (-Z), 3 left (-X); "along" a side runs +X, -Z, -X, +Z.
plan() is plain Python (no hou): tools can run it outside Houdini.
"""
import math

ALONG = ((1.0, 0.0), (0.0, -1.0), (-1.0, 0.0), (0.0, 1.0))
NORMAL = ((0.0, 1.0), (1.0, 0.0), (0.0, -1.0), (-1.0, 0.0))
TOKEN_SOCKET = {"W": "bay_window", "WA": "bay_window_arch", "D": "bay_door", "DA": "bay_door_arch", "S": "bay_shop"}
CLASSES = ("S", "M", "L")
DEFAULTS = {
    "width": 10.0, "depth": 8.0, "ground_h": 3.6, "floor_n": 2, "floor_h": 3.0, "jetty": 0.0, "ground_mat": 0,
    "bay_w": 2.2, "bay_w_side": 0.0, "ground_front": "S D S", "ground_side": "W0", "upper_front": "W", "upper_side": "W W0", "center_door": 1,
    "plinth_h": 0.5, "plinth_out": 0.08,
    "timber": 0, "timber_w": 0.18, "timber_d": 0.06, "timber_from": 0, "timber_brace": 1, "timber_rail": 1, "timber_gable": 1,
    "roof_axis": 0, "roof_pitch": 38.0, "roof_overhang": 0.4, "roof_t": 0.2, "verge_w": 0.0, "verge_t": 0.06, "ridge_boss": 0.0, "eave_beam": 0.0,
    "chimney": 1, "chimney_n": 1, "chimney_u": 0.75, "chimney_v": 0.18,
    "dormer_n": 0, "dormer_side": 0, "dormer_pos": 0.6, "dormer_off": 0.0,
    "stripe_w": 0.5, "valance_h": 0.25, "post_w": 0.18, "canopy_t": 0.08,
    "pilaster_w": 0.0, "pilaster_out": 0.08, "pilaster_mat": 0, "quoin_h": 0.0, "pilaster_floors": 0, "cornice_h": 0.0, "cornice_out": 0.3,
    "balcony": 0, "balcony_side": 0, "balcony_floor": 1, "balcony_w": 3.0, "balcony_off": 0.0, "balcony_d": 0.9, "balcony_t": 0.15, "balcony_rail_h": 1.0,
    "balcony_rail_w": 0.08, "balcony_gap": 0.18,
}
for _s in "ab":
    DEFAULTS.update({"tower_%s" % _s: 0, "tower_%s_mode" % _s: 0, "tower_%s_u" % _s: 0.0, "tower_%s_v" % _s: 0.0, "tower_%s_shape" % _s: 0, "tower_%s_sides" % _s: 8,
                     "tower_%s_w" % _s: 3.0, "tower_%s_h" % _s: 12.0, "tower_%s_levels" % _s: 3, "tower_%s_win_w" % _s: 0.3, "tower_%s_win_h" % _s: 0.5, "tower_%s_cap" % _s: 1,
                     "tower_%s_cap_h" % _s: 4.0, "tower_%s_cap_over" % _s: 0.3, "tower_%s_pinnacles" % _s: 0, "tower_%s_mat" % _s: 1, "tower_%s_flue" % _s: 0.0})
for _s in "ab":
    DEFAULTS.update({"wing_%s" % _s: 0, "wing_%s_side" % _s: 0, "wing_%s_w" % _s: 4.0, "wing_%s_d" % _s: 3.0, "wing_%s_off" % _s: 0.0, "wing_%s_floors" % _s: 1,
                     "wing_%s_ground" % _s: "W D W", "wing_%s_upper" % _s: "W", "wing_%s_roof" % _s: 0, "wing_%s_pitch" % _s: 40.0})
for _s in "abc":
    DEFAULTS.update({"canopy_%s" % _s: 0, "canopy_%s_side" % _s: 0, "canopy_%s_kind" % _s: 0, "canopy_%s_w" % _s: 3.0, "canopy_%s_off" % _s: 0.0,
                     "canopy_%s_d" % _s: 1.5, "canopy_%s_h" % _s: 3.0, "canopy_%s_drop" % _s: 0.6, "canopy_%s_posts" % _s: 0})


def quat_y(nx, nz):
    """Quaternion (x, y, z, w) that turns +Z to (nx, 0, nz) about Y."""
    a = math.atan2(nx, nz)
    return (0.0, math.sin(a * 0.5), 0.0, math.cos(a * 0.5))


class Face:
    """One wall face of a rectangle: a frame on the ground plan. p(u, v) = c + along * u + normal * v."""

    def __init__(self, cx, cz, along, normal, length):
        self.c, self.a, self.n, self.length = (cx, cz), along, normal, length

    def p(self, u, v=0.0, y=0.0):
        return (self.c[0] + self.a[0] * u + self.n[0] * v, y, self.c[1] + self.a[1] * u + self.n[1] * v)


def rect_faces(cx, cz, hx, hz):
    """The four faces of a rectangle with half sizes hx (X) and hz (Z) round (cx, cz), in side order."""
    return [Face(cx, cz + hz, ALONG[0], NORMAL[0], 2 * hx), Face(cx + hx, cz, ALONG[1], NORMAL[1], 2 * hz),
            Face(cx, cz - hz, ALONG[2], NORMAL[2], 2 * hx), Face(cx - hx, cz, ALONG[3], NORMAL[3], 2 * hz)]


def tokens_for(pattern, n, center_door):
    t = [x for x in str(pattern).split() if x] or ["W0"]
    if len(t) == n:
        return t
    doors = [x for x in t if x in ("D", "DA")]
    if center_door and len(doors) == 1 and len(t) < n:
        rest = [x for x in t if x not in ("D", "DA")] or ["W0"]
        out = [rest[i % len(rest)] for i in range(n)]
        out[n // 2] = doors[0]
        return out
    return [t[i % len(t)] for i in range(n)]


def find_kit(manifest, socket, size_class, need_w, need_h, overrides, fits=None):
    """The kit of a bay: a preset's override for the socket, else the FIRST manifest entry made for the socket and the
    class; a class too large for the bay falls back to the smaller ones. None: the bay stays a plain wall.
    fits(kit) -> bool, when given, decides the width instead of need_w (it knows the posts on each side of the bay)."""
    order = [c for c in reversed(CLASSES[:CLASSES.index(size_class) + 1])]
    for cls in order:
        for kit in manifest["kits"]:
            if kit.get("socket") != socket or cls not in kit.get("size_classes", ()):
                continue
            wide_ok = fits(kit) if fits is not None else kit["width"] <= need_w + 1e-6
            if wide_ok and kit.get("sill_m", 0.0) + kit["height"] <= need_h + 1e-6:
                named = overrides.get(socket)
                if named:
                    for other in manifest["kits"]:
                        if other["kit_id"] == named and other["width"] == kit["width"] and other["height"] == kit["height"]:
                            return other, cls
                return kit, cls
            break                                              # the first entry of the class decides; try the smaller class
    return None, None


def plan(preset, standards, manifest):
    q = dict(DEFAULTS)
    q.update(preset.get("params", {}))
    overrides = preset.get("kit_overrides", {}) or {}
    sink, proud = standards["body"]["sink_m"], standards["body"]["proud_m"]
    op = standards["openings"]
    trims, tow, bal = standards["trims"], standards["towers"], standards["balcony"]
    out = {"storeys": [], "bays": [], "cuts": [], "slabs": [], "roofs": [], "paths": [], "caps": [], "sockets": [], "notes": []}
    W, D = float(q["width"]), float(q["depth"])
    floors = 1 + int(q["floor_n"])
    heights = [float(q["ground_h"])] + [float(q["floor_h"])] * int(q["floor_n"])
    base = [sum(heights[:i]) for i in range(floors)]
    wall_top = sum(heights)
    timber = bool(q["timber"])
    tw, td = float(q["timber_w"]), float(q["timber_d"])
    t_from = int(q["timber_from"]) if timber else 99
    jetty = float(q["jetty"])
    bay_w = float(q["bay_w"])
    bay_w_side = float(q["bay_w_side"]) or bay_w
    pitch = float(q["roof_pitch"])
    tan_p = math.tan(math.radians(pitch))
    over = float(q["roof_overhang"])
    # the roof frame (1.3): rafters rest on the wall top, a thin deck on the rafters, battens on the deck, tiles on the battens
    rf = standards["roof_frame"]
    RD, RW, RS, DT = rf["rafter_d_m"], rf["rafter_w_m"], rf["rafter_spacing_m"], rf["deck_t_m"]
    BW_, BH_, PW_, PD_, BT_ = rf["batten_w_m"], rf["batten_h_m"], rf["purlin_w_m"], rf["purlin_d_m"], rf["eave_block_t_m"]
    CRW, CRD, CRS = rf["canopy_rafter_w_m"], rf["canopy_rafter_d_m"], rf["canopy_rafter_spacing_m"]
    tile_kit = next((k for k in manifest["kits"] if k.get("socket") == "roof_tile"), None)
    t_len = float(tile_kit["length"]) if tile_kit else 0.42
    t_step = t_len - rf["tile_overlap_m"]                      # the course grid of kt::roof_tiles
    cos_p = math.cos(math.radians(pitch))
    deck_rise = (RD + DT) / cos_p                              # rafter underside -> the deck's top surface, measured upright
    clear = op.get("shutter_clear_m", 0.03)
    # pilasters (stone: quoins) take the corners of the body: the bays start after them
    pil_w, pil_out, pil_floors = float(q["pilaster_w"]), float(q["pilaster_out"]), int(q["pilaster_floors"])

    def pilaster_on(i):
        return pil_w > 0 and (pil_floors <= 0 or i < pil_floors)

    # a cornice runs under the rafters, where their underside is at the cornice's outer edge
    c_h, c_out = float(q["cornice_h"]), float(q["cornice_out"])
    c_top = wall_top - c_out * tan_p + sink
    cornice_zone = (wall_top - c_top + c_h) if c_h > 0 else 0.0

    def grow(i):                                               # how far storey i stands in front of the ground storey
        return i * proud + (jetty if i >= 1 else 0.0)

    def size_class(h):
        a, b = op["class_by_storey_m"]
        return "S" if h < a else ("M" if h < b else "L")

    # ---------------------------------------------------------------- wings (needed first: they blank main bays)
    wings = []
    for s in "ab":
        if not q["wing_" + s]:
            continue
        side = int(q["wing_%s_side" % s]) % 4
        face = rect_faces(0.0, 0.0, W / 2, D / 2)[side]
        w, d, off = float(q["wing_%s_w" % s]), float(q["wing_%s_d" % s]), float(q["wing_%s_off" % s])
        w = min(w, face.length)
        off = max(-(face.length - w) / 2, min((face.length - w) / 2, off))
        wings.append({"id": "wing_" + s, "side": side, "u0": off - w / 2, "u1": off + w / 2, "d": d, "floors": max(1, min(floors, int(q["wing_%s_floors" % s]))),
                      "ground": q["wing_%s_ground" % s], "upper": q["wing_%s_upper" % s], "roof": int(q["wing_%s_roof" % s]), "pitch": float(q["wing_%s_pitch" % s])})

    # ---------------------------------------------------------------- towers: where each one stands
    towers = []
    for s in "ab":
        if not q["tower_" + s]:
            continue

        def tq(name, s=s):
            return q["tower_%s_%s" % (s, name)]

        mode, u, v = int(tq("mode")), float(tq("u")) * W, float(tq("v"))
        if mode == 2:                                          # every corner, out along the corner's diagonal
            k = v * math.sqrt(0.5)
            centres = [(sx * (W / 2 + k), sz * (D / 2 + k)) for sz in (1, -1) for sx in (-1, 1)]
        elif mode == 1 and abs(u) > 1e-6:                      # a pair, mirrored about the middle of the front
            centres = [(-abs(u), D / 2 + v), (abs(u), D / 2 + v)]
        else:
            centres = [(u, D / 2 + v)]
        for k, (cx, cz) in enumerate(centres):
            towers.append({"id": "tower_%s%d" % (s, k), "cx": cx, "cz": cz, "w": float(tq("w")), "h": float(tq("h")), "n": 4 if int(tq("shape")) == 0 else max(5, int(tq("sides"))),
                           "levels": max(1, int(tq("levels"))), "win_w": float(tq("win_w")), "cap": int(tq("cap")), "cap_h": float(tq("cap_h")), "cap_over": float(tq("cap_over")),
                           "stone": int(tq("mat")) == 1, "flue": float(tq("flue"))})
        if int(tq("pinnacles")):
            out["notes"].append("tower_%s: corner pinnacles are not built" % s)

    def in_tower(x, z, y, pad=0.1):
        for t in towers:
            if abs(x - t["cx"]) < t["w"] / 2 + pad and abs(z - t["cz"]) < t["w"] / 2 + pad and y < t["h"]:
                return True
        return False

    # ---------------------------------------------------------------- canopies: where each one hangs
    canopies = []
    for s in "abc":
        if not q["canopy_" + s]:
            continue
        side = int(q["canopy_%s_side" % s]) % 4
        w, d, off = float(q["canopy_%s_w" % s]), float(q["canopy_%s_d" % s]), float(q["canopy_%s_off" % s])
        h, drop = float(q["canopy_%s_h" % s]), float(q["canopy_%s_drop" % s])
        u0, u1, v0 = off - w / 2, off + w / 2, 0.0
        for wing in wings:                                     # a canopy hangs on the wall that stands in front of it
            cover = min(u1, wing["u1"]) - max(u0, wing["u0"])
            if wing["side"] == side and cover >= 0.5 * w and base[wing["floors"] - 1] + heights[wing["floors"] - 1] >= h - 0.01:
                u0, u1 = max(u0, wing["u0"] - 0.15), min(u1, wing["u1"] + 0.15)
                if d - wing["d"] >= 0.6:
                    d -= wing["d"]
                v0 = wing["d"]
                break
        c = {"id": "canopy_" + s, "side": side, "u0": u0, "u1": u1, "v0": v0, "d": d, "h": h, "drop": min(drop, h - 1.9),
             "kind": int(q["canopy_%s_kind" % s]), "posts": bool(q["canopy_%s_posts" % s])}
        # 1.3: a canopy or an awning rests on a ledger in front of what is on the wall (timber or plaster), never in it
        c_i = max([i for i in range(floors) if base[i] <= h - 0.01] or [0])
        c["ledger_out"] = (td if (timber and c_i >= t_from) else 0.0) + rf["ledger_out_m"]
        c["tan"] = c["drop"] / max(d, 0.1)
        c_cos = 1.0 / math.sqrt(1.0 + c["tan"] ** 2)
        c["rise"] = (CRD + DT) / c_cos if c["kind"] == 0 else 0.03
        c["ledger_top"] = h + c["rise"] + 0.06                 # over the deck (or the cloth) where it meets the ledger
        c["ledger_h"] = c["rise"] + 0.10                       # down to 4 cm under the rafters (the cloth)
        # (u0, u1, y0, y1) on the wall: what an opening's kit keeps clear of. The struts are placed after the openings,
        # where the wall is free (see the canopies below), so they are not obstacles.
        c["obstacles"] = [(u0, u1, c["ledger_top"] - c["ledger_h"], c["ledger_top"])] if c["kind"] != 2 else []
        canopies.append(c)

    def wall_obstacles(side, i):
        """What stands on the body's face `side` in front of storey i (canopy ledgers, balcony side rails): (u0, u1, y0, y1)."""
        obst = [o for c in canopies if c["side"] == side and c["v0"] == 0.0 for o in c["obstacles"]]
        if q["balcony"] and int(q["balcony_side"]) % 4 == side:
            fl = max(0, min(floors - 1, int(q["balcony_floor"])))
            fl_len = (W if side in (0, 2) else D) + 2 * grow(fl)
            b_w = min(float(q["balcony_w"]), fl_len)
            r_h, r_w = float(q["balcony_rail_h"]), float(q["balcony_rail_w"])
            off = max(-(fl_len - b_w) / 2, min((fl_len - b_w) / 2, float(q["balcony_off"])))
            u0, u1 = off - b_w / 2, off + b_w / 2
            y_deck = base[fl] + sink
            pad = 0.01 + clear
            obst.append((u0 - pad, u0 + r_w + pad, y_deck, y_deck + r_h))
            obst.append((u1 - r_w - pad, u1 + pad, y_deck, y_deck + r_h))
        return obst

    # ---------------------------------------------------------------- one host = a rectangle with storeys and faces
    def host(hid, faces_of, n_floors, patterns, plinth_open, blank, drop=0.0, margin=0.0, top_trim=0.0, obstacles=None, cover=None):
        """faces_of(i) -> list of (face name, Face) of storey i. patterns(i, name) -> token pattern. blank(face name, i,
        u0, u1) -> True when an opening there is hidden. margin: the corner zone at both ends of every face (pilasters,
        or the corner post that takes their place): the bays lie between them. top_trim: what a cornice takes of the top
        storey's wall. obstacles(face name, i) -> [(u0, u1, y0, y1)]: what hangs on the face (canopy ledgers, struts):
        an opening's kit keeps clear of it. cover(face name, u) -> the top of a wing's roof in front of the face at u
        (None: no roof there): no opening, rail or brace under it, and posts start over it."""
        doors = []                                             # (face name, u0, u1) of the ground storey: the plinth stops there
        for i in range(n_floors):
            seid = "%s/f%d" % (hid, i)
            h = heights[i]
            cls = size_class(h)
            timbered = i >= t_from
            cuts = {}
            for name, face in faces_of(i):
                front = name in ("e0", "o")
                target = bay_w if front else bay_w_side
                pattern = patterns(i, name)
                n_tok = len(str(pattern).split())
                usable = face.length - 2 * margin
                n = max(1, int(round(usable / target)))
                if front and n_tok > 1 and abs(n_tok - n) == 1 and usable / n_tok >= 1.5:
                    n = n_tok                                  # a pattern written for this wall is taken bay for bay
                bw = usable / n
                toks = tokens_for(pattern, n, bool(q["center_door"]) and i == 0)
                edges = [-usable / 2 + bw * j for j in range(n + 1)]
                stone_corner = margin > 0 and pilaster_on(i)    # pilasters stand at the ends: no timber corner post there
                cw_corner = max(tw, margin)                    # the corner post where no pilaster stands
                obst = obstacles(name, i) if obstacles else []
                for j in range(n):
                    token = toks[j]
                    uc = (edges[j] + edges[j + 1]) / 2
                    # 1.3: the free wall on each side of the bay's middle, to the nearest post (a corner post is wider and
                    # stands wholly inside the end bay) or, on a plain wall, to the bay's edge
                    if timbered:
                        lo_e = edges[j] + tw / 2 if (j > 0 or stone_corner) else max(edges[0], -face.length / 2 + cw_corner)
                        hi_e = edges[j + 1] - tw / 2 if (j < n - 1 or stone_corner) else min(edges[n], face.length / 2 - cw_corner)
                        uc = (lo_e + hi_e) / 2                 # the opening stands in the middle of the wall between the posts
                    else:
                        lo_e, hi_e = edges[j], edges[j + 1]
                    half = min(uc - lo_e, hi_e - uc)
                    kit, variant_max = None, 0
                    if token in TOKEN_SOCKET and bw >= 0.6 * target:
                        room = (h - (drop if i == n_floors - 1 else 0.0) - tw - 0.03) if timbered else (h - 0.2 - (top_trim if i == n_floors - 1 else 0.0))

                        def allowed(kit, half=half, uc=uc, i=i):
                            """How many variants of the kit fit the bay (a prefix 1..k: 1 = sill and header, 2 = with
                            shutters): each keeps clear of the posts beside it (the first may touch them), and no variant
                            may reach a ledger that hangs on the wall (the header may tuck 4 cm under it)."""
                            reach = kit.get("variant_reach_m") or [kit["width"] / 2 - 0.02]      # a door's frame may meet a post
                            y0_, y1_ = base[i] + kit.get("sill_m", 0.0) - 0.05, base[i] + kit.get("sill_m", 0.0) + kit["height"] + 0.04
                            k = 0
                            for r in reach:
                                if r + (clear if k > 0 else 0.0) > half + 1e-6:
                                    break
                                if any(o[1] > uc - r and o[0] < uc + r and o[3] > y0_ and o[2] < y1_ for o in obst):
                                    break
                                k += 1
                            return k

                        def fits(kit, half=half):
                            # a window keeps 5 cm from a post (its sill reaches further, see allowed()); a door or a shop
                            # front may stand against the posts, as a frame does (2 cm of its pocket under a post at most)
                            side_keep = (0.05 if kit.get("variant_reach_m") else -0.02) if timbered else op["side_min_m"]
                            return kit["width"] / 2 + side_keep <= half + 1e-6 and allowed(kit) > 0

                        socket = TOKEN_SOCKET[token]
                        kit, kcls = find_kit(manifest, socket, cls, 0.0, room, overrides, fits)
                        if kit is None and token == "WA":
                            socket = "bay_window"
                            kit, kcls = find_kit(manifest, socket, cls, 0.0, room, overrides, fits)
                        if kit is None:
                            out["notes"].append("%s/%s/b%d: no kit of %s fits (%.2f m free each side, %.2f m high): plain wall" % (seid, name, j, socket, half, room))
                        if kit is not None and blank(name, i, uc - kit["width"] / 2 - 0.12, uc + kit["width"] / 2 + 0.12):
                            kit = None
                        if kit is not None and cover is not None:   # a wing's roof in front of the opening
                            oy_ = base[i] + kit.get("sill_m", 0.0)
                            tops = [cover(name, u) for u in (uc - kit["width"] / 2 - 0.15, uc, uc + kit["width"] / 2 + 0.15)]
                            if any(t is not None and t > oy_ - 0.1 for t in tops):
                                out["notes"].append("%s/%s/b%d: a wing's roof stands in front of it: plain wall" % (seid, name, j))
                                kit = None
                        if kit is not None:
                            variant_max = allowed(kit)
                            if variant_max >= int(kit.get("variants", 1)):
                                variant_max = 0                # every variant fits: the hash chooses freely
                    eid = "%s/%s/b%d" % (seid, name, j)
                    if kit is not None:
                        ow, oh, oy = kit["width"], kit["height"], base[i] + kit.get("sill_m", 0.0)
                        out["bays"].append({"P": face.p(uc, 0.0, oy), "N": (face.n[0], 0.0, face.n[1]), "orient": quat_y(*face.n), "socket": socket, "size_class": kcls,
                                            "socket_size": (ow, oh, op["reveal_m"]), "eid": eid, "storey": seid, "open_w": ow, "open_h": oh, "token": token,
                                            "kit_id": kit["kit_id"], "variant_max": variant_max, "host": hid, "face": name, "u": uc,
                                            "reach": (kit.get("variant_reach_m") or [ow / 2])[max(variant_max, len(kit.get("variant_reach_m") or [0])) - 1],
                                            "y_range": (oy - 0.1, oy + oh + 0.15)})
                        for off_u in (-ow / 2, ow / 2):
                            p = face.p(uc + off_u, 0.0, base[i])
                            cuts[("v", name, round(uc + off_u, 4))] = {"P": p, "N": (face.a[0], 0.0, face.a[1]), "storey": seid}
                        for y in ((oy,) if oy > base[i] + 0.02 else ()) + (oy + oh,):
                            cuts[("h", round(y, 4))] = {"P": (0.0, y, 0.0), "N": (0.0, 1.0, 0.0), "storey": seid}
                        if i == 0 and token in ("D", "DA", "S"):
                            doors.append((name, uc - ow / 2 - 0.13, uc + ow / 2 + 0.13))
                    # timber of the bay
                    if timbered:
                        y0, y1 = base[i], base[i] + h - (drop if i == n_floors - 1 else 0.0)      # the top storey's timber ends under the roof
                        bottom_plate = i >= 1 and (i == t_from or jetty > 0)
                        lo = max(0.0, y0 + (tw if bottom_plate else 0.0) - 0.02)
                        hi = y1 - tw + 0.02

                        def post_foot(u, lo=lo):
                            """Where a post starts: over a wing's roof in front of the face (1.3), else on the plate."""
                            t = cover(name, u) if cover is not None else None
                            return max(lo, t + 0.05) if t is not None and t > lo else lo

                        for k_e in ([j] if (j > 0 or stone_corner) else []) + ([n] if (j == n - 1 and stone_corner) else []):
                            foot = post_foot(edges[k_e])       # a post on every boundary between two bays (and next to a pilaster)
                            if hi - foot >= 0.3:
                                member(out, "timber_post", "timber", [face.p(edges[k_e], 0.0, foot), face.p(edges[k_e], 0.0, hi)], face.n, tw, td,
                                       "%s/post%d" % (eid, k_e), sink)
                        left, right = edges[j] + tw / 2 - 0.02, edges[j + 1] - tw / 2 + 0.02
                        if margin > 0 and not stone_corner:    # the corner post ends where the first bay begins
                            left = edges[0] - 0.02 if j == 0 else left
                            right = edges[n] + 0.02 if j == n - 1 else right
                        if not (margin > 0) and not stone_corner:   # the corner post stands inside the end bay
                            left = -face.length / 2 + cw_corner - 0.02 if j == 0 else left
                            right = face.length / 2 - cw_corner + 0.02 if j == n - 1 else right
                        covered = cover is not None and any(post_foot(u) > lo for u in (left, (left + right) / 2, right))
                        if kit is not None and q["timber_rail"] and kit.get("sill_m", 0.0) > 0.3 and not covered:
                            ry = base[i] + kit["sill_m"] - 0.6 * tw / 2 - 0.01
                            member(out, "timber_rail", "timber", [face.p(left, 0.0, ry), face.p(right, 0.0, ry)], face.n, 0.6 * tw, td - 0.01, eid + "/rail", sink)
                        if kit is None and int(q["timber_brace"]) and bw - tw > 0.5 and not covered:
                            kind = int(q["timber_brace"])
                            a, b = (left, lo + 0.02), (right, hi - 0.02)
                            # one solid per brace: the two legs of an inverted V are ONE swept path, mitred at the apex (1.3)
                            lines = [[a, b]] if kind == 1 else ([[a, b], [(left, hi - 0.02), (right, lo + 0.02)]] if kind == 2 else
                                                                 [[a, ((left + right) / 2, hi - 0.02), (right, lo + 0.02)]])
                            for k, line in enumerate(lines):
                                pts = [face.p(u, 0.0, y) for u, y in line]
                                member(out, "timber_brace", "timber", pts, face.n, 0.7 * tw, td - 0.012 - 0.008 * k, "%s/brace%d" % (eid, k), sink)
                # corner posts of the face (the front and back faces cover the corner)
                if timbered and not stone_corner:
                    lo = max(0.0, base[i] + (tw if (i >= 1 and (i == t_from or jetty > 0)) else 0.0) - 0.02)
                    hi = base[i] + h - (drop if i == n_floors - 1 else 0.0) - tw + 0.02
                    wide = name in ("e0", "e2", "o")
                    cw = cw_corner                             # above a pilaster the corner post is as wide as it
                    for k, sgn in enumerate((-1, 1)):
                        ext = (td + 0.005) if wide else 0.0
                        u = sgn * (face.length / 2 - cw / 2 + ext / 2)
                        t = cover(name, sgn * (face.length / 2 - cw / 2)) if cover is not None else None
                        foot = max(lo, t + 0.05) if t is not None and t > lo else lo
                        if hi - foot >= 0.3:
                            member(out, "timber_post", "timber", [face.p(u, 0.0, foot), face.p(u, 0.0, hi)], face.n, cw + ext, td,
                                   "%s/%s/corner%d" % (seid, name, k), sink)
            out["cuts"] += list(cuts.values())
        return doors

    # ---------------------------------------------------------------- the main body
    def main_faces(i):
        return [("e%d" % k, f) for k, f in enumerate(rect_faces(0.0, 0.0, W / 2 + grow(i), D / 2 + grow(i)))]

    def main_pattern(i, name):
        return q[("ground_" if i == 0 else "upper_") + ("front" if name == "e0" else "side")]

    def main_blank(name, i, u0, u1):
        side = int(name[1:])
        for wing in wings:
            if wing["side"] == side and i < wing["floors"] and u1 > wing["u0"] - 0.12 and u0 < wing["u1"] + 0.12:
                return True
        face = main_faces(i)[side][1]
        for u in (u0, u1):                                     # a tower stands in front of it
            p = face.p(u)
            if in_tower(p[0], p[2], base[i] + 0.5):
                return True
        return False

    for i in range(floors):
        g = grow(i)
        y0 = base[i] - (sink if i else 0.0)
        hx, hz = W / 2 + g, D / 2 + g
        out["storeys"].append({"eid": "main/f%d" % i, "outline": [(-hx, y0, hz), (hx, y0, hz), (hx, y0, -hz), (-hx, y0, -hz)], "height": base[i] + heights[i] - y0,
                               "mat_id": "stone" if (i == 0 and int(q["ground_mat"]) == 1) else "wall", "part": "wall"})
    # a member on the wall stands td in front of it, where the roof's surface is already lower: the timber of the top
    # storey ends that much under the wall top (the old generator pulled such points under the roof afterwards)
    main_drop = (td + 0.01) * tan_p + 0.02 if timber else 0.0

    def wing_cover(name, u):
        """The top of a wing's roof (its tiles) where it meets the body's face `name` at u along that face; None where no
        wing roof stands in front of it (1.3: timber and openings of the body keep clear of it)."""
        side, best = int(name[1:]), None
        for w in wings:
            if w["side"] != side:
                continue
            n_fl = w["floors"]
            w_top_, g_ = base[n_fl - 1] + heights[n_fl - 1], (n_fl - 1) * proud
            w_tan_ = math.tan(math.radians(w["pitch"]))
            top_ = (RD + DT) * math.sqrt(1.0 + w_tan_ * w_tan_) + 0.12        # the deck and the tiles over the rafters
            if w["roof"] == 1:                                 # a lean-to: highest where it meets the body
                y = w_top_ + top_ if w["u0"] - g_ - over <= u <= w["u1"] + g_ + over else None
            else:
                uc_, hw_ = (w["u0"] + w["u1"]) / 2, (w["u1"] - w["u0"]) / 2 + g_
                y = w_top_ + (hw_ - abs(u - uc_)) * w_tan_ + top_ if abs(u - uc_) <= hw_ + over else None
            if y is not None and (best is None or y > best):
                best = y
        return best

    main_doors = host("main", main_faces, floors, main_pattern, None, main_blank, main_drop, margin=pil_w, top_trim=cornice_zone,
                      obstacles=lambda name, i: wall_obstacles(int(name[1:]), i), cover=wing_cover)

    # ---------------------------------------------------------------- timber plates of the body (rings), plinth
    def ring(hx, hz, y, v):
        f = rect_faces(0.0, 0.0, hx, hz)
        return [f[0].p(-f[0].length / 2 - v, v, y), f[0].p(f[0].length / 2 + v, v, y), f[2].p(-f[2].length / 2 - v, v, y), f[2].p(f[2].length / 2 + v, v, y)]

    def plates(hid, faces_of, n_floors, closed=True, drop=0.0):
        for i in range(n_floors):
            if i < t_from:
                continue
            fs = [f for _n, f in faces_of(i)]
            v = (td + 0.008 - sink) / 2
            rows = [("top", base[i] + heights[i] - (drop if i == n_floors - 1 else 0.0) - tw / 2)]
            if i >= 1 and (i == t_from or jetty > 0):
                rows.append(("foot", base[i] + tw / 2))
            for name, y in rows:
                if closed:
                    pts = [fs[0].p(-fs[0].length / 2 - v, v, y), fs[0].p(fs[0].length / 2 + v, v, y), fs[2].p(-fs[2].length / 2 - v, v, y), fs[2].p(fs[2].length / 2 + v, v, y)]
                else:                                          # a wing: side, outer face, side
                    s0, o, s1 = fs
                    pts = [s0.p(-s0.length / 2, v, y), o.p(-o.length / 2 - v, v, y), o.p(o.length / 2 + v, v, y), s1.p(s1.length / 2, v, y)]
                out["paths"].append({"points": pts, "closed": closed, "N": None, "width": tw, "depth": td + 0.008 + sink, "part": "timber_plate", "mat_id": "timber",
                                     "eid": "%s/f%d/plate_%s" % (hid, i, name), "up": (0.0, 1.0, 0.0), "bevel": 1})

    if timber:
        plates("main", main_faces, floors, drop=main_drop)

    # pilasters stand on the plinth, which is always a little prouder than they are
    plinth_out = max(float(q["plinth_out"]), pil_out + trims["plinth_over_pilaster_m"]) if pil_w > 0 else float(q["plinth_out"])

    def plinth(hid, faces, doors, closed):
        """A band round the foot, cut where a door or a shop front stands. faces: (name, Face) in walking order."""
        ph, po = float(q["plinth_h"]), plinth_out
        if ph <= 0:
            return
        v = (po - sink) / 2
        runs, cur = [], []
        for name, face in faces:
            gaps = sorted((a, b) for n_, a, b in doors if n_ == name)
            u = -face.length / 2 - (v if closed or name in ("o", "s1") else 0.0)      # a corner is ONE point of the walk
            end = face.length / 2 + (v if closed or name in ("o", "s0") else 0.0)
            cur.append(face.p(u, v, ph / 2))
            for a, b in gaps:
                cur.append(face.p(a, v, ph / 2))
                runs.append(cur)
                cur = [face.p(b, v, ph / 2)]
            cur.append(face.p(end, v, ph / 2))
            if closed or name == "o":                           # the corner point is shared with the next face: drop the double
                pass
        runs.append(cur)
        whole = closed and len(runs) == 1
        if closed and len(runs) > 1:                           # the walk ends where it began: join the last run to the first
            runs[0] = runs[-1] + runs[0]
            runs.pop()
        for k, pts in enumerate(runs):
            clean = [pts[0]]
            for p in pts[1:]:
                if max(abs(p[0] - clean[-1][0]), abs(p[2] - clean[-1][2])) > 1e-4:
                    clean.append(p)
            if whole and max(abs(clean[0][0] - clean[-1][0]), abs(clean[0][2] - clean[-1][2])) < 1e-4:
                clean.pop()
            if len(clean) >= 2:
                out["paths"].append({"points": clean, "closed": whole, "N": None, "width": ph, "depth": po + sink, "part": "plinth", "mat_id": "stone",
                                     "eid": "%s/plinth%d" % (hid, k), "up": (0.0, 1.0, 0.0), "bevel": 1})

    plinth("main", main_faces(0), main_doors, True)

    # ---------------------------------------------------------------- the roof frame (1.3), shared by every roof
    def frame_path(points, part, width, depth, eid, up=(0.0, 1.0, 0.0), N=None, mat_id="timber"):
        out["paths"].append({"points": [tuple(p) for p in points], "closed": False, "N": N, "width": width, "depth": depth, "part": part,
                             "mat_id": mat_id, "eid": eid, "up": tuple(up) if up is not None else None, "bevel": 1})

    def spread(ends, spacing):
        """Positions from ends[0] to ends[-1] through every one of `ends`, no more than `spacing` apart."""
        ends = sorted(ends)
        pos = []
        for a0, a1 in zip(ends[:-1], ends[1:]):
            n = max(1, int(math.ceil((a1 - a0) / spacing - 1e-6)))
            pos += [a0 + (a1 - a0) * k / n for k in range(n)]
        return pos + [ends[-1]]

    def vsub(p, q_):
        return (p[0] - q_[0], p[1] - q_[1], p[2] - q_[2])

    def vdot(p, q_):
        return p[0] * q_[0] + p[1] * q_[1] + p[2] * q_[2]

    def vnorm(p):
        ln = math.sqrt(vdot(p, p)) or 1.0
        return (p[0] / ln, p[1] / ln, p[2] / ln)

    def battens(vid, P, deck_top, x_eave, x_ridge, l0, l1):
        """One batten under the head of every tile course of one slope. P(al, x, y) -> world point, x across the slope
        (x_eave at its low edge, x_ridge at its high one), deck_top(x) the deck's top surface. The courses are the grid of
        kt::roof_tiles: rows t_step apart along the slope, counted from the world origin, a tile's middle on a row."""
        lo, hi = P(0.0, x_eave, deck_top(x_eave)), P(0.0, x_ridge, deck_top(x_ridge))
        s_w = vnorm(vsub(hi, lo))                              # up the slope
        a_w = vnorm(vsub(P(1.0, x_eave, 0.0), P(0.0, x_eave, 0.0)))
        n_w = (a_w[1] * s_w[2] - a_w[2] * s_w[1], a_w[2] * s_w[0] - a_w[0] * s_w[2], a_w[0] * s_w[1] - a_w[1] * s_w[0])
        if n_w[1] < 0:
            n_w = (-n_w[0], -n_w[1], -n_w[2])
        f_lo, f_hi = vdot(lo, s_w), vdot(hi, s_w)
        if abs(f_hi - f_lo) < 1e-6:
            return
        k0, k1 = int(math.floor((f_lo - t_len) / t_step)), int(math.ceil(f_hi / t_step))
        count = 0
        for k in range(k0, k1 + 1):
            f = k * t_step + t_len / 2 - BW_ / 2 - 0.01         # under the head of the tiles of row k
            t = (f - f_lo) / (f_hi - f_lo)
            if t < 0.02 or t > 0.98:
                continue
            x = x_eave + (x_ridge - x_eave) * t
            pts = []
            for al in (l0, l1):
                p = P(al, x, deck_top(x))
                pts.append((p[0] + n_w[0] * BH_ / 2, p[1] + n_w[1] * BH_ / 2, p[2] + n_w[2] * BH_ / 2))
            frame_path(pts, "batten", BW_, BH_, "%s/batten%d" % (vid, count), up=n_w)
            count += 1

    # ---------------------------------------------------------------- the main roof
    axis = int(q["roof_axis"]) or (1 if W >= D else 2)
    ridge = (1.0, 0.0) if axis == 1 else (0.0, 1.0)
    gt = grow(floors - 1)
    hx, hz = W / 2 + gt, D / 2 + gt
    half_span, half_len = (hz, hx) if axis == 1 else (hx, hz)
    ridge_y = wall_top + half_span * tan_p                     # the rafters' underside at the ridge
    # the deck (kt::roof's slab) lies on the rafters, whose underside rests on the wall top: nothing of the roof hangs in
    # front of a wall (1.2 put the slab's TOP on the wall top, so its 0.23 m hung in front of the eave walls)
    out["roofs"].append({"eid": "roof1", "outline": [(-hx, wall_top + deck_rise, hz), (hx, wall_top + deck_rise, hz), (hx, wall_top + deck_rise, -hz),
                                                     (-hx, wall_top + deck_rise, -hz)], "roof_type": "gable", "pitch": pitch,
                         "overhang": over, "ext_front": over, "ext_back": over, "thickness": DT, "ridge_dir": (ridge[0], 0.0, ridge[1]), "fall_dir": (0.0, 0.0, 0.0)})

    def under_main(a):                                         # the rafters' underside, a = distance from the ridge line
        return ridge_y - abs(a) * tan_p

    def roof_y(a):                                             # the deck's top surface (the battens and tiles lie on it)
        return under_main(a) + deck_rise

    def on_roof(along, across, y):                             # a point given along the ridge and across it
        return (along, y, across) if axis == 1 else (across, y, along)

    # gables: the wall under the roof at both ends of the ridge, one solid through the attic, up into the rafters
    gm = "wall"
    ga, gl = half_span - 0.02, half_len + proud
    gable = [(-ga, wall_top - 0.10), (ga, wall_top - 0.10), (ga, under_main(ga) + sink), (0.0, ridge_y + sink), (-ga, under_main(ga) + sink)]
    out["slabs"].append({"points": [on_roof(gl, a, y) for a, y in gable], "thickness": 2 * gl, "part": "gable", "mat_id": gm, "eid": "main/gable",
                         "dir": (-ridge[0], 0.0, -ridge[1])})

    # rafters: a gable rafter on each gable face (in the layer of the wall's timber), a fly rafter under each end of the
    # deck, the others between them no more than rafter_spacing_m apart; a rafter is ONE path eave - ridge - eave
    al_end = half_len + over
    gable_timber = timber and floors - 1 >= t_from
    g_w = (td + sink) if gable_timber else RW                  # the gable rafter: as deep as the wall's timber
    g_c = gl + (td - sink) / 2 if gable_timber else gl + RW / 2 - sink
    ends = [-g_c, g_c]
    if al_end - RW / 2 - 0.005 > g_c + g_w / 2 + RW / 2:
        ends += [-(al_end - RW / 2 - 0.005), al_end - RW / 2 - 0.005]
    wing_runs = {}                                             # eave side -> (al0, al1) of wings as tall as the body
    for s2 in (-1, 1):
        side = (0 if s2 > 0 else 2) if axis == 1 else (1 if s2 > 0 else 3)
        flip = -1.0 if side in (1, 2) else 1.0
        wing_runs[s2] = [tuple(sorted((flip * (w["u0"] - over - 0.1), flip * (w["u1"] + over + 0.1)))) for w in wings
                         if w["side"] == side and w["roof"] != 1 and abs(base[w["floors"] - 1] + heights[w["floors"] - 1] - wall_top) < 0.05]
    half_t = RD / (2 * cos_p)                                  # the rafter's middle over its underside, upright
    for k, al in enumerate(spread(ends, RS)):
        w_ = g_w if abs(abs(al) - g_c) < 1e-6 else RW
        al_ = al
        tails = []
        for s2 in (-1, 1):                                     # a rafter ends at the wall where a wing's roof covers the eave
            hidden = any(r0 <= al <= r1 for r0, r1 in wing_runs[s2])
            tails.append(0.0 if hidden else over)
        pts = [on_roof(al_, -(half_span + tails[0]), under_main(half_span + tails[0]) + half_t), on_roof(al_, 0.0, ridge_y + half_t),
               on_roof(al_, half_span + tails[1], under_main(half_span + tails[1]) + half_t)]
        frame_path(pts, "rafter", w_, RD, "roof1/rafter%d" % k)
    # purlins: the ridge beam and one half way down each slope, from fly rafter to fly rafter (their ends show at the gables)
    for k, a in enumerate((0.0, -half_span / 2, half_span / 2)):
        y = under_main(a) + 0.02 - PD_ / 2
        frame_path([on_roof(-(al_end - 0.02), a, y), on_roof(al_end - 0.02, a, y)], "purlin", PW_, PD_, "roof1/purlin%d" % k)
    # the eave walls are closed between the rafters by a board from the wall top up to the deck
    for k, s2 in enumerate((-1, 1)):
        a = s2 * (half_span - BT_ / 2)
        y0_, y1_ = wall_top - 0.03, wall_top + RD / cos_p + 0.01
        frame_path([on_roof(-half_len, a, (y0_ + y1_) / 2), on_roof(half_len, a, (y0_ + y1_) / 2)], "eave_block", BT_, y1_ - y0_, "roof1/eave_block%d" % k)
    for k, s2 in enumerate((-1, 1)):
        battens("roof1/slope_%s" % "ab"[k], lambda al, x, y, s2=s2: on_roof(al, s2 * x, y), lambda x: roof_y(x), half_span + over, 0.0,
                -(al_end - 0.01), al_end - 0.01)
    if q["eave_beam"]:
        out["notes"].append("eave_beam: not built since 1.3 (the rafters' tails carry the eave)")

    # the gable's timber: king post from the top plate up under the ridge beam, a collar the purlins rest on
    if gable_timber and q["timber_gable"]:
        for k, sgn in enumerate((-1, 1)):
            n = (sgn * ridge[0], 0.0, sgn * ridge[1])
            g_face = sgn * gl
            king_hi = ridge_y + 0.02 - PD_ + 0.02              # 2 cm into the ridge beam
            king = [on_roof(g_face, 0.0, wall_top - main_drop - 0.02), on_roof(g_face, 0.0, king_hi)]
            member(out, "timber_gable", "timber", king, (n[0], n[2]), tw, td, "main/gable%d/king" % k, sink)
            ch_ = 0.7 * tw
            c_top_ = under_main(half_span / 2) + 0.02 - PD_ + 0.02   # the purlins sit 2 cm into the collar
            ca = half_span - (c_top_ - 0.03 - wall_top) / tan_p      # its ends run 3 cm into the gable rafters
            if ca > half_span / 2 + PW_:
                collar = [on_roof(g_face, -ca, c_top_ - ch_ / 2), on_roof(g_face, ca, c_top_ - ch_ / 2)]
                member(out, "timber_gable", "timber", collar, (n[0], n[2]), ch_, td - 0.012, "main/gable%d/collar" % k, sink)
    # verge boards: in front of the deck's ends, ONE board per gable bent at the ridge, standing a little over the tiles
    vw, vt = float(q["verge_w"]), float(q["verge_t"])
    if vw > 0:
        def verge_y(a):
            return roof_y(a) + 0.10 - (vw / 2) / cos_p

        for k, sgn in enumerate((-1, 1)):
            al = sgn * (al_end + vt / 2 + 0.003)
            n = (sgn * ridge[0], sgn * ridge[1])
            a_out = half_span + over
            pts = [on_roof(al, -a_out, verge_y(a_out)), on_roof(al, 0.0, verge_y(0.0)), on_roof(al, a_out, verge_y(a_out))]
            member(out, "verge", "timber", pts, n, vw, vt, "roof1/verge%d" % k, 0.0, depth_all=vt)
            if float(q["ridge_boss"]) > 0:
                bp = on_roof(sgn * (al_end + vt + 0.03), 0.0, verge_y(0.0) - 0.2)
                out["sockets"].append({"P": bp, "orient": quat_y(*n), "socket": "ridge_boss", "size_class": "M", "socket_size": (0.46, 0.46, 0.3), "eid": "roof1/boss%d" % k})

    # ---------------------------------------------------------------- cornice, pilasters / quoins of the body
    def band(points, y_mid, height, depth, part, mat_id, eid):
        """A ring round a body: its section stands `depth` deep (out of the wall) and `height` high."""
        out["paths"].append({"points": points, "closed": True, "N": None, "width": height, "depth": depth, "part": part, "mat_id": mat_id, "eid": eid,
                             "up": (0.0, 1.0, 0.0), "bevel": 1, "band": True})

    if c_h > 0:                                                # a bed and a crown, the crown twice as far out
        bed_h = c_h * trims["cornice_bed_share"]
        for name, y0, y1, c_o in (("bed", c_top - c_h, c_top - c_h + bed_h, c_out * trims["cornice_bed_out_share"]), ("crown", c_top - c_h + bed_h - 0.01, c_top, c_out)):
            band(ring(hx, hz, (y0 + y1) / 2, (c_o - sink) / 2), (y0 + y1) / 2, y1 - y0, c_o + sink, "cornice", "trim", "main/cornice_" + name)

    def wing_at(side, x, z, i):
        """True when a wing covers the point (x, z) of the body's side `side` on storey i."""
        f = rect_faces(0.0, 0.0, W / 2, D / 2)[side]
        u = (x - f.c[0]) * f.a[0] + (z - f.c[1]) * f.a[1]
        return any(w["side"] == side and i < w["floors"] and w["u0"] - 0.05 < u < w["u1"] + 0.05 for w in wings)

    if pil_w > 0:
        stone = int(q["pilaster_mat"]) == 1
        q_h, joint, short = float(q["quoin_h"]), trims["quoin_joint_m"], trims["quoin_short_share"]
        for i in range(floors):
            if not pilaster_on(i):
                continue
            g = grow(i)
            foot_plate = i >= 1 and i >= t_from and (i == t_from or jetty > 0)
            y_lo = (float(q["plinth_h"]) if i == 0 else base[i] + (tw if foot_plate else 0.0)) - 0.02
            if i >= t_from:                                    # up into the top plate of its timbered storey
                y_hi = base[i] + heights[i] - (main_drop if i == floors - 1 else 0.0) - tw + 0.02
            elif i == floors - 1:                              # under the roof slab, or into the cornice
                y_hi = (c_top - c_h + 0.02) if c_h > 0 else wall_top - pil_out * tan_p + sink
            elif i + 1 >= t_from:                              # up into the foot plate of the timbered storey above
                y_hi = base[i + 1] + 0.02
            else:
                y_hi = base[i + 1] - (joint if pilaster_on(i + 1) else 0.0)
            blocks = max(1, int(round((y_hi - y_lo) / q_h))) if (stone and q_h > 0) else 1
            step = (y_hi - y_lo) / blocks
            for ci, (sx, sz) in enumerate(((-1, 1), (1, 1), (1, -1), (-1, -1))):
                cx, cz = sx * (W / 2 + g), sz * (D / 2 + g)
                if in_tower(cx, cz, y_lo + 0.1, pad=0.0) or wing_at(0 if sz > 0 else 2, cx, cz, i) or wing_at(1 if sx > 0 else 3, cx, cz, i):
                    continue
                for k in range(blocks):
                    # a quoin block: long on one wall and short on the other, the other way round on the next course
                    lx, lz = (pil_w, pil_w) if blocks == 1 else ((pil_w, pil_w * short) if (k + ci) % 2 == 0 else (pil_w * short, pil_w))
                    y0 = y_lo + k * step
                    y1 = y0 + step - (joint if k < blocks - 1 else 0.0)
                    px, pz = cx + sx * (pil_out - lx) / 2, cz + sz * (pil_out - lz) / 2
                    out["paths"].append({"points": [(px, y0, pz), (px, y1, pz)], "closed": False, "N": (1.0, 0.0, 0.0), "width": lz + pil_out, "depth": lx + pil_out,
                                         "part": "quoin" if blocks > 1 else "pilaster", "mat_id": "stone" if stone else "trim", "eid": "main/f%d/quoin%d_%d" % (i, ci, k),
                                         "up": None, "bevel": 1})

    # ---------------------------------------------------------------- wings
    for wing in wings:
        mface = rect_faces(0.0, 0.0, W / 2, D / 2)[wing["side"]]
        uc, wl = (wing["u0"] + wing["u1"]) / 2, wing["u1"] - wing["u0"]
        n_fl = wing["floors"]
        w_top = base[n_fl - 1] + heights[n_fl - 1]
        wing["top"] = w_top
        shed = wing["roof"] == 1
        if wing["roof"] not in (0, 1):
            out["notes"].append("%s: roof type %d is built as a cross gable" % (wing["id"], wing["roof"]))
        w_tan = math.tan(math.radians(wing["pitch"]))
        fall = wing["d"] * w_tan if shed else 0.0
        eave_y = w_top - fall

        def wing_faces(i, wing=wing, mface=mface, uc=uc, wl=wl):
            g = i * proud
            o = Face(mface.c[0] + mface.a[0] * uc + mface.n[0] * (wing["d"] + g), mface.c[1] + mface.a[1] * uc + mface.n[1] * (wing["d"] + g), mface.a, mface.n, wl + 2 * g)
            s0 = Face(mface.c[0] + mface.a[0] * (wing["u0"] - g) + mface.n[0] * (wing["d"] + g) / 2, mface.c[1] + mface.a[1] * (wing["u0"] - g) + mface.n[1] * (wing["d"] + g) / 2,
                      mface.n, (-mface.a[0], -mface.a[1]), wing["d"] + g)
            s1 = Face(mface.c[0] + mface.a[0] * (wing["u1"] + g) + mface.n[0] * (wing["d"] + g) / 2, mface.c[1] + mface.a[1] * (wing["u1"] + g) + mface.n[1] * (wing["d"] + g) / 2,
                      (-mface.n[0], -mface.n[1]), mface.a, wing["d"] + g)
            return [("s0", s0), ("o", o), ("s1", s1)]

        def wing_pattern(i, name, wing=wing):
            if name == "o":
                return wing["ground"] if i == 0 else wing["upper"]
            return q["ground_side"] if i == 0 else q["upper_side"]

        for i in range(n_fl):
            g = i * proud
            y0 = base[i] - (sink if i else 0.0)
            top = base[i] + heights[i]
            if shed and i == n_fl - 1:
                top = eave_y - 0.02                             # the walls end under the low edge of the lean-to
            pts = [mface.p(wing["u0"] - g, -sink, y0), mface.p(wing["u1"] + g, -sink, y0), mface.p(wing["u1"] + g, wing["d"] + g, y0), mface.p(wing["u0"] - g, wing["d"] + g, y0)]
            out["storeys"].append({"eid": "%s/f%d" % (wing["id"], i), "outline": pts, "height": top - y0, "mat_id": "stone" if (i == 0 and int(q["ground_mat"]) == 1) else "wall",
                                   "part": "wall"})
        wing_drop = ((w_top - eave_y) + 0.04 if shed else (td + 0.01) * w_tan + 0.02) if timber else 0.0
        wing_doors = host(wing["id"], wing_faces, n_fl, wing_pattern, None, lambda name, i, u0, u1: False, wing_drop)
        if timber:
            plates(wing["id"], wing_faces, n_fl, closed=False, drop=wing_drop)
        plinth(wing["id"], wing_faces(0), wing_doors, False)
        g = (n_fl - 1) * proud
        w_cos = 1.0 / math.sqrt(1.0 + w_tan * w_tan)
        w_rise = (RD + DT) / w_cos                             # rafter underside -> deck top, upright
        w_half_t = RD / (2 * w_cos)
        corners = [mface.p(wing["u1"] + g, 0.0, w_top + w_rise), mface.p(wing["u0"] - g, 0.0, w_top + w_rise), mface.p(wing["u0"] - g, wing["d"] + g, w_top + w_rise),
                   mface.p(wing["u1"] + g, wing["d"] + g, w_top + w_rise)]
        nrm = (mface.n[0], 0.0, mface.n[1])
        w_timber = timber and n_fl - 1 >= t_from
        if shed:
            out["roofs"].append({"eid": wing["id"], "outline": corners, "roof_type": "shed", "pitch": wing["pitch"], "overhang": over, "ext_front": over, "ext_back": over,
                                 "thickness": DT, "ridge_dir": (0.0, 0.0, 0.0), "fall_dir": nrm})

            def under_s(v, w_top=w_top, w_tan=w_tan):          # the rafters' underside, v out from the body's wall
                return w_top - v * w_tan

            # the wedge under the lean-to: one solid across the wing, up into the rafters
            prof = [(-sink, eave_y - 0.12), (wing["d"] + g - 0.02, eave_y - 0.12), (wing["d"] + g - 0.02, under_s(wing["d"] + g - 0.02) + sink),
                    (-sink, under_s(-sink) + sink)]
            out["slabs"].append({"points": [mface.p(wing["u1"] + g + proud, v, y) for v, y in prof], "thickness": wl + 2 * g + 2 * proud, "part": "gable", "mat_id": "wall",
                                 "eid": wing["id"] + "/wedge", "dir": (-mface.a[0], 0.0, -mface.a[1])})
            v_end = wing["d"] + g + over
            s_lo, s_hi = wing["u0"] - g, wing["u1"] + g
            ends = [s_lo - (RW / 2 - sink), s_hi + (RW / 2 - sink)]
            if over > RW * 1.5:
                ends += [s_lo - over + RW / 2 + 0.005, s_hi + over - RW / 2 - 0.005]
            for k, u in enumerate(spread(ends, RS)):
                frame_path([mface.p(u, -sink, under_s(-sink) + w_half_t), mface.p(u, v_end, under_s(v_end) + w_half_t)], "rafter", RW, RD,
                           "%s/rafter%d" % (wing["id"], k))
            y0_, y1_ = eave_y - 0.05, under_s(wing["d"] + g) + RD / w_cos + 0.01
            frame_path([mface.p(s_lo, wing["d"] + g - BT_ / 2, (y0_ + y1_) / 2), mface.p(s_hi, wing["d"] + g - BT_ / 2, (y0_ + y1_) / 2)], "eave_block", BT_, y1_ - y0_,
                       wing["id"] + "/eave_block")
            battens(wing["id"] + "/slope", lambda al, x, y, mface=mface: mface.p(al, x, y), lambda x, under_s=under_s, w_rise=w_rise: under_s(x) + w_rise,
                    v_end, 0.0, s_lo - over + 0.01, s_hi + over - 0.01)
        else:
            rise = (wl / 2 + g) * w_tan
            w_ridge = w_top + rise                             # the rafters' underside at the wing's ridge
            hs_w = wl / 2 + g
            eave_side = abs(mface.n[0] * ridge[0] + mface.n[1] * ridge[1]) < 0.5       # the wing stands on an eave wall of the main roof
            back = 0.0
            if eave_side and abs(w_top - wall_top) < 0.05:
                back = min(half_span, rise / tan_p + 0.1)
            out["roofs"].append({"eid": wing["id"], "outline": corners, "roof_type": "gable", "pitch": wing["pitch"], "overhang": over, "ext_front": over, "ext_back": back,
                                 "thickness": DT, "ridge_dir": nrm, "fall_dir": (0.0, 0.0, 0.0)})

            def under_w(x, w_ridge=w_ridge, w_tan=w_tan):     # x = across the wing's ridge
                return w_ridge - abs(x) * w_tan

            def on_wing(al, x, y, mface=mface, uc=uc):        # al along the wing's ridge (out of the body), x across it
                return mface.p(uc + x, al, y)

            hw_ = hs_w - 0.02
            prof = [(-hw_, w_top - 0.10), (hw_, w_top - 0.10), (hw_, under_w(hw_) + sink), (0.0, w_ridge + sink), (-hw_, under_w(hw_) + sink)]
            deep = wing["d"] + g + proud + (back if back else sink)
            out["slabs"].append({"points": [mface.p(uc + a, wing["d"] + g + proud, y) for a, y in prof], "thickness": deep, "part": "gable", "mat_id": "wall",
                                 "eid": wing["id"] + "/gable", "dir": (-mface.n[0], 0.0, -mface.n[1])})
            g_face = wing["d"] + g + proud
            v_end = wing["d"] + g + over
            g_w = (td + sink) if w_timber else RW
            g_c = g_face + (td - sink) / 2 if w_timber else g_face + RW / 2 - sink
            ends = [RW / 2 + 0.01, g_c]
            if v_end - RW / 2 - 0.005 > g_c + g_w / 2 + RW / 2:
                ends.append(v_end - RW / 2 - 0.005)
            for k, al in enumerate(spread(ends, RS)):
                w_ = g_w if abs(al - g_c) < 1e-6 else RW
                pts = [on_wing(al, -(hs_w + over), under_w(hs_w + over) + w_half_t), on_wing(al, 0.0, w_ridge + w_half_t),
                       on_wing(al, hs_w + over, under_w(hs_w + over) + w_half_t)]
                frame_path(pts, "rafter", w_, RD, "%s/rafter%d" % (wing["id"], k))
            for k, x in enumerate((0.0, -hs_w / 2, hs_w / 2)):
                y = under_w(x) + 0.02 - PD_ / 2
                frame_path([on_wing(-0.05, x, y), on_wing(v_end - 0.02, x, y)], "purlin", PW_, PD_, "%s/purlin%d" % (wing["id"], k))
            for k, s2 in enumerate((-1, 1)):
                x = s2 * (hs_w - BT_ / 2)
                y0_, y1_ = w_top - 0.03, w_top + RD / w_cos + 0.01
                frame_path([on_wing(0.0, x, (y0_ + y1_) / 2), on_wing(wing["d"] + g, x, (y0_ + y1_) / 2)], "eave_block", BT_, y1_ - y0_,
                           "%s/eave_block%d" % (wing["id"], k))
            for k, s2 in enumerate((-1, 1)):
                battens("%s/slope_%s" % (wing["id"], "ab"[k]), lambda al, x, y, s2=s2, on_wing=on_wing: on_wing(al, s2 * x, y),
                        lambda x, under_w=under_w, w_rise=w_rise: under_w(x) + w_rise, hs_w + over, 0.0, 0.01, v_end - 0.01)
            if vw > 0:
                def verge_w(x, under_w=under_w, w_rise=w_rise, w_cos=w_cos):
                    return under_w(x) + w_rise + 0.10 - (vw / 2) / w_cos

                v_at = v_end + vt / 2 + 0.003
                a_out = hs_w + over
                pts = [on_wing(v_at, -a_out, verge_w(a_out)), on_wing(v_at, 0.0, verge_w(0.0)), on_wing(v_at, a_out, verge_w(a_out))]
                member(out, "verge", "timber", pts, mface.n, vw, vt, "%s/verge" % wing["id"], 0.0, depth_all=vt)
                if float(q["ridge_boss"]) > 0:
                    out["sockets"].append({"P": on_wing(v_end + vt + 0.03, 0.0, verge_w(0.0) - 0.2), "orient": quat_y(*mface.n), "socket": "ridge_boss",
                                           "size_class": "M", "socket_size": (0.46, 0.46, 0.3), "eid": wing["id"] + "/boss"})

    # ---------------------------------------------------------------- canopies
    # 1.3: every canopy hangs on a ledger standing in front of what is on the wall (its timber, or the plaster), so
    # nothing of it runs into the wall's posts and braces; a tiled one is framed like a roof (rafters, deck, battens);
    # posts stand under its outer beam (1.2 pushed them 15 cm out, past the eave)
    pw = float(q["post_w"])
    for c in canopies:
        face = rect_faces(0.0, 0.0, W / 2, D / 2)[c["side"]]
        u0, u1, v0, v1, h, drop = c["u0"], c["u1"], c["v0"], c["v0"] + c["d"], c["h"], c["drop"]
        nrm = (face.n[0], 0.0, face.n[1])
        v_s = v0 + c["ledger_out"] - 0.02                      # where the canopy starts: 2 cm into the ledger
        tan_c = c["tan"]
        cos_c = 1.0 / math.sqrt(1.0 + tan_c * tan_c)

        def under_c(v, h=h, v_s=v_s, tan_c=tan_c):           # a tiled canopy: its rafters' underside
            return h - (v - v_s) * tan_c

        if c["kind"] != 2:                                     # the ledger, from end to end of the canopy
            l_top, l_h = c["ledger_top"], c["ledger_h"]
            member(out, "ledger", "timber", [face.p(u0, v0, l_top - l_h / 2), face.p(u1, v0, l_top - l_h / 2)], face.n, l_h, c["ledger_out"], c["id"] + "/ledger", sink)
        if c["kind"] == 0:                                     # a small tiled roof
            pts = [face.p(u0, v_s, h + c["rise"]), face.p(u1, v_s, h + c["rise"]), face.p(u1, v1, h + c["rise"]), face.p(u0, v1, h + c["rise"])]
            out["roofs"].append({"eid": c["id"], "outline": pts, "roof_type": "shed", "pitch": math.degrees(math.atan(tan_c)), "overhang": 0.0, "ext_front": 0.0,
                                 "ext_back": 0.0, "thickness": DT, "ridge_dir": (0.0, 0.0, 0.0), "fall_dir": nrm})
            c_half = CRD / (2 * cos_c)
            for k, u in enumerate(spread([u0 + CRW / 2, u1 - CRW / 2], CRS)):
                frame_path([face.p(u, v_s, under_c(v_s) + c_half), face.p(u, v1, under_c(v1) + c_half)], "rafter", CRW, CRD, "%s/rafter%d" % (c["id"], k))
            battens(c["id"] + "/slope", lambda al, x, y, face=face: face.p(al, x, y), lambda x, under_c=under_c, c=c: under_c(x) + c["rise"], v1, v_s,
                    u0 + 0.01, u1 - 0.01)
            y_out = under_c(v1)                                # the rafters' underside at the low edge
        elif c["kind"] == 1:                                   # a cloth awning in stripes, with a valance
            sw = max(0.2, float(q["stripe_w"]))
            n = max(1, int(round((u1 - u0) / sw)))
            us = [u0 + (u1 - u0) * k / n for k in range(n + 1)]
            mats = ["fabric" if k % 2 == 0 else "fabric2" for k in range(n)]
            out["slabs"].append({"strip": [[face.p(u, v_s, h), face.p(u, v1, h - drop)] for u in us], "mats": mats, "thickness": 0.03, "part": "awning",
                                 "eid": c["id"] + "/cloth", "dir": (0.0, -1.0, 0.0)})
            vh = float(q["valance_h"])
            if vh > 0:
                out["slabs"].append({"strip": [[face.p(u, v1 + 0.005, h - drop - 0.005), face.p(u, v1 + 0.005, h - drop - vh)] for u in us], "mats": mats, "thickness": 0.03,
                                     "part": "awning_valance", "eid": c["id"] + "/valance", "dir": (-nrm[0], 0.0, -nrm[2])})
            y_out = h - drop - 0.03                            # under the cloth's low edge
        else:                                                  # a pergola: two rails and slats
            for k, u in enumerate((u0 + pw / 2, u1 - pw / 2)):
                member(out, "beam", "timber", [face.p(u, v_s, h), face.p(u, v1, h)], None, 0.12, 0.14, "%s/rail%d" % (c["id"], k), 0.0, up=(0.0, 1.0, 0.0))
            n = max(2, int(round(c["d"] / 0.4)))
            for k in range(n):
                v = v_s + (v1 - v_s) * (k + 0.5) / n
                member(out, "beam", "timber", [face.p(u0 - 0.1, v, h + 0.1), face.p(u1 + 0.1, v, h + 0.1)], None, 0.08, 0.08, "%s/slat%d" % (c["id"], k), 0.0, up=(0.0, 1.0, 0.0))
            y_out = h - 0.07                                   # under the rails
        if c["posts"]:
            v_p = v1 - pw / 2 - 0.05                           # the posts and their beam stand inside the canopy's edge
            if c["kind"] == 0:
                beam_top = under_c(v_p + 0.06) + 0.01           # the rafters rest on the beam
            else:
                beam_top = y_out + 0.01 if c["kind"] == 2 else h - drop * (v_p + 0.06 - v_s) / max(v1 - v_s, 0.1) - 0.02
            if c["kind"] != 2:
                frame_path([face.p(u0 + 0.02, v_p, beam_top - 0.06), face.p(u1 - 0.02, v_p, beam_top - 0.06)], "beam", 0.12, 0.12, c["id"] + "/beam")
                post_top = beam_top - 0.12 + 0.02
            else:
                post_top = beam_top
            for k, u in enumerate((u0 + pw / 2 + 0.03, u1 - pw / 2 - 0.03)):
                frame_path([face.p(u, v_p, 0.0), face.p(u, v_p, post_top)], "post", pw, pw, "%s/post%d" % (c["id"], k), up=None, N=nrm)
        elif c["kind"] != 2:                                   # no posts: a strut from the wall under each end
            reach = min(c["d"] * 0.8, 1.0)
            v_root = v0 + c["ledger_out"] - rf["ledger_out_m"] - 0.02     # in front of the wall's timber
            tip_lo = h - drop - reach - 0.1
            on_face = [b for b in out["bays"] if b.get("host") == "main" and b.get("face") == "e%d" % c["side"] and c["v0"] == 0.0
                       and b["y_range"][1] > tip_lo and b["y_range"][0] < h]

            def free_u(u, on_face=on_face):
                return all(abs(u - b["u"]) > b["reach"] + 0.08 for b in on_face)

            struts = []
            for start, step in ((u0 + 0.12, 0.05), (u1 - 0.12, -0.05)):   # from each end inwards, to the first free wall
                u = start
                while not free_u(u) and abs(u - start) < (u1 - u0) / 2 - 0.1:
                    u += step
                if free_u(u):
                    struts.append(u)
                else:
                    out["notes"].append("%s: no free wall for a strut near u = %.2f: a tie rod hangs that end" % (c["id"], start))
            if len(struts) < 2:                                # where no strut fits, an iron tie rod hangs the canopy from the wall
                edge_y = (under_c(v1) if c["kind"] == 0 else h - drop) + 0.02
                for k, u in enumerate((u0 + 0.05, u1 - 0.05)):
                    if any(abs(u - s_) < 0.6 for s_ in struts):
                        continue
                    frame_path([face.p(u, v0 + c["ledger_out"] - 0.03, c["ledger_top"] + 0.45), face.p(u, v1 - 0.06, edge_y)], "tie_rod", 0.03, 0.03,
                               "%s/tie%d" % (c["id"], k), mat_id="metal")
            for k, u in enumerate(struts):
                tip_v = v_s + reach
                tip_y = (under_c(tip_v) if c["kind"] == 0 else h - drop * (tip_v - v_s) / max(v1 - v_s, 0.1) - 0.03) - 0.04
                member(out, "bracket", "timber", [face.p(u, v_root, tip_y - reach * 0.85), face.p(u, tip_v, tip_y)], (face.a[0], face.a[1]), 0.08, 0.08,
                       "%s/strut%d" % (c["id"], k), 0.0)

    # ---------------------------------------------------------------- chimneys and dormers (kits on the main roof)
    if q["chimney"]:
        us = [float(q["chimney_u"])] + ([1.0 - float(q["chimney_u"])] if int(q["chimney_n"]) >= 2 else [])
        for k, u in enumerate(us):
            al = (max(0.0, min(1.0, u)) - 0.5) * 2 * (half_len - 0.6)
            ac = max(-1.0, min(1.0, float(q["chimney_v"]))) * (half_span - 0.6)
            out["sockets"].append({"P": on_roof(al, ac, roof_y(ac) - 2.2), "orient": (0.0, 0.0, 0.0, 1.0), "socket": "chimney", "size_class": "M",
                                   "socket_size": (1.0, 3.4, 1.0), "eid": "roof1/chimney%d" % k})
    nd = int(q["dormer_n"])
    side = int(q["dormer_side"]) % 4
    sn = NORMAL[side]
    if nd > 0 and abs(sn[0] * ridge[0] + sn[1] * ridge[1]) < 0.5:
        ac_sign = 1.0 if (sn[1] > 0 or sn[0] > 0) else -1.0
        for k in range(nd):
            al = (k - (nd - 1) / 2.0) * (2 * half_len / (nd + 0.5)) + float(q["dormer_off"])
            a = float(q["dormer_pos"]) * half_span
            p = on_roof(al, 0.0, roof_y(a) - 0.05)
            p = (p[0] + sn[0] * a, p[1], p[2] + sn[1] * a)
            out["sockets"].append({"P": p, "orient": quat_y(*sn), "socket": "dormer", "size_class": "M", "socket_size": (1.4, 1.5, 2.4), "eid": "roof1/dormer%d" % k})
    elif nd > 0:
        out["notes"].append("dormers on a gable side are not built")
    # ---------------------------------------------------------------- balcony
    if q["balcony"]:
        fl = max(0, min(floors - 1, int(q["balcony_floor"])))
        face = main_faces(fl)[int(q["balcony_side"]) % 4][1]
        b_w, b_d, b_t = min(float(q["balcony_w"]), face.length), float(q["balcony_d"]), float(q["balcony_t"])
        r_h, r_w, gap = float(q["balcony_rail_h"]), float(q["balcony_rail_w"]), float(q["balcony_gap"])
        off = max(-(face.length - b_w) / 2, min((face.length - b_w) / 2, float(q["balcony_off"])))
        u0, u1 = off - b_w / 2, off + b_w / 2
        y_deck = base[fl] + sink                               # the deck's top: sunk into what stands at the storey's foot
        # the balusters are a kit of ONE height: the top rail stands at balcony_rail_h, the foot rail where the kit ends
        y_rail, y_foot = y_deck + r_h - 0.035, y_deck + bal["bottom_rail_m"]
        b_kit = next((k for k in manifest["kits"] if k.get("socket") == bal["baluster_socket"]), None)
        if b_kit is not None:
            lift = (y_rail - 0.035 + bal["baluster_sink_m"]) - b_kit["height"] - y_deck      # the baluster's foot over the deck
            if bal["foot_rail_min_m"] <= lift + bal["baluster_sink_m"] - 0.03 <= bal["foot_rail_max_m"]:
                y_foot = y_deck + lift + bal["baluster_sink_m"] - 0.03
            else:
                out["notes"].append("balcony: the baluster kit (%.2f m) does not fit a railing of %.2f m: no balusters" % (b_kit["height"], r_h))
                b_kit = None
        else:
            out["notes"].append("balcony: no kit for the socket %s: no balusters" % bal["baluster_socket"])

        def bar(part, u, v, y0, y1, n, w, d, eid):
            out["paths"].append({"points": [face.p(u, v, y0), face.p(u, v, y1)], "closed": False, "N": (n[0], 0.0, n[1]), "width": w, "depth": d, "part": part,
                                 "mat_id": "timber", "eid": eid, "up": None, "bevel": 1})

        member(out, "balcony_deck", "timber", [face.p(u0, (b_d - sink) / 2, y_deck - b_t / 2), face.p(u1, (b_d - sink) / 2, y_deck - b_t / 2)], None, b_d + sink, b_t,
               "balcony/deck", 0.0, up=(0.0, 1.0, 0.0))
        posts = [(u0 + r_w / 2, r_w / 2 - sink), (u0 + r_w / 2, b_d - r_w / 2), (u1 - r_w / 2, b_d - r_w / 2), (u1 - r_w / 2, r_w / 2 - sink)]
        for k, (u, v) in enumerate(posts):
            bar("post", u, v, y_deck - 0.02, y_deck + r_h - 0.02, face.n, r_w, r_w, "balcony/post%d" % k)
        walk = [(posts[0][0], -sink), posts[1], posts[2], (posts[3][0], -sink)]       # wall, corner, corner, wall: one rail round both corners
        for name, y, w_, d_ in (("rail_top", y_rail, r_w + 0.02, 0.07), ("rail_foot", y_foot, r_w - 0.02, 0.06)):
            out["paths"].append({"points": [face.p(u, v, y) for u, v in walk], "closed": False, "N": None, "width": w_, "depth": d_, "part": "rail", "mat_id": "timber",
                                 "eid": "balcony/" + name, "up": (0.0, 1.0, 0.0), "bevel": 1})
        runs = [((u0 + r_w, b_d - r_w / 2), (u1 - r_w, b_d - r_w / 2)), ((posts[0][0], r_w - sink), (posts[0][0], b_d - r_w)),
                ((posts[3][0], r_w - sink), (posts[3][0], b_d - r_w))]
        for r, (a, b) in enumerate(runs if b_kit is not None else ()):         # sockets between the rails, `balcony_gap` apart
            length = abs(b[0] - a[0]) + abs(b[1] - a[1])
            count = int(length / (gap + b_kit["width"]))
            for k in range(count):
                f = (k + 1.0) / (count + 1)
                out["sockets"].append({"P": face.p(a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f, y_foot + 0.03 - bal["baluster_sink_m"]), "orient": quat_y(*face.n),
                                       "socket": bal["baluster_socket"], "size_class": "M", "socket_size": (b_kit["width"], b_kit["height"], b_kit["length"]),
                                       "eid": "balcony/baluster%d_%d" % (r, k)})
        reach = min(b_d * 0.8, bal["bracket_reach_m"])
        for k, u in enumerate((u0 + 0.15, u1 - 0.15)):
            member(out, "bracket", "timber", [face.p(u, -sink, y_deck - b_t - reach * 0.9), face.p(u, reach, y_deck - b_t + 0.02)], (face.a[0], face.a[1]), 0.1, 0.1,
                   "balcony/bracket%d" % k, 0.0)

    # ---------------------------------------------------------------- towers
    def roof_over(x, z):
        """Height of the main roof's top (its tiles) over a point of the plan; None outside the roof."""
        al, ac = (x, z) if axis == 1 else (z, x)
        return roof_y(ac) + 0.1 if (abs(al) <= half_len + over and abs(ac) <= half_span + over) else None

    def buried(x, y, z):
        """True when the point lies inside the body, a wing or the roof (rafters to tiles): nothing is to be seen there."""
        al, ac = (x, z) if axis == 1 else (z, x)
        if abs(al) <= half_len + 0.02 and abs(ac) <= half_span + 0.02:
            return y <= roof_y(ac) + 0.15
        top = roof_over(x, z)
        if top is not None and under_main(ac) - 0.1 <= y <= top + 0.05:
            return True
        for wing in wings:
            f = rect_faces(0.0, 0.0, W / 2, D / 2)[wing["side"]]
            u = (x - f.c[0]) * f.a[0] + (z - f.c[1]) * f.a[1]
            v = (x - f.c[0]) * f.n[0] + (z - f.c[1]) * f.n[1]
            if wing["u0"] - 0.02 <= u <= wing["u1"] + 0.02 and -0.02 <= v <= wing["d"] + 0.02 and y <= wing["top"] + 0.05:
                return True
        return False

    for t in towers:
        tid, n, w, h, cx, cz = t["id"], t["n"], t["w"], t["h"], t["cx"], t["cz"]

        def poly(apothem, y, n=n, cx=cx, cz=cz):
            """The tower's outline `apothem` from its axis: a flat looks to the front."""
            r, a0 = apothem / math.cos(math.pi / n), math.pi / 2 - math.pi / n
            return [(cx + r * math.cos(a0 + 2 * math.pi * k / n), y, cz + r * math.sin(a0 + 2 * math.pi * k / n)) for k in range(n)]

        def seen(y, poly=poly, w=w):
            return any(not buried(p[0], y, p[2]) for p in poly(w / 2 + 0.06, y))

        foot = poly(w / 2, 0.0)
        y0 = 0.0
        if all(abs(p[0]) <= W / 2 and abs(p[2]) <= D / 2 for p in foot):      # wholly inside the body: it starts under the roof
            y0 = max(0.0, min(roof_over(p[0], p[2]) for p in foot) - tow["start_under_roof_m"])
        if h - y0 < 0.5:
            out["notes"].append("%s: lower than the roof it stands in, not built" % tid)
            continue
        mat = "stone" if t["stone"] else "wall"
        shaft = tid + "/shaft"
        out["storeys"].append({"eid": shaft, "outline": poly(w / 2, y0), "height": h - y0, "mat_id": mat, "part": "wall"})
        level = h / t["levels"]
        if n == 4 and t["win_w"] > 0:                          # one window per level and face, where it can be seen
            cuts = {}
            kit, kcls = find_kit(manifest, tow["window_socket"], tow["window_class"], w - 2 * op["side_min_m"], level - tow["window_clear_m"], overrides)
            if kit is None:
                out["notes"].append("%s: no window kit fits a face of %.2f m and a level of %.2f m" % (tid, w, level))
            for lv in range(t["levels"] if kit is not None else 0):
                ow, oh = kit["width"], kit["height"]
                oy = lv * level + (level - oh) / 2
                for k, face in enumerate(rect_faces(cx, cz, w / 2, w / 2)):
                    probes = [face.p(su * (ow / 2 + 0.1), 0.02, oy + dy) for su in (-1, 0, 1) for dy in (-0.1, oh / 2, oh + 0.1)]
                    if oy < y0 + 0.2 or any(buried(*p) for p in probes):
                        continue
                    out["bays"].append({"P": face.p(0.0, 0.0, oy), "N": (face.n[0], 0.0, face.n[1]), "orient": quat_y(*face.n), "socket": tow["window_socket"], "size_class": kcls,
                                        "socket_size": (ow, oh, op["reveal_m"]), "eid": "%s/l%d/e%d" % (tid, lv, k), "storey": shaft, "open_w": ow, "open_h": oh, "token": "W",
                                        "kit_id": kit["kit_id"]})
                    along_x = abs(face.a[0]) > 0.5
                    for su in (-1, 1):
                        p = face.p(su * ow / 2, 0.0, oy)
                        cuts[("x" if along_x else "z", round(p[0] if along_x else p[2], 4))] = {"P": p, "N": (abs(face.a[0]), 0.0, abs(face.a[1])), "storey": shaft}
                    for y in (oy, oy + oh):
                        cuts[("y", round(y, 4))] = {"P": (cx, y, cz), "N": (0.0, 1.0, 0.0), "storey": shaft}
            out["cuts"] += list(cuts.values())
        b_h, b_o = tow["band_h_m"], tow["band_out_m"]
        for lv in range(1, t["levels"]):                       # a string course between two levels
            y = lv * level
            if y > y0 + b_h and seen(y):
                band(poly(w / 2 + (b_o - sink) / 2, y), y, b_h, b_o + sink, "tower_band", "stone" if t["stone"] else "trim", "%s/band%d" % (tid, lv))
        p_h = float(q["plinth_h"])
        if y0 == 0.0 and p_h > 0 and seen(p_h / 2):
            band(poly(w / 2 + (plinth_out - sink) / 2, p_h / 2), p_h / 2, p_h, plinth_out + sink, "plinth", "stone", tid + "/plinth")
        c_a = w / 2 + t["cap_over"]                            # the cap: a pyramid on its eave slab, or a coping (with a flue sunk into it)
        if t["cap"] == 1:
            out["caps"].append({"outline": poly(c_a, h - sink), "cap_kind": 1, "slab": tow["eave_slab_m"], "height": t["cap_h"], "inset": c_a, "mat_id": "roof", "eid": tid + "/cap"})
        else:
            flue = t["flue"] * w / 2
            out["caps"].append({"outline": poly(c_a, h - sink), "cap_kind": 2 if flue > 0.05 else 0, "slab": tow["coping_m"], "height": tow["coping_m"] - tow["flue_floor_m"],
                                "inset": c_a - flue, "mat_id": "stone", "eid": tid + "/cap"})
    out["info"] = {"wall_top": wall_top, "ridge_y": ridge_y, "floors": floors, "axis": axis, "wings": [w["id"] for w in wings], "canopies": [c["id"] for c in canopies],
                   "towers": [t["id"] for t in towers]}
    return out


def member(out, part, mat_id, points, normal, width, depth, eid, sink, up=None, depth_all=None):
    """A straight member on a wall face: its centre line lies `sink` behind the face on one side and `depth` in front on
    the other (so the path is moved to the middle of that). normal None: a free beam, `up` says where its width looks."""
    if normal is not None:
        d = depth_all if depth_all is not None else depth + sink
        shift = (depth - sink) / 2 if depth_all is None else 0.0
        pts = [(p[0] + normal[0] * shift, p[1], p[2] + normal[1] * shift) for p in points]
        out["paths"].append({"points": pts, "closed": False, "N": (normal[0], 0.0, normal[1]), "width": width, "depth": d, "part": part, "mat_id": mat_id, "eid": eid,
                             "up": None, "bevel": 1})
    else:
        out["paths"].append({"points": list(points), "closed": False, "N": None, "width": width, "depth": depth, "part": part, "mat_id": mat_id, "eid": eid,
                             "up": up or (0.0, 1.0, 0.0), "bevel": 1})
