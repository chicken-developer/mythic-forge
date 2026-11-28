"""Build the Kingdom BLOCKOUT level in TDKProps from the two layout references in Assets/img_refs
(Map.jpg = district plan, Map_Overview.png = tiers and scale).

Run in the full Unreal editor (not a commandlet):
  UnrealEditor.exe <repo>/TDGAssets/TDKProps.uproject -ExecutePythonScript="<this file>"
or, with the project already open: Output Log > Cmd > py "<this file>"
Run Tools/Kingdom/export_hip_buildings.py with hython first (run_kingdom_blockout.bat does both).

Reads   SourceAssets/Kingdom/{manifest.json, kingdom_layout.json, SM_KD_Terrain.glb, SM_KD_Calib.glb}
        SourceAssets/KingdomBlockout/<asset>/{SM_<asset>_BLK.fbx, blockout.json}   (buildings from Assets/hip)
        Tools/Kingdom/kingdom_config.json
Creates /Game/Kingdom/Meshes/terrain      terrain with the 0 / +2 / +4 m tiers, roads, plots, cliffs (glTF import)
        /Game/Kingdom/Buildings           SM_<asset>_BLK, no textures: one flat base colour per material slot
        /Game/Kingdom/Materials           M_KD_* flat colours
        /Game/Kingdom/Maps/L_Kingdom_Main new level; an existing one only has its own "Kingdom" actors replaced
Places  the buildings on the district plots (kingdom_place.py) and every other prop as a scaled
        /Engine/BasicShapes actor (walls, towers, gates, fountain, lighthouse, piers, trees, sea),
        sun / sky / fog, a PlayerStart inside the north gate and six cameras.
Writes  RenderTests/Kingdom/report.json, placed_buildings.json and, when "captures" is true, kingdom_<view>.png.
Does not touch the project settings or any asset outside /Game/Kingdom.
"""
from pathlib import Path
import importlib
import json
import math
import random
import subprocess
import sys
import time
import traceback
import unreal as u

HERE = Path(__file__).resolve().parent
P = HERE.parents[1]                                          # <repo>/TDGAssets
sys.path.insert(0, str(HERE))
import kingdom_place                                         # noqa: E402

importlib.reload(kingdom_place)                              # a second run in the same editor session picks up edits

SRC = P / "SourceAssets/Kingdom"
BLD = P / "SourceAssets/KingdomBlockout"
OUT = P / "RenderTests/Kingdom"
OUT.mkdir(parents=True, exist_ok=True)
CFG = json.loads((HERE / "kingdom_config.json").read_text(encoding="utf-8"))
MAN = json.loads((SRC / "manifest.json").read_text(encoding="utf-8"))
LAY = json.loads((SRC / "kingdom_layout.json").read_text(encoding="utf-8"))
MAP = CFG.get("map", "/Game/Kingdom/Maps/L_Kingdom_Main")
ROOT = "/Game/Kingdom"
EXPORT_VERSION = 5                                           # keep in step with export_hip_buildings.py
QUALITY = CFG.get("building_quality", "high")
NEUTRAL_MAP = "/Game/HBuildGame/Maps/L_HBuildGame_Review"   # opened while the Kingdom level's assets are replaced
ENV = CFG.get("environment", {}) if CFG.get("environment", {}).get("enabled") else {}
AT = u.AssetToolsHelpers.get_asset_tools()
ML = u.MaterialEditingLibrary
EAL = u.EditorAssetLibrary
EA = u.get_editor_subsystem(u.EditorActorSubsystem)
LE = u.get_editor_subsystem(u.LevelEditorSubsystem)
report = {"status": "running", "engine": u.SystemLibrary.get_engine_version(), "map": MAP, "steps": [],
          "meshes": {}, "captures": [], "warnings": []}


def save_report():
    (OUT / "report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")


def step(msg):
    report["steps"].append(msg)
    print("KINGDOM", msg)
    save_report()


def warn(msg):
    report["warnings"].append(msg)
    print("KINGDOM WARNING", msg)


def finish(status, quit_editor=True):
    report["status"] = status
    save_report()
    if quit_editor and CFG.get("quit", True):
        u.SystemLibrary.quit_editor()


# ------------------------------------------------------------------ assets
def static_meshes_in(folder):
    found = []
    for path in EAL.list_assets(folder, recursive=True, include_folder=False):
        a = u.load_asset(path.split(".")[0])
        if isinstance(a, u.StaticMesh):
            found.append(a)
    return found


def import_glb(key):
    info = MAN["meshes"][key]
    folder = "%s/Meshes/%s" % (ROOT, key)
    marker = OUT / ("imported_%s.json" % key)
    have = static_meshes_in(folder) if EAL.does_directory_exist(folder) else []
    if have and marker.exists() and json.loads(marker.read_text()).get("sha256") == info["sha256"]:
        return max(have, key=lambda m: m.get_num_triangles(0)), "kept"
    if EAL.does_directory_exist(folder):
        EAL.delete_directory(folder)
    t = u.AssetImportTask()
    for k, v in {"filename": str(SRC / info["file"]), "destination_path": folder, "destination_name": info["asset"],
                 "automated": True, "save": True, "replace_existing": True}.items():
        t.set_editor_property(k, v)
    AT.import_asset_tasks([t])
    have = static_meshes_in(folder)
    if not have:
        raise RuntimeError("glTF import produced no static mesh: %s" % info["file"])
    mesh = max(have, key=lambda m: m.get_num_triangles(0))
    marker.write_text(json.dumps({"sha256": info["sha256"], "asset": mesh.get_path_name()}), encoding="utf-8")
    return mesh, "imported"


def material(name):
    col = MAN["palette_linear"].get(name, [0.5, 0.5, 0.5])
    path = "%s/Materials/M_KD_%s" % (ROOT, name)
    mat = u.load_asset(path)
    if mat is not None:
        return mat
    mat = AT.create_asset("M_KD_" + name, ROOT + "/Materials", u.Material, u.MaterialFactoryNew())
    c = ML.create_material_expression(mat, u.MaterialExpressionConstant3Vector, -500, 0)
    c.set_editor_property("constant", u.LinearColor(col[0], col[1], col[2], 1.0))
    ML.connect_material_property(c, "", u.MaterialProperty.MP_BASE_COLOR)
    r = ML.create_material_expression(mat, u.MaterialExpressionConstant, -500, 180)
    r.set_editor_property("r", 0.12 if name == "water" else 0.8)
    ML.connect_material_property(r, "", u.MaterialProperty.MP_ROUGHNESS)
    if name == "crystal_blue":
        ML.connect_material_property(c, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    ML.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    return mat


def color_material(col):
    """Shared flat material per base colour (linear RGB)."""
    col = [min(max(float(c), 0.0), 1.0) for c in (col or [0.5, 0.5, 0.5])[:3]]
    name = "M_KD_C_%02X%02X%02X" % tuple(int(round(255 * c ** (1 / 2.2))) for c in col)
    mat = u.load_asset("%s/Materials/Buildings/%s" % (ROOT, name))
    if mat is not None:
        return mat
    mat = AT.create_asset(name, ROOT + "/Materials/Buildings", u.Material, u.MaterialFactoryNew())
    c = ML.create_material_expression(mat, u.MaterialExpressionConstant3Vector, -500, 0)
    c.set_editor_property("constant", u.LinearColor(col[0], col[1], col[2], 1.0))
    ML.connect_material_property(c, "", u.MaterialProperty.MP_BASE_COLOR)
    r = ML.create_material_expression(mat, u.MaterialExpressionConstant, -500, 180)
    r.set_editor_property("r", 0.8)
    ML.connect_material_property(r, "", u.MaterialProperty.MP_ROUGHNESS)
    ML.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    return mat


def import_building(asset, info):
    """FBX import with the same settings as Tools/HBuild/import_render.py; slots get flat base colours."""
    dest = ROOT + "/Buildings"
    name = "SM_%s_BLK" % asset
    path = dest + "/" + name
    marker = OUT / ("imported_building_%s.json" % asset)
    mesh = u.load_asset(path) if EAL.does_asset_exist(path) else None
    how = "kept"
    if mesh is None or not marker.exists() or json.loads(marker.read_text()).get("sha256") != info["fbx_sha256"]:
        if mesh is not None and not EAL.delete_asset(path):
            raise RuntimeError("cannot replace " + path)
        o = u.FbxImportUI()
        o.set_editor_property("import_mesh", True)
        o.set_editor_property("import_as_skeletal", False)
        o.set_editor_property("mesh_type_to_import", u.FBXImportType.FBXIT_STATIC_MESH)
        o.set_editor_property("automated_import_should_detect_type", False)
        o.set_editor_property("import_materials", False)
        o.set_editor_property("import_textures", False)
        d = o.get_editor_property("static_mesh_import_data")
        d.set_editor_property("combine_meshes", True)
        d.set_editor_property("generate_lightmap_u_vs", False)
        d.set_editor_property("auto_generate_collision", False)
        d.set_editor_property("normal_import_method", u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
        if CFG.get("building_nanite", True):
            try:
                d.set_editor_property("build_nanite", True)
            except Exception:
                pass
        t = u.AssetImportTask()
        for k, v in {"filename": str(BLD / asset / ("SM_%s_BLK.fbx" % asset)), "destination_path": dest,
                     "destination_name": name, "automated": True, "save": True, "replace_existing": True, "options": o}.items():
            t.set_editor_property(k, v)
        AT.import_asset_tasks([t])
        mesh = u.load_asset(path)
        if mesh is None:
            raise RuntimeError("FBX import failed: " + asset)
        marker.write_text(json.dumps({"sha256": info["fbx_sha256"]}), encoding="utf-8")
        how = "imported"
        if CFG.get("building_nanite", True):
            try:
                ns = mesh.get_editor_property("nanite_settings")
                if not ns.get_editor_property("enabled"):
                    ns.set_editor_property("enabled", True)
                    u.get_editor_subsystem(u.StaticMeshEditorSubsystem).set_nanite_settings(mesh, ns, True)
            except Exception:
                warn("could not turn Nanite on for %s" % asset)
    cols = info.get("colors_linear", {})
    for i, slot in enumerate(mesh.get_editor_property("static_materials")):
        nm = str(slot.get_editor_property("imported_material_slot_name") or slot.get_editor_property("material_slot_name"))
        mid = nm.split("/")[-1]
        mid = mid[2:] if mid.startswith("M_") else mid
        mesh.set_material(i, color_material(cols.get(mid)))
    body = mesh.get_editor_property("body_setup")
    if body:
        body.set_editor_property("collision_trace_flag", u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    EAL.save_loaded_asset(mesh)
    return mesh, how


def terrain_material(name):
    """Textured surface from the environment packs (kingdom_config.json -> environment.surfaces): base colour x tint
    and normal map on the terrain's planar UVs (4 m per tile). Falls back to the flat colour."""
    spec = ENV.get("surfaces", {}).get(name)
    if not spec:
        return material(name), "flat"
    base = u.load_asset(spec["base"]) if EAL.does_asset_exist(spec["base"]) else None
    if base is None:
        warn("texture missing for %s: %s" % (name, spec["base"]))
        return material(name), "flat"
    nrm = u.load_asset(spec["normal"]) if spec.get("normal") and EAL.does_asset_exist(spec["normal"]) else None
    mname = "M_KD_T_" + name
    path = "%s/Materials/Terrain/%s" % (ROOT, mname)
    mat = u.load_asset(path) if EAL.does_asset_exist(path) else None
    if mat is None:
        mat = AT.create_asset(mname, ROOT + "/Materials/Terrain", u.Material, u.MaterialFactoryNew())
    else:
        ML.delete_all_material_expressions(mat)
    uv = ML.create_material_expression(mat, u.MaterialExpressionTextureCoordinate, -1100, 0)
    til = float(ENV.get("uv_tiling", 1.0))
    uv.set_editor_property("u_tiling", til)
    uv.set_editor_property("v_tiling", til)
    t = ML.create_material_expression(mat, u.MaterialExpressionTextureSample, -800, 0)
    t.set_editor_property("texture", base)
    ML.connect_material_expressions(uv, "", t, "UVs")
    tint = spec.get("tint", [1, 1, 1])
    c = ML.create_material_expression(mat, u.MaterialExpressionConstant3Vector, -800, 300)
    c.set_editor_property("constant", u.LinearColor(tint[0], tint[1], tint[2], 1.0))
    m = ML.create_material_expression(mat, u.MaterialExpressionMultiply, -450, 100)
    ML.connect_material_expressions(t, "RGB", m, "A")
    ML.connect_material_expressions(c, "", m, "B")
    ML.connect_material_property(m, "", u.MaterialProperty.MP_BASE_COLOR)
    r = ML.create_material_expression(mat, u.MaterialExpressionConstant, -450, 400)
    r.set_editor_property("r", 0.85)
    ML.connect_material_property(r, "", u.MaterialProperty.MP_ROUGHNESS)
    if nrm is not None:
        n = ML.create_material_expression(mat, u.MaterialExpressionTextureSample, -800, 550)
        n.set_editor_property("texture", nrm)
        n.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        ML.connect_material_expressions(uv, "", n, "UVs")
        ML.connect_material_property(n, "RGB", u.MaterialProperty.MP_NORMAL)
    ML.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    return mat, "textured"


def export_missing_buildings():
    """Run hython on Tools/Kingdom/export_hip_buildings.py: first the generator HDA from the current sources,
    then every hip whose export is missing or was made by an older export version / other quality."""
    if not CFG.get("auto_export_buildings", True):
        return
    assets_root = P.parent / "Assets" / "Houdini"        # <repo>/Assets/Houdini (hip, hda, houdini_env.json)

    def stale(n):
        jf = BLD / n / "blockout.json"
        if not jf.exists():
            return True
        j = json.loads(jf.read_text(encoding="utf-8"))
        return j.get("export_version") != EXPORT_VERSION or j.get("quality") != QUALITY

    # a building that still has a preset file can be exported (the gothic ones were dropped on 2026-11-28:
    # their existing blockouts stay as they are)
    todo = [n for n in kingdom_place.ALL_MESHES if (assets_root / "presets" / (n + ".json")).exists()
            and (stale(n) or CFG.get("force_export"))]
    if not todo:
        return
    try:
        hython = json.loads((assets_root / "houdini_env.json").read_text(encoding="utf-8")).get("hython", "")
    except Exception:
        hython = ""
    if not hython or not Path(hython).exists():
        warn("hython not found (Assets/houdini_env.json): cannot export %d buildings" % len(todo))
        return
    flags = getattr(subprocess, "CREATE_NO_WINDOW", 0)
    script = str(HERE / "export_hip_buildings.py")
    # Nothing is built here: the buildings are the master hip (plain nodes), the export reads it as it is.
    master = assets_root / "hip" / "building_master.hip"
    report["generator_build"] = {"ok": master.exists(), "hip": str(master).replace("\\", "/"),
                                 "note": "master hip, edited in Houdini; nothing is built here"}
    if not master.exists():
        warn("master hip not found: %s" % master)
    log = {}
    for n in todo:
        t0 = time.time()
        try:
            r = subprocess.run([hython, script, str(assets_root), "--assets", n, "--quality", QUALITY],
                               capture_output=True, text=True, timeout=1800, creationflags=flags)
            ok = not stale(n)
            log[n] = {"ok": ok, "seconds": round(time.time() - t0, 1),
                      "tail": (r.stdout or "")[-300:] if ok else ((r.stdout or "") + (r.stderr or ""))[-1500:]}
        except Exception as e:
            log[n] = {"ok": False, "error": repr(e)}
        report["hython_export"] = log
        step("hython export %s: %s" % (n, "ok" if log[n].get("ok") else "FAILED"))


def assign_materials(mesh, key):
    names = MAN["meshes"][key]["materials"]
    slots = mesh.get_editor_property("static_materials")
    used = []
    for i, slot in enumerate(slots):
        label = str(slot.get_editor_property("imported_material_slot_name")) + " " + str(slot.get_editor_property("material_slot_name"))
        hit = [n for n in names if ("M_KD_" + n) in label]
        hit = max(hit, key=len) if hit else (names[i] if len(slots) == len(names) else None)
        if hit is None:
            warn("%s: slot %d (%s) has no palette match" % (key, i, label))
            continue
        if key == "terrain":
            mat, kind = terrain_material(hit)
            mesh.set_material(i, mat)
            used.append("%s (%s)" % (hit, kind))
        else:
            mesh.set_material(i, material(hit))
            used.append(hit)
    if key == "terrain":
        # the glTF importer turns Nanite on; its coarse fallback would also be the collision mesh
        try:
            ns = mesh.get_editor_property("nanite_settings")
            if ns.get_editor_property("enabled"):
                ns.set_editor_property("enabled", False)
                mesh.set_editor_property("nanite_settings", ns)
                u.get_editor_subsystem(u.StaticMeshEditorSubsystem).set_nanite_settings(mesh, ns, True)
        except Exception:
            warn("could not turn Nanite off on the terrain: %s" % traceback.format_exc().splitlines()[-1])
    body = mesh.get_editor_property("body_setup")
    if body:
        body.set_editor_property("collision_trace_flag", u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    EAL.save_loaded_asset(mesh)
    return used


def bounds_m(mesh):
    b = mesh.get_bounds()
    o, e = b.origin, b.box_extent
    return ([(o.x - e.x) / 100, (o.y - e.y) / 100, (o.z - e.z) / 100], [(o.x + e.x) / 100, (o.y + e.y) / 100, (o.z + e.z) / 100])


def calibrate(mesh):
    """The calibration mesh is an L: 100 m to the north, 50 m to the east, 20 m high. Its imported bounds tell
    which way the glTF importer turned the axes; the returned actor transform undoes that for every KD mesh."""
    mn, mx = bounds_m(mesh)
    sx, sy, sz = mx[0] - mn[0], mx[1] - mn[1], mx[2] - mn[2]
    k = 100.0 / max(sx, sy, 1e-6)
    if abs(sz * k - 20.0) > 1.0 or mn[2] * k < -1.0:
        raise RuntimeError("calibration mesh has an unexpected up axis: %s %s" % (mn, mx))
    if abs(sx * k - 100.0) < 1.0 and abs(sy * k - 50.0) < 1.0:
        s_n = 1.0 if mn[0] * k > -1.0 else -1.0
        s_e = 1.0 if mn[1] * k > -1.0 else -1.0
        m = ((s_n, 0.0), (0.0, s_e))                         # rows of M; columns = images of north, east
    elif abs(sy * k - 100.0) < 1.0 and abs(sx * k - 50.0) < 1.0:
        s_n = 1.0 if mn[1] * k > -1.0 else -1.0
        s_e = 1.0 if mn[0] * k > -1.0 else -1.0
        m = ((0.0, s_e), (s_n, 0.0))
    else:
        raise RuntimeError("calibration mesh has unexpected spans: %s %s" % (mn, mx))
    t = ((m[0][0], m[1][0]), (m[0][1], m[1][1]))             # inverse = transpose
    yaw = math.degrees(math.atan2(t[1][0], t[0][0]))
    det = t[0][0] * t[1][1] - t[0][1] * t[1][0]
    return {"yaw": yaw, "scale": [k, k * det, k], "imported_min_m": mn, "imported_max_m": mx,
            "identity": abs(yaw) < 0.01 and det > 0 and abs(k - 1.0) < 0.001}


# ------------------------------------------------------------------ level
def spawn(cls, label, loc, rot=None, folder="Kingdom"):
    a = EA.spawn_actor_from_class(cls, loc, rot or u.Rotator(roll=0.0, pitch=0.0, yaw=0.0))
    a.set_actor_label(label)
    a.set_folder_path(folder)
    return a


def V(x_m, y_m, z_m):
    return u.Vector(x_m * 100.0, y_m * 100.0, z_m * 100.0)


def look(eye, target):
    return u.MathLibrary.find_look_at_rotation(eye, target)


def building_transform(b, mesh, front_sign):
    """Houdini facade = +z side; after the FBX import that is local +Y (front_sign 1) or -Y (-1).
    The actor origin is the Houdini origin (ground floor level, footprint centre)."""
    o = mesh.get_bounds().origin
    fx, fy = b["fx"], b["fy"]
    yaw = math.atan2(-front_sign * fx, front_sign * fy)
    if CFG.get("front_flip", {}).get(b["mesh"]):
        yaw += math.pi
    c, s = math.cos(yaw), math.sin(yaw)
    lx = b["x"] * 100.0 - (o.x * c - o.y * s)
    ly = b["y"] * 100.0 - (o.x * s + o.y * c)
    # the floor is lifted a few cm above the plot so it is not coplanar with the terrain (the plinth goes 15 cm down)
    return u.Vector(lx, ly, b["z"] * 100.0 + float(CFG.get("building_lift_cm", 5))), \
        u.Rotator(roll=0.0, pitch=0.0, yaw=math.degrees(yaw))


SHAPES = {"cube": "/Engine/BasicShapes/Cube.Cube", "cylinder": "/Engine/BasicShapes/Cylinder.Cylinder",
          "cone": "/Engine/BasicShapes/Cone.Cone", "plane": "/Engine/BasicShapes/Plane.Plane",
          "sphere": "/Engine/BasicShapes/Sphere.Sphere"}


def spawn_prop(p, shapes):
    """Basic shapes are 100 cm across, centred on their pivot (the plane lies at z = 0)."""
    a = spawn(u.StaticMeshActor, p["label"], V(*p["loc"]), u.Rotator(roll=0.0, pitch=0.0, yaw=p["yaw"]), p["folder"])
    a.static_mesh_component.set_static_mesh(shapes[p["shape"]])
    a.set_actor_scale3d(u.Vector(p["size"][0], p["size"][1], p["size"][2]))
    a.static_mesh_component.set_material(0, material(p["mat"]))
    return a


jobs = []
state = {"i": 0, "next": 0.0, "pending": None}
handle = None


def stop_tick():
    if handle is not None:
        u.unregister_slate_post_tick_callback(handle)
    u.EditorPythonScripting.set_keep_python_script_alive(False)


def tick(delta):
    try:
        now = time.monotonic()
        if state["pending"] is not None:
            job = state["pending"]
            if job["file"].exists() and job["file"].stat().st_mtime >= state["start"]:
                report["captures"].append({"id": job["id"], "file": str(job["file"]), "resolution": list(job["size"]),
                                           "image_provenance": "unreal_engine_capture"})
                save_report()
                state.update(pending=None, i=state["i"] + 1, next=now + 1.0)
            elif now - state["asked"] > 180:
                raise RuntimeError("screenshot timed out: %s" % job["file"])
            return
        if now < state["next"]:
            return
        if state["i"] >= len(jobs):
            LE.save_current_level()
            stop_tick()
            finish("pass")
            return
        job = jobs[state["i"]]
        u.EditorLevelLibrary.set_level_viewport_camera_info(job["cam"].get_actor_location(), job["cam"].get_actor_rotation())
        state.update(pending=job, start=time.time(), asked=now)
        u.AutomationLibrary.take_high_res_screenshot(job["size"][0], job["size"][1], str(job["file"]), camera=job["cam"], delay=2.0)
    except Exception:
        report["error"] = traceback.format_exc()
        stop_tick()
        finish("fail")


def main():
    if Path(u.Paths.project_dir()).resolve() != P.resolve():
        raise RuntimeError("wrong Unreal project: " + u.Paths.project_dir())
    # leave the Kingdom level before touching its assets (a re-run starts with that level open)
    try:
        world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
        if world and MAP.split("/")[-1] in world.get_path_name() and EAL.does_asset_exist(NEUTRAL_MAP):
            LE.load_level(NEUTRAL_MAP)
    except Exception:
        warn("could not switch away from the Kingdom level before the import")
    # 1. terrain (glTF) + calibration of the importer's axes
    meshes, cal = {}, None
    try:
        for key in ("calib", "terrain"):
            mesh, how = import_glb(key)
            used = assign_materials(mesh, key)
            mn, mx = bounds_m(mesh)
            meshes[key] = mesh
            report["meshes"][key] = {"asset": mesh.get_path_name(), "import": how, "triangles": mesh.get_num_triangles(0),
                                     "expected_triangles": MAN["meshes"][key]["triangles"], "materials": used,
                                     "imported_bounds_min_m": mn, "imported_bounds_max_m": mx,
                                     "expected_bounds_min_m": MAN["meshes"][key]["bounds_min_m"],
                                     "expected_bounds_max_m": MAN["meshes"][key]["bounds_max_m"]}
            step("mesh %s: %s" % (key, how))
        cal = calibrate(meshes["calib"])
        report["calibration"] = cal
        step("calibration yaw %.1f scale %s" % (cal["yaw"], cal["scale"]))
    except Exception:
        cal = None
        report["terrain_error"] = traceback.format_exc()
        warn("terrain import failed: flat stand-in ground is used, the tiers are missing (see terrain_error)")

    # 2. buildings exported from Assets/hip (blockout: flat base colours, no textures)
    export_missing_buildings()
    lib, sizes, votes, binfo = {}, {}, [], {}
    for name in kingdom_place.ALL_MESHES:
        if name in CFG.get("skip_meshes", []):
            continue
        jf = BLD / name / "blockout.json"
        if not jf.exists() or not (BLD / name / ("SM_%s_BLK.fbx" % name)).exists():
            warn("building not exported yet: %s (run export_hip_buildings.py)" % name)
            continue
        info = json.loads(jf.read_text(encoding="utf-8"))
        mesh, how = import_building(name, info)
        bb = mesh.get_bounds()
        o, e = bb.origin, bb.box_extent
        lib[name] = mesh
        sizes[name] = (round(2 * e.x / 100, 2), round(2 * e.y / 100, 2))
        hz_c = info["bbox_min_m"][2] + info["bounds_m"][2] / 2.0
        if abs(hz_c) > 0.05 and abs(o.y) > 5.0:
            votes.append(1 if o.y * hz_c > 0 else -1)
        binfo[name] = {"import": how, "quality": info.get("quality"), "export_version": info.get("export_version"),
                       "generator": info.get("generator"),
                       "zfight_fix": info.get("zfight_fix"),
                       "triangles": mesh.get_num_triangles(0), "expected_triangles": info["triangles"],
                       "size_m_xyz": [round(2 * e.x / 100, 3), round(2 * e.y / 100, 3), round(2 * e.z / 100, 3)],
                       "houdini_size_m_xyz": info["bounds_m"]}
    report["buildings_imported"] = binfo
    if not lib:
        raise RuntimeError("no building found in %s: run Tools/Kingdom/export_hip_buildings.py with hython first" % BLD)
    mode = CFG.get("front_axis", "auto")
    front_sign = {"+Y": 1, "-Y": -1}.get(mode, 1 if sum(votes) >= 0 else -1)
    report["front_axis"] = {"mode": mode, "votes_plus_y": votes.count(1), "votes_minus_y": votes.count(-1),
                            "used": "+Y" if front_sign > 0 else "-Y"}
    step("%d building meshes ready, facade axis %s" % (len(lib), report["front_axis"]["used"]))

    # 3. level
    if EAL.does_asset_exist(MAP):
        if not LE.load_level(MAP):
            raise RuntimeError("cannot load " + MAP)
        for a in EA.get_all_level_actors():
            if str(a.get_folder_path()).startswith("Kingdom"):
                EA.destroy_actor(a)
        report["level"] = "existing level, Kingdom actors replaced"
    else:
        if not LE.new_level(MAP):
            raise RuntimeError("cannot create " + MAP)
        report["level"] = "new level"
    shapes = {k: u.load_asset(v) for k, v in SHAPES.items()}
    if cal is not None:
        a = spawn(u.StaticMeshActor, "KD_Terrain", u.Vector(0, 0, 0), u.Rotator(roll=0.0, pitch=0.0, yaw=cal["yaw"]), "Kingdom/Ground")
        a.static_mesh_component.set_static_mesh(meshes["terrain"])
        a.set_actor_scale3d(u.Vector(cal["scale"][0], cal["scale"][1], cal["scale"][2]))
    else:
        bx, by = LAY["bounds_m"]["x"], LAY["bounds_m"]["y"]
        spawn_prop({"shape": "cube", "label": "KD_Ground_StandIn", "folder": "Kingdom/Ground", "yaw": 0.0, "mat": "grass",
                    "loc": [(bx[0] + bx[1]) / 2, (by[0] + by[1]) / 2, -1.0], "size": [bx[1] - bx[0], by[1] - by[0], 2.0]}, shapes)

    placed = kingdom_place.place_buildings(LAY, sizes, seed=int(CFG.get("seed", 11)))
    per_plot, per_mesh = {}, {}
    for i, b in enumerate(placed):
        loc, r = building_transform(b, lib[b["mesh"]], front_sign)
        a = spawn(u.StaticMeshActor, "KD_P%02d_%s_%03d" % (b["plot"], b["mesh"], i), loc, r,
                  "Kingdom/Buildings/Plot_%02d_%s" % (b["plot"], b["zone"]))
        a.static_mesh_component.set_static_mesh(lib[b["mesh"]])
        per_plot[str(b["plot"])] = per_plot.get(str(b["plot"]), 0) + 1
        per_mesh[b["mesh"]] = per_mesh.get(b["mesh"], 0) + 1
        if b.get("fits_plot") is False:
            warn("%s is larger than the palace plot" % b["mesh"])
    report["buildings"] = {"count": len(placed), "per_plot": per_plot, "per_mesh": per_mesh}
    (OUT / "placed_buildings.json").write_text(json.dumps(placed, indent=1), encoding="utf-8")
    step("%d buildings placed" % len(placed))

    # props = basic shapes; sea and trees take the environment packs when they are in the project
    have_palace = any(b["zone"] == "palace" for b in placed)
    sea_mat = u.load_asset(ENV["sea_material"]) if ENV.get("sea_material") and EAL.does_asset_exist(ENV["sea_material"]) else None
    tree_meshes = [u.load_asset(p) for p in ENV.get("tree_meshes", []) if EAL.does_asset_exist(p)]
    tree_meshes = [m for m in tree_meshes if isinstance(m, u.StaticMesh)]
    rnd = random.Random(int(CFG.get("seed", 11)))
    lo, hi = ENV.get("tree_scale", [0.85, 1.25])
    n_props, n_skipped, n_trees = 0, 0, 0
    for p in LAY["props"]:
        if p.get("only_if_missing") == "palace_buildings" and have_palace:
            continue
        is_tree = "_Tree_" in p["label"]
        if is_tree and kingdom_place.blocked(placed, p["loc"][0], p["loc"][1]):
            n_skipped += 1
            continue
        if is_tree and tree_meshes:
            if p["label"].endswith("_Trunk"):
                ground = p["loc"][2] - p["size"][2] / 2.0 + 0.3
                a = spawn(u.StaticMeshActor, p["label"].replace("_Trunk", ""), V(p["loc"][0], p["loc"][1], ground - 0.1),
                          u.Rotator(roll=0.0, pitch=0.0, yaw=rnd.uniform(0.0, 360.0)), "Kingdom/Trees")
                a.static_mesh_component.set_static_mesh(rnd.choice(tree_meshes))
                k = rnd.uniform(lo, hi)
                a.set_actor_scale3d(u.Vector(k, k, k))
                a.set_actor_enable_collision(False)
                n_trees += 1
            continue
        a = spawn_prop(p, shapes)
        if p["shape"] == "plane" and sea_mat is not None:
            a.static_mesh_component.set_material(0, sea_mat)
        if p["shape"] == "plane" or is_tree:
            a.set_actor_enable_collision(False)
        n_props += 1
    report["props"] = {"basic_shape_actors": n_props, "tree_mesh_actors": n_trees,
                       "tree_parts_skipped_under_buildings": n_skipped,
                       "trees": "environment pack meshes" if tree_meshes else "basic shapes",
                       "sea": ENV.get("sea_material") if sea_mat is not None else "flat colour",
                       "palace": "landmark buildings" if have_palace else "basic-shape stand-in"}
    step("%d basic-shape props, %d trees placed" % (n_props, n_trees))

    # 4. light, sky, player start
    sun = spawn(u.DirectionalLight, "KD_Sun", V(0, 0, 60), u.Rotator(roll=0.0, pitch=-42.0, yaw=35.0), "Kingdom/Lighting")
    sun.light_component.set_editor_property("intensity", 6.0)
    sun.light_component.set_editor_property("atmosphere_sun_light", True)
    sky = spawn(u.SkyLight, "KD_SkyLight", V(0, 0, 50), None, "Kingdom/Lighting")
    sky.light_component.set_editor_property("real_time_capture", True)
    spawn(u.SkyAtmosphere, "KD_SkyAtmosphere", V(0, 0, 0), None, "Kingdom/Lighting")
    for cls, label in ((getattr(u, "ExponentialHeightFog", None), "KD_Fog"), (getattr(u, "VolumetricCloud", None), "KD_Clouds")):
        if cls is not None:
            try:
                spawn(cls, label, V(0, 0, 5), None, "Kingdom/Lighting")
            except Exception:
                warn("could not spawn " + label)
    g = LAY["gates"]["north"]
    spawn(u.PlayerStart, "KD_PlayerStart_NorthGate", V(g[0] - 16.0, g[1], g[2] + 1.2),
          u.Rotator(roll=0.0, pitch=0.0, yaw=180.0), "Kingdom")
    # district labels for the art team
    for pid, plot in LAY["plots"].items():
        c = plot["center"]
        try:
            t = spawn(u.TextRenderActor, "KD_Label_%02d" % int(pid), V(c[0], c[1], c[2] + 30.0),
                      u.Rotator(roll=0.0, pitch=90.0, yaw=180.0), "Kingdom/Labels")
            t.text_render.set_editor_property("text", "%s  %s" % (pid, plot["zone"]))
            t.text_render.set_editor_property("world_size", 900.0)
            t.text_render.set_editor_property("horizontal_alignment", u.HorizTextAligment.EHTA_CENTER)
            t.set_is_temporarily_hidden_in_editor(True)
        except Exception:
            warn("label %s not created" % pid)
            break

    # 5. cameras
    c0 = V(-20, 0, 0)
    views = [("top", V(-30, 0, 620), V(-30, 0.01, 0), (2048, 2048), 55.0),
             ("key_south", V(-560, 40, 300), c0, (1920, 1080), 50.0),
             ("north_gate", V(g[0] + 110, g[1] - 30, 70), V(g[0] - 60, g[1], 5), (1920, 1080), 55.0),
             ("plaza", V(60, -45, 28), V(0, 0, 6), (1920, 1080), 70.0),
             ("harbor", V(-330, 330, 90), V(-150, 170, 0), (1920, 1080), 55.0),
             ("street", V(g[0] - 20.0, g[1], g[2] + 1.7), V(0, 0, 6), (1920, 1080), 80.0)]
    for cid, eye, tgt, size, fov in views:
        cam = spawn(u.CameraActor, "KD_CAM_" + cid, eye, look(eye, tgt), "Kingdom/Cameras")
        cam.camera_component.set_editor_property("field_of_view", fov)
        jobs.append({"id": cid, "cam": cam, "file": OUT / ("kingdom_%s.png" % cid), "size": size})
    LE.save_current_level()
    step("level saved: %s" % MAP)
    if not CFG.get("captures", True):
        jobs.clear()
    for cmd in ("Slate.bAllowThrottling 0", "r.ScreenPercentage 100", "r.Streaming.PoolSize 3000"):
        u.SystemLibrary.execute_console_command(None, cmd)
    try:
        perf = u.get_default_object(u.load_class(None, "/Script/UnrealEd.EditorPerformanceSettings"))
        perf.set_editor_property("bThrottleCPUWhenNotForeground", False)
    except Exception:
        warn("could not disable background CPU throttling")
    state["next"] = time.monotonic() + 45.0                   # let shaders / sky capture settle


try:
    main()
    u.EditorPythonScripting.set_keep_python_script_alive(True)
    handle = u.register_slate_post_tick_callback(tick)
except Exception:
    report["error"] = traceback.format_exc()
    finish("fail")
