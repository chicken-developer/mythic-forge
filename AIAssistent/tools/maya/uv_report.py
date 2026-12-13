"""UV numbers of a mesh file, measured in Maya (see uvqa.py for what each number means).

  mayapy AIAssistent/tools/maya/uv_report.py <file.fbx|.ma|.mb> [--set <uv set>] [--atlas <uv set>] [--out <json>]

  --set     the tiling UV set to check (default: the mesh's current one)
  --atlas   a unique UV set to check as an atlas (bounds, overlap, density), if the mesh has one
With no file: every game FBX the hip has exported (TDGAssets/SourceAssets/HBuildGame/*/SM_*.fbx), one table.
"""
import glob
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import mayalib      # noqa: E402
import uvqa         # noqa: E402

COLUMNS = ("zero_uv", "scale_off", "stretched", "tilted", "upside_down", "mirrored", "flat_seam_m", "corner_seam_m")


def open_file(cmds, path):
    cmds.file(new=True, force=True)
    if path.lower().endswith(".fbx"):
        cmds.file(path, i=True, type="FBX", ignoreVersion=True, options="fbx")
    else:
        cmds.file(path, open=True, force=True)


def report(cmds, path, uv_set=None, atlas=None):
    import numpy as np
    open_file(cmds, path)
    uv_m, grain = mayalib.material_table()
    parts = [mayalib.arrays(shape, uv_set) for shape in mayalib.mesh_shapes()]
    offset, P, UV, TV, M = 0, [], [], [], []
    for p, uv, tv, m in parts:                       # several meshes: one table, vertex ids kept apart
        P.append(p), UV.append(uv), TV.append(tv + offset), M.append(m)
        offset += int(tv.max()) + 1
    P, UV, TV, M = np.concatenate(P), np.concatenate(UV), np.concatenate(TV), np.concatenate(M)
    out = {"file": path.replace("\\", "/"), "uv_set": uv_set or "(current)", "tiling": uvqa.measure(P, UV, TV, M, uv_m, grain)}
    if atlas:
        parts = [mayalib.arrays(shape, atlas) for shape in mayalib.mesh_shapes()]
        out["atlas"] = uvqa.measure_atlas(np.concatenate([p[0] for p in parts]), np.concatenate([p[1] for p in parts]))
        out["atlas"]["uv_set"] = atlas
    return out


def line(name, block):
    cells = []
    for key in COLUMNS:
        v = block.get(key)
        cells.append("     -" if v is None else ("%6d" % v if key == "zero_uv" else ("%6.1f" % v if key.endswith("_m") else "%5.1f%%" % (100 * v))))
    return "%-24s %7d tri %8.1f m2  %s" % (name, block["triangles"], block["area_m2"], " ".join(cells))


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]

    def opt(name):
        return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else None

    for value in (opt("--set"), opt("--atlas"), opt("--out")):
        if value in args:
            args.remove(value)
    files = args or sorted(glob.glob(mayalib.GAME_FBX + "/*/SM_*.fbx"))
    cmds = mayalib.start()
    head = "%-24s %11s %11s  %s" % ("", "", "", " ".join("%6s" % c[:6] for c in COLUMNS))
    results = []
    for path in files:
        r = report(cmds, path, opt("--set"), opt("--atlas"))
        results.append(r)
        print(os.path.basename(path))
        print(head)
        print(line("  ALL", r["tiling"]["all"]))
        if len(files) == 1:
            for name, block in r["tiling"]["materials"].items():
                print(line("  " + name, block))
        if "atlas" in r:
            print("  atlas:", json.dumps(r["atlas"]))
        sys.stdout.flush()
    if opt("--out"):
        with open(opt("--out"), "w", encoding="utf-8", newline="\n") as f:
            json.dump(results if len(results) > 1 else results[0], f, indent=1)
    mayalib.finish(0)


if __name__ == "__main__":
    main()
