"""The Maya stage between the Houdini hip and the game engines (trial of 2026-12-01).

  hip (building_master.hip, its own ROP)  ->  TDGAssets/SourceAssets/HBuildGame/<b>/SM_<b>.fbx      (unchanged)
  bake    that FBX -> Assets/Maya/scenes/buildings/<b>.mb     one Maya scene per building: mesh SM_<b>, shaders
                                                              M_<mat_id> with the preset colours, UV set "tiling"
                                                              (the hip's metric UVs, untouched) and UV set "atlas"
                                                              (unique: Unfold3D + layout, for baked maps / lightmaps)
  export  the scene -> TDGAssets/SourceAssets/MayaGame/<b>/SM_<b>.fbx + maya.json   what an engine imports:
                                                              UV0 tiling, UV1 atlas, normals and vertex colours
                                                              compared with the hip's FBX, UV numbers (uvqa.py)

  mayapy AIAssistent/tools/maya/maya_stage.py project                 create / repair the Maya project (workspace.mel, folders)
  mayapy AIAssistent/tools/maya/maya_stage.py bake [building ...] [--force] [--atlas-px 2048]
  mayapy AIAssistent/tools/maya/maya_stage.py export [building ...]
  mayapy AIAssistent/tools/maya/maya_stage.py list

A scene an artist has saved since its bake is NOT baked over (its hash differs from the recorded one): `bake`
skips it and says so; `--force` replaces it. `export` always reads the scene as it is, so hand-made UV fixes
reach the engines. Numbers of every run: AIAssistent/docs/maya_stage.json.
"""
import hashlib
import json
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import mayalib      # noqa: E402
import uvqa         # noqa: E402

SCENES = mayalib.PROJECT + "/scenes/buildings"
OUT = os.path.join(mayalib.REPO, "TDGAssets", "SourceAssets", "MayaGame").replace("\\", "/")
STATE = os.path.join(mayalib.TOOLS, "..", "docs", "maya_stage.json")
FOLDERS = ("scenes", "scenes/buildings", "sourceimages", "data", "images")
RULES = {"scene": "scenes", "mayaAscii": "scenes", "mayaBinary": "scenes", "sourceImages": "sourceimages",
         "images": "images", "FBX": "data", "FBX export": "data", "fileCache": "data", "autoSave": "autosave"}


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def read_state():
    try:
        with open(STATE, encoding="utf-8") as f:
            return json.load(f)
    except (OSError, ValueError):
        return {"_doc": "Written by tools/maya/maya_stage.py: one entry per building, replaced at every bake / export.",
                "buildings": {}}


def write_state(state):
    with open(STATE, "w", encoding="utf-8", newline="\n") as f:
        json.dump(state, f, indent=1)
        f.write("\n")


def names():
    return sorted(d for d in os.listdir(mayalib.GAME_FBX) if os.path.isfile("%s/%s/SM_%s.fbx" % (mayalib.GAME_FBX, d, d)))


def project(cmds):
    """Assets/Maya as a Maya project: workspace.mel with the file rules, and the folders."""
    os.makedirs(mayalib.PROJECT, exist_ok=True)
    for folder in FOLDERS:
        os.makedirs(os.path.join(mayalib.PROJECT, folder), exist_ok=True)
    cmds.workspace(mayalib.PROJECT, openWorkspace=True)
    for rule, folder in RULES.items():
        cmds.workspace(fileRule=[rule, folder])
    cmds.workspace(saveWorkspace=True)
    return mayalib.PROJECT


def the_mesh(cmds):
    shapes = mayalib.mesh_shapes()
    if len(shapes) != 1:
        raise RuntimeError("expected one mesh, found %d: %s" % (len(shapes), shapes))
    return shapes[0]


def signature(shape):
    """Positions, face-vertex normals and face-vertex colours, per triangle corner, as numpy arrays."""
    import numpy as np
    import maya.api.OpenMaya as om
    sel = om.MSelectionList()
    sel.add(shape)
    fn = om.MFnMesh(sel.getDagPath(0))
    P, _uv, tv, mat = mayalib.arrays(shape)
    values = np.array([[n.x, n.y, n.z] for n in fn.getNormals(om.MSpace.kWorld)])
    _counts, ids = fn.getNormalIds()
    normals = values[np.array(ids, dtype=np.int64)].reshape(len(tv), 3, 3)
    colours = None
    if fn.getColorSetNames():
        colours = np.array([[c.r, c.g, c.b, c.a] for c in fn.getFaceVertexColors(fn.getColorSetNames()[0])]).reshape(len(tv), 3, 4)
    return {"P": P, "N": normals, "C": colours, "material": mat}


def compare(a, b):
    """Largest differences between two signatures (same triangle order expected)."""
    import numpy as np
    if a["P"].shape != b["P"].shape:
        return {"same_topology": False, "triangles": [int(len(a["P"])), int(len(b["P"]))]}
    out = {"same_topology": True,
           "position_max_mm": round(float(np.abs(a["P"] - b["P"]).max()) * 1000.0, 4),
           "normal_max_deg": round(float(np.degrees(np.arccos(np.clip(np.einsum("ijk,ijk->ij", a["N"], b["N"]), -1, 1))).max()), 3),
           "materials_same": bool((a["material"] == b["material"]).all())}
    if a["C"] is not None and b["C"] is not None:
        out["colour_max"] = round(float(np.abs(a["C"] - b["C"]).max()), 5)
    else:
        out["colour_max"] = None
    return out


def uv_numbers(shape, atlas_px):
    uv_m, grain = mayalib.material_table()
    P, UV, TV, M = mayalib.arrays(shape, "tiling")
    out = {"tiling": uvqa.measure(P, UV, TV, M, uv_m, grain)["all"]}
    Pa, UVa, _tv, _m = mayalib.arrays(shape, "atlas")
    out["atlas"] = uvqa.measure_atlas(Pa, UVa, 1024, atlas_px)
    return out


def dress(cmds, name):
    """Names and colours an artist can read: SM_<building>, M_<mat_id> with the preset colour."""
    shape = the_mesh(cmds)
    transform = cmds.listRelatives(shape, parent=True, fullPath=True)[0]
    transform = cmds.rename(transform, "SM_" + name)
    shape = cmds.listRelatives(transform, shapes=True, fullPath=True)[0]
    colours = {}
    try:
        with open("%s/%s/game.json" % (mayalib.GAME_FBX, name), encoding="utf-8") as f:
            colours = json.load(f).get("colours_linear", {})
    except (OSError, ValueError):
        pass
    for sg in sorted(set(cmds.listConnections(shape, type="shadingEngine") or [])):
        mat_id = mayalib.mat_id_of(sg)
        shader = (cmds.listConnections(sg + ".surfaceShader") or [None])[0]
        if shader:
            if shader != "M_" + mat_id:
                shader = cmds.rename(shader, "M_" + mat_id)
            if mat_id in colours and cmds.attributeQuery("color", node=shader, exists=True):
                cmds.setAttr(shader + ".color", *colours[mat_id], type="double3")
        if sg != "M_%sSG" % mat_id:
            cmds.rename(sg, "M_%sSG" % mat_id)
    return shape


def non_manifold(cmds, shape):
    def count(**flag):
        return len(cmds.ls(cmds.polyInfo(shape, **flag) or [], flatten=True))
    return {"vertices": count(nonManifoldVertices=True), "edges": count(nonManifoldEdges=True),
            "uvs": count(nonManifoldUVs=True), "lamina_faces": count(laminaFaces=True)}


def make_atlas(cmds, shape, px, snapshot=None):
    """UV set "tiling" = what the hip made; UV set "atlas" = its shells unfolded and packed into 0-1.

    Unfold3D refuses a mesh with non-manifold vertices or UVs (the hip's game mesh has some: pieces that
    touch in one point), so Maya's Cleanup splits them first. That adds vertices; it moves nothing.
    """
    import maya.mel as mel
    found = non_manifold(cmds, shape)
    vertices_before = cmds.polyEvaluate(shape, vertex=True)
    if found["vertices"] or found["edges"] or found["uvs"]:
        cmds.select(shape, replace=True)
        # Mesh > Cleanup: non-manifold geometry, "cleanup only" (no conform of normals); nothing else ticked
        mel.eval('polyCleanupArgList 4 { "0","1","0","0","0","0","0","0","0","1e-05","0","1e-05","0","1e-05","0","2","0","0" }')
        cmds.delete(shape, constructionHistory=True)
    left = non_manifold(cmds, shape)
    sets = cmds.polyUVSet(shape, q=True, allUVSets=True)
    if "tiling" not in sets:
        cmds.polyUVSet(shape, rename=True, uvSet=sets[0], newUVSet="tiling")
    if "atlas" in sets:
        cmds.polyUVSet(shape, delete=True, uvSet="atlas")
    cmds.polyUVSet(shape, copy=True, uvSet="tiling", newUVSet="atlas")
    cmds.polyUVSet(shape, currentUVSet=True, uvSet="atlas")
    faces = shape + ".f[*]"
    t0 = time.time()
    cmds.u3dUnfold(faces, ite=1, p=0, bi=1, tf=1, ms=1024, rs=0)
    t1 = time.time()
    cmds.u3dLayout(faces, res=px, scl=1, spc=2.0 / px, mar=2.0 / px, box=(0, 1, 0, 1))
    t2 = time.time()
    picture = None
    if snapshot:
        try:
            os.makedirs(os.path.dirname(snapshot), exist_ok=True)
            cmds.select(shape, replace=True)
            cmds.uvSnapshot(name=snapshot, xResolution=2048, yResolution=2048, overwrite=True, fileFormat="png",
                            antiAliased=True, uvSetName="atlas")
            picture = os.path.relpath(snapshot, mayalib.REPO).replace("\\", "/")
        except Exception as e:      # noqa: BLE001  (a picture for people, not a result)
            picture = "failed: %s" % str(e).strip().splitlines()[0][:120]
    cmds.polyUVSet(shape, currentUVSet=True, uvSet="tiling")
    cmds.delete(shape, constructionHistory=True)
    return {"unfold_s": round(t1 - t0, 1), "layout_s": round(t2 - t1, 1), "non_manifold_found": found,
            "non_manifold_left": left, "vertices_before": vertices_before,
            "vertices_after": cmds.polyEvaluate(shape, vertex=True), "uv_shells": cmds.polyEvaluate(shape, uvShell=True),
            "snapshot": picture}


def export_fbx(cmds, shape, path):
    import maya.mel as mel
    os.makedirs(os.path.dirname(path), exist_ok=True)
    cmds.select(cmds.listRelatives(shape, parent=True, fullPath=True)[0], replace=True)
    # no smoothing groups: the normals are written as they are (locked, authored in the hip), and working the
    # groups out of 50,000 hard-edged triangles took Maya more than 14 minutes in the first trial
    for line in ("FBXResetExport", "FBXExportSmoothingGroups -v false", "FBXExportHardEdges -v false",
                 "FBXExportTangents -v false", "FBXExportSmoothMesh -v false", "FBXExportTriangulate -v false",
                 "FBXExportInAscii -v false", "FBXExportEmbeddedTextures -v false", "FBXExportCameras -v false",
                 "FBXExportLights -v false", "FBXExportSkins -v false", "FBXExportShapes -v false",
                 "FBXExportConstraints -v false", "FBXExportInputConnections -v false", "FBXExportUpAxis y",
                 "FBXExportFileVersion -v FBX202000", 'FBXExport -f "%s" -s' % path):
        mel.eval(line)


def bake(cmds, name, state, force=False, atlas_px=2048):
    source = "%s/%s/SM_%s.fbx" % (mayalib.GAME_FBX, name, name)
    scene = "%s/%s.mb" % (SCENES, name)
    old = state["buildings"].get(name, {})
    if os.path.exists(scene) and not force:
        if old.get("scene_sha256") and sha256(scene) != old["scene_sha256"]:
            print("%-26s scene was saved by hand since its bake: NOT replaced (--force to replace)" % name, flush=True)
            return None
        if old.get("source_sha256") == sha256(source):
            print("%-26s up to date" % name, flush=True)
            return old
    t0 = time.time()
    cmds.file(new=True, force=True)
    cmds.file(source, i=True, type="FBX", ignoreVersion=True, options="fbx")
    shape = dress(cmds, name)
    before = signature(shape)
    timing = make_atlas(cmds, shape, atlas_px, "%s/images/uv/%s_atlas.png" % (mayalib.PROJECT, name))
    after = signature(shape)
    os.makedirs(SCENES, exist_ok=True)
    cmds.fileInfo("tdg_source_fbx", os.path.relpath(source, mayalib.REPO).replace("\\", "/"))
    cmds.fileInfo("tdg_source_sha256", sha256(source))
    cmds.file(rename=scene)
    cmds.file(save=True, type="mayaBinary", force=True)
    entry = {
        "source_fbx": os.path.relpath(source, mayalib.REPO).replace("\\", "/"), "source_sha256": sha256(source),
        "scene": os.path.relpath(scene, mayalib.REPO).replace("\\", "/"), "scene_sha256": sha256(scene),
        "scene_mb": round(os.path.getsize(scene) / 1e6, 2), "triangles": int(len(before["P"])),
        "atlas_px": atlas_px, "bake_seconds": round(time.time() - t0, 1), "atlas": timing,
        "scene_vs_source": compare(before, after), "uv": uv_numbers(shape, atlas_px),
        "baked": time.strftime("%Y-%m-%dT%H:%M:%S"),
    }
    state["buildings"][name] = entry
    print("%-26s baked: %d triangles, atlas %s, scene %.1f MB, %.0f s" % (
        name, entry["triangles"], json.dumps(entry["uv"]["atlas"]), entry["scene_mb"], entry["bake_seconds"]), flush=True)
    return entry


def export(cmds, name, state):
    scene = "%s/%s.mb" % (SCENES, name)
    if not os.path.exists(scene):
        print("%-26s no scene: bake it first" % name, flush=True)
        return None
    entry = state["buildings"].setdefault(name, {})
    source = "%s/%s/SM_%s.fbx" % (mayalib.GAME_FBX, name, name)
    target = "%s/%s/SM_%s.fbx" % (OUT, name, name)
    t0 = time.time()
    cmds.file(new=True, force=True)
    cmds.file(source, i=True, type="FBX", ignoreVersion=True, options="fbx")
    hip = signature(the_mesh(cmds))
    cmds.file(scene, open=True, force=True)
    shape = the_mesh(cmds)
    atlas_px = int(entry.get("atlas_px", 2048))
    uv = uv_numbers(shape, atlas_px)
    t1 = time.time()
    export_fbx(cmds, shape, target)
    write_seconds = round(time.time() - t1, 1)
    cmds.file(new=True, force=True)                           # read back what was written, as an engine would
    cmds.file(target, i=True, type="FBX", ignoreVersion=True, options="fbx")
    back = the_mesh(cmds)
    written = signature(back)
    sets = cmds.polyUVSet(back, q=True, allUVSets=True)
    result = {
        "fbx": os.path.relpath(target, mayalib.REPO).replace("\\", "/"), "fbx_sha256": sha256(target),
        "fbx_mb": round(os.path.getsize(target) / 1e6, 2), "scene_edited_by_hand": sha256(scene) != entry.get("scene_sha256"),
        "uv_sets_in_fbx": sets, "fbx_vs_hip": compare(hip, written), "uv": uv,
        "export_seconds": round(time.time() - t0, 1), "fbx_write_seconds": write_seconds,
        "exported": time.strftime("%Y-%m-%dT%H:%M:%S"),
    }
    entry["export"] = result
    with open(os.path.join(os.path.dirname(target), "maya.json"), "w", encoding="utf-8", newline="\n") as f:
        json.dump(result, f, indent=1)
    print("%-26s exported: UV sets %s, against the hip's FBX %s, %.0f s" % (
        name, sets, json.dumps(result["fbx_vs_hip"]), result["export_seconds"]), flush=True)
    return result


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    atlas_px = 2048
    if "--atlas-px" in sys.argv:
        value = sys.argv[sys.argv.index("--atlas-px") + 1]
        atlas_px = int(value)
        args.remove(value)
    if not args or args[0] not in ("project", "bake", "export", "list"):
        raise SystemExit(__doc__)
    if args[0] == "list":
        for n in names():
            print(n)
        return
    cmds = mayalib.start()
    code = 0
    try:
        if args[0] == "project":
            print("Maya project:", project(cmds))
        else:
            if not os.path.exists(os.path.join(mayalib.PROJECT, "workspace.mel")):
                project(cmds)
            state = read_state()
            for name in args[1:] or names():
                try:
                    if args[0] == "bake":
                        bake(cmds, name, state, "--force" in sys.argv, atlas_px)
                    else:
                        export(cmds, name, state)
                except Exception as e:      # noqa: BLE001  (one building failing must not lose the others)
                    code = 1
                    print("%-26s !! %s: %s" % (name, type(e).__name__, e), flush=True)
                write_state(state)
    finally:
        mayalib.finish(code)


if __name__ == "__main__":
    main()
