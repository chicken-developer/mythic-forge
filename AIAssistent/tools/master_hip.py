"""The master hip (2026-11-28): ONE Houdini scene holds all the logic of the buildings, as plain nodes (no HDA).

  <root>/hip/building_master.hip
        /obj/building/generator      the network (a subnet: dive in, edit, save the hip)
                                     tab "Building": choose a building = a file of <root>/presets, reload it, save
                                     the current values to it, export the game FBX
                                     tab "Native": the switches of the native fixes (window / door bays, canopy cut,
                                     roof courses, interior kept, game tail)
        /out/export_building_game    FBX ROP, take "game" ->
                                     <repo>/TDGAssets/SourceAssets/HBuildGame/<building>/SM_<building>.fbx
  <root>/presets/<building>.json     the values of one building

Nothing builds the hip: it is edited in Houdini. This tool only reads it.

  hython tools/master_hip.py <root> export [building ...]   choose each game-ready building (or the named ones), press
                                                            the ROP, write game.json next to the FBX; prints the
                                                            triangle count against the last export
  hython tools/master_hip.py <root> list                    the buildings and whether each is game-ready
"""
import collections
import hashlib
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import hou                                                   # noqa: E402
from hbuild import polite, master as M                       # noqa: E402

# the switches of the tab "Native" of the generator (what each does is in the parameter's help)
NATIVE = ("native_w", "native_d", "canopy_cut", "roof_courses", "course_len", "course_t", "keep_interior",
          "game_tail", "game_free")


def game_report(name, gen, g, fbx, over):
    """game.json for the FBX just written (what TDGAssets/Tools/HBuild/import_game.py reads; g = exported mesh, cm)."""
    nv = [len(p.vertices()) for p in g.prims()]
    per = collections.Counter()
    for n, m in zip(nv, g.primStringAttribValues("mat_id")):
        per[m] += max(n - 2, 0)
    bb = g.boundingBox()
    with open(os.path.join(HERE, "game_export.json"), encoding="utf-8") as f:
        budget = json.load(f).get("triangle_budget")
    with open(fbx, "rb") as f:
        sha = hashlib.sha256(f.read()).hexdigest()
    rep = {
        "asset": name, "fbx": fbx.replace("\\", "/"), "sha256": sha,
        "triangles": sum(max(n - 2, 0) for n in nv), "points": len(g.points()), "triangle_budget": budget,
        "triangles_per_material": dict(per.most_common()),
        "size_m": [round(v / 100.0, 3) for v in bb.sizevec()], "min_m": [round(v / 100.0, 3) for v in bb.minvec()],
        "uv_tile_m": gen.parm("uv_tile").eval(), "uv_tile_wood_m": gen.parm("uv_tile_wood").eval(),
        "vertex_colour": {"R": "edge (bevel strips)", "G": "recess", "B": "ground dirt", "A": "random per piece"},
        "has_vertex_colour": g.findVertexAttrib("Cd") is not None, "has_alpha": g.findVertexAttrib("Alpha") is not None,
        "fixed_vertices": 0,
        "colours_linear": {m: [round(c, 4) for c in gen.parmTuple("col_" + m).eval()] for m in sorted(per)
                           if gen.parmTuple("col_" + m)},
        "overrides": over,
        "exported_by": "%s of %s (tools/master_hip.py export), take 'game'" % (M.ROP, M.FILE),
        "generator": "%s of %s (plain nodes, no HDA)" % (M.GEN, M.FILE),
        "interior": "kept (hidden faces are culled in the generator network: game_seen / game_cull)",
        "native": {k: gen.parm(k).eval() for k in NATIVE},
    }
    with open(os.path.join(os.path.dirname(fbx), "game.json"), "w", encoding="utf-8", newline="\n") as f:
        json.dump(rep, f, indent=1)
    return rep


def export(root, names):
    """Choose each building in the master hip (in memory), press its ROP, write game.json next to the FBX."""
    with open(os.path.join(HERE, "game_export.json"), encoding="utf-8") as f:
        over = json.load(f)["overrides"]
    bad = 0
    for name in names or M.names(root, gameready=True):
        geo, gen = M.load(root, name)
        rop = hou.node(M.ROP)
        if rop is None:
            raise SystemExit("no %s in %s" % (M.ROP, M.path(root)))
        fbx = os.path.normpath(rop.parm("sopoutput").eval())
        old = {}
        try:
            old = json.load(open(os.path.join(os.path.dirname(fbx), "game.json"), encoding="utf-8"))
        except (OSError, ValueError):
            pass
        rop.render()
        hou.takes.setCurrentTake(M.game_take())
        g = hou.node(M.EXPORT_SOP).geometry()
        size = os.path.getsize(fbx) if os.path.exists(fbx) else 0
        if size < 100000:
            print("%-26s !! %s is %d bytes: no mesh was written" % (name, fbx, size), flush=True)
            bad += 1
            continue
        rep = game_report(name, gen, g, fbx, over)
        nontri = sum(1 for p in g.prims() if len(p.vertices()) != 3)
        was = old.get("triangles")
        print("%-26s %d triangles (%d non-triangles), %.2f MB | before %s | %s" % (
            name, rep["triangles"], nontri, size / 1e6, was, "SAME" if was == rep["triangles"] else "CHANGED"), flush=True)
        bad += nontri > 0
    return 1 if bad else 0


def main():
    polite.apply()
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if len(args) < 2:
        raise SystemExit(__doc__)
    root = os.path.abspath(args[0]).replace("\\", "/")
    if args[1] == "export":
        return export(root, args[2:])
    if args[1] == "list":
        ready = set(M.names(root, gameready=True))
        for n in M.names(root):
            print("%-26s %s" % (n, "game-ready" if n in ready else "not game-ready"))
        return 0
    raise SystemExit(__doc__)


if __name__ == "__main__":
    sys.exit(main())
