"""Scale audit: concept front view vs. model front elevation at the SAME metres-per-pixel (hython, read-only).

  hython tools/scale_audit.py <Assets root> <out dir> [asset ...]

Concept side: pixel positions read by hand from the front view of each sheet (REF below; measured on 3-4x
crops with a pixel grid, +-1 px). The scale of a sheet is its own height label (px between the arrow heads /
metres); two sheets keep the scale their preset adopted instead (see `label`). Model side: LOW output of
hip/<asset>.hip, drawn as a flat-shaded orthographic front elevation (painter's algorithm, no renderer).
Writes <out dir>/<asset>.png (side by side, common ground line, 1 m grid) and scale_audit.json. Nothing in the
project is modified. The targets in tools/rescale_presets.py come from these measurements.
"""
import json
import math
import os
import sys

import hou
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from hbuild import master as MASTER                          # noqa: E402  (hip/building_master.hip)
import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT, OUT = sys.argv[1], sys.argv[2]
REFS = os.path.join(os.path.dirname(os.path.abspath(ROOT)), "img_refs", "medievals_refs")   # <workspace>/img_refs
PPM = 40.0                                  # output pixels per metre

# px = pixel positions in the concept sheet. ground / top / ridge / eave / storey are y; wall / roof are x pairs.
# s = px per metre from the sheet's height label (arrow length / label). post, door_w, door_h in px.
REF = {
    "med_tavern": dict(file="ConceptArt_04_Tarven_V1.png", box=(750, 95, 1000, 258), s=152 / 9.8, label="9.8 m",
                       ground=252, top=101, ridge=121, eave=163, storey=190, wall=(804, 966), roof=(792, 982),
                       post=5, door=(16, 31), win=(15, 20), plan="12.0 x 9.6"),
    "med_food_shop": dict(file="ConceptArt_04_FoodShop_V1.png", box=(700, 95, 935, 285), s=173 / 6.4, label="6.4 m",
                          ground=279, top=100, ridge=122, eave=193, storey=None, wall=(782, 907), roof=(780, 914),
                          post=9, door=None, win=None, plan="8.0 x 6.8"),
    "med_general_store": dict(file="ConceptArt_04_GeneralStore_V1.png", box=(770, 95, 985, 247), s=140 / 6.8,
                              label="6.8 m", ground=242, top=102, ridge=121, eave=174, storey=None,
                              wall=(805, 958), roof=(794, 970), post=6, door=(16, 31), win=None, plan="9.6 x 7.2"),
    "med_herbal_store": dict(file="ConceptArt_04_HerbalStore_V1.png", box=(775, 92, 1000, 258), s=153 / 6.4,
                             label="6.4 m", ground=253.5, top=97, ridge=121, eave=174.5, storey=None,
                             wall=(827, 971), roof=(823, 983), post=8.5, door=None, win=None, plan="8.0 x 6.8"),
    "med_merchant_house": dict(file="ConceptArt_04_MerchantHouse_V1.png", box=(800, 95, 965, 250), s=140 / 8.8,
                               label="8.8 m", ground=244.75, top=100.5, ridge=116, eave=163.5, storey=198,
                               wall=(832, 938.5), roof=(827, 943), post=7.5, door=(16, 28), win=(18, 24),
                               plan="8.4 x 7.2"),
    "med_mixed_shop": dict(file="ConceptArt_04_MixedShop_V1.png", box=(780, 95, 985, 258), s=151 / 9.4,
                           label="9.4 m", ground=253, top=100, ridge=119, eave=165, storey=199, wall=(815, 957),
                           roof=(810, 965), post=7, door=(15.5, 32), win=(19, 17), plan="9.6 x 8.4"),
    "med_weapon_guild": dict(file="ConceptArt_04_WeaponGuild_V1.png", box=(770, 95, 1025, 260), s=156 / 9.2,
                             label="9.2 m", ground=255, top=99, ridge=129, eave=172, storey=201, wall=(818, 978),
                             roof=(815, 990), post=6.5, door=(17, 44), win=None, plan="10.6 x 8.8"),
    "med_normal_house_b": dict(file="ConceptArt_05_NormalHouse_02_V1.png", box=(715, 398, 1010, 705), s=294 / 8.9,
                               label="8.9 m", ground=700, top=401, ridge=430, eave=497, storey=572,
                               wall=(768, 986), roof=(751, 999), post=15, door=(63, 84), win=(42, 47),
                               plan="8.2 x 6.8"),
    "med_normal_house_c": dict(file="ConceptArt_05_NormalHouse_V1.png", box=(715, 398, 1045, 702), s=290 / 9.8,
                               label="9.8 m", ground=696, top=403, ridge=428, eave=511, storey=576,
                               wall=(743, 920), roof=(725, 947), post=12.7, door=(48, 67), win=(41, 48),
                               plan="8.8 x 7.6"),
    "med_artisan_house": dict(file="ConceptArt_06_ArtisanHouse_v1.png", box=(745, 118, 1005, 292), s=98 / 5.6,
                              label="5.8 m = ridge; kept at 1.48x: eave 5.6 m", ground=287, top=122, ridge=130, eave=189, storey=230,
                              wall=(831, 946), roof=(825, 956), post=9, door=(31, 45), win=None, plan="8.6 x 7.4"),
    "med_toolmaker_workshop": dict(file="ConceptArt_06_ToolmakerWorkshop_v1.png", box=(765, 115, 1000, 263),
                                   s=78 / 5.6, label="5.6 m = ridge; kept at 1.63x: eave 5.6 m", ground=258, top=113, ridge=141, eave=180,
                                   storey=None, wall=(820, 946), roof=(812, 951), post=6.5, door=(25, 32), win=None,
                                   plan="8.8 x 7.6"),
    "med_material_storage": dict(file="ConceptArt_06_MarterialStorageBuilding_v1.png", box=(750, 112, 1045, 270),
                                 s=149 / 6.8, label="(no height label; gable roof span = 6.8 m)", ground=265,
                                 top=119, ridge=119, eave=193, storey=None, wall=(848, 975), roof=(837, 986),
                                 post=8.5, door=(70, 65), win=None, plan="9.2 x 6.8"),
    "med_craft_guild_hall": dict(file="ConceptArt_06_CraftGuildHall_v1.png", box=(765, 105, 985, 245), s=107 / 7.8,
                                 label="7.8 m (to turret tips)", ground=241, top=110, ridge=124, eave=180, wall_top=True,
                                 storey=None, wall=(809, 955), roof=(790, 963.5), post=None, door=(32, 34),
                                 win=None, plan="11.4 x 9.6"),
    "med_forgehouse": dict(file="ConceptArt_07_Forgehouse_V1.png", box=(720, 45, 925, 238), s=194 / 13.6,
                           label="(no height label; plan 13.6 m)", ground=232, top=78, ridge=118, eave=180,
                           storey=None, wall=(748, 905), roof=(726, 916), post=6.5, door=(15, 36), win=None,
                           plan="13.6 x 11.2"),
}


def font(size):
    try:
        return ImageFont.truetype("arial.ttf", size)
    except Exception:
        return ImageFont.load_default()


def elevation(asset, wall_top_ref=False):
    """Front elevation (camera on +Z) of the LOW output -> (image, x_min_m, y_max_m, model numbers)."""
    geo_node, _gen = MASTER.load(ROOT, asset)        # the master hip, this building chosen
    gen = geo_node.node("generator")
    sel = geo_node.createNode("null", "_audit_low")
    sel.setInput(0, gen, 1)
    g = sel.geometry()
    P = np.array(g.pointFloatAttribValues("P")).reshape(-1, 3)
    prim_cd = g.findPrimAttrib("Cd") is not None
    if prim_cd:
        Cd = np.array(g.primFloatAttribValues("Cd")).reshape(-1, 3)
    else:
        Cd = np.array(g.pointFloatAttribValues("Cd")).reshape(-1, 3)
    part = g.primStringAttribValues("part")
    polys = []
    L = np.array([0.25, 0.55, 0.8])
    L /= np.linalg.norm(L)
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
        if ln < 1e-9:
            continue
        n /= ln
        col = Cd[i] if prim_cd else Cd[ids].mean(0)
        shade = 0.5 + 0.5 * abs(float(n @ L))
        rgb = tuple(int(255 * min(1.0, (max(c, 0.0) ** (1 / 2.2)) * shade)) for c in col)
        polys.append((float(q[:, 2].mean()), q[:, :2], rgb))
    polys.sort(key=lambda t: t[0])
    mn, mx = P.min(0), P.max(0)
    x0, y1 = mn[0] - 0.3, mx[1] + 0.3
    w = int((mx[0] - mn[0] + 0.6) * PPM)
    h = int((y1 + 0.2) * PPM)
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    for _, q, rgb in polys:
        pts = [((x - x0) * PPM, (y1 - y) * PPM) for x, y in q]
        d.polygon(pts, fill=rgb + (255,), outline=tuple(int(c * 0.72) for c in rgb) + (255,))
    pv = {p.name(): p.eval() for p in gen.parms() if p.parmTemplate().type() != hou.parmTemplateType.Button}
    slope_y = max(P[[v.point().number() for v in pr.vertices()]][:, 1].max()
                  for pr, s in zip(g.prims(), part) if s in ("slope", "hip", "core_top", "tower_roof"))
    main_ridge = max((P[[v.point().number() for v in pr.vertices()]][:, 1].max()
                      for pr, s in zip(g.prims(), part) if s in ("slope", "hip")), default=slope_y)
    # eave = what the concept shows as the eave: the visible lower edge of the roof (underside of the slab at
    # the end of the overhang), not the wall top behind it
    wall_top = pv["ground_h"] + pv["floor_n"] * pv["floor_h"]
    tp = math.tan(math.radians(pv["roof_pitch"]))
    edge = wall_top - pv["roof_overhang"] * tp - pv["roof_t"] * math.sqrt(1 + tp * tp)
    nums = dict(wall_w=pv["width"] + 2 * pv["jetty"] * (1 if pv["floor_n"] > 0 else 0), depth=pv["depth"],
                eave=wall_top if wall_top_ref else edge, wall_top=wall_top,
                storey=pv["ground_h"] if pv["floor_n"] else None,
                ridge=float(main_ridge), top=float(mx[1]), post=pv["timber_w"] if pv["timber"] else None,
                canopy_post=pv["post_w"], door=(pv["door_w"], pv["door_h"]),
                win=(pv["bay_w"] * pv["win_w"], pv["floor_h"] * pv["win_h"]), frame_w=pv["frame_w"],
                roof_axis=pv["roof_axis"], pitch=pv["roof_pitch"])
    return img, x0, y1, nums


def sheet(asset, r):
    img, mx0, my1, m = elevation(asset, r.get("wall_top", False))
    s = r["s"]
    k = PPM / s
    ref = Image.open(os.path.join(REFS, r["file"])).convert("RGB")
    bx0, by0, bx1, by1 = r["box"]
    crop = ref.crop(r["box"]).resize((int((bx1 - bx0) * k), int((by1 - by0) * k)), Image.LANCZOS)
    ref_h = lambda y: (r["ground"] - y) / s                       # noqa: E731
    rn = dict(wall_w=(r["wall"][1] - r["wall"][0]) / s, roof_w=(r["roof"][1] - r["roof"][0]) / s,
              eave=ref_h(r["eave"]), ridge=ref_h(r["ridge"]), top=ref_h(r["top"]),
              storey=ref_h(r["storey"]) if r["storey"] else None, post=r["post"] / s if r["post"] else None,
              door=(r["door"][0] / s, r["door"][1] / s) if r["door"] else None,
              win=(r["win"][0] / s, r["win"][1] / s) if r["win"] else None)
    top_m = max(rn["top"], m["top"]) + 1.2
    ml, gap, foot = 70, 50, 150
    H = int(top_m * PPM) + foot + 50
    W = ml + crop.width + gap + img.width + 30
    out = Image.new("RGB", (max(W, 900), H), (250, 247, 240))
    d = ImageDraw.Draw(out, "RGBA")
    gy = 50 + int(top_m * PPM)                                    # ground line y
    out.paste(crop, (ml, gy - int((r["ground"] - by0) * k)))
    xm = ml + crop.width + gap
    out.paste(img, (xm, gy - int(my1 * PPM)), img)
    f, fb, fs = font(15), font(19), font(12)
    d.line([(ml - 10, gy), (out.width - 10, gy)], fill=(40, 40, 40, 255), width=2)
    for i in range(0, int(top_m) + 1):
        y = gy - i * PPM
        d.line([(ml - 14, y), (ml - 4, y)], fill=(0, 0, 0, 255), width=1)
        d.line([(ml, y), (out.width - 10, y)], fill=(0, 0, 0, 22), width=1)
        if i % 2 == 0:
            d.text((8, y - 8), "%d m" % i, fill=(0, 0, 0, 255), font=fs)
    for key, name in (("eave", "eave"), ("ridge", "ridge"), ("top", "top")):
        y = gy - rn[key] * PPM
        d.line([(ml, y), (out.width - 10, y)], fill=(0, 140, 60, 210), width=2)
        d.text((ml + crop.width + 4, y - 15), "ref %s %.1f" % (name, rn[key]), fill=(0, 110, 40, 255), font=fs)
        y2 = gy - m[key] * PPM
        d.line([(xm, y2), (out.width - 10, y2)], fill=(220, 40, 40, 210), width=2)
        d.text((out.width - 118, y2 - 15), "model %s %.1f" % (name, m[key]), fill=(200, 30, 30, 255), font=fs)
    d.text((ml, 8), "%s  |  %s" % (asset, r["file"]), fill=(0, 0, 0, 255), font=fb)
    d.text((ml, 30), "concept front view (scale from its height label %s = %.1f px/m)        |        model LOW, "
           "front elevation, same scale" % (r["label"], s), fill=(60, 60, 60, 255), font=fs)

    def pct(a, b):
        return "%+.0f%%" % ((a / b - 1) * 100)
    lines = [
        "wall width (front):  ref %.1f m   model %.1f m  (%s)    [plan label %s m]" % (
            rn["wall_w"], m["wall_w"], pct(m["wall_w"], rn["wall_w"]), r["plan"]),
        "eave edge: ref %.1f / model %.1f (%s)    ridge: ref %.1f / model %.1f (%s)    top: ref %.1f / model %.1f (%s)" % (
            rn["eave"], m["eave"], pct(m["eave"], rn["eave"]), rn["ridge"], m["ridge"], pct(m["ridge"], rn["ridge"]),
            rn["top"], m["top"], pct(m["top"], rn["top"])),
        "wall width / eave edge height:  ref %.2f   model %.2f  (%s)" % (
            rn["wall_w"] / rn["eave"], m["wall_w"] / m["eave"],
            pct(m["wall_w"] / m["eave"], rn["wall_w"] / rn["eave"])),
    ]
    if rn["post"] and m["post"]:
        lines.append("timber post width:  ref %.2f m   model %.2f m  (%s);  canopy post model %.2f m" % (
            rn["post"], m["post"], pct(m["post"], rn["post"]), m["canopy_post"]))
    if rn["storey"] and m["storey"]:
        lines.append("ground storey height:  ref %.1f m   model %.1f m" % (rn["storey"], m["storey"]))
    if rn["door"]:
        lines.append("door (w x h):  ref %.2f x %.2f m   model %.2f x %.2f m" % (rn["door"] + m["door"]))
    for i, t in enumerate(lines):
        d.text((ml, gy + 14 + i * 21), t, fill=(0, 0, 0, 255), font=f)
    out.save(os.path.join(OUT, asset + ".png"))
    return dict(ref=rn, model=m, px_per_m=s, label=r["label"], plan=r["plan"])


os.makedirs(OUT, exist_ok=True)
only = sys.argv[3:]
res = {}
for a, r in REF.items():
    if only and a not in only:
        continue
    res[a] = sheet(a, r)
    print(a, json.dumps(res[a], default=float), flush=True)
if not only:
    json.dump(res, open(os.path.join(OUT, "scale_audit.json"), "w", encoding="utf-8"), indent=1, default=float)
