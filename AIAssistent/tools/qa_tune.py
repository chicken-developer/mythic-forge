"""Search the weld tolerances of ONE preset for a game-ready shell without visible blocking faces (hython).

  hython tools/qa_tune.py <project_root> <asset> [--write]

What is left on a building after the generator's own cleaning are crumbs of the Boolean where several solids
meet within a fraction of a millimetre (the foot of an arch, a post on a plate, a sill against a frame). They
react to the weld tolerances without a pattern: a value that clears one building breaks another (2026-11-24:
weld_inflate 0.0004 clears med_toolmaker_workshop and gives med_normal_house_c 40 faces). So the tolerances
are tried per preset: one parm at a time around its default, in memory, on the master hip with the building chosen.
The best variant = no visible face in the blocking classes of tools/qa_gate.json, then fewest visible
unbevelled faces, then fewest hidden offences. `--write` puts it into presets/<asset>.json ("parms"); rebuild
nothing: the master hip reads the preset file when the building is chosen. A preset that already passes is left alone.
The result holds for this generator build only: after a change of the generator run the gate again and tune
the presets that fail.
"""
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from hbuild import polite, meshqa                     # noqa: E402

VARIANTS = [
    {},
    {"weld_tol": 0.0008}, {"weld_tol": 0.0012},
    {"weld_inflate": 0.0002}, {"weld_inflate": 0.00025}, {"weld_inflate": 0.00035}, {"weld_inflate": 0.0004},
    {"weld_sliver_w": 0.0}, {"weld_sliver_w": 0.001}, {"weld_sliver_w": 0.002},
]


def main():
    root = os.path.abspath(sys.argv[1])
    asset = sys.argv[2]
    write = "--write" in sys.argv
    print("limits:", polite.apply(), flush=True)
    import hou
    gate = json.load(open(os.path.join(HERE, "qa_gate.json"), encoding="utf-8"))
    blocking = [k for k in gate["blocking"] if not k.startswith("_")]
    from hbuild import master as MASTER
    _geo, gen = MASTER.load(root, asset)             # the master hip, this building chosen; never saved
    rows = []
    for var in VARIANTS:
        old = {k: gen.parm(k).eval() for k in var}
        if any(abs(old[k] - v) < 1e-9 for k, v in var.items()):
            continue                                   # the preset already has this value
        for k, v in var.items():
            gen.parm(k).set(v)
        st = meshqa.check(gen)["stats"]
        for k, v in old.items():
            gen.parm(k).set(v)
        over = {k[3:]: st.get(k, 0) for k in blocking if st.get(k, 0) > gate["blocking"][k]}
        row = {"parms": var, "blocking": sum(over.values()), "over": over, "unbevelled": st.get("qa_unbevelled", 0),
               "hidden": st.get("qa_hidden", 0), "bevel_share": st.get("bevel_share")}
        rows.append(row)
        print("TUNE %-24s %-26s blocking %3d %s unbevelled %d hidden %d share %s" % (
            asset, var or "preset", row["blocking"], over or "", row["unbevelled"], row["hidden"], row["bevel_share"]),
            flush=True)
        if not var and row["blocking"] == 0:
            print(json.dumps({"asset": asset, "ok": True, "note": "the preset passes as it is"}))
            return 0
    clean = [r for r in rows if r["blocking"] == 0 and (r["bevel_share"] or 1) >= gate["bevel_share_min"]]
    if not clean:
        print(json.dumps({"asset": asset, "ok": False, "note": "no variant is clean", "rows": rows}))
        return 1
    best = min(clean, key=lambda r: (r["unbevelled"], r["hidden"]))
    if write:
        p = os.path.join(root, "presets", asset + ".json")
        s = open(p, encoding="utf-8", newline="").read()
        for k, v in best["parms"].items():
            line = '"%s": %s' % (k, json.dumps(v))
            if re.search(r'"%s"\s*:' % k, s):
                s = re.sub(r'"%s"\s*:\s*[^,\n}]+' % k, line, s, count=1)
            else:
                m = re.search(r'("parms"\s*:\s*\{)(\r?\n)(\s*)', s)
                s = s[:m.end()] + line + "," + m.group(2) + m.group(3) + s[m.end():]
        json.loads(s)
        open(p, "w", encoding="utf-8", newline="").write(s)
    print(json.dumps({"asset": asset, "ok": True, "best": best, "written": write}))
    return 0


if __name__ == "__main__":
    sys.exit(main())
