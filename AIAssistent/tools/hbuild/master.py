"""Where the buildings live since 2026-11-28: ONE hip, the master, with the network as plain nodes (no HDA).

  <root>/hip/building_master.hip
        /obj/building/generator      subnet: the whole network of the buildings. Tab "Building": menu of the files
                                     in <root>/presets (one per building), save to the file, export
        /obj/building_game_fbx       what the FBX ROP reads (centimetres)
        /out/export_building_game    FBX ROP, take "game"
        hou.session.bldg_*           the Python behind the tab (stored in the hip: Python Source Editor)
  <root>/presets/<building>.json     the values of one building

The network is edited in Houdini and saved with the hip; no script builds it. The tools open the hip read-only,
choose a building with `load(root, building)` and never save it.
"""
import glob
import json
import os

FILE = "hip/building_master.hip"
OBJ = "/obj/building"
GEN = OBJ + "/generator"
OUT = OBJ + "/OUT"
ROP = "/out/export_building_game"
EXPORT_SOP = "/obj/building_game_fbx/metres_to_cm"


def path(root):
    return str(root).replace("\\", "/").rstrip("/") + "/" + FILE


def names(root, gameready=False):
    """The buildings: the preset files of <root>/presets (gameready: only those with "gameready": 1)."""
    out = []
    for f in sorted(glob.glob(str(root).replace("\\", "/").rstrip("/") + "/presets/*.json")):
        if gameready:
            with open(f, encoding="utf-8") as fh:
                if not json.load(fh).get("parms", {}).get("gameready"):
                    continue
        out.append(os.path.splitext(os.path.basename(f))[0])
    return out


def load(root, building=None):
    """Open the master hip (in memory, never saved here) and choose a building. Returns (geo, generator)."""
    import hou
    hou.hipFile.clear(suppress_save_prompt=True)
    try:
        hou.hipFile.load(path(root), suppress_save_prompt=True, ignore_load_warnings=True)
    except hou.LoadWarning:
        pass
    hou.takes.setCurrentTake(hou.takes.rootTake())
    gen = hou.node(GEN)
    if gen is None:
        raise RuntimeError("no %s in %s" % (GEN, path(root)))
    if building:
        apply(gen, building)
    return hou.node(OBJ), gen


def apply(gen, building):
    """Defaults, then the values of presets/<building>.json (the hip's own hou.session.bldg_apply)."""
    import hou
    return hou.session.bldg_apply(gen, building)


def game_take():
    import hou
    return [t for t in hou.takes.rootTake().children() if t.name() == "game"][0]
