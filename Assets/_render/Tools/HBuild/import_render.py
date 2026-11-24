"""Import a baked hbuild asset (LOW + HIGH FBX, baked normal map) into TDKProps and render it in a level.

Run in the full Unreal editor (not a commandlet), e.g.
  UnrealEditor.exe TDKProps.uproject -ExecutePythonScript="<this file>"
Request: RenderTests/HBuild/request.json
  {"asset": "med_tavern", "map": "/Game/HBuildToony/Maps/L_HBuildToony_Review", "dest_root": "/Game/HBuildToony",
   "textures": true, "quit": true}
  dest_root (default /Game/HBuild) is the content folder the asset goes into; the map is created when it does
  not exist yet. A second editor that has the destination assets loaded keeps their files locked: import into
  another dest_root / map, or close that editor first.
Reads   SourceAssets/HBuild/<asset>/{SM_<asset>_LOW.fbx, SM_<asset>_HIGH.fbx, T_<asset>_N.png, bake.json}
Creates /Game/HBuild/<asset>/: SM_<asset>_LOW, SM_<asset>_HIGH, T_<asset>_N, one material instance per slot
        (MI_<asset>_<mat>[_HIGH], parent /Game/HBuild/_Shared/M_HB_Atlas): base colour = a patch of the Toony
        Tiny RTS building atlas repeated over the metric UV set (UV1), chosen per material id in
        Tools/HBuild/atlas.json; ids without a patch (cloth) keep the preset colour; LOW instances add the
        baked normal map on UV0. "textures": false in the request gives the preset colours on every slot.
Places  LOW and HIGH side by side in the map (Outliner folder HBuild/<asset>) at the asset's spot from
        Tools/HBuild/layout.json ([x_m, y_m]; one spot per asset, so the assets do not stand in each other),
        adds a sun / sky only if the map has none, cameras CAM_<asset>_*, then high-res screenshots
        (camera actors, no Movie Render Queue)
        into RenderTests/HBuild/<asset>/ and report.json. Saves the map, quits when "quit" is true.
"""
from pathlib import Path
import json
import time
import traceback
import unreal as u

P = Path(__file__).resolve().parents[2]                     # .../Assets/_render
REQ = json.loads((P / "RenderTests/HBuild/request.json").read_text(encoding="utf-8"))
ASSET = REQ["asset"]
MAP = REQ.get("map", "/Game/Levels/NewMap")
SRC = P / "SourceAssets/HBuild" / ASSET
OUT = P / "RenderTests/HBuild" / ASSET
OUT.mkdir(parents=True, exist_ok=True)
ROOT = REQ.get("dest_root", "/Game/HBuild").rstrip("/")
DEST = ROOT + "/" + ASSET
AT = u.AssetToolsHelpers.get_asset_tools()
ML = u.MaterialEditingLibrary
SM = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
EA = u.get_editor_subsystem(u.EditorActorSubsystem)
LE = u.get_editor_subsystem(u.LevelEditorSubsystem)
BAKE = json.loads((SRC / "bake.json").read_text(encoding="utf-8"))
LAYOUT = json.loads((Path(__file__).resolve().parent / "layout.json").read_text(encoding="utf-8"))
ATLAS = json.loads((Path(__file__).resolve().parent / "atlas.json").read_text(encoding="utf-8"))
USE_TEX = bool(REQ.get("textures", True))
SHARED = ROOT + "/_Shared"
OFFSET = LAYOUT.get(ASSET, [0, 0])                          # metres, see layout.json
report = {"status": "running", "engine": u.SystemLibrary.get_engine_version(), "asset": ASSET, "map": MAP,
          "dest": DEST, "offset_m": OFFSET, "steps": [], "captures": []}


def save_report():
    (OUT / "report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")


def step(msg):
    report["steps"].append(msg)
    print("HBUILD", msg)
    save_report()


def import_task(path, name, options=None):
    t = u.AssetImportTask()
    for k, v in {"filename": str(path), "destination_path": DEST, "destination_name": name, "automated": True,
                 "save": True, "replace_existing": True}.items():
        t.set_editor_property(k, v)
    if options:
        t.set_editor_property("options", options)
    AT.import_asset_tasks([t])
    a = u.load_asset(DEST + "/" + name)
    if a is None:
        raise RuntimeError("import failed: %s" % path)
    return a


def import_mesh(fbx, name):
    path = DEST + "/" + name
    if u.EditorAssetLibrary.does_asset_exist(path) and not u.EditorAssetLibrary.delete_asset(path):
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
    mesh = import_task(fbx, name, o)
    s = SM.get_lod_build_settings(mesh, 0)
    s.set_editor_property("recompute_normals", False)
    s.set_editor_property("recompute_tangents", True)
    s.set_editor_property("use_mikk_t_space", True)
    s.set_editor_property("generate_lightmap_u_vs", False)
    s.set_editor_property("use_full_precision_u_vs", True)
    SM.set_lod_build_settings(mesh, 0, s)
    return mesh


def _expr(mat, cls, x, y, **props):
    e = ML.create_material_expression(mat, cls, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def _link(a, out, b, inp):
    if not ML.connect_material_expressions(a, out, b, inp):
        raise RuntimeError("cannot connect %s.%s -> %s.%s" % (a.get_name(), out, b.get_name(), inp))


def parent_material():
    """/Game/HBuild/_Shared/M_HB_Atlas, rebuilt on every run so it always matches this script.
    UV1 * Scale -> (Rot: swap U / V) -> frac -> * RectSize + RectMin -> Atlas; mip level from the derivatives of
    the unwrapped coordinate, so the repeat seam shows no line. BaseColor = lerp(atlas, Tint, UseColor).
    Normal = NormalMap on UV0 (default: flat)."""
    mat = u.load_asset(SHARED + "/M_HB_Atlas")
    if mat is None:
        mat = AT.create_asset("M_HB_Atlas", SHARED, u.Material, u.MaterialFactoryNew())
    else:
        ML.delete_all_material_expressions(mat)
    E = u
    uv = _expr(mat, E.MaterialExpressionTextureCoordinate, -1900, 0, coordinate_index=1)
    sw = _expr(mat, E.MaterialExpressionComponentMask, -1700, 120, r=False, g=True, b=False, a=False)
    su = _expr(mat, E.MaterialExpressionComponentMask, -1700, 220, r=True, g=False, b=False, a=False)
    _link(uv, "", sw, "")
    _link(uv, "", su, "")
    vu = _expr(mat, E.MaterialExpressionAppendVector, -1500, 160)
    _link(sw, "", vu, "A")
    _link(su, "", vu, "B")
    rot = _expr(mat, E.MaterialExpressionScalarParameter, -1500, 320, parameter_name="Rot", default_value=0.0)
    pick = _expr(mat, E.MaterialExpressionLinearInterpolate, -1300, 60)
    _link(uv, "", pick, "A")
    _link(vu, "", pick, "B")
    _link(rot, "", pick, "Alpha")
    scale = _expr(mat, E.MaterialExpressionVectorParameter, -1300, 300, parameter_name="Scale",
                  default_value=u.LinearColor(1, 1, 0, 0))
    sc2 = _expr(mat, E.MaterialExpressionComponentMask, -1100, 300, r=True, g=True, b=False, a=False)
    _link(scale, "", sc2, "")
    scaled = _expr(mat, E.MaterialExpressionMultiply, -1000, 80)
    _link(pick, "", scaled, "A")
    _link(sc2, "", scaled, "B")
    fr = _expr(mat, E.MaterialExpressionFrac, -850, 0)
    _link(scaled, "", fr, "")
    rsize = _expr(mat, E.MaterialExpressionVectorParameter, -1100, 480, parameter_name="RectSize",
                  default_value=u.LinearColor(1, 1, 0, 0))
    rs2 = _expr(mat, E.MaterialExpressionComponentMask, -900, 480, r=True, g=True, b=False, a=False)
    _link(rsize, "", rs2, "")
    rmin = _expr(mat, E.MaterialExpressionVectorParameter, -1100, 660, parameter_name="RectMin",
                 default_value=u.LinearColor(0, 0, 0, 0))
    rm2 = _expr(mat, E.MaterialExpressionComponentMask, -900, 660, r=True, g=True, b=False, a=False)
    _link(rmin, "", rm2, "")
    inrect = _expr(mat, E.MaterialExpressionMultiply, -700, 0)
    _link(fr, "", inrect, "A")
    _link(rs2, "", inrect, "B")
    auv = _expr(mat, E.MaterialExpressionAdd, -550, 0)
    _link(inrect, "", auv, "A")
    _link(rm2, "", auv, "B")
    cont = _expr(mat, E.MaterialExpressionMultiply, -700, 200)       # unwrapped coordinate in atlas units
    _link(scaled, "", cont, "A")
    _link(rs2, "", cont, "B")
    ddx = _expr(mat, E.MaterialExpressionDDX, -550, 180)
    ddy = _expr(mat, E.MaterialExpressionDDY, -550, 280)
    _link(cont, "", ddx, "")
    _link(cont, "", ddy, "")
    tex = _expr(mat, E.MaterialExpressionTextureSampleParameter2D, -350, 0, parameter_name="Atlas",
                texture=u.load_asset(ATLAS["texture_dir"] + "/T_Buildings_blue"))
    tex.set_editor_property("mip_value_mode", u.TextureMipValueMode.TMVM_DERIVATIVE)
    _link(auv, "", tex, "UVs")
    report["atlas_derivatives"] = True
    for e, nm in ((ddx, "DDX(UVs)"), (ddy, "DDY(UVs)")):
        if not ML.connect_material_expressions(e, "", tex, nm):
            report["atlas_derivatives"] = False               # falls back to the hardware mip: a thin line on repeats
    if not report["atlas_derivatives"]:
        tex.set_editor_property("mip_value_mode", u.TextureMipValueMode.TMVM_NONE)
    tint = _expr(mat, E.MaterialExpressionVectorParameter, -350, 320, parameter_name="Tint",
                 default_value=u.LinearColor(0.5, 0.5, 0.5, 1))
    usec = _expr(mat, E.MaterialExpressionScalarParameter, -350, 500, parameter_name="UseColor", default_value=0.0)
    base = _expr(mat, E.MaterialExpressionLinearInterpolate, -100, 100)
    _link(tex, "RGB", base, "A")
    _link(tint, "", base, "B")
    _link(usec, "", base, "Alpha")
    ML.connect_material_property(base, "", u.MaterialProperty.MP_BASE_COLOR)
    r = _expr(mat, E.MaterialExpressionScalarParameter, -100, 320, parameter_name="Roughness", default_value=0.8)
    ML.connect_material_property(r, "", u.MaterialProperty.MP_ROUGHNESS)
    nrm = _expr(mat, E.MaterialExpressionTextureSampleParameter2D, -350, 700, parameter_name="NormalMap",
                texture=u.load_asset("/Engine/EngineMaterials/DefaultNormal"),
                sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    ML.connect_material_property(nrm, "RGB", u.MaterialProperty.MP_NORMAL)
    ML.recompile_material(mat)
    u.EditorAssetLibrary.save_loaded_asset(mat)
    return mat


def ground_material():
    """Unlit flat grey for the wide backdrop ground: a lit plane of that size showed blotchy indirect lighting in
    single-frame captures. Shadows of the buildings fall on their own ground slabs."""
    mat = u.load_asset(SHARED + "/M_HB_Ground")
    if mat is None:
        mat = AT.create_asset("M_HB_Ground", SHARED, u.Material, u.MaterialFactoryNew())
    else:
        ML.delete_all_material_expressions(mat)
    mat.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    c = _expr(mat, u.MaterialExpressionConstant3Vector, -300, 0, constant=u.LinearColor(0.42, 0.42, 0.40, 1.0))
    ML.connect_material_property(c, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    ML.recompile_material(mat)
    u.EditorAssetLibrary.save_loaded_asset(mat)
    return mat


def atlas_variant(roof_linear):
    """Atlas whose roof tiles are closest to the preset's roof colour (linear -> sRGB, distance in RGB)."""
    srgb = [255.0 * (c ** (1 / 2.2)) for c in roof_linear]
    return min(ATLAS["variants"], key=lambda k: sum((a - b) ** 2 for a, b in zip(ATLAS["variants"][k], srgb)))


def material(name, mid, color, normal, parent, variant, folder=None):
    folder = folder or DEST + "/Materials"
    path = folder + "/" + name
    mi = u.load_asset(path)
    if mi is None:
        mi = AT.create_asset(name, folder, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    ML.set_material_instance_parent(mi, parent)
    spec = ATLAS["mats"].get(mid) if USE_TEX else None
    n = float(ATLAS["size"])
    if spec:
        x0, y0, x1, y1 = spec["rect"]
        ML.set_material_instance_texture_parameter_value(
            mi, "Atlas", u.load_asset("%s/T_Buildings_%s" % (ATLAS["texture_dir"], variant)))
        ML.set_material_instance_vector_parameter_value(mi, "RectMin", u.LinearColor(x0 / n, y0 / n, 0, 0))
        ML.set_material_instance_vector_parameter_value(mi, "RectSize", u.LinearColor((x1 - x0) / n, (y1 - y0) / n, 0, 0))
        ML.set_material_instance_vector_parameter_value(
            mi, "Scale", u.LinearColor(ATLAS["uv_tile_m"] / spec["size_m"][0], ATLAS["uv_tile_m"] / spec["size_m"][1], 0, 0))
        ML.set_material_instance_scalar_parameter_value(mi, "Rot", float(spec.get("rot", 0)))
        ML.set_material_instance_scalar_parameter_value(mi, "UseColor", 0.0)
    else:
        ML.set_material_instance_scalar_parameter_value(mi, "UseColor", 1.0)
    ML.set_material_instance_vector_parameter_value(mi, "Tint", u.LinearColor(color[0], color[1], color[2], 1.0))
    if normal is not None:
        ML.set_material_instance_texture_parameter_value(mi, "NormalMap", normal)
    ML.update_material_instance(mi)
    u.EditorAssetLibrary.save_loaded_asset(mi)
    return mi


def assign(mesh, normal, suffix):
    used = []
    cols = BAKE["colors_linear"]
    parent = parent_material()
    variant = atlas_variant(cols.get("roof") or [0.1, 0.2, 0.5])
    report["atlas_variant"] = variant if USE_TEX else None
    for i, slot in enumerate(mesh.get_editor_property("static_materials")):
        nm = str(slot.get_editor_property("imported_material_slot_name") or slot.get_editor_property("material_slot_name"))
        mid = nm.split("/")[-1]
        mid = mid[2:] if mid.startswith("M_") else mid
        col = cols.get(mid) or [0.5, 0.5, 0.5]
        mesh.set_material(i, material("MI_%s_%s%s" % (ASSET, mid, suffix), mid, col, normal, parent, variant))
        used.append(mid)
    body = mesh.get_editor_property("body_setup")
    if body:
        body.set_editor_property("collision_trace_flag", u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    u.EditorAssetLibrary.save_loaded_asset(mesh)
    return used


def mesh_info(mesh, key):
    ext = mesh.get_bounds().box_extent
    size = [round(2 * ext.x / 100, 3), round(2 * ext.y / 100, 3), round(2 * ext.z / 100, 3)]
    exp = BAKE[key]["bounds_m"]
    tris = mesh.get_num_triangles(0)
    return {"asset": mesh.get_path_name(), "triangles": tris, "expected_triangles": BAKE[key]["triangles"],
            "size_m": size, "expected_size_m_houdini_xyz": exp,
            "size_ok": max(abs(a - b) for a, b in zip(sorted(size), sorted(exp))) < 0.03}


def spawn(cls, label, loc, rot=None):
    a = EA.spawn_actor_from_class(cls, loc, rot or u.Rotator())
    a.set_actor_label(label)
    a.set_folder_path("HBuild/" + ASSET)
    return a


def look(eye, target):
    return u.MathLibrary.find_look_at_rotation(eye, target)


jobs = []
state = {"i": 0, "next": 0.0, "pending": None}


def tick(delta):
    try:
        now = time.monotonic()
        if state["pending"] is not None:
            job = state["pending"]
            if job["file"].exists() and job["file"].stat().st_mtime >= state["start"]:
                report["captures"].append({"id": job["id"], "file": str(job["file"]), "camera": job["cam"].get_actor_label(),
                                           "resolution": list(job["size"]), "image_provenance": "unreal_engine_capture"})
                save_report()
                state.update(pending=None, i=state["i"] + 1, next=now + 1.0)
            elif now - state["asked"] > 120:
                raise RuntimeError("screenshot timed out: %s" % job["file"])
            return
        if now < state["next"]:
            return
        if state["i"] >= len(jobs):
            LE.save_current_level()
            report["status"] = "pass"
            save_report()
            u.unregister_slate_post_tick_callback(handle)
            u.EditorPythonScripting.set_keep_python_script_alive(False)
            if REQ.get("quit", True):
                u.SystemLibrary.quit_editor()
            return
        job = jobs[state["i"]]
        u.EditorLevelLibrary.set_level_viewport_camera_info(job["cam"].get_actor_location(), job["cam"].get_actor_rotation())
        state.update(pending=job, start=time.time(), asked=now)
        u.AutomationLibrary.take_high_res_screenshot(job["size"][0], job["size"][1], str(job["file"]), camera=job["cam"], delay=2.0)
    except Exception:
        report["status"] = "fail"
        report["error"] = traceback.format_exc()
        save_report()
        u.unregister_slate_post_tick_callback(handle)
        u.EditorPythonScripting.set_keep_python_script_alive(False)
        if REQ.get("quit", True):
            u.SystemLibrary.quit_editor()


def main():
    if Path(u.Paths.project_dir()).resolve() != P.resolve():
        raise RuntimeError("wrong Unreal project: " + u.Paths.project_dir())
    normal = import_task(SRC / ("T_%s_N.png" % ASSET), "T_%s_N" % ASSET)
    normal.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_NORMALMAP)
    normal.set_editor_property("srgb", False)
    normal.set_editor_property("flip_green_channel", False)       # baked DirectX, green down = Unreal
    u.EditorAssetLibrary.save_loaded_asset(normal)
    step("normal imported")
    low = import_mesh(SRC / ("SM_%s_LOW.fbx" % ASSET), "SM_%s_LOW" % ASSET)
    high = import_mesh(SRC / ("SM_%s_HIGH.fbx" % ASSET), "SM_%s_HIGH" % ASSET)
    report["low"] = dict(mesh_info(low, "low"), materials=assign(low, normal, ""))
    report["high"] = dict(mesh_info(high, "high"), materials=assign(high, None, "_HIGH"))
    step("meshes imported")

    if not u.EditorAssetLibrary.does_asset_exist(MAP):
        if not LE.new_level(MAP):
            raise RuntimeError("cannot create " + MAP)
        report["map_created"] = True
    elif not LE.load_level(MAP):
        raise RuntimeError("cannot load " + MAP)
    actors = EA.get_all_level_actors()
    report["map_actors_before"] = sorted(set(a.get_class().get_name() for a in actors))
    for a in actors:                                        # re-run: replace our own actors only
        if str(a.get_folder_path()).startswith("HBuild/" + ASSET):
            EA.destroy_actor(a)
    actors = EA.get_all_level_actors()
    # base: on top of the largest flat static mesh near the origin (a floor), else z = 0 with a ground slab.
    # The ground slabs of other HBuild assets are not floors: an asset placed "on" one would stand in that asset.
    off = u.Vector(OFFSET[0] * 100.0, OFFSET[1] * 100.0, 0)
    base = off
    floor = None
    for a in actors:
        if isinstance(a, u.StaticMeshActor) and not str(a.get_folder_path()).startswith("HBuild/"):
            o, e = a.get_actor_bounds(False)
            if e.x > 1500 and e.y > 1500 and e.z < 200 and abs(o.x) < 20000 and abs(o.y) < 20000:
                if floor is None or e.x * e.y > floor[1].x * floor[1].y:
                    floor = (o, e, a)
    ext = low.get_bounds().box_extent
    gap = 600.0
    if floor:
        base = u.Vector(floor[0].x - ext.x - gap * 0.5, floor[0].y, floor[0].z + floor[1].z) + off
        report["placed_on"] = floor[2].get_actor_label()
    else:
        # top 3 cm under z = 0: the building's ground floor slab sits at z = 0 (no z-fight inside)
        g = spawn(u.StaticMeshActor, "%s ground" % ASSET, base + u.Vector(ext.x + gap * 0.5, 0, -28))
        g.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Cube.Cube"))
        g.set_actor_scale3d(u.Vector((4 * ext.x + 3 * gap) / 100, (4 * ext.y + 2 * gap) / 100, 0.5))
        report["placed_on"] = "new ground slab"
        # one wide ground under all assets (top 10 cm under z = 0), so the view never ends in the black below
        # the horizon; it lives in its own folder and is never taken for a floor or removed with an asset
        if not any(x.get_actor_label() == "HBuild ground" for x in actors):
            gg = EA.spawn_actor_from_class(u.StaticMeshActor, u.Vector(12000, 5000, -60), u.Rotator())
            gg.set_actor_label("HBuild ground")
            gg.set_folder_path("HBuild/_ground")
            gg.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Cube.Cube"))
            gg.set_actor_scale3d(u.Vector(900, 700, 1.0))
        for x in EA.get_all_level_actors():          # plain grey: the engine's grid material turns to noise at this size
            if x.get_actor_label() == "HBuild ground":
                # a cube scaled to 900 m has no usable distance field / Lumen card: keep it out of the indirect
                # lighting, or it shows bright cloudy patches
                for prop, val in (("affect_dynamic_indirect_lighting", False), ("affect_distance_field_lighting", False),
                                  ("cast_shadow", False)):
                    try:
                        x.static_mesh_component.set_editor_property(prop, val)
                    except Exception:
                        pass
                x.static_mesh_component.set_material(0, ground_material())
    lo = spawn(u.StaticMeshActor, "%s_LOW" % ASSET, base)
    lo.static_mesh_component.set_static_mesh(low)
    hi = spawn(u.StaticMeshActor, "%s_HIGH" % ASSET, base + u.Vector(2 * ext.x + gap, 0, 0))
    hi.static_mesh_component.set_static_mesh(high)
    kinds = set(a.get_class().get_name() for a in actors)
    if "DirectionalLight" not in kinds:
        s = spawn(u.DirectionalLight, "%s sun" % ASSET, base + u.Vector(0, 0, 2000), u.Rotator(roll=0.0, pitch=-42.0, yaw=-35.0))   # 35 deg off the building axes: no wall is lit at a grazing angle
        s.light_component.set_editor_property("intensity", 6.0)
        s.light_component.set_editor_property("atmosphere_sun_light", True)
    if "SkyLight" not in kinds:
        k = spawn(u.SkyLight, "%s sky light" % ASSET, base + u.Vector(0, 0, 1500))
        k.light_component.set_editor_property("real_time_capture", True)
    if "SkyAtmosphere" not in kinds:
        spawn(u.SkyAtmosphere, "%s sky" % ASSET, base)
    report["lights_added"] = sorted({"DirectionalLight", "SkyLight", "SkyAtmosphere"} - kinds)

    c_lo = lo.get_actor_location() + low.get_bounds().origin
    c_hi = hi.get_actor_location() + high.get_bounds().origin
    mid = (c_lo + c_hi) * 0.5
    R = max(ext.x, ext.y, ext.z)
    cams = []
    for side, sy in (("a", -1.0), ("b", 1.0)):
        eye = mid + u.Vector(-1.2 * R, sy * 5.6 * R, 2.6 * R)
        cams.append(("pair_" + side, eye, mid, (2400, 1350), 50.0))
        for nm, c in (("low", c_lo), ("high", c_hi)):
            e2 = c + u.Vector(2.3 * R, sy * 3.2 * R, 1.7 * R)
            cams.append(("%s_%s" % (nm, side), e2, c, (1920, 1080), 45.0))
    # interior (LOW, ground floor) + a point light, looking both ways along the long axis
    fl = lo.get_actor_location() + u.Vector(0, 0, 165)
    pl = spawn(u.PointLight, "%s interior light" % ASSET, lo.get_actor_location() + u.Vector(0, 0, 230))
    pl.light_component.set_editor_property("intensity", 3000.0)
    pl.light_component.set_editor_property("attenuation_radius", 1800.0)
    for side, sx in (("a", 1.0), ("b", -1.0)):
        cams.append(("interior_" + side, fl + u.Vector(-sx * 0.35 * ext.x, 0, 0), fl + u.Vector(sx * ext.x, 0, -40), (1920, 1080), 85.0))
    for cid, eye, tgt, size, fov in cams:
        cam = spawn(u.CameraActor, "CAM_%s_%s" % (ASSET, cid), eye, look(eye, tgt))
        cam.camera_component.set_editor_property("field_of_view", fov)
        jobs.append({"id": cid, "cam": cam, "file": OUT / ("%s_%s.png" % (ASSET, cid)), "size": size})
    LE.save_current_level()
    step("level ready: %d cameras" % len(jobs))
    for cmd in ("Slate.bAllowThrottling 0", "r.ScreenPercentage 100", "r.Streaming.PoolSize 3000"):
        u.SystemLibrary.execute_console_command(None, cmd)
    perf = u.get_default_object(u.load_class(None, "/Script/UnrealEd.EditorPerformanceSettings"))
    perf.set_editor_property("bThrottleCPUWhenNotForeground", False)
    state["next"] = time.monotonic() + 30.0                   # let shaders / lighting settle


try:
    main()
    u.EditorPythonScripting.set_keep_python_script_alive(True)
    handle = u.register_slate_post_tick_callback(tick)
except Exception:
    report["status"] = "fail"
    report["error"] = traceback.format_exc()
    save_report()
    if REQ.get("quit", True):
        u.SystemLibrary.quit_editor()
