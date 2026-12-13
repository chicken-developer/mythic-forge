"""The kit modules in Houdini (run with hython):

    hython tools/houdini/kit_preview.py [kit_id ...]

For every variant of every kit of the manifest (or the named kits):
  preview   its final mesh ('fbx', written by Maya) -> its 'preview' file: metres, s@mat_id per face, the palette's
            preview colour as Cd. kt::kit_place shows it in the viewport when Preview Detail = Kit Meshes.
  topology  the counters of the repository's topology check (AIAssistent/tools/hbuild/topoqa.py; rules:
            AIAssistent/skills/design-hda-building/references/topology-rules.md) on the kit's 'base': the MODELLED
            mesh, polygons as Maya left them. A kit with sculpted stone has a final mesh whose stone is decimated
            triangles (what Nanite gets); the rules of modelling are not counted on that.
  gallery   houdini/tests/kit_gallery.hip: every variant side by side (object kit_gallery, a working scene)
Writes houdini/tests/kit_topology.json. Exit 1 when a counter that must be 0 is not.
"""
import json
import os
import sys

import hou

sys.path.insert(0, os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")))
import ktpaths  # noqa: E402
ROOT = ktpaths.ASSETS
sys.path.insert(0, ktpaths.REPO_TOOLS)
from hbuild import polite, topoqa                            # noqa: E402

MUST_BE_ZERO = ("topo_curved_ngon", "topo_curved_tri", "topo_tri_zero", "topo_sliver", "topo_pole_curved")
LISTED = ("topo_faces", "topo_curved_faces", "topo_bevel_faces", "topo_tris", "topo_long_tri", "topo_density", "topo_stretch",
          "topo_pole6", "topo_bevel_taper", "topo_bevel_pinch", "topo_inline", "topo_redundant")


def load_kit(path, palette):
    """An FBX of a kit as geometry in metres with s@mat_id and the palette's colour; and what the file carried."""
    g = hou.Geometry()
    g.loadFromFile(path)
    g.transform(hou.hmath.buildScale(0.01, 0.01, 0.01))
    mat = g.addAttrib(hou.attribType.Prim, "mat_id", "")
    colour = g.addAttrib(hou.attribType.Prim, "Cd", (1.0, 1.0, 1.0))
    source = g.findPrimAttrib("shop_materialpath")
    for prim in g.prims():
        name = prim.attribValue(source).split("/")[-1] if source else ""
        name = name[2:] if name.startswith("M_") else name
        prim.setAttribValue(mat, name)
        prim.setAttribValue(colour, tuple(palette.get(name, {}).get("preview", (1.0, 0.0, 1.0))))
    has = {"vertex_colour": g.findVertexAttrib("Cd") is not None, "alpha": g.findVertexAttrib("Alpha") is not None,
           "uv": g.findVertexAttrib("uv") is not None, "normals": g.findVertexAttrib("N") is not None}
    for a in list(g.vertexAttribs()) + list(g.pointAttribs()) + list(g.primAttribs()):
        if a.name() in ("Cd", "Alpha") and a.type() == hou.attribType.Vertex or a.name().startswith("fbx_") or a.name() == "name":
            a.destroy()
    return g, has


def main():
    polite.apply()
    wanted = [a for a in sys.argv[1:] if not a.startswith("-")]
    with open(ROOT + "/data/kit/kit_manifest.json", encoding="utf-8") as f:
        kits = [k for k in json.load(f)["kits"] if not wanted or k["kit_id"] in wanted]
    with open(ROOT + "/data/standards/palettes.json", encoding="utf-8") as f:
        palette = json.load(f)["town"]
    out_file = ktpaths.TESTS + "/kit_topology.json"
    report = json.load(open(out_file, encoding="utf-8")) if os.path.exists(out_file) and wanted else {}
    hou.hipFile.clear(suppress_save_prompt=True)
    hou.hipFile.setName(ktpaths.TESTS + "/kit_gallery.hip")      # $HIP of the file nodes below
    obj = hou.node("/obj").createNode("geo", "kit_gallery")
    scratch = hou.node("/obj").createNode("geo", "base_check")       # not kept in the gallery scene
    scratch_file = hou.text.expandString("$HOUDINI_TEMP_DIR") + "/kt_base_check.bgeo.sc"
    merge = obj.createNode("merge", "gallery")
    x, failed, order = 0.0, False, []
    for kit in kits:
        for variant in range(1, int(kit["variants"]) + 1):
            key = "%s/%02d" % (kit["kit_id"], variant)
            fbx = os.path.join(ROOT, kit["fbx"].format(v=variant)).replace(os.sep, "/")
            preview = os.path.join(ROOT, kit["preview"].format(v=variant)).replace(os.sep, "/")
            g, has = load_kit(fbx, palette)
            g.saveToFile(preview)
            node = obj.createNode("file", "%s_v%02d" % (kit["kit_id"], variant))
            node.parm("file").set("$HIP/../../" + kit["preview"].format(v=variant))
            box = g.boundingBox()
            final_tris = sum(len(prim.vertices()) - 2 for prim in g.prims())
            high = os.path.join(ROOT, kit["high"].format(v=variant)) if kit.get("high") else ""
            sculpted = bool(high) and os.path.exists(high)
            checked = node
            if sculpted:                                    # the rules are counted on the modelled mesh
                base, _has = load_kit(os.path.join(ROOT, kit["base"].format(v=variant)).replace(os.sep, "/"), palette)
                base.saveToFile(scratch_file)
                for old in scratch.children():
                    old.destroy()
                checked = scratch.createNode("file", "base")
                checked.parm("file").set(scratch_file)
                checked.parm("reload").pressButton()
            rep = topoqa.check(checked)
            stats = rep["stats"]
            fails = ["%s = %d" % (n, stats.get(n, 0)) for n in MUST_BE_ZERO if stats.get(n, 0)] + ["check: " + e[:160] for e in rep["errors"][:2]]
            report[key] = {"checked": "base" if sculpted else "fbx (= base)", "triangles": stats.get("topo_tris"), "final_triangles": final_tris,
                           "sculpted": sculpted, "must_be_zero": {n: stats.get(n, 0) for n in MUST_BE_ZERO},
                           "listed": {n: stats.get(n, 0) for n in LISTED}, "fbx_has": has,
                           "size_m": [round(v, 3) for v in box.sizevec()], "failures": fails}
            failed = failed or bool(fails)
            move = obj.createNode("xform", "place_%s_v%02d" % (kit["kit_id"], variant))
            move.setInput(0, node)
            move.parm("tx").set(x - box.minvec()[0])
            merge.setNextInput(move)
            node.setPosition(hou.Vector2(len(order) * 2.5, 0))
            move.setPosition(hou.Vector2(len(order) * 2.5, -1.2))
            order.append(key)
            x += box.sizevec()[0] + 1.0
            print("%-20s base %5d final %6d tris | curved n-gon %d tri %d | zero %d sliver %d long %d | pole curved %d any %d | bevel taper %d pinch %d | %s" % (
                key, stats.get("topo_tris", 0), final_tris, stats.get("topo_curved_ngon", 0), stats.get("topo_curved_tri", 0), stats.get("topo_tri_zero", 0),
                stats.get("topo_sliver", 0), stats.get("topo_long_tri", 0), stats.get("topo_pole_curved", 0), stats.get("topo_pole6", 0),
                stats.get("topo_bevel_taper", 0), stats.get("topo_bevel_pinch", 0), "ok" if not fails else "FAIL " + "; ".join(fails)), flush=True)
    with open(out_file, "w", encoding="utf-8", newline="\n") as f:
        json.dump(report, f, indent=1)
    scratch.destroy()
    if os.path.exists(scratch_file):
        os.remove(scratch_file)
    if not wanted:
        out = obj.createNode("null", "OUT_GALLERY")
        out.setInput(0, merge)
        merge.setPosition(hou.Vector2(len(order) * 1.25, -3.0))
        out.setPosition(hou.Vector2(len(order) * 1.25, -4.2))
        out.setDisplayFlag(True)
        out.setRenderFlag(True)
        note = obj.createStickyNote("readme")
        note.setText("Kit gallery (a working scene, written by tools/houdini/kit_preview.py): the final mesh of every kit variant, in the\n"
                     "manifest's order, left to right: " + ", ".join(order))
        note.setSize(hou.Vector2(16, 3))
        note.setPosition(hou.Vector2(0, 2))
        hou.hipFile.save(ktpaths.TESTS + "/kit_gallery.hip")
    return 1 if failed else 0


sys.exit(main())
