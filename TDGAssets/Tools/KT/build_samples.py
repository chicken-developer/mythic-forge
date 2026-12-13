"""Unreal side of the kt building pipeline (standard: L5), run inside the Unreal editor by Tools/KT/run_unreal.py:

  UnrealEditor.exe TDGAssets/TDKProps.uproject -ExecutePythonScript="<this file>"

Reads   TDGAssets/Saved/KinhThanh/request.json (written by run_unreal.py), Assets/data/standards/*.json,
        Assets/data/kit/kit_manifest.json, Assets/data/presets/*.json, Tools/KT/look.json.
Does    1. the master material and one instance per mat_id of every palette in use (MI_KT_<mat_id>_<palette>): the base
           palette 'town' and one palette per building (its own wall, roof, timber, cloth colours)
        2. every kit variant of the manifest: FBX -> its unreal_path, Nanite as the manifest says, materials of 'town'
        3. the staging map with ground, sky, sun, clouds and fog
        4. per preset: the archetype HDA instantiated through Houdini Engine, the preset file given as its one
           parameter, cooked, baked to actors (kit modules stay instanced), the HDA actor deleted; the kit components of
           the building then get the material instances of ITS palette (the kit meshes are shared by all buildings)
        5. a Blueprint per building (BP_KT_<building_id> in /Game/KinhThanh/Buildings: body + instanced kits, the
           building's materials) and SourceAssets/KinhThanh/buildings.json, which the Kingdom map reads
        6. the final renders into RenderTests/KinhThanh/, and unreal_report.json there
Nothing under /Game/KinhThanh/Baked is edited by hand: run this again instead.
"""
from pathlib import Path
import json
import math
import time
import traceback
import unreal as u

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
P = REPO / "Assets"                                          # data/ and kit/ (the manifest's paths are relative to it)
PROJECT = REPO / "TDGAssets"
WORK = PROJECT / "Saved" / "KinhThanh"
RENDERS = PROJECT / "RenderTests" / "KinhThanh"
REQ = json.loads((WORK / "request.json").read_text(encoding="utf-8"))
LOOK = json.loads((HERE / "look.json").read_text(encoding="utf-8"))
STANDARDS = json.loads((P / "data/standards/standards.json").read_text(encoding="utf-8"))
PALETTES = json.loads((P / "data/standards/palettes.json").read_text(encoding="utf-8"))
MANIFEST = json.loads((P / "data/kit/kit_manifest.json").read_text(encoding="utf-8"))
AT = u.AssetToolsHelpers.get_asset_tools()
ML = u.MaterialEditingLibrary
EAL = u.EditorAssetLibrary
SM = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
EA = u.get_editor_subsystem(u.EditorActorSubsystem)
LE = u.get_editor_subsystem(u.LevelEditorSubsystem)
report = {"status": "running", "engine": u.SystemLibrary.get_engine_version(), "steps": [], "notes": [], "kit": {}, "buildings": {}, "captures": []}
state = {"phase": "start", "since": time.monotonic(), "queue": [], "current": None, "wrapper": None, "cooked": None, "baked": None,
         "instantiated": False, "processed": False, "jobs": [], "i": 0, "pending": None, "before": set()}


def save_report():
    WORK.mkdir(parents=True, exist_ok=True)
    (WORK / "report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")


def step(msg):
    report["steps"].append(msg)
    print("KINHTHANH", msg)
    save_report()


def attempt(what, fn):
    """A property this engine version may name differently: note it instead of stopping."""
    try:
        return fn()
    except Exception as error:
        report["notes"].append("%s: %s" % (what, str(error)[:200]))
        return None


def colour(c, a=1.0):
    return u.LinearColor(float(c[0]), float(c[1]), float(c[2]), a)


# ------------------------------------------------------------------------------------------------------ materials
def expr(mat, cls, x, y, **props):
    e = ML.create_material_expression(mat, cls, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def link(a, out, b, inp):
    if not ML.connect_material_expressions(a, out, b, inp):
        raise RuntimeError("cannot connect %s.%s -> %s.%s" % (a.get_name(), out, b.get_name(), inp))


def master_material():
    """M_Building_Master: flat looks by parameter. Tone per piece = per-instance custom data 0 (kit modules) plus the
    vertex alpha (bodies), a soft world-space noise on top."""
    path = STANDARDS["unreal"]["master_material"]
    folder, name = path.rsplit("/", 1)
    mat = u.load_asset(path)
    if mat is None:
        mat = AT.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    else:
        ML.delete_all_material_expressions(mat)

    def scalar(pname, default, x, y):
        return expr(mat, u.MaterialExpressionScalarParameter, x, y, parameter_name=pname, default_value=default)

    def const(v, x, y):
        return expr(mat, u.MaterialExpressionConstant, x, y, r=v)

    def op(cls, a, b, x, y, ao="", bo=""):
        m = expr(mat, cls, x, y)
        link(a, ao, m, "A")
        link(b, bo, m, "B")
        return m

    def lerp(a, b, alpha, x, y, lo=""):
        m = expr(mat, u.MaterialExpressionLinearInterpolate, x, y)
        link(a, "", m, "A")
        link(b, "", m, "B")
        link(alpha, lo, m, "Alpha")
        return m

    base = expr(mat, u.MaterialExpressionVectorParameter, -1500, -300, parameter_name="BaseColor", default_value=u.LinearColor(0.5, 0.5, 0.5, 1))
    emis = expr(mat, u.MaterialExpressionVectorParameter, -1500, 500, parameter_name="EmissiveColor", default_value=u.LinearColor(0, 0, 0, 1))
    var = scalar("Variation", 0.0, -1500, -60)
    one = const(1.0, -1500, 40)
    tone = expr(mat, u.MaterialExpressionPerInstanceCustomData, -1500, 140)
    attempt("per-instance default", lambda: tone.set_editor_property("const_default_value", 0.5))
    attempt("per-instance index", lambda: tone.set_editor_property("data_index", 0))
    vc = expr(mat, u.MaterialExpressionVertexColor, -1500, 260)
    tsum = op(u.MaterialExpressionAdd, tone, op(u.MaterialExpressionSubtract, vc, const(0.5, -1350, 330), -1200, 280, ao="A"), -1050, 200)
    tsat = expr(mat, u.MaterialExpressionSaturate, -900, 200)
    link(tsum, "", tsat, "")
    factor = lerp(op(u.MaterialExpressionSubtract, one, var, -1200, -40), op(u.MaterialExpressionAdd, one, var, -1200, 60), tsat, -750, 40)
    noise = expr(mat, u.MaterialExpressionNoise, -1500, -620)
    for k, v in (("scale", 0.004), ("levels", 4), ("output_min", 0.0), ("output_max", 1.0)):
        attempt("noise." + k, lambda k=k, v=v: noise.set_editor_property(k, v))
    nstr = scalar("Noise", 0.0, -1500, -480)
    nfac = lerp(op(u.MaterialExpressionSubtract, one, nstr, -1200, -560), one, noise, -900, -520)
    shaded = op(u.MaterialExpressionMultiply, op(u.MaterialExpressionMultiply, base, factor, -550, -260), nfac, -350, -300)
    # UV check: a checkerboard read from UV0 (UVCells squares per UV unit), tinted by the material's colour
    uvcheck = scalar("UVCheck", 0.0, -1500, -1100)
    coords = expr(mat, u.MaterialExpressionTextureCoordinate, -1500, -980)
    cells = expr(mat, u.MaterialExpressionFloor, -1050, -980)
    link(op(u.MaterialExpressionMultiply, coords, scalar("UVCells", 8.0, -1500, -880), -1250, -980), "", cells, "")
    cu = expr(mat, u.MaterialExpressionComponentMask, -900, -1040, r=True, g=False, b=False, a=False)
    cv = expr(mat, u.MaterialExpressionComponentMask, -900, -920, r=False, g=True, b=False, a=False)
    link(cells, "", cu, "")
    link(cells, "", cv, "")
    parity = expr(mat, u.MaterialExpressionFrac, -500, -980)
    link(op(u.MaterialExpressionMultiply, op(u.MaterialExpressionAdd, cu, cv, -750, -980), const(0.5, -750, -860), -620, -980), "", parity, "")
    board = lerp(const(0.18, -400, -1100), const(0.85, -400, -1040), op(u.MaterialExpressionMultiply, parity, const(2.0, -500, -860), -360, -980), -200, -1000)
    tinted = op(u.MaterialExpressionMultiply, board, op(u.MaterialExpressionAdd, op(u.MaterialExpressionMultiply, base, const(0.6, -500, -700), -360, -720),
                                                        const(0.4, -360, -640), -220, -700), -80, -860)
    shaded = lerp(shaded, tinted, uvcheck, 60, -400)
    ML.connect_material_property(shaded, "", u.MaterialProperty.MP_BASE_COLOR)
    ML.connect_material_property(scalar("Roughness", 0.6, -550, 60), "", u.MaterialProperty.MP_ROUGHNESS)
    ML.connect_material_property(scalar("Metallic", 0.0, -550, 160), "", u.MaterialProperty.MP_METALLIC)
    glow = op(u.MaterialExpressionMultiply, op(u.MaterialExpressionMultiply, emis, scalar("EmissiveStrength", 0.0, -1500, 700), -1100, 560), factor, -550, 420)
    glow = op(u.MaterialExpressionMultiply, glow, op(u.MaterialExpressionSubtract, one, uvcheck, -400, 560), -250, 460)       # no glow in the UV check
    ML.connect_material_property(glow, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    for prop in ("used_with_instanced_static_meshes", "used_with_nanite"):
        attempt(prop, lambda prop=prop: mat.set_editor_property(prop, True))
    ML.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    step("master material: %d expressions" % ML.get_num_material_expressions(mat))
    return mat


def palette_looks(palette):
    """The looks of a palette with what it inherits."""
    looks = {k: dict(v) for k, v in PALETTES.get(PALETTES[palette].get("inherits", ""), {}).items() if isinstance(v, dict)}
    for mat_id, look in PALETTES[palette].items():
        if isinstance(look, dict):
            looks.setdefault(mat_id, {}).update(look)
    return looks


def material_instances(parent, palette):
    out = {}
    for mat_id, look in palette_looks(palette).items():
        path = STANDARDS["unreal"]["material_instance"].format(mat_id=mat_id, palette=palette)
        folder, name = path.rsplit("/", 1)
        mi = u.load_asset(path)
        if mi is None:
            mi = AT.create_asset(name, folder, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
        ML.set_material_instance_parent(mi, parent)
        ML.set_material_instance_vector_parameter_value(mi, "BaseColor", colour(look["base"]))
        ML.set_material_instance_vector_parameter_value(mi, "EmissiveColor", colour(look["emissive"]))
        for pname, key in (("Roughness", "roughness"), ("Metallic", "metallic"), ("EmissiveStrength", "emissive_strength"),
                           ("Variation", "variation"), ("Noise", "noise")):
            ML.set_material_instance_scalar_parameter_value(mi, pname, float(look[key]))
        check = bool(REQ.get("uv_check"))
        ML.set_material_instance_scalar_parameter_value(mi, "UVCheck", 1.0 if check else 0.0)
        ML.set_material_instance_scalar_parameter_value(mi, "UVCells", float(LOOK["render"].get("uv_check_cells_per_uv", 8.0)))
        if check:                                               # a matt surface shows the squares best
            ML.set_material_instance_scalar_parameter_value(mi, "Metallic", 0.0)
            ML.set_material_instance_scalar_parameter_value(mi, "Roughness", 0.8)
        ML.update_material_instance(mi)
        EAL.save_loaded_asset(mi)
        out[mat_id] = mi
    report.setdefault("palettes", {})[palette] = sorted(out)
    return out


# ------------------------------------------------------------------------------------------------------------ kit
def import_task(path, dest, name, options=None):
    t = u.AssetImportTask()
    for k, v in {"filename": str(path), "destination_path": dest, "destination_name": name, "automated": True,
                 "save": True, "replace_existing": True}.items():
        t.set_editor_property(k, v)
    if options:
        t.set_editor_property("options", options)
    AT.import_asset_tasks([t])
    a = u.load_asset(dest + "/" + name)
    if a is None:
        raise RuntimeError("import failed: %s" % path)
    return a


def import_kits(mats):
    """Every variant of every kit of the manifest: FBX -> its unreal_path, Nanite and materials as the manifest says."""
    total = 0
    for kit in MANIFEST["kits"]:
        entry = {"status": kit["status"], "variants": []}
        for v in range(1, int(kit["variants"]) + 1):
            package = kit["unreal_path"].format(v=v)
            dest, name = package.rsplit("/", 1)
            fbx = P / kit["fbx"].format(v=v)
            if EAL.does_asset_exist(package) and not EAL.delete_asset(package):
                raise RuntimeError("cannot replace " + package)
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
            d.set_editor_property("vertex_color_import_option", u.VertexColorImportOption.REPLACE)
            mesh = import_task(fbx, dest, name, o)
            nanite = mesh.get_editor_property("nanite_settings")
            nanite.set_editor_property("enabled", bool(kit.get("nanite")))
            SM.set_nanite_settings(mesh, nanite, True)
            slots = []
            for i, slot in enumerate(mesh.get_editor_property("static_materials")):
                nm = str(slot.get_editor_property("imported_material_slot_name") or slot.get_editor_property("material_slot_name"))
                mid = nm.split("/")[-1]
                mid = mid[2:] if mid.startswith("M_") else mid
                if mid not in mats or mid not in kit["mat_ids"]:
                    raise RuntimeError("%s: slot '%s' is not one of the kit's mat_ids %s" % (name, nm, kit["mat_ids"]))
                mesh.set_material(i, mats[mid])
                slots.append(mid)
            EAL.save_loaded_asset(mesh)
            ext = mesh.get_bounds().box_extent
            tris = mesh.get_num_triangles(0)
            entry["variants"].append({"asset": package, "triangles": tris, "within_budget": tris <= kit["tri_budget"], "slots": slots,
                                      "size_cm": [round(2 * ext.x, 1), round(2 * ext.y, 1), round(2 * ext.z, 1)]})
            total += 1
        report["kit"][kit["kit_id"]] = entry
    step("kit imported: %d meshes of %d kits" % (total, len(MANIFEST["kits"])))


# ---------------------------------------------------------------------------------------------------------- level
def prepare_level():
    path = LOOK["map"]
    if EAL.does_asset_exist(path):
        if not LE.load_level(path):
            raise RuntimeError("cannot load " + path)
        for a in EA.get_all_level_actors():
            folder = str(a.get_folder_path())
            if folder.startswith("RENDER") or (folder.startswith("Samples") and not REQ.get("render_only")):
                EA.destroy_actor(a)
    elif not LE.new_level(path):
        raise RuntimeError("cannot create " + path)
    base = u.Vector(0, 0, LOOK["altitude_m"] * 100.0)

    def add(cls, label, loc=base, rot=None):
        a = EA.spawn_actor_from_class(cls, loc, rot or u.Rotator())
        a.set_actor_label(label)
        a.set_folder_path("RENDER")
        return a

    s = LOOK["sun"]
    sun = add(u.DirectionalLight, "RENDER sun", base + u.Vector(0, 0, 20000), u.Rotator(roll=0.0, pitch=float(s["pitch"]), yaw=float(s["yaw"])))
    sun.light_component.set_editor_property("intensity", float(s["intensity"]))
    sun.light_component.set_editor_property("light_color", u.Color(r=int(s["colour"][0] * 255), g=int(s["colour"][1] * 255), b=int(s["colour"][2] * 255), a=255))
    attempt("sun.atmosphere_sun_light", lambda: sun.light_component.set_editor_property("atmosphere_sun_light", True))
    sky = add(u.SkyLight, "RENDER sky light", base + u.Vector(0, 0, 10000))
    sky.light_component.set_editor_property("real_time_capture", True)
    sky.light_component.set_editor_property("intensity", float(LOOK["sky_light"]["intensity"]))
    c = LOOK["clouds"]
    over = float(c.get("scene_over_planet_km", LOOK["altitude_m"] / 1000.0)) * 100000.0
    atmosphere = add(u.SkyAtmosphere, "RENDER sky", u.Vector(0, 0, base.z - over))     # the planet's top: `over` under the scene
    acomp = atmosphere.get_component_by_class(u.SkyAtmosphereComponent)
    attempt("sky.transform_mode", lambda: acomp.set_editor_property("transform_mode", u.SkyAtmosphereTransformMode.PLANET_TOP_AT_COMPONENT_TRANSFORM))
    if c.get("enabled"):
        cloud = add(u.VolumetricCloud, "RENDER clouds", u.Vector(0, 0, 0))
        comp = cloud.get_component_by_class(u.VolumetricCloudComponent)
        attempt("clouds.layer_bottom_altitude", lambda: comp.set_editor_property("layer_bottom_altitude", float(c["layer_bottom_km"])))
        attempt("clouds.layer_height", lambda: comp.set_editor_property("layer_height", float(c["layer_height_km"])))
        attempt("clouds.view_sample_count_scale", lambda: comp.set_editor_property("view_sample_count_scale", float(c.get("view_sample_count_scale", 1.0))))
        report["cloud_material"] = attempt("clouds.material", lambda: str(comp.get_editor_property("material").get_path_name()))
    f = LOOK["fog"]
    fog = add(u.ExponentialHeightFog, "RENDER fog", base - u.Vector(0, 0, float(f.get("below_m", 0.0)) * 100.0))
    attempt("fog.density", lambda: fog.component.set_editor_property("fog_density", float(f["density"])))
    attempt("fog.falloff", lambda: fog.component.set_editor_property("fog_height_falloff", float(f["height_falloff"])))
    attempt("fog.colour", lambda: fog.component.set_editor_property("fog_inscattering_luminance", colour(f["inscatter"])))
    attempt("fog.volumetric", lambda: fog.component.set_editor_property("enable_volumetric_fog", bool(f.get("volumetric"))))
    g = LOOK.get("ground")
    if g:                                                       # the ground the samples stand on
        plane = add(u.StaticMeshActor, "RENDER ground", base - u.Vector(0, 0, 1.0))
        plane.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Plane"))
        plane.set_actor_scale3d(u.Vector(float(g["size_m"]), float(g["size_m"]), 1.0))
        plane.static_mesh_component.set_material(0, u.load_asset(STANDARDS["unreal"]["material_instance"].format(mat_id=g["mat_id"], palette=g["palette"])))
    pp = add(u.PostProcessVolume, "RENDER post process")
    pp.set_editor_property("unbound", True)
    st = pp.get_editor_property("settings")
    for flag, name, value in (("override_auto_exposure_bias", "auto_exposure_bias", float(LOOK["post"]["exposure_bias"])),
                              ("override_bloom_intensity", "bloom_intensity", float(LOOK["post"]["bloom"])),
                              ("override_auto_exposure_speed_up", "auto_exposure_speed_up", float(LOOK["post"].get("exposure_speed", 3.0))),
                              ("override_auto_exposure_speed_down", "auto_exposure_speed_down", float(LOOK["post"].get("exposure_speed", 1.0)))):
        attempt("post." + name, lambda flag=flag, name=name, value=value: (st.set_editor_property(flag, True), st.set_editor_property(name, value)))
    if LOOK["post"].get("local_exposure_off"):
        # local exposure works on a coarse grid of luminance: on the smooth gradients of sky and clouds it shows as contour bands
        for flag, name in (("override_local_exposure_highlight_contrast_scale", "local_exposure_highlight_contrast_scale"),
                           ("override_local_exposure_shadow_contrast_scale", "local_exposure_shadow_contrast_scale")):
            attempt("post." + name, lambda flag=flag, name=name: (st.set_editor_property(flag, True), st.set_editor_property(name, 1.0)))
    pp.set_editor_property("settings", st)
    step("level %s ready at %.0f m" % (path, LOOK["altitude_m"]))
    return base


# -------------------------------------------------------------------------------------------------- Houdini Engine
def start_houdini():
    hda = import_task(REQ["hda"], STANDARDS["unreal"]["content_root"] + "/HDA", Path(REQ["hda"]).stem)
    step("HDA imported: %s (%s)" % (hda.get_path_name(), hda.get_class().get_name()))
    api = u.HoudiniPublicAPIBlueprintLib.get_api()
    if not api.is_session_valid():
        api.create_session()
    report["houdini_session_valid"] = bool(api.is_session_valid())
    step("Houdini Engine session valid: %s" % report["houdini_session_valid"])
    state["api"], state["hda"] = api, hda


def next_building(now):
    if not state["queue"]:
        return False
    preset = state["queue"].pop(0)
    bid = preset["building_id"]
    loc = LOOK["samples"].get(bid, {}).get("location_m", [0, 0, 0])
    where = state["base"] + u.Vector(loc[0] * 100.0, loc[1] * 100.0, loc[2] * 100.0)
    state["before"] = set(a.get_path_name() for a in EA.get_all_level_actors())
    wrapper = state["api"].instantiate_asset(state["hda"], u.Transform(location=where), enable_auto_cook=False, enable_auto_bake=False)
    if wrapper is None:
        raise RuntimeError("Houdini Engine did not instantiate the HDA for " + bid)
    wrapper.on_post_instantiation_delegate.add_callable(lambda w: state.update(instantiated=True))
    wrapper.on_post_cook_delegate.add_callable(lambda w, ok: state.update(cooked=bool(ok)))
    wrapper.on_post_processing_delegate.add_callable(lambda w: state.update(processed=True))
    wrapper.on_post_bake_delegate.add_callable(lambda w, ok: state.update(baked=bool(ok)))
    state.update(current=preset, wrapper=wrapper, where=where, phase="instantiating", since=now, instantiated=False, cooked=None,
                 processed=False, baked=None)
    report["buildings"][bid] = {"preset": preset["_file"], "archetype": preset["archetype"], "location_m": loc}
    return True


def set_parameters():
    w, preset = state["wrapper"], state["current"]
    values = {"preset_file": str(P / "data/presets" / preset["_file"]).replace("\\", "/"), "data_root": str(P / "data").replace("\\", "/"),
              "allow_unapproved": True, "export_mode": 1}
    done = {}
    for name, value in values.items():
        if isinstance(value, bool):
            ok = w.set_bool_parameter_value(name, value)
        elif isinstance(value, int):
            ok = w.set_int_parameter_value(name, value)
        else:
            ok = w.set_string_parameter_value(name, str(value))
        done[name] = bool(ok)
    if not all(done.values()):
        raise RuntimeError("parameters not set: %s" % [k for k, v in done.items() if not v])
    folder = STANDARDS["unreal"]["baked"].format(district=LOOK["district"], building_id=preset["building_id"])
    report["buildings"][preset["building_id"]]["bake_folder_set"] = attempt(
        "set_bake_folder", lambda: bool(w.set_bake_folder(u.DirectoryPath(path=folder)) or True)) or False
    report["buildings"][preset["building_id"]]["bake_folder"] = folder


def collect_baked():
    """What the bake left in the level for the current building."""
    preset = state["current"]
    bid = preset["building_id"]
    entry = report["buildings"][bid]
    new = [a for a in EA.get_all_level_actors() if a.get_path_name() not in state["before"]]
    meshes, instanced, instances, body_tris, inst_tris, nanite, singles, slots = [], {}, 0, 0, 0, [], 0, []
    kit_root = STANDARDS["unreal"]["content_root"] + "/Kit/"
    for a in new:
        a.set_folder_path("Samples/" + bid)
        for c in a.get_components_by_class(u.StaticMeshComponent):
            mesh = c.static_mesh
            if mesh is None:
                continue
            if isinstance(c, u.InstancedStaticMeshComponent):
                n = c.get_instance_count()
                instanced[mesh.get_name()] = instanced.get(mesh.get_name(), 0) + n
                instances += n
                inst_tris += n * mesh.get_num_triangles(0)
            elif mesh.get_path_name().startswith(kit_root):       # a kit used once in the building is baked as a plain mesh actor
                instanced[mesh.get_name()] = instanced.get(mesh.get_name(), 0) + 1
                instances += 1
                singles += 1
                inst_tris += mesh.get_num_triangles(0)
            else:
                meshes.append(mesh.get_path_name())
                body_tris += mesh.get_num_triangles(0)
                nanite.append(bool(mesh.get_editor_property("nanite_settings").get_editor_property("enabled")))
                slots += [str(m.get_name()) for m in c.get_materials() if m is not None]
    # the kit meshes carry the base palette: on this building their components take the building's own
    palette = preset.get("palette", "town")
    swapped = 0
    for a in new:
        for c in a.get_components_by_class(u.StaticMeshComponent):
            mesh = c.static_mesh
            if mesh is None or not mesh.get_path_name().startswith(kit_root):
                continue
            for i, slot in enumerate(mesh.get_editor_property("static_materials")):
                nm = str(slot.get_editor_property("imported_material_slot_name") or slot.get_editor_property("material_slot_name")).split("/")[-1]
                mid = nm[2:] if nm.startswith("M_") else nm
                mi = u.load_asset(STANDARDS["unreal"]["material_instance"].format(mat_id=mid, palette=palette))
                if mi is not None:
                    c.set_material(i, mi)
                    swapped += 1
    entry["kit_material_overrides"] = swapped
    entry.update({"actors": len(new), "body_meshes": meshes, "body_triangles": body_tris, "body_nanite": nanite,
                  "body_materials": sorted(set(slots)), "kits_used_once": singles,
                  "instances": instances, "instanced_meshes": instanced, "instance_triangles": inst_tris})
    qa = P / "Houdini/tests" / ("qa_%s.json" % bid)
    if qa.exists():
        h = json.loads(qa.read_text(encoding="utf-8"))
        entry["houdini_instances"] = h["instances"]["points"]
        entry["matches_houdini"] = h["instances"]["points"] == instances
    state["actors"][bid] = new
    step("%s baked: %d actors, body %d triangles, %d instances of %d kit meshes" % (bid, len(new), body_tris, instances, len(instanced)))
    if not instances or not meshes:
        raise RuntimeError("the bake of %s left no body or no instances" % bid)


# ----------------------------------------------------------------------------------------------------- blueprints
def make_blueprint(bid, actors, origin):
    """One Blueprint per building, BP_KT_<building_id> in <content_root>/Buildings: the baked body as a static mesh
    component and every kit as an instanced static mesh component, with the building's material instances, placed
    relative to the HDA's origin (the footprint's middle on the ground; the facade looks along +Y). Other maps (the
    Kingdom) place these Blueprints; nothing in them is edited by hand: run this again instead."""
    root = STANDARDS["unreal"]["content_root"] + "/Buildings"
    name = "BP_KT_" + bid
    path = root + "/" + name
    sds = u.get_engine_subsystem(u.SubobjectDataSubsystem)
    lib = u.SubobjectDataBlueprintFunctionLibrary
    if EAL.does_asset_exist(path):                 # an earlier run's Blueprint: keep the asset, replace its components
        bp = EAL.load_asset(path)
        handles = list(sds.k2_gather_subobject_data_for_blueprint(bp))
        if len(handles) > 1:
            sds.delete_subobjects(handles[0], handles[1:], bp)
    else:
        factory = u.BlueprintFactory()
        factory.set_editor_property("parent_class", u.Actor)
        bp = AT.create_asset(name, root, None, factory)
    handles = list(sds.k2_gather_subobject_data_for_blueprint(bp))
    if not handles:
        raise RuntimeError("%s: the Blueprint %s has no root component to add to" % (bid, path))
    root_handle = handles[0]
    lo, hi = [1e18] * 3, [-1e18] * 3
    counts, names = {"body": 0, "instances": 0, "components": 0}, set()
    for a in actors:
        for c in a.get_components_by_class(u.StaticMeshComponent):
            mesh = c.static_mesh
            if mesh is None:
                continue
            ism = isinstance(c, u.InstancedStaticMeshComponent)
            cls = u.InstancedStaticMeshComponent if ism else u.StaticMeshComponent
            handle, fail = sds.add_new_subobject(u.AddNewSubobjectParams(parent_handle=root_handle, new_class=cls, blueprint_context=bp))
            if not lib.is_handle_valid(handle):
                raise RuntimeError("%s: cannot add a component (%s)" % (bid, fail))
            base = ("Kit_" if ism or mesh.get_path_name().startswith(STANDARDS["unreal"]["content_root"] + "/Kit/") else "Body_") + mesh.get_name()
            nm, k = base, 1
            while nm in names:
                k += 1
                nm = "%s_%d" % (base, k)
            names.add(nm)
            sds.rename_subobject(handle, u.Text(nm))
            comp = lib.get_object(lib.get_data(handle))
            comp.set_editor_property("static_mesh", mesh)
            wt = c.get_world_transform()
            comp.set_editor_property("relative_location", wt.translation - origin)
            comp.set_editor_property("relative_rotation", wt.rotation.rotator())
            comp.set_editor_property("relative_scale3d", wt.scale3d)
            comp.set_editor_property("override_materials", [c.get_material(i) for i in range(c.get_num_materials())])
            if ism:
                n = c.get_instance_count()
                data = []
                for i in range(n):
                    t = c.get_instance_transform(i, False)
                    d = u.InstancedStaticMeshInstanceData()
                    d.set_editor_property("transform", t.to_matrix())
                    data.append(d)
                comp.set_editor_property("per_instance_sm_data", data)
                floats = c.get_editor_property("num_custom_data_floats")
                if floats:
                    attempt("custom data " + nm, lambda: (comp.set_editor_property("num_custom_data_floats", floats),
                                                          comp.set_editor_property("per_instance_sm_custom_data",
                                                                                   c.get_editor_property("per_instance_sm_custom_data"))))
                counts["instances"] += n
            else:
                counts["body" if nm.startswith("Body_") else "instances"] += 1
            counts["components"] += 1
        o, e = a.get_actor_bounds(False)
        for i, (oo, ee, org) in enumerate(((o.x, e.x, origin.x), (o.y, e.y, origin.y), (o.z, e.z, origin.z))):
            lo[i], hi[i] = min(lo[i], oo - ee - org), max(hi[i], oo + ee - org)
    u.BlueprintEditorLibrary.compile_blueprint(bp)
    EAL.save_loaded_asset(bp)
    return {"blueprint": path, "components": counts["components"], "body_components": counts["body"], "instances": counts["instances"],
            "bounds_min_cm": [round(v, 1) for v in lo], "bounds_max_cm": [round(v, 1) for v in hi], "front": "+Y"}


def make_blueprints():
    """A Blueprint per baked building, and SourceAssets/KinhThanh/buildings.json: what the Kingdom map reads."""
    out = {}
    for bid, actors in sorted(state["actors"].items()):
        loc = LOOK["samples"].get(bid, {}).get("location_m", [0, 0, 0])
        origin = state["base"] + u.Vector(loc[0] * 100.0, loc[1] * 100.0, loc[2] * 100.0)
        out[bid] = make_blueprint(bid, actors, origin)
        step("blueprint %s: %d components, %d instances" % (bid, out[bid]["components"], out[bid]["instances"]))
    target = PROJECT / "SourceAssets" / "KinhThanh" / "buildings.json"
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(json.dumps({"_doc": "Written by Tools/KT/build_samples.py: the Blueprint of every building of the kt pipeline and its "
                                          "bounds round its origin (cm, Unreal axes; the facade looks along +Y). Read by Tools/Kingdom.",
                                  "buildings": out}, indent=1), encoding="utf-8")
    report["blueprints"] = out


# -------------------------------------------------------------------------------------------------------- renders
def bounds_of(actors):
    lo, hi = None, None
    for a in actors:
        origin, extent = a.get_actor_bounds(False)
        if extent.x + extent.y + extent.z <= 0:
            continue
        mn, mx = origin - extent, origin + extent
        lo = mn if lo is None else u.Vector(min(lo.x, mn.x), min(lo.y, mn.y), min(lo.z, mn.z))
        hi = mx if hi is None else u.Vector(max(hi.x, mx.x), max(hi.y, mx.y), max(hi.z, mx.z))
    return lo, hi


def camera(label, lo, hi, direction, fov, fill=1.04, lift=0.0, aspect=16.0 / 9.0):
    """A camera that frames the box lo..hi, looking against `direction` (from the box towards the eye)."""
    centre = (lo + hi) * 0.5
    size = hi - lo
    d = u.Vector(direction[0], direction[1], direction[2])
    d.normalize()
    wide = math.hypot(size.x, size.y)
    half_v = math.radians(fov) * 0.5 / aspect
    dist = fill * max(wide * 0.5 / math.tan(math.radians(fov) * 0.5), size.z * 0.5 / math.tan(half_v)) + wide * 0.3
    target = centre + u.Vector(0, 0, size.z * lift)
    eye = target + d * dist
    cam = EA.spawn_actor_from_class(u.CameraActor, eye, u.MathLibrary.find_look_at_rotation(eye, target))
    cam.set_actor_label("CAM_" + label)
    cam.set_folder_path("RENDER/cameras")
    cam.camera_component.set_editor_property("field_of_view", fov)
    attempt("camera.constrain", lambda: cam.camera_component.set_editor_property("constrain_aspect_ratio", False))
    return cam


def cameras():
    r = LOOK["render"]
    size = (int(r["width"]), int(r["height"]))
    jobs = []
    every = [a for actors in state["actors"].values() for a in actors]
    lo, hi = bounds_of(every)
    jobs.append({"id": "all", "cam": camera("all", lo, hi, r.get("view_dir_all", r["view_dir"]), r["fov"] + 6, fill=0.92), "size": size})
    for bid, actors in sorted(state["actors"].items()):
        lo, hi = bounds_of(actors)
        short = bid.replace("med_", "")
        jobs.append({"id": short, "cam": camera(short, lo, hi, r["view_dir"], r["fov"]), "size": size})
        report["buildings"].setdefault(bid, {})["bounds_m"] = [[round(v / 100.0, 2) for v in (lo.x, lo.y, lo.z)], [round(v / 100.0, 2) for v in (hi.x, hi.y, hi.z)]]
    for bid in r.get("detail", []):                              # a close view of the front of a building
        if bid in state["actors"]:
            lo, hi = bounds_of(state["actors"][bid])
            size_v = hi - lo
            mid = (lo + hi) * 0.5
            clo = u.Vector(mid.x - size_v.x * 0.22, mid.y - size_v.y * 0.3, lo.z + size_v.z * 0.05)
            chi = u.Vector(mid.x + size_v.x * 0.22, mid.y + size_v.y * 0.3, lo.z + size_v.z * 0.6)
            name = bid.replace("med_", "") + "_detail"
            jobs.append({"id": name, "cam": camera(name, clo, chi, r["view_dir"], 26.0, fill=1.0), "size": size})
    for job in jobs:
        job["file"] = RENDERS / (("uv_check_%s.png" if REQ.get("uv_check") else "med_town_%s.png") % job["id"])
    return jobs


def capture_step(job, now):
    """One shot through a SceneCapture2D: capture the view every tick for Capture Seconds (its rendering state persists,
    so exposure, clouds and anti-aliasing settle), then export the target."""
    cap = state.get("capture")
    if cap is None or cap["id"] != job["id"]:
        world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
        target = u.RenderingLibrary.create_render_target2d(world, job["size"][0], job["size"][1], u.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
        cam = job["cam"]
        actor = EA.spawn_actor_from_class(u.SceneCapture2D, cam.get_actor_location(), cam.get_actor_rotation())
        actor.set_actor_label("CAPTURE_" + job["id"])
        actor.set_folder_path("RENDER/cameras")
        comp = actor.capture_component2d
        comp.set_editor_property("texture_target", target)
        comp.set_editor_property("capture_source", u.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
        comp.set_editor_property("fov_angle", float(cam.camera_component.get_editor_property("field_of_view")))
        comp.set_editor_property("capture_every_frame", False)
        comp.set_editor_property("capture_on_movement", False)
        attempt("capture.persist", lambda: comp.set_editor_property("always_persist_rendering_state", True))
        u.EditorLevelLibrary.set_level_viewport_camera_info(cam.get_actor_location(), cam.get_actor_rotation())
        state["capture"] = {"id": job["id"], "actor": actor, "comp": comp, "target": target, "world": world, "since": now, "frames": 0}
        return
    cap["comp"].capture_scene()
    cap["frames"] += 1
    if now - cap["since"] < float(LOOK["render"].get("capture_seconds", 6.0)):
        return
    if job["file"].exists():
        job["file"].unlink()
    u.RenderingLibrary.export_render_target(cap["world"], cap["target"], str(job["file"].parent), job["file"].name)
    if not job["file"].exists():
        raise RuntimeError("the render target was not exported: %s" % job["file"])
    report["captures"].append({"id": job["id"], "file": str(job["file"]), "frames": cap["frames"]})
    EA.destroy_actor(cap["actor"])
    state["capture"] = None
    save_report()
    state.update(i=state["i"] + 1, next=now + 1.0)


def finish(status, error=None):
    report["status"] = status
    if error:
        report["error"] = error
    save_report()
    RENDERS.mkdir(parents=True, exist_ok=True)
    if not REQ.get("uv_check"):                                 # the UV check leaves the report of the real run alone
        (RENDERS / "unreal_report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    u.unregister_slate_post_tick_callback(handle)
    u.EditorPythonScripting.set_keep_python_script_alive(False)
    if REQ.get("quit", True):
        u.SystemLibrary.quit_editor()


def tick(delta):
    # Houdini Engine's bake and instantiation pump the editor's message loop: this callback is then called again from
    # inside them. Without the guard the same step would start once more, and again inside that one.
    if state.get("busy"):
        return
    state["busy"] = True
    try:
        step_once()
    except Exception:
        finish("fail", traceback.format_exc())
    finally:
        state["busy"] = False


def step_once():
    if True:
        now = time.monotonic()
        waited = now - state["since"]
        phase = state["phase"]
        if phase == "next":
            if not next_building(now):
                if not REQ.get("render_only") or REQ.get("blueprints_only"):
                    make_blueprints()
                if REQ.get("blueprints_only"):
                    finish("pass")
                    return
                state["jobs"] = cameras()
                LE.save_current_level()
                for cmd in ["Slate.bAllowThrottling 0", "r.ScreenPercentage 100", "r.Streaming.PoolSize 4000"] + list(LOOK["render"].get("console", [])):
                    u.SystemLibrary.execute_console_command(None, cmd)
                state.update(phase="shots", since=now, next=now + float(REQ.get("settle_seconds", 120.0)))
        elif phase == "instantiating":
            if state["instantiated"]:
                set_parameters()
                state["wrapper"].recook()
                state.update(phase="cooking", since=now)
            elif waited > 300:
                raise RuntimeError("the HDA was not instantiated within 300 s")
        elif phase == "cooking":
            if state["cooked"] is False:
                raise RuntimeError("Houdini Engine reports a failed cook of " + state["current"]["building_id"])
            if state["processed"]:
                report["buildings"][state["current"]["building_id"]]["cook_seconds"] = round(waited, 1)
                state.update(phase="baking", since=now)
                ok = state["wrapper"].bake_all_outputs_with_settings(u.HoudiniEngineBakeOption.TO_ACTOR, True, True, False)
                report["buildings"][state["current"]["building_id"]]["bake_call"] = bool(ok)
            elif waited > 900:
                raise RuntimeError("no processed output within 900 s (cooked: %s)" % state["cooked"])
        elif phase == "baking":
            if state["baked"] is not None or waited > 90:
                state["wrapper"].delete_instantiated_asset()
                collect_baked()
                # the baked meshes are new assets: unsaved, they are gone when the map is opened again
                report["buildings"][state["current"]["building_id"]]["baked_assets_saved"] = bool(
                    EAL.save_directory(STANDARDS["unreal"]["content_root"] + "/Baked", only_if_is_dirty=True, recursive=True))
                LE.save_current_level()
                state.update(phase="next", since=now)
        elif phase == "shots":
            if state["pending"] is not None:
                job = state["pending"]
                if job["file"].exists() and job["file"].stat().st_mtime >= state["start"]:
                    report["captures"].append({"id": job["id"], "file": str(job["file"])})
                    save_report()
                    state.update(pending=None, i=state["i"] + 1, next=now + 2.0)
                elif now - state["asked"] > 180:
                    raise RuntimeError("screenshot timed out: %s" % job["file"])
                return
            if now < state["next"]:
                return
            if state["i"] >= len(state["jobs"]):
                LE.save_current_level()
                finish("pass")
                return
            job = state["jobs"][state["i"]]
            if LOOK["render"].get("capture", "high_res_shot") == "scene_capture":
                capture_step(job, now)
                return
            if state.get("warming") != state["i"]:      # the view first, the shot when exposure and clouds have settled on it
                u.EditorLevelLibrary.set_level_viewport_camera_info(job["cam"].get_actor_location(), job["cam"].get_actor_rotation())
                state.update(warming=state["i"], next=now + float(LOOK["render"].get("warm_up_seconds", 0.0)))
                return
            state.update(pending=job, start=time.time(), asked=now)
            u.AutomationLibrary.take_high_res_screenshot(job["size"][0], job["size"][1], str(job["file"]), camera=job["cam"], delay=4.0)


try:
    if Path(u.Paths.project_dir()).resolve() != PROJECT.resolve():
        raise RuntimeError("wrong Unreal project: " + u.Paths.project_dir())
    RENDERS.mkdir(parents=True, exist_ok=True)
    perf = u.get_default_object(u.load_class(None, "/Script/UnrealEd.EditorPerformanceSettings"))
    perf.set_editor_property("bThrottleCPUWhenNotForeground", False)
    presets = []
    for name in REQ["presets"]:
        preset = json.loads((P / "data/presets" / name).read_text(encoding="utf-8"))
        preset["_file"] = name
        presets.append(preset)
    parent = master_material()
    mats = material_instances(parent, "town")                    # the kit meshes carry the base palette
    for palette in sorted(set(p.get("palette", "town") for p in presets) - {"town"}):
        material_instances(parent, palette)
    step("material instances: %d palettes of %d mat_ids" % (len(report["palettes"]), len(mats)))
    if REQ.get("blueprints_only"):
        REQ["render_only"] = True                # the buildings baked by the last full run, made into Blueprints again
    if REQ.get("render_only"):                   # the look alone: the buildings baked by the last full run stay as they are
        state["base"] = prepare_level()
        state["actors"] = {}
        for a in EA.get_all_level_actors():
            folder = str(a.get_folder_path())
            if folder.startswith("Samples/"):
                state["actors"].setdefault(folder.split("/", 1)[1], []).append(a)
        if not state["actors"]:
            raise RuntimeError("render_only: the map holds no baked building, run without --render-only first")
        old = RENDERS / "unreal_report.json"
        if old.exists():
            report["buildings"] = json.loads(old.read_text(encoding="utf-8")).get("buildings", {})
            report["kit"] = json.loads(old.read_text(encoding="utf-8")).get("kit", {})
        step("render only: %s" % {k: len(v) for k, v in state["actors"].items()})
        state["queue"] = []
    else:
        import_kits(mats)
        state["base"] = prepare_level()
        state["actors"] = {}
        start_houdini()
        state["queue"] = presets
    state.update(phase="next", since=time.monotonic())
    u.EditorPythonScripting.set_keep_python_script_alive(True)
    handle = u.register_slate_post_tick_callback(tick)
except Exception:
    report["status"] = "fail"
    report["error"] = traceback.format_exc()
    save_report()
    if REQ.get("quit", True):
        u.SystemLibrary.quit_editor()
