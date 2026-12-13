"""Check of the exported kit modules (standard, 7.2 and 10.2), run with mayapy:

    mayapy tools/maya/validate_kit.py [kit_id ...]

Reads every variant's 'fbx' (the file Unreal imports) into an empty Maya scene and checks it against its manifest
entry and data/standards/standards.json:
  pivot      the lowest point is on y = 0
  bounds     not wider than 'width' + 2 x 'margin_m' and not higher than 'height' + 'margin_m', or inside 'bounds_m'
             where the kit gives it (2 cm of tolerance)
  budget     triangles <= 'tri_budget'
  solids     no open edge, no non-manifold edge
  topology   no triangle and no n-gon on a curved surface (rule 1.1; bevel strips aside, as in the repository's check).
             A kit with sculpted stone (it has a 'high' file) is checked twice: its 'fbx' without this rule (the
             decimated stone is triangles), and its 'base', the modelled mesh, with it
  materials  every slot is one of the kit's 'mat_ids'
  UV         no face without UV area, no mirrored shell; metres per UV unit and stretch are reported
  colours    a colour set is present (alpha = tone)
Writes kit/export/kit_validate.json. Exit 1 when a variant fails. The remaining topology counters (needle triangles,
poles, bevel width) are measured in Houdini on the same files: tools/houdini/kit_preview.py.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import kitlib                                                # noqa: E402
import kit_cleanup                                           # noqa: E402


def read(cmds, mel, path, kit, standards, sculpted):
    """The checks of one FBX file; None when it does not hold exactly one mesh."""
    cmds.file(new=True, force=True)
    cmds.currentUnit(linear="cm")
    mel.eval('FBXImport -f "%s"' % path)
    shapes = cmds.ls(type="mesh", long=True, noIntermediate=True)
    if len(shapes) != 1:
        return {"failures": ["%d meshes in %s, one expected" % (len(shapes), os.path.basename(path))]}
    mesh = cmds.listRelatives(shapes[0], parent=True, fullPath=True)[0]
    rep = kit_cleanup.check_mesh(cmds, mesh, kit, standards, sculpted=sculpted)
    lo, hi = rep["bounds_m"]
    margin = float(kit.get("margin_m", 0.0))
    wide, high = kit.get("bounds_m", [kit["width"] + 2.0 * margin, kit["height"] + margin])[:2]
    if hi[0] - lo[0] > wide + 0.02:
        rep["failures"].append("%.3f m wide, the manifest allows %.3f" % (hi[0] - lo[0], wide))
    if hi[1] > high + 0.02:
        rep["failures"].append("%.3f m high, the manifest allows %.3f" % (hi[1], high))
    if not rep["colour_sets"]:
        rep["failures"].append("no colour set (the tone of the piece is its vertex alpha)")
    return rep


def main():
    wanted = [a for a in sys.argv[1:] if not a.startswith("-")]
    standards = kitlib.load("standards", "standards.json")
    cmds, mel = kitlib.start()
    out_file = os.path.join(kitlib.ROOT, "kit", "export", "kit_validate.json")
    report, failed = {}, False
    if wanted and os.path.exists(out_file):                 # some kits only: the others keep their entries
        with open(out_file, encoding="utf-8") as f:
            report = json.load(f)
    for kit in kitlib.kits(wanted):
        for variant in range(1, int(kit["variants"]) + 1):
            key = "%s/%02d" % (kit["kit_id"], variant)
            path = kitlib.kit_file(kit, "fbx", variant)
            if not os.path.exists(path):
                report[key] = {"failures": ["no file %s" % path]}
                failed = True
                continue
            sculpted = bool(kit.get("high")) and os.path.exists(kitlib.kit_file(kit, "high", variant))
            rep = read(cmds, mel, path, kit, standards, sculpted)
            rep["sculpted"] = sculpted
            if sculpted and "faces" in rep:                 # the modelled mesh under the whole of the rules
                base = read(cmds, mel, kitlib.kit_file(kit, "base", variant), kit, standards, False)
                rep["base"] = {k: base.get(k) for k in ("faces", "open_edges", "nonmanifold_edges", "failures")}
                rep["failures"] += ["base: " + f for f in base["failures"]]
            report[key] = rep
            failed = failed or bool(rep["failures"])
            if "faces" not in rep:
                print("%-20s FAIL %s" % (key, "; ".join(rep["failures"])), flush=True)
                continue
            (lo, hi), uv = rep["bounds_m"], rep["uv"]["all"]
            print("%-20s %6d triangles%s, %.2f x %.2f x %.2f m, %s m per UV unit, UV stretched on %.1f %% of the surface, %s" % (
                key, rep["faces"]["triangles"], " (base %d)" % rep["base"]["faces"]["triangles"] if sculpted else "", hi[0] - lo[0], hi[1] - lo[1],
                hi[2] - lo[2], uv.get("uv_m_median"), 100.0 * uv.get("stretched", 0.0), "ok" if not rep["failures"] else "FAIL " + "; ".join(rep["failures"])), flush=True)
    with open(out_file, "w", encoding="utf-8", newline="\n") as f:
        json.dump(report, f, indent=1)
    kitlib.finish(1 if failed else 0)


if __name__ == "__main__":
    main()
