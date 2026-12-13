"""Where the fortification lives (2026-11-29): ONE hip of its own, with the network as plain nodes (no HDA).

  <root>/hip/fortification_master.hip
        /obj/fortification/generator       subnet: walls, towers, gates, watchtower, the ring along a curve.
                                           Tab "Fortification": menu of the files in <root>/presets/fortification
                                           (one per piece), save to the file, export
        /obj/fortification_ring            the curves of the ring (wall line, tower points, gate points)
        /obj/fortification_game_fbx        what the FBX ROP reads (centimetres)
        /out/export_fortification_game     FBX ROP
        hou.session.fort_*                 the Python behind the tab (stored in the hip: Python Source Editor)
  <root>/presets/fortification/<piece>.json   the values of one piece

The network is edited in Houdini and saved with the hip; no script builds it. The tools open the hip read-only,
choose a piece with `load(root, piece)` and never save it. The buildings are another hip: hbuild/master.py.
"""
import glob
import os

FILE = "hip/fortification_master.hip"
PRESETS = "presets/fortification"
OBJ = "/obj/fortification"
GEN = OBJ + "/generator"
OUT = OBJ + "/OUT"
QA = GEN + "/OUT_QA"
ROP = "/out/export_fortification_game"
EXPORT_SOP = "/obj/fortification_game_fbx/metres_to_cm"


def _root(root):
    return str(root).replace("\\", "/").rstrip("/")


def path(root):
    return _root(root) + "/" + FILE


def names(root):
    """The pieces: the preset files of <root>/presets/fortification."""
    return [os.path.splitext(os.path.basename(f))[0] for f in sorted(glob.glob("%s/%s/*.json" % (_root(root), PRESETS)))]


def load(root, piece=None):
    """Open the hip (in memory, never saved here) and choose a piece. Returns (geo, generator)."""
    import hou
    hou.hipFile.clear(suppress_save_prompt=True)
    try:
        hou.hipFile.load(path(root), suppress_save_prompt=True, ignore_load_warnings=True)
    except hou.LoadWarning:
        pass
    gen = hou.node(GEN)
    if gen is None:
        raise RuntimeError("no %s in %s" % (GEN, path(root)))
    if piece:
        apply(gen, piece)
    return hou.node(OBJ), gen


def apply(gen, piece):
    """Defaults, then the values of presets/fortification/<piece>.json (the hip's own hou.session.fort_apply)."""
    import hou
    return hou.session.fort_apply(gen, piece)
