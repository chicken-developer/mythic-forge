"""The 14 medieval buildings of the master hip as presets of this project (plain Python, run once and again when an
old preset changes):

    python tools/convert_presets.py

Reads   <repo>/Assets/Houdini/presets/med_*.json (the master hip's buildings: a flat list of its parameters; read only)
Writes  data/presets/<building_id>.json     the standard's preset (L3): building_id, archetype with version, seed,
                                            palette, params, kit_overrides, overrides, and under 'source' where it
                                            came from and which features of the old building the archetype does not build
        data/standards/palettes.json        one palette per building, made from its col_* colours over the base
                                            palette 'town' (kept as written by hand: only the building palettes are replaced)
The parameter NAMES and their meaning are those of the master hip's generator (AIAssistent/docs/building_generator.md):
a value that moves from the old preset to the new one keeps its name. Only parameters the archetype kt::med_house reads
are copied (PARAMS); nothing is renamed or rescaled here.
"""
import glob
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ktpaths  # noqa: E402
ROOT, REPO = ktpaths.ASSETS, ktpaths.REPO
OLD = REPO + "/Assets/Houdini/presets"
ARCHETYPE = "kt::med_house::1.3"

# what kt::med_house 1.3 reads (see the README sticky of the archetype)
PARAMS = """width depth ground_h floor_n floor_h wall_t jetty ground_mat
bay_w bay_w_side ground_front ground_side upper_front upper_side center_door
win_w win_h sill_h door_w door_h arch_shape
plinth_h plinth_out
timber timber_w timber_d timber_from timber_brace timber_rail timber_gable
roof_axis roof_pitch roof_overhang roof_t verge_w verge_t ridge_boss eave_beam
chimney chimney_n chimney_u chimney_v chimney_size chimney_h
dormer_n dormer_side dormer_w dormer_h dormer_pos dormer_off
wing_a wing_a_side wing_a_w wing_a_d wing_a_off wing_a_floors wing_a_ground wing_a_upper wing_a_roof wing_a_pitch
wing_b wing_b_side wing_b_w wing_b_d wing_b_off wing_b_floors wing_b_ground wing_b_upper wing_b_roof wing_b_pitch
stripe_w valance_h post_w post_gap canopy_t
canopy_a canopy_a_side canopy_a_kind canopy_a_w canopy_a_off canopy_a_d canopy_a_h canopy_a_drop canopy_a_posts
canopy_b canopy_b_side canopy_b_kind canopy_b_w canopy_b_off canopy_b_d canopy_b_h canopy_b_drop canopy_b_posts
canopy_c canopy_c_side canopy_c_kind canopy_c_w canopy_c_off canopy_c_d canopy_c_h canopy_c_drop canopy_c_posts
pilaster_w pilaster_out pilaster_mat quoin_h pilaster_floors cornice_h cornice_out
balcony balcony_side balcony_floor balcony_w balcony_off balcony_d balcony_t balcony_rail_h balcony_rail_w balcony_gap
tower_a tower_a_mode tower_a_u tower_a_v tower_a_shape tower_a_sides tower_a_w tower_a_h tower_a_levels tower_a_win_w tower_a_win_h
tower_a_cap tower_a_cap_h tower_a_cap_over tower_a_pinnacles tower_a_mat tower_a_flue
tower_b tower_b_mode tower_b_u tower_b_v tower_b_shape tower_b_sides tower_b_w tower_b_h tower_b_levels tower_b_win_w tower_b_win_h
tower_b_cap tower_b_cap_h tower_b_cap_over tower_b_pinnacles tower_b_mat tower_b_flue""".split()

# features of the old generator that kt::med_house 1.3 does not build: (label, test on the old parameters)
NOT_MIGRATED = (
    ("corner pinnacles of tower_a", lambda q: q.get("tower_a") and q.get("tower_a_pinnacles") and ()),
    ("corner pinnacles of tower_b", lambda q: q.get("tower_b") and q.get("tower_b_pinnacles") and ()),
    ("band between storeys (%s m)", lambda q: q.get("band_h", 0) > 0 and (q.get("band_h"),)),
    ("interior shell (floors, ceiling, stairs)", lambda q: q.get("interior") and ()),
    ("buttresses", lambda q: q.get("buttress") and ()),
    ("footprint from an input curve", lambda q: q.get("footprint_mode") and ()),
    ("roof type %s (only the gable is built)", lambda q: q.get("roof_type", 1) != 1 and (q.get("roof_type"),)),
    ("second chimney mirrored along the ridge is built; chimney flue shaft is not", lambda q: False),
)
MATS = (("wall", "col_wall"), ("trim", "col_trim"), ("frame", "col_frame"), ("glass", "col_glass"), ("door", "col_door"), ("roof", "col_roof"),
        ("stone", "col_stone"), ("timber", "col_timber"), ("fabric", "col_fabric"), ("fabric2", "col_fabric2"), ("metal", "col_metal"))


def colour(q, name):
    v = q.get(name)
    if isinstance(v, (list, tuple)) and len(v) >= 3:
        return [round(float(c), 4) for c in v[:3]]
    if name + "r" in q:
        return [round(float(q[name + c]), 4) for c in "rgb"]
    return None


def main():
    palettes_file = ROOT + "/data/standards/palettes.json"
    palettes = json.load(open(palettes_file, encoding="utf-8"))
    base = palettes["town"]
    palettes = {k: v for k, v in palettes.items() if k in ("_doc", "town")}
    os.makedirs(ROOT + "/data/presets", exist_ok=True)
    for path in sorted(glob.glob(OLD + "/med_*.json")):
        old = json.load(open(path, encoding="utf-8"))
        q = old["parms"]
        name = old["name"]
        params = {k: q[k] for k in PARAMS if k in q}
        missing = []
        for label, test in NOT_MIGRATED:
            hit = test(q)
            if hit is not False and hit is not None and hit != 0:
                missing.append(label % tuple(hit) if hit else label)
        overrides = {}
        if q.get("arch_shape") == 1:                            # pointed arches: the kits of the pointed family
            overrides = {"bay_door_arch": "door_arch_pointed_m", "bay_window_arch": "window_arch_pointed_m"}
        preset = {"_doc": "%s, converted from the master hip's building by tools/convert_presets.py. %s" % (name, old.get("notes", "")),
                  "building_id": name, "archetype": ARCHETYPE, "seed": 23, "palette": name, "district": "Samples", "params": params,
                  "kit_overrides": overrides, "overrides": [],
                  "source": {"preset": "Assets/Houdini/presets/%s.json" % name, "concept": old.get("concept", []), "not_migrated": missing}}
        with open("%s/data/presets/%s.json" % (ROOT, name), "w", encoding="utf-8", newline="\n") as f:
            json.dump(preset, f, indent=1, ensure_ascii=False)
        look = {"inherits": "town"}
        for mat_id, key in MATS:
            c = colour(q, key)
            if c is not None and mat_id in base:
                look[mat_id] = {"preview": c, "base": c}
        palettes[name] = look
        print("%-26s %3d params, not migrated: %s" % (name, len(params), "; ".join(missing) or "-"))
    with open(palettes_file, "w", encoding="utf-8", newline="\n") as f:
        json.dump(palettes, f, indent=1)


if __name__ == "__main__":
    main()
