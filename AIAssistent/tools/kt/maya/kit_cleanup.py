"""Maya step of the kit modules (standard, 7.2), run with mayapy:

    mayapy tools/maya/kit_cleanup.py [kit_id ...]

For every variant of every kit of data/kit/kit_manifest.json (or the named kits):
  reads   its 'blockout' FBX: the unbevelled solids Houdini wrote, each named <level>__<mat_id>__<part>
          (A flat and hard, B round; a 0 after the letter = its edges are left as they are)
  does    per solid: weld, bevel of the hard edges (real geometry, one width along the whole solid: rule 4.2;
          width from standards.kit, never more than a share of the solid's thinnest side), soft edges up to
          standards.kit.soft_angle_deg, UVs (automatic projection from six sides, every shell then relaxed by
          Unfold3D to its true shape and scaled to standards.uv.tiling_m_per_uv; a mirrored shell is turned
          over), shader M_<mat_id>
  writes  its 'maya' scene: group blockout_grp (the solids as they came, hidden: rule 4.4, the bevel can be taken
          off again), group solids_grp (cleaned, bevel history kept), and the mesh SM_... (the solids united)
          its 'base': SM_... as polygons with a colour set (alpha 0.5 = neutral tone): the modelled mesh, the one
          the topology check reads. It is copied to 'fbx' (what Unreal imports) until tools/maya/kit_finish.py
          puts the sculpted stone in.
          its 'sculpt_base': the cleaned solids of the sculpted materials (data/kit/kit_sculpt.json) as one OBJ
  writes  kit/export/kit_cleanup.json: what was done per variant, with the checks of tools/maya/validate_kit.py
The solids of a kit stay separate closed shells sunk into each other: they are not united by a Boolean.
"""
import json
import os
import shutil
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import kitlib                                                # noqa: E402


def parse(name):
    """A__stone__wall -> ('A', 'stone', 'wall'); None for anything else."""
    parts = name.split("|")[-1].split("__")
    if len(parts) >= 3 and parts[0] in kitlib.LEVELS:
        return parts[0], parts[1], "__".join(parts[2:])
    return None


def shader(cmds, mat_id):
    """The shading group of the material M_<mat_id> (the FBX import may have brought the material already)."""
    name = "M_" + mat_id
    if not cmds.objExists(name):
        cmds.shadingNode("lambert", asShader=True, name=name)
    groups = cmds.listConnections(name + ".outColor", type="shadingEngine") or []
    if groups:
        return groups[0]
    group = cmds.sets(renderable=True, noSurfaceShader=True, empty=True, name=name + "SG")
    cmds.connectAttr(name + ".outColor", group + ".surfaceShader", force=True)
    return group


def clean_solid(cmds, node, level, standards, bevel_m):
    """Weld, bevel, soften and unwrap one solid. Returns what was done."""
    k = standards["kit"]
    shape = cmds.listRelatives(node, shapes=True, fullPath=True, noIntermediate=True)[0]
    cmds.makeIdentity(node, apply=True, translate=True, rotate=True, scale=True)
    cmds.polyNormalPerVertex(shape, unFreezeNormal=True)
    cmds.polyMergeVertex(node, distance=0.002, alwaysMergeTwoVertices=True, constructionHistory=False)
    box = cmds.exactWorldBoundingBox(node)
    thinnest = min(box[3] - box[0], box[4] - box[1], box[5] - box[2]) / 100.0
    width = min(bevel_m, k["bevel_share_of_thinnest"] * thinnest)
    census = kitlib.edge_census(shape, k["hard_angle_deg"])
    done = {"hard_edges": len(census["hard"]), "bevel_m": 0.0, "open_before": census["open"], "nonmanifold_before": census["nonmanifold"]}
    if not level.endswith("0") and census["hard"] and width >= k["bevel_min_m"]:
        edges = ["%s.e[%d]" % (node, i) for i in census["hard"]]
        cmds.polyBevel3(edges, offset=width * 100.0, offsetAsFraction=False, segments=2 if width >= 0.006 else 1, depth=1.0, chamfer=True,
                        mitering=0, miterAlong=0, autoFit=True, worldSpace=True, smoothingAngle=30, subdivideNgons=True, mergeVertices=True,
                        mergeVertexTolerance=0.0001, constructionHistory=True)
        done["bevel_m"] = round(width, 4)
        # a flat n-gon the bevel leaves (the end of a swept bar, a face beside a kink) is fanned from its middle:
        # triangulated from a corner it would give needle triangles (rule 1.2)
        shape = cmds.listRelatives(node, shapes=True, fullPath=True, noIntermediate=True)[0]
        fn, _path = kitlib.fn_mesh(shape)
        ngons = ["%s.f[%d]" % (node, i) for i in range(fn.numPolygons) if fn.polygonVertexCount(i) > 4]
        if ngons:
            cmds.polyPoke(ngons, constructionHistory=True)
        done["ngons_fanned"] = len(ngons)
    cmds.polySoftEdge(node, angle=k["soft_angle_deg"], constructionHistory=True)
    cmds.polyAutoProjection(node + ".f[*]", layoutMethod=0, projectBothDirections=False, insertBeforeDeformers=True, createNewMap=False,
                            layout=0, scaleMode=0, optimize=1, planes=6, percentageSpace=0.2, worldSpace=True, constructionHistory=False)
    done["uv"] = "projection"
    try:                                                    # every shell of the projection relaxed to its true shape
        cmds.u3dUnfold(node + ".map[*]", iterations=2, pack=False, borderintersection=True, triangleflip=True, mapsize=1024, roomspace=0)
        done["uv"] = "projection + unfold3d"
    except Exception as error:                              # the projection stays
        done["uv_note"] = str(error)[:120]
    done["uv_shells"] = kitlib.metric_uvs(cmds, node, standards["uv"]["tiling_m_per_uv"] * 100.0)
    shape = cmds.listRelatives(node, shapes=True, fullPath=True, noIntermediate=True)[0]
    after = kitlib.edge_census(shape, k["hard_angle_deg"])
    faces = kitlib.face_census(shape)
    done.update(open_edges=after["open"], nonmanifold_edges=after["nonmanifold"], ngons=faces["ngons"], curved_ngons=faces["curved_ngons"],
                curved_tris=faces["curved_tris"])
    return done


def check_mesh(cmds, mesh, kit, standards, sculpted=False):
    """The checks of validate_kit.py on a mesh in the scene. sculpted: the mesh holds decimated sculpted stone, which
    is triangles; rule 1.1 is then not a failure here (it is checked on the kit's 'base')."""
    shape = cmds.listRelatives(mesh, shapes=True, fullPath=True, noIntermediate=True)[0]
    box = cmds.exactWorldBoundingBox(mesh)
    lo, hi = [v / 100.0 for v in box[:3]], [v / 100.0 for v in box[3:]]
    faces = kitlib.face_census(shape)
    edges = kitlib.edge_census(shape, standards["kit"]["hard_angle_deg"])
    uv = kitlib.uv_numbers(cmds, mesh, standards["uv"]["tiling_m_per_uv"])
    slots = sorted(set(m for m in uv["materials"]))
    out = {"bounds_m": [[round(v, 3) for v in lo], [round(v, 3) for v in hi]], "faces": faces,
           "open_edges": edges["open"], "nonmanifold_edges": edges["nonmanifold"], "hard_edges_left": len(edges["hard"]),
           "materials": slots, "colour_sets": cmds.polyColorSet(mesh, query=True, allColorSets=True) or [],
           "uv": {"all": uv["all"], "materials": {m: {key: v[key] for key in ("uv_m_median", "scale_off", "stretched", "stretch_p95", "mirrored", "zero_uv") if key in v}
                                                  for m, v in uv["materials"].items()}}}
    failures = []
    if faces["triangles"] > kit["tri_budget"]:
        failures.append("%d triangles, budget %d" % (faces["triangles"], kit["tri_budget"]))
    if edges["open"] or edges["nonmanifold"]:
        failures.append("%d open, %d non-manifold edges" % (edges["open"], edges["nonmanifold"]))
    if not sculpted and (faces["curved_ngons"] or faces["curved_tris"]):
        failures.append("%d n-gons, %d triangles on curved surfaces (rule 1.1)" % (faces["curved_ngons"], faces["curved_tris"]))
    if any(m not in kit["mat_ids"] for m in slots):
        failures.append("material slots %s, the kit allows %s" % (slots, kit["mat_ids"]))
    if abs(lo[1]) > 0.01:
        failures.append("the pivot is not on the bottom: lowest point at y = %.3f m" % lo[1])
    if uv["all"].get("zero_uv") or uv["all"].get("mirrored", 0) > 0.001:
        failures.append("UV: %s faces without area, mirrored share %s" % (uv["all"].get("zero_uv"), uv["all"].get("mirrored")))
    out["failures"] = failures
    return out


def cleanup(cmds, mel, kit, variant, standards, sculpt):
    t0 = time.time()
    src = kitlib.kit_file(kit, "blockout", variant)
    if not os.path.exists(src):
        raise RuntimeError("no blockout at %s: export it from the kit scene first" % src)
    cmds.file(new=True, force=True)
    cmds.currentUnit(linear="cm")
    mel.eval('FBXImport -f "%s"' % src)
    solids = []
    for shape in cmds.ls(type="mesh", long=True, noIntermediate=True):
        node = cmds.listRelatives(shape, parent=True, fullPath=True)[0]
        tag = parse(node)
        if tag is None:
            raise RuntimeError("%s: mesh '%s' is not named <level>__<mat_id>__<part>" % (src, node))
        solids.append((node, tag))
    cmds.group(empty=True, name="blockout_grp")
    cmds.group(empty=True, name="solids_grp")
    report = {"kit_id": kit["kit_id"], "variant": variant, "solids": {}, "bevelled_solids": 0}
    cleaned = []
    for node, (level, mat_id, part) in sorted(solids, key=lambda s: s[1][2]):
        node = cmds.parent(node, world=True)[0] if cmds.listRelatives(node, parent=True) else node.split("|")[-1]
        work = cmds.duplicate(node, name="%s__%s__%s_clean" % (level, mat_id, part))[0]
        cmds.parent(node, "blockout_grp")
        done = clean_solid(cmds, work, level, standards, float(kit.get("bevel_m", standards["kit"]["bevel_m"])))
        cmds.sets(work, edit=True, forceElement=shader(cmds, mat_id))
        cmds.parent(work, "solids_grp")
        cleaned.append(work)
        report["solids"][part] = dict(done, level=level, mat_id=mat_id)
        report["bevelled_solids"] += 1 if done["bevel_m"] else 0
    cmds.setAttr("blockout_grp.visibility", 0)
    name = kit["unreal_path"].format(v=variant).rsplit("/", 1)[1]
    copies = [cmds.duplicate(c)[0] for c in cleaned]
    mesh = cmds.polyUnite(copies, constructionHistory=False, mergeUVSets=1, name=name)[0] if len(copies) > 1 else cmds.rename(copies[0], name)
    if cmds.listRelatives(mesh, parent=True):
        mesh = cmds.parent(mesh, world=True)[0]
    cmds.delete(mesh, constructionHistory=True)
    for leftover in copies:
        if cmds.objExists(leftover) and leftover != mesh:
            cmds.delete(leftover)
    cmds.xform(mesh, pivots=(0, 0, 0), worldSpace=True)
    cmds.polyColorPerVertex(mesh, rgb=(0.0, 0.0, 0.0), alpha=0.5, colorDisplayOption=True)      # masks: none; A 0.5 = neutral tone
    report["mesh"] = check_mesh(cmds, mesh, kit, standards)
    scene = kitlib.kit_file(kit, "maya", variant)
    os.makedirs(os.path.dirname(scene), exist_ok=True)
    cmds.file(rename=scene)
    cmds.file(save=True, type="mayaAscii", force=True)
    stone = [c for c, (_n, (_l, mat_id, _p)) in zip(cleaned, sorted(solids, key=lambda s: s[1][2])) if mat_id in sculpt["mat_ids"]]
    report["sculpt_base"] = None
    if stone:                                    # the solids the sculpt step works on, as one OBJ with their UVs
        target = kitlib.kit_file(kit, "sculpt_base", variant)
        copies = [cmds.duplicate(c)[0] for c in stone]
        united = cmds.polyUnite(copies, constructionHistory=False, mergeUVSets=1, name="sculpt_base")[0] if len(copies) > 1 else copies[0]
        cmds.delete(united, constructionHistory=True)
        cmds.select(united, replace=True)
        cmds.file(target, force=True, options="groups=0;ptgroups=0;materials=0;smoothing=1;normals=1", type="OBJexport", exportSelected=True)
        faces = kitlib.face_census(cmds.listRelatives(united, shapes=True, fullPath=True, noIntermediate=True)[0])
        report["sculpt_base"] = {"file": os.path.relpath(target, kitlib.ROOT).replace(os.sep, "/"), "solids": len(stone),
                                 "polygons": faces["polygons"], "quads": faces["quads"], "tris": faces["tris"], "ngons": faces["ngons"]}
        cmds.delete(united)
        for leftover in copies:
            if cmds.objExists(leftover):
                cmds.delete(leftover)
    out = kitlib.kit_file(kit, "base", variant)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    kitlib.export_fbx(cmds, mel, mesh, out)
    final = kitlib.kit_file(kit, "fbx", variant)       # until the sculpt step replaces its stone, the kit IS its base
    os.makedirs(os.path.dirname(final), exist_ok=True)
    shutil.copyfile(out, final)
    report["base"] = os.path.relpath(out, kitlib.ROOT).replace(os.sep, "/")
    report["fbx"] = os.path.relpath(final, kitlib.ROOT).replace(os.sep, "/")
    report["seconds"] = round(time.time() - t0, 1)
    return report


def main():
    wanted = [a for a in sys.argv[1:] if not a.startswith("-")]
    standards = kitlib.load("standards", "standards.json")
    sculpt = kitlib.load("kit", "kit_sculpt.json")
    cmds, mel = kitlib.start()
    cmds.loadPlugin("objExport", quiet=True)
    out_file = os.path.join(kitlib.ROOT, "kit", "export", "kit_cleanup.json")
    reports = json.load(open(out_file, encoding="utf-8")) if os.path.exists(out_file) and wanted else {}
    failed = False
    for kit in kitlib.kits(wanted):
        for variant in range(1, int(kit["variants"]) + 1):
            key = "%s/%02d" % (kit["kit_id"], variant)
            try:
                rep = cleanup(cmds, mel, kit, variant, standards, sculpt)
            except Exception as error:
                rep = {"kit_id": kit["kit_id"], "variant": variant, "error": str(error)[:400], "mesh": {"failures": ["cleanup failed"]}}
            reports[key] = rep
            m = rep.get("mesh", {})
            failed = failed or bool(m.get("failures"))
            f = m.get("faces", {})
            print("%-20s %2d solids, %2d bevelled, %5s triangles (%s quads, %s tris, %s n-gons), uv stretch p95 %s, %ss  %s" % (
                key, len(rep.get("solids", {})), rep.get("bevelled_solids", 0), f.get("triangles"), f.get("quads"), f.get("tris"), f.get("ngons"),
                m.get("uv", {}).get("all", {}).get("stretch_p95"), rep.get("seconds"),
                "ok" if not m.get("failures") else "FAIL " + "; ".join(m["failures"]) + " " + rep.get("error", "")), flush=True)
            with open(out_file, "w", encoding="utf-8", newline="\n") as fh:
                json.dump(reports, fh, indent=1)
    kitlib.finish(1 if failed else 0)


if __name__ == "__main__":
    main()
