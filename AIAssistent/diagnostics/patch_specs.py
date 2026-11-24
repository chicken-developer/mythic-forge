"""One-off: bring specs/med_*.md in line with the presets after tools/rescale_presets.py."""
import json, os, re, sys
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import rescale_presets as R

PROSE = {
 "med_tavern": "{W} x {D} m main block, 2 storeys ({gh} + {fh} m), {p} deg terracotta gable; shallow front cross gable (wing A); lower side wing with a shed roof (wing B); big stone chimney",
 "med_food_shop": "{W} x {D} m, one storey ({gh} m) + attic in a {p} deg gable roof, ridge along the front; dormer on the front slope; 2 chimneys",
 "med_general_store": "{W} x {D} m, one storey ({gh} m) + attic, {p} deg gable along the front, blue slate, dormer, 2 chimneys",
 "med_herbal_store": "{W} x {D} m, one storey ({gh} m), {p} deg blue gable along the front; stone wall part with a round-arched window; open shop under a green awning",
 "med_merchant_house": "{W} x {D} m, 2 storeys ({gh} + {fh} m), {p} deg blue gable along the front, dormer, stone quoins, timber posts/bands",
 "med_mixed_shop": "{W} x {D} m, 2 storeys ({gh} + {fh} m), upper storey jettied ~0.25 m, {p} deg terracotta gable, dormer, 2 chimneys",
 "med_weapon_guild": "{W} x {D} m, stone ground storey ({gh} m) + timber upper ({fh} m), {p} deg blue gable, front cross gable with banner (wing A), pointed-arch door, cream awning over the weapon stalls",
 "med_normal_house_b": "{W} x {D} m, 2 storeys ({gh} + {fh} m), {p} deg terracotta gable along the front, stone quoins and ground, blue fabric door canopy on brackets",
 "med_normal_house_c": "{W} x {D} m, 2 storeys ({gh} + {fh} m), gable end to the front (ridge across the front edge), {p} deg terracotta; front balcony; pergola over the door; side canvas canopy on posts; stone chimney",
 "med_artisan_house": "{W} x {D} m, 2 storeys ({gh} + {fh} m), gable end with the round-arched door to the front ({p} deg blue roof, ridge across the front edge); lean-to workshop porches left and right",
 "med_toolmaker_workshop": "{W} x {D} m, stone ground ({gh} m) + timber upper ({fh} m), {p} deg blue gable along the front; front cross gable with the gear emblem (wing A); canvas canopy on posts; lean-to on the left; big stone chimney",
 "med_material_storage": "{W} x {D} m barn, one tall storey ({gh} m), gable end to the front ({p} deg blue), big double barn door, timber frame on a stone base; lean-to shed on the left",
 "med_craft_guild_hall": "{W} x {D} m stone hall, one tall storey ({gh} m), gable end to the front ({p} deg blue roof), 4 square corner turrets with pyramid caps, big round-arched portal, round-arched side windows",
 "med_forgehouse": "{W} x {D} m, one storey ({gh} m) + mezzanine under a steep {p} deg blue roof; front cross gable with a big round forge arch (wing A); round stone flue tower (TOWER b); belvedere on the ridge (TOWER a); red awning; side lean-to",
}
EDITS = {   # exact line replacements (old -> new; new None = drop the line)
 "med_food_shop": [("| front | ground | `W D S S` | window + door left, open shop counter right under the striped awning |",
                    "| front | ground | `D S S` | door left, open shop counter right under the striped awning (the small window left of the door is dropped: 3 bays of 1.9 m) |"),
                   ("- small awning over the left window -> CANOPY b", "- small awning over the door -> CANOPY b")],
 "med_normal_house_c": [("| front | ground | `W0 D WA` | door under the pergola, big round-arched window right |",
                         "| front | ground | `D WA` | door under the pergola, big round-arched window right |"),
                        ("| front | upper | `W0 W W` | balcony window + small window |", "| front | upper | `W W` | balcony window + small window |")],
 "med_artisan_house": [("| front | ground | `W W0 W` |  |", "| front | ground | `W0 DA W0` | arched door in stone, centred under the gable |"),
                       ("| wing A | ground | `DA` | arched door in stone |", None),
                       ("| front | upper | `W` |  |", "| front | upper | `W W0 W` |  |"),
                       ("- cross gable -> WINGS a", "- gable over the door -> main roof (roof_axis across the front); wing A is off"),
                       ("- 5.8 m label read as eave height; the ridge is then ~9.5 m",
                        "- the 5.8 m label spans ground to ridge; the preset keeps the 1.48x scale of the first version (eave 5.6 m) so storeys stay walkable")],
 "med_material_storage": [("| front | ground | `W0 D W0` | barn door 2.6 x 3.0 m |", "| front | ground | `D` | barn door 3.2 x 3.0 m in one 5.8 m bay |"),
                          ("| sides (preset) | ground / upper | `W0 W W0` / `W W0` | |", "| sides (preset) | ground / upper | `W0` / `W W0` | side bays 2.0 m (`bay_w_side`), cross braced |")],
 "med_craft_guild_hall": [("| front | ground | `W0 DA W0` | portal 2.6 x 4.2 m |", "| front | ground | `W0 DA W0` | portal 2.4 x 3.4 m |")],
 "med_tavern": [("- roof plan depth 9.6 m includes the porch; main block taken as 8.0 m",
                 "- the 12.0 x 9.6 m plan label includes the side wing and the porch; main block 10.4 x 7.0 m from the front view")],
 "med_toolmaker_workshop": [],
}
g = lambda v: ("%.2f" % v).rstrip("0").rstrip(".") if abs(v * 10 - round(v * 10)) > 1e-6 else "%.1f" % v
for name, f in R.FIX.items():
    p = json.load(open(os.path.join(ROOT, "presets", name + ".json"), encoding="utf-8"))["parms"]
    path = os.path.join(ROOT, "specs", name + ".md")
    raw = open(path, encoding="utf-8", newline="").read()
    nl = "\r\n" if "\r\n" in raw else "\n"
    L = raw.split(nl)
    i1, i2 = L.index("## 1. Scale anchors"), L.index("## 2. Massing")
    L[i1 + 1] = f["anchors"] + " (scale audit 2026-11-17)"
    i2 = L.index("## 2. Massing")
    fmt = dict(W=g(p["width"]), D=g(p["depth"]), gh=g(p["ground_h"]), fh=g(p["floor_h"]), p="%.0f" % p["roof_pitch"])
    L[i2 + 1] = PROSE[name].format(**fmt)
    assert L[i2 + 2].startswith("- footprint"), L[i2 + 2]
    L[i2 + 2] = "- footprint %s x %s m; ground %s m, %d upper x %s m; roof gable %s deg (axis %s front), overhang %s m" % (
        fmt["W"], fmt["D"], fmt["gh"], p["floor_n"], fmt["fh"], g(p["roof_pitch"]),
        "along" if p["roof_axis"] == 1 else "across", g(p["roof_overhang"]))
    for k, ln in enumerate(L):
        if ln.startswith("## 3. Facades"):
            L[k] = re.sub(r"bay [0-9.]+ m", "bay %s m" % g(round(p["bay_w"], 2)), ln)
        if ln.startswith("plinth ") and "timber on" in ln:
            L[k] = re.sub(r"timber on( \([0-9.]+ m members\))?", "timber on (%s m members)" % g(p["timber_w"]),
                          re.sub(r"plinth [0-9.]+ m", "plinth %.2f m" % p["plinth_h"], ln))
    for old, new in EDITS.get(name, []):
        if old not in L:                      # already applied
            continue
        k = L.index(old)
        if new is None:
            del L[k]
        else:
            L[k] = new
    open(path, "w", encoding="utf-8", newline="").write(nl.join(L))
    print(name, "ok")
