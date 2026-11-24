"""Apply the 2026-11-17 scale audit to the 14 medieval presets (plain Python, no Houdini).

  python tools/rescale_presets.py [--check]

Why: the review in Unreal found the buildings too wide for their height and the timber far too thin. The plan
labels of the concept sheets ("8.8 x 7.6 m") span roof overhangs, awnings, wings and the yard; the presets had
used them as wall footprints while the heights followed the height labels. Targets below were measured on the
front view of each sheet at the scale of its own height label (tools/scale_audit.py, docs/review_log.md).

Every target is data in FIX; derived values (bay width, window fractions, roof pitch, chimney height) are
computed here so that a changed target stays a one-number edit. --check prints the result without writing.
"""
import json
import math
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CAP_H = 0.15                                   # chimney_cap_h of every medieval preset

# members / openings shared by all medieval presets (concept: chunky timber, heavy frames, 2x2 panes)
COMMON = dict(timber_d=0.10, post_w=0.30, frame_w=0.13, frame_d=0.08, sill_t=0.12, sill_out=0.14, win_transom=1,
              ground_win_fit=1, bay_w_side=0.0, pilaster_floors=0,
              # solid parts / clean joints, and the chunky carpentry of the target look (review 2026-11-18):
              # thick roof slab, heavy verge boards with a boss on the ridge end, eave beams on corbels, quoin blocks
              clean_joints=1, uv_mode=1, gameready=1, bevel_w=0.025, bevel_div=2, roof_t=0.20, verge_w=0.38, verge_t=0.18, ridge_w=0.30, ridge_boss=0.44,
              eave_beam=0.18, quoin_h=0.42,
              chimney_flue=0.55, chimney_flue_d=0.5,     # chimneys have their flue (owner, 2026-11-23)
              bevel_parts="frame mullion sill header door bulkhead sign plinth band cornice pilaster coping chimney "
                          "chimney_cap timber_* verge ridge_beam buttress pinnacle tower_band arch_frame rose_frame "
                          "rose_spoke rose_hub beam post rail baluster bracket balcony_deck stair dormer_frame "
                          "dormer_sill eave_beam corbel ridge_boss tower_frame tower_sill",
              roof_clip_skip="slope hip soffit verge ridge_beam chimney chimney_cap chimney_flue dormer_* tower_* pinnacle* canopy "
                             "awning* core_top parapet coping eave_beam corbel ridge_boss")
MIN_STOREY = 2.4                               # ground_h / floor_h minimum of the generator

# W, D = wall footprint; nfront = bays on the front. Heights above ground, as the front view shows them:
# eave = the visible lower edge of the roof (NOT the wall top: the wall plate sits behind the overhang, higher by
# overhang x tan(pitch) + the slab; wall_top=True where the measured line is a wall top), storey = floor line of
# the upper storey (None = one storey), ridge, top = chimney top incl. cap (None = leave the chimney).
# tw = timber member width; win = wanted opening (w, h); sill = wanted sill height (default 0.9); door = (w, h);
# set = explicit parms; anchors = what the concept sheet gives.
FIX = {
    "med_tavern": dict(
        W=10.4, D=7.0, eave=5.74, storey=4.0, nfront=5, ridge=8.45, top=9.75, tw=0.32, win=(0.95, 1.25), door=(1.1, 2.1),
        set=dict(chimney_size=1.1, wing_a_w=3.8, wing_a_off=-0.35, wing_a_back=2.3, wing_a_ground="W D",
                 wing_b_w=4.0, wing_b_d=2.0, wing_b_off=0.5, wing_b_pitch=7,
                 canopy_a_w=5.2, canopy_a_off=-0.35, canopy_a_d=2.4, canopy_b_w=1.8, canopy_b_off=4.16),
        anchors="front view 9.8 m = ground to chimney top; walls 10.4 m wide, eave 5.7 m, ridge 8.4 m, timber "
                "0.32 m. Plan label 12.0 x 9.6 m spans the roof, the side wing and the porch"),
    "med_food_shop": dict(
        W=5.6, D=5.0, eave=3.18, storey=None, nfront=3, ridge=5.8, top=6.6, tw=0.33, win=(0.9, 1.2), door=(1.0, 2.1),
        set=dict(ground_front="D S S", canopy_a_w=3.5, canopy_a_off=0.93, canopy_a_d=1.5, canopy_a_drop=0.55,
                 canopy_b_w=1.6, canopy_b_off=-1.87, canopy_b_d=0.8, canopy_b_drop=0.4, dormer_w=1.2),
        anchors="front view 6.4 m = ground to chimney top; eave 3.2 m, ridge 5.8 m, timber 0.33 m. The front view "
                "draws the walls 4.6 m wide, the roof plan 5.9-7.2 m (sheet is inconsistent): 5.6 m taken. Plan "
                "label 8.0 x 6.8 m spans roof, lean-to and yard"),
    "med_general_store": dict(
        W=7.4, D=5.6, eave=3.3, storey=None, nfront=4, ridge=5.88, top=6.8, tw=0.30, win=(0.9, 1.25), door=(1.0, 2.1),
        set=dict(canopy_a_w=3.7, canopy_a_off=1.85, canopy_a_d=1.7, canopy_b_w=3.3, canopy_b_off=-1.85,
                 dormer_off=-0.45),
        anchors="front view 6.8 m = ground to chimney top; walls 7.4 m wide, eave 3.3 m, ridge 5.9 m, timber "
                "0.30 m. Plan label 9.6 x 7.2 m spans the paved yard and the awnings (roof 8.2 x 5.3 m)"),
    "med_herbal_store": dict(
        W=6.0, D=5.1, eave=3.3, storey=None, nfront=3, ridge=5.54, top=6.55, tw=0.36, win=(1.0, 1.45), door=(1.0, 2.1),
        set=dict(canopy_a_w=3.9, canopy_a_off=1.0, canopy_a_d=1.6),
        anchors="front view 6.4 m = ground to finial top; walls 6.0 m wide, eave 3.3 m, ridge 5.5 m, timber "
                "0.36 m. Plan label 8.0 x 6.8 m spans the lean-to, the awning and the yard"),
    "med_merchant_house": dict(
        W=6.7, D=5.8, eave=5.11, storey=2.94, nfront=3, ridge=8.09, top=9.07, tw=0.40, win=(0.95, 1.25), door=(1.0, 2.1),
        set=dict(canopy_a_w=1.6, canopy_a_h=2.5),
        anchors="front view 8.8 m = ground to chimney top; walls 6.7 m wide, eave edge 5.1 m, upper floor line "
                "2.95 m, ridge 8.1 m, corner posts 0.47 m. Plan label "
                "8.4 x 7.2 m spans the yard (roof 7.3 x 6.4 m)"),
    "med_mixed_shop": dict(
        W=8.4, D=7.3, eave=5.48, storey=3.36, nfront=4, ridge=8.34, top=9.52, tw=0.42, win=(1.05, 1.1), door=(1.0, 2.1),
        set=dict(weld_inflate=0.0002,     # weld tolerance found by tools/qa_tune.py (2026-11-24)
                 canopy_a_w=4.2, canopy_a_off=2.1, canopy_a_d=1.8, canopy_a_h=2.9, canopy_b_w=1.5,
                 canopy_b_off=-1.05, canopy_b_h=2.6),
        anchors="front view 9.4 m = ground to chimney top; upper walls 8.8 m wide (ground 8.4 + 0.25 jetty), eave "
                "5.5 m, ridge 8.3 m, timber 0.43 m. Plan label 9.6 x 8.4 m = roof incl. overhang and awning"),
    "med_weapon_guild": dict(
        W=9.4, D=7.8, eave=4.89, storey=3.18, nfront=4, ridge=7.5, top=9.2, tw=0.38, win=(0.95, 1.15), door=(1.2, 2.5),
        set=dict(canopy_a_w=4.1, canopy_a_off=2.4, canopy_a_d=1.8, canopy_a_h=2.7, canopy_a_drop=0.6,
                 wing_a_w=3.0, wing_a_off=0.55, wing_a_back=2.5),
        anchors="front view 9.2 m = ground to chimney top; walls 9.4 m wide, eave edge 4.9 m, upper floor line "
                "3.2 m in the drawing (2.9 m here: the upper storey keeps the 2.4 m minimum), ridge 7.4 m, timber "
                "0.38 m. Plan label 10.6 x 8.8 m = roof"),
    "med_normal_house_b": dict(
        W=6.9, D=5.7, eave=6.15, storey=3.87, nfront=3, ridge=8.17, top=9.05, tw=0.42, win=(1.05, 1.3), door=(1.6, 2.5),
        set=dict(canopy_a_w=2.6, canopy_a_h=3.3, canopy_b_w=1.2, canopy_b_off=-2.9, canopy_b_h=3.0,
                 canopy_c_w=1.2, canopy_c_off=2.9, canopy_c_h=3.0),
        anchors="front view 8.9 m = ground to chimney top, 8.2 m = roof incl. overhang; walls 6.6-7.2 m wide "
                "(the two labels differ by 8%), eave 6.15 m (ground storey 3.9 m), ridge 8.2 m, corner posts 0.45 m"),
    "med_normal_house_c": dict(
        W=6.0, D=5.6, eave=6.25, storey=4.06, nfront=2, ridge=9.06, top=9.9, tw=0.42, win=(1.25, 1.35), door=(1.5, 2.25),
        set=dict(weld_sliver_w=0.001,     # weld tolerance found by tools/qa_tune.py (2026-11-24)
                 ground_front="D WA", upper_front="W W", roof_overhang=0.6,
                 canopy_a_w=2.8, canopy_a_off=-1.25, canopy_a_d=1.4, canopy_a_h=3.2,
                 balcony_w=2.8, balcony_off=-1.25, balcony_rail_w=0.1,
                 canopy_b_w=3.0, canopy_b_h=4.4, canopy_b_drop=1.0,
                 weld_split_parts="beam"),     # crossing floor beams: bevel piece by piece (weld_coin.vfl)
        anchors="front view 9.8 m = ground to chimney top; gable front walls 6.0 m wide (roof 7.5 m), eave 6.25 m "
                "(ground storey 4.05 m), ridge 9.05 m, timber 0.43 m. Label 8.8 m spans pergola to awning post"),
    "med_artisan_house": dict(
        W=6.6, D=8.0, eave=5.6, storey=3.26, nfront=3, ridge=8.96, top=9.4, tw=0.45, win=(0.95, 1.2), door=(1.3, 2.5),
        set=dict(weld_tol=0.0008,     # weld tolerance found by tools/qa_tune.py (2026-11-24)
                 roof_axis=2, wing_a=0, ground_front="W0 DA W0", upper_front="W W0 W", chimney_n=1,
                 chimney_u=0.7, chimney_v=-0.3, canopy_a_h=2.9, canopy_b_h=2.8),
        anchors="front view 5.8 m = ground to ridge (not the eave). At that scale the door is 1.7 m and a storey "
                "2.2 m, so the building keeps the 1.48x scale of the first preset (eave 5.6 m): the gable front "
                "with the door is then 6.6 m wide, ridge 9.0 m, timber 0.45 m. Massing corrected: the main ridge "
                "runs front to back (gable over the door), not along the front"),
    "med_toolmaker_workshop": dict(
        W=8.8, D=7.6, eave=5.6, storey=3.2, nfront=4, ridge=8.4, top=None, tw=0.42, win=(0.95, 1.15), door=(1.1, 2.2),
        set=dict(weld_tol=0.0008,     # weld tolerance found by tools/qa_tune.py (2026-11-24)
                 post_w=0.32, canopy_b_w=2.4),
        anchors="front view 5.6 m = ground to ridge (not the eave). The first preset's 1.63x scale is kept (door "
                "2.3 m); at that scale the walls are 9.05 m wide and the ridge 8.4 m, i.e. the massing already "
                "matched. Only the members changed: timber 0.42 m, awning posts 0.32 m"),
    "med_material_storage": dict(
        W=5.8, D=8.0, eave=3.29, storey=None, nfront=1, ridge=6.5, top=None, tw=0.39, win=(1.0, 1.2), door=(3.2, 3.0),
        set=dict(ground_front="D", ground_side="W0", bay_w_side=2.0, canopy_a_h=2.7, canopy_a_drop=0.8),
        anchors="no height label; scale from the gable roof span = 6.8 m. Gable front (barn door side) 5.8 m "
                "wide, long side about 8 m, eave 3.4 m, ridge 6.6 m, barn door 3.2 x 3.0 m, timber 0.39 m. The "
                "first preset had the gable on the 9.2 m side"),
    "med_craft_guild_hall": dict(
        W=10.6, D=8.9, eave=4.45, storey=None, nfront=3, ridge=8.53, top=9.55, tw=None, wall_top=True, sill=1.2, win=(1.05, 1.9), door=(2.4, 3.4),
        set=dict(weld_vary_parts="wall",     # walls welded with unequal growth (no seams above the arches)
                 tower_a_w=1.5, tower_a_h=5.9, tower_a_cap_h=1.8, tower_a_v=0.3, chimney=0),
        anchors="front view 7.8 m = ground to the turret tips; 10.6 m between the outer turret faces, side walls "
                "4.45 m, gable apex 8.5 m, turrets 1.5 m wide, door 2.3 x 2.5 m in a 4.0 x 3.6 m arch"),
    "med_forgehouse": dict(
        W=11.0, D=8.0, eave=3.65, storey=None, nfront=4, ridge=8.0, top=None, tw=0.45, win=(1.0, 1.2), door=(1.9, 3.0),
        set=dict(floor_n=0, timber_from=0, ground_mat=0, plinth_h=0.6, wing_a_floors=1, wing_a_off=-0.7,
                 wing_a_pitch=58, wing_a_back=2.5, tower_a_w=2.0, tower_a_h=8.6, tower_a_cap_h=2.2,
                 tower_a_v=-4.0, tower_a_u=-0.14, tower_b_h=9.8, tower_b_u=0.23, tower_b_v=-5.0, tower_b_flue=0.6, weld_keep_parts="wall timber_plate timber_gable slope", canopy_a_off=-3.8,
                 canopy_b_w=2.6),
        anchors="no height label; plan 13.6 x 11.2 m gives 14.3 px/m (both axes agree). One storey + mezzanine "
                "under the roof: eave 3.6 m, main ridge 8.0 m, bell tower apex 10.8 m, flue top 10.1 m, posts "
                "0.45 m. The first preset had two full storeys (eave 6.6 m, ridge 12.4 m)"),
}

# what stays unmodelled / simplified (carried over from the first presets' notes)
KEEP = {
    "med_tavern": "tables, barrels, sign, ivy = props",
    "med_food_shop": "back facade: plain plaster + one window (back view); bread stalls, sign, lanterns, plants = "
                     "props (not modelled)",
    "med_general_store": "both awnings share the fabric colours (generator has one stripe pair per building) -> "
                         "big awning is striped, concept is plain cream; fruit crates, banner, lantern = props",
    "med_herbal_store": "side entrance not visible in the hero view: door placed on the left side; potions, "
                        "herbs, banner, lanterns = props",
    "med_merchant_house": "flower boxes, ivy, lanterns = props",
    "med_mixed_shop": "round (curved) door hood approximated by a flat slab",
    "med_weapon_guild": "gold ridge ornaments, banners, shields, weapon racks = props / texture",
    "med_normal_house_b": "flower boxes, barrel, lanterns = props",
    "med_normal_house_c": "NormalHouse_03 has identical bytes: same preset; vines on the pergola, flower boxes = "
                          "props",
    "med_artisan_house": "workbench, banner, barrels = props",
    "med_toolmaker_workshop": "hoist arm, anvils, workbenches, tool racks = props",
    "med_material_storage": "hoist crane + hanging crate, crates, barrels, logs = props; gable window not modelled",
    "med_craft_guild_hall": "the taller central gable block is one full-width gable; gold finials, banners, "
                            "emblems, capitals = props / texture",
    "med_forgehouse": "curved / flared eaves, bell, weather vane, fire, smoke = not modelled (straight roofs); "
                      "annex plan simplified to a rectangle",
}


def roof(ridge, eave, span, ov, rt):
    """tan(pitch) and wall-top height of a gable whose top surface reaches `ridge` over the middle of `span`
    and whose visible lower edge (underside of the slab at the end of the overhang) is at `eave`."""
    tp = (ridge - eave) / (span * 0.5 + ov)
    for _ in range(30):
        tp = (ridge - eave - rt * math.sqrt(1 + tp * tp)) / (span * 0.5 + ov)
    return tp, ridge - tp * span * 0.5


def fix(name, p, f):
    """Return the updated parm dict of preset `name`."""
    p = dict(p)
    p.update(COMMON)
    p.update(width=f["W"], depth=f["D"])
    p.update(f["set"])
    n = p["floor_n"]
    pil, jet = p["pilaster_w"], p["jetty"] if n > 0 else 0.0
    bay = (f["W"] - 2 * pil) / f["nfront"]
    p["bay_w"] = round(bay, 3)
    if f["tw"]:
        p["timber_w"] = f["tw"]
    tw = p["timber_w"] if p["timber"] else 0.0
    st = p["sill_t"]

    # roof: pitch and wall top from the ridge and the visible eave edge
    span = (f["D"] if p["roof_axis"] == 1 else f["W"]) + 2 * jet      # 1 = ridge along the front, 2 = across
    if f.get("wall_top"):
        H, tp = f["eave"], (f["ridge"] - f["eave"]) / (span * 0.5)
    else:
        tp, H = roof(f["ridge"], f["eave"], span, p["roof_overhang"], p["roof_t"])
    p["roof_pitch"] = round(math.degrees(math.atan(tp)), 1)
    drop = 0.0 if f.get("wall_top") else H - f["eave"]               # how far the eave hangs below the wall top

    # storeys
    if n == 0:
        gh = fh = H
    else:
        fh = max(MIN_STOREY, (H - f["storey"]) / n)
        gh = H - n * fh
    assert gh >= MIN_STOREY, (name, gh)
    p["ground_h"], p["floor_h"] = round(gh, 3), round(fh, 3)
    gh, fh = p["ground_h"], p["floor_h"]

    # windows: between the timber below (bottom plate of the first timbered upper storey) and whatever is lower
    # of the top plate and the visible eave edge; clear of the bay posts incl. the header (opening + 0.3 m)
    tim_g = bool(tw) and p["timber_from"] == 0                       # ground storey timbered
    tim_u = bool(tw) and n > 0 and p["timber_from"] <= 1             # first upper storey timbered
    hs = fh if n else gh                                             # storey the opening is sized on
    timbered = tim_u if n else tim_g
    bot = tw if (n and tim_u and (p["timber_from"] == 1 or jet > 0)) else 0.0
    # ... and of the eave beam hanging under the eave
    so = p["timber_d"] if tw else 0.0
    beam = ((so + p["eave_beam"]) * tp + p["roof_t"] * math.sqrt(1 + tp * tp) + 0.01 + p["eave_beam"]
            if p["eave_beam"] > 0 and p["roof_overhang"] >= so + p["eave_beam"] + 0.03 else 0.0)
    y1max = hs - max(tw + 0.03 if timbered else 0.15, drop + 0.03, beam + 0.02)
    y0min = bot + st + 0.10 if n else 0.6
    oh = min(f["win"][1], y1max - y0min)
    sill = min(max(y0min, f.get("sill", 0.9)), y1max - oh)
    assert oh >= 0.7, (name, oh)
    if n and tim_g:                                                  # same opening on the timbered ground storey
        assert sill + oh <= gh - tw - 0.03, (name, sill, oh, gh)
    # an end bay loses a whole post width to the corner post (no pilaster to take the corner), a middle bay
    # half a post on each side; the header / sill are 0.3 m wider than the opening
    clear = bay - (2 * tw if (tw and pil == 0) else tw) - 0.34
    ow = min(f["win"][0], clear)
    p["win_w"], p["win_h"], p["sill_h"] = round(ow / bay, 3), round(oh / fh, 3), round(sill, 2)
    p["door_w"] = round(min(f["door"][0], clear), 2) if (tim_g and f["nfront"] > 1) else f["door"][0]
    if tim_g:
        p["shop_pier"] = round(max(p["shop_pier"], tw + 0.02), 2)   # shop glazing and sign stay off the posts
    p["door_h"] = round(min(f["door"][1], gh - max(0.3, (tw if tim_g else 0.0) + 0.05)), 2)

    # canopies hang under the top plate of a timbered ground storey / under the upper storey
    for c in "abc":
        if p["canopy_" + c]:
            p["canopy_%s_h" % c] = round(min(p["canopy_%s_h" % c], gh - (tw if tim_g else 0.0) - 0.05), 2)
    # a canopy that would end inside a wing on the same side stops 8 cm before it (a wing completely under the
    # canopy, like the tavern's porch awning in front of its cross gable, is left alone)
    for c in "abc":
        if not p["canopy_" + c]:
            continue
        c0 = p["canopy_%s_off" % c] - p["canopy_%s_w" % c] * 0.5
        c1 = p["canopy_%s_off" % c] + p["canopy_%s_w" % c] * 0.5
        for g in "ab":
            if not p["wing_" + g] or p["wing_%s_side" % g] != p["canopy_%s_side" % c]:
                continue
            g0 = p["wing_%s_off" % g] - p["wing_%s_w" % g] * 0.5
            g1 = p["wing_%s_off" % g] + p["wing_%s_w" % g] * 0.5
            if c1 <= g0 or c0 >= g1 or (c0 <= g0 and c1 >= g1):
                continue
            if (c0 + c1) * 0.5 < (g0 + g1) * 0.5:
                c1 = g0 - 0.08
            else:
                c0 = g1 + 0.08
        assert c1 - c0 >= 0.8, (name, c, c0, c1)
        p["canopy_%s_w" % c], p["canopy_%s_off" % c] = round(c1 - c0, 2), round((c0 + c1) * 0.5, 2)
    # dormers: low on the slope, and small enough that their own gable roof ends 0.3 m under the main ridge
    # (a dormer that is too tall for its place gets its ridge capped by the generator and looks flat-roofed)
    if p["dormer_n"] > 0:
        p["dormer_pos"], p["dormer_pitch"] = 0.8, 40.0
        p["dormer_w"] = min(p["dormer_w"], 1.2)
        below_ridge = span * 0.5 * p["dormer_pos"] * tp       # main roof drop from the ridge to the dormer front
        fit = below_ridge - p["dormer_w"] * 0.5 * math.tan(math.radians(p["dormer_pitch"])) - 0.3
        assert fit >= 0.6, (name, fit)
        p["dormer_h"] = round(min(1.0, fit), 2)
    # stone quoins on the ground storey, timber corner posts above
    p["pilaster_floors"] = 1 if (pil > 0 and tw and n > 0) else 0
    if f["top"] and p["chimney"]:
        p["chimney_h"] = round(max(0.3, f["top"] - f["ridge"] - (CAP_H if p["chimney_cap"] else 0.0)), 2)
    return p, dict(bay=bay, opening=(ow, oh), sill=sill, wall_top=H, gh=gh, fh=fh, span=span)


def main():
    check = "--check" in sys.argv
    for name, f in FIX.items():
        path = os.path.join(ROOT, "presets", name + ".json")
        with open(path, "r", encoding="utf-8") as fh:
            d = json.load(fh)
        d["parms"], info = fix(name, d["parms"], f)
        d["notes"] = "anchors (scale audit 2026-11-17): %s. %s" % (f["anchors"], KEEP[name])
        p = d["parms"]
        print("%-24s %4.1f x %4.1f  wall top %.2f (%.2f + %d x %.2f)  eave edge %.2f  pitch %4.1f  bay %.2f  "
              "win %.2f x %.2f sill %.2f  timber %.2f" % (
                  name, p["width"], p["depth"], info["wall_top"], info["gh"], p["floor_n"], info["fh"], f["eave"],
                  p["roof_pitch"], info["bay"], info["opening"][0], info["opening"][1], info["sill"], p["timber_w"]))
        if not check:
            with open(path, "w", encoding="utf-8", newline="\n") as fh:
                json.dump(d, fh, indent=1)
                fh.write("\n")


if __name__ == "__main__":
    main()
