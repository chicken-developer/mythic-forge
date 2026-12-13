"""Last Maya step of the kit modules: the sculpted stone goes into the kit. Run with mayapy, after the sculpt step
(tools/blender/kit_sculpt.py for the time being):

    mayapy tools/maya/kit_finish.py [kit_id ...]

For every variant of every kit of data/kit/kit_manifest.json (or the named kits):
  with a 'high' file   opens its 'maya' scene, takes from solids_grp the cleaned solids of the materials that are
                       NOT sculpted (data/kit/kit_sculpt.json), imports 'high' (the full sculpt of the stone, with
                       the UVs of the base), reduces it to kit_sculpt.decimate.keep_ratio of its triangles (polyReduce:
                       UV borders and hard edges kept), gives it the stone shader and soft edges up to
                       standards.kit.soft_angle_deg, unites the two, colour set alpha 0.5, and writes 'fbx' (what
                       Unreal imports). The scene is not saved: it stays the modelled base.
  without one          'fbx' is a copy of 'base' (the kit has no sculpted material)
Writes kit/export/kit_finish.json with the checks of tools/maya/validate_kit.py. Exit 1 when a variant fails.
The decimated stone is triangles: rule 1.1 (no triangle on a curved surface) is a rule of the MODELLED mesh and is
checked on 'base'; on the final mesh the check keeps closed solids, bounds, budget, slots, UV and colour set.
"""
import json
import os
import shutil
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import kitlib                                                # noqa: E402
import kit_cleanup                                           # noqa: E402


def collapse_uv_slivers(cmds, node, rounds=4):
    """The reduction can leave a sliver triangle on a UV border whose three UVs lie on one line (surface, but no UV
    area: one smeared texel row). Its shortest edge is collapsed; the solid stays closed. Returns how many."""
    import maya.api.OpenMaya as om
    total = 0
    for _ in range(rounds):
        shape = cmds.listRelatives(node, shapes=True, fullPath=True, noIntermediate=True)[0]
        fn, path = kitlib.fn_mesh(shape)
        us, vs = fn.getUVs()
        points = fn.getPoints(om.MSpace.kWorld)
        edges = set()
        it = om.MItMeshPolygon(path)
        while not it.isDone():
            n = it.polygonVertexCount()
            if it.hasUVs() and it.getArea(om.MSpace.kWorld) > 1e-9:
                ids = [it.getUVIndex(i) for i in range(n)]
                area = 0.5 * abs(sum(us[ids[i]] * vs[ids[(i + 1) % n]] - us[ids[(i + 1) % n]] * vs[ids[i]] for i in range(n)))
                if area < 1e-10:                            # the limit of the UV measure (uvqa)
                    verts = it.getVertices()
                    local = min(range(n), key=lambda i: (points[verts[i]] - points[verts[(i + 1) % n]]).length())
                    edges.add(it.getEdges()[local])
            it.next()
        if not edges:
            break
        cmds.polyCollapseEdge(["%s.e[%d]" % (node, i) for i in sorted(edges)], constructionHistory=False)
        total += len(edges)
    return total


def finish(cmds, mel, kit, variant, standards, sculpt):
    t0 = time.time()
    final = kitlib.kit_file(kit, "fbx", variant)
    base = kitlib.kit_file(kit, "base", variant)
    high = kitlib.kit_file(kit, "high", variant)
    if not os.path.exists(base):
        raise RuntimeError("no base at %s: run kit_cleanup.py first" % base)
    os.makedirs(os.path.dirname(final), exist_ok=True)
    if not os.path.exists(high):
        shutil.copyfile(base, final)
        return {"kit_id": kit["kit_id"], "variant": variant, "sculpted": False, "fbx": os.path.relpath(final, kitlib.ROOT).replace(os.sep, "/")}
    if os.path.getmtime(high) < os.path.getmtime(kitlib.kit_file(kit, "sculpt_base", variant)):
        raise RuntimeError("'high' is older than its sculpt base: run the sculpt step again")
    cmds.file(kitlib.kit_file(kit, "maya", variant), open=True, force=True)
    cmds.currentUnit(linear="cm")
    name = kit["unreal_path"].format(v=variant).rsplit("/", 1)[1]
    if cmds.objExists(name):
        cmds.rename(name, name + "_base")
    parts = []
    for node in cmds.listRelatives("solids_grp", children=True, fullPath=True) or []:
        tag = kit_cleanup.parse(node)
        if tag and tag[1] not in sculpt["mat_ids"]:
            copy = cmds.duplicate(node)[0]
            parts.append(cmds.parent(copy, world=True)[0])
    new = cmds.file(high, i=True, type="OBJ", options="mo=1", returnNewNodes=True, ignoreVersion=True)
    shapes = [n for n in cmds.ls(new, type="mesh", long=True) if not cmds.getAttr(n + ".intermediateObject")]
    if len(shapes) != 1:
        raise RuntimeError("%d meshes in %s, one expected" % (len(shapes), high))
    stone = cmds.listRelatives(shapes[0], parent=True, fullPath=True)[0]
    if cmds.listRelatives(stone, parent=True):
        stone = cmds.parent(stone, world=True)[0]
    stone = cmds.rename(stone, "stone_sculpted")
    cmds.polyNormalPerVertex(stone, unFreezeNormal=True)
    cmds.polySoftEdge(stone, angle=standards["kit"]["soft_angle_deg"], constructionHistory=False)
    full, slivers = cmds.polyEvaluate(stone, triangle=True), 0
    keep = float(sculpt["decimate"]["keep_ratio"])
    if keep < 1.0:                                          # the creased corners are hard edges here: they are kept
        cmds.polyReduce(stone, version=1, termination=0, percentage=100.0 * (1.0 - keep), keepMapBorder=True, keepHardEdge=True, uvWeights=1.0,
                        keepQuadsWeight=0.0, triangulate=True, preserveTopology=True, constructionHistory=False)
        slivers = collapse_uv_slivers(cmds, stone)
        cmds.polySoftEdge(stone, angle=standards["kit"]["soft_angle_deg"], constructionHistory=False)
    cmds.sets(stone, edit=True, forceElement=kit_cleanup.shader(cmds, sculpt["mat_ids"][0]))
    stone_faces = cmds.polyEvaluate(stone, triangle=True)
    mesh = cmds.polyUnite(parts + [stone], constructionHistory=False, mergeUVSets=1, name=name)[0] if parts else cmds.rename(stone, name)
    if cmds.listRelatives(mesh, parent=True):
        mesh = cmds.parent(mesh, world=True)[0]
    cmds.delete(mesh, constructionHistory=True)
    for leftover in parts + [stone]:
        if cmds.objExists(leftover) and leftover != mesh:
            cmds.delete(leftover)
    cmds.xform(mesh, pivots=(0, 0, 0), worldSpace=True)
    cmds.polyColorPerVertex(mesh, rgb=(0.0, 0.0, 0.0), alpha=0.5, colorDisplayOption=True)
    report = {"kit_id": kit["kit_id"], "variant": variant, "sculpted": True, "sculpt_triangles": full, "stone_triangles": stone_faces, "uv_slivers_collapsed": slivers, "other_solids": len(parts),
              "mesh": kit_cleanup.check_mesh(cmds, mesh, kit, standards, sculpted=True)}
    kitlib.export_fbx(cmds, mel, mesh, final)
    report["fbx"] = os.path.relpath(final, kitlib.ROOT).replace(os.sep, "/")
    report["fbx_mb"] = round(os.path.getsize(final) / 1e6, 2)
    report["seconds"] = round(time.time() - t0, 1)
    return report


def main():
    wanted = [a for a in sys.argv[1:] if not a.startswith("-")]
    standards = kitlib.load("standards", "standards.json")
    sculpt = kitlib.load("kit", "kit_sculpt.json")
    cmds, mel = kitlib.start()
    cmds.loadPlugin("objExport", quiet=True)
    out_file = os.path.join(kitlib.ROOT, "kit", "export", "kit_finish.json")
    reports = json.load(open(out_file, encoding="utf-8")) if os.path.exists(out_file) and wanted else {}
    failed = False
    for kit in kitlib.kits(wanted):
        for variant in range(1, int(kit["variants"]) + 1):
            key = "%s/%02d" % (kit["kit_id"], variant)
            try:
                rep = finish(cmds, mel, kit, variant, standards, sculpt)
            except Exception as error:                      # noqa: BLE001
                rep = {"kit_id": kit["kit_id"], "variant": variant, "error": str(error)[:400], "mesh": {"failures": ["finish failed: %s" % str(error)[:200]]}}
            reports[key] = rep
            m = rep.get("mesh", {})
            failed = failed or bool(m.get("failures"))
            if rep.get("sculpted"):
                uv = m["uv"]["all"]
                print("%-20s sculpted stone %6d triangles + %2d solids = %6d of %6d, open %d, %s m per UV unit, stretch p95 %s, %ss  %s" % (
                    key, rep["stone_triangles"], rep["other_solids"], m["faces"]["triangles"], kit["tri_budget"], m["open_edges"],
                    uv.get("uv_m_median"), uv.get("stretch_p95"), rep.get("seconds"), "ok" if not m["failures"] else "FAIL " + "; ".join(m["failures"])), flush=True)
            else:
                print("%-20s %s" % (key, "no sculpted material: fbx = base" if not m.get("failures") else "FAIL " + "; ".join(m["failures"])), flush=True)
            with open(out_file, "w", encoding="utf-8", newline="\n") as fh:
                json.dump(reports, fh, indent=1)
    kitlib.finish(1 if failed else 0)


if __name__ == "__main__":
    main()
