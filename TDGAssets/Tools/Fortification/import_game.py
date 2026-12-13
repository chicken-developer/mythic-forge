"""Import the game mesh of a fortification piece with the tiling Substance materials and render it in a level.

Run in the full Unreal editor (not a commandlet):
  UnrealEditor.exe TDKProps.uproject -ExecutePythonScript="<this file>"
Request: RenderTests/Fortification/request.json (written by Tools/Fortification/run_fort_batch.py)
  {"asset": "fort_gate_main", "map": "/Game/Fortification/Maps/L_Fortification_Review", "dest_root": "/Game/Fortification", "quit": true,
   "offset_m": [0, 0]}                                   (offset_m: the asset's spot, written by run_game_batch.py)
Optional keys, for another family of assets (the fortification: run_fort_batch.py). The defaults are the buildings:
  "source": "SourceAssets/Fortification"     folder that holds <asset>/SM_<asset>.fbx and game.json
  "out": "RenderTests/Fortification"         folder of the captures and report.json
  "materials": "fort_materials.json"         table mat_id -> material, next to this file
  "folder": "Fortification"                  outliner folder of the actors (the actors of <folder>/<asset> are replaced)
  "ground_m": 60                             side of the ground slab
  "render": {...}                            lighting of the map and colour of the ground (see render_setup)
  "shots": [{"id": "gate", "eye": [x, y, z], "target": [x, y, z], "fov": 40}]   extra cameras, metres in Unreal
                                             axes from the asset's spot
Reads   SourceAssets/Fortification/<asset>/{SM_<asset>.fbx, game.json}         (exported in Houdini: fortification_master.hip, tab Fortification)
        SourceAssets/Fortification/Materials/<material>/T_<material>_{BC,N,ORM}.png (rendered from Assets/SubstanceDesigner)
        Tools/Fortification/fort_materials.json                                 (mat_id -> material, mask strengths)
Creates <dest_root>/_Shared/M_HB_Tile (rebuilt every run) and <dest_root>/_Shared/Textures/T_<material>_*,
        <dest_root>/<asset>/SM_<asset> and one instance MI_<asset>_<mat_id> per material slot.
M_HB_Tile: UV0 x UVScale -> BC (a tint map centred on mid grey), N, ORM.  BaseColor = BC x 2 x Tint (the preset
        colour), then the vertex-colour masks of the mesh: R edge wear (lighter), G recess (darker), B ground dirt,
        A random per piece (brightness). Normal = N, Roughness = ORM.G, AO = ORM.R. UseTex 0 = flat Tint.
Places  the mesh on its own ground slab, adds sun / sky only if the map has none, cameras CAM_<asset>_*, takes
        high-res screenshots into RenderTests/Fortification/<asset>/ and writes report.json. Quits when "quit" is true.
"""
from pathlib import Path
import json
import time
import traceback
import unreal as u

P = Path(__file__).resolve().parents[2]                     # <repo>/TDGAssets
REQ = json.loads((P / "RenderTests/Fortification/request.json").read_text(encoding="utf-8"))
ASSET = REQ["asset"]
MAP = REQ.get("map", "/Game/Fortification/Maps/L_Fortification_Review")
ROOT = REQ.get("dest_root", "/Game/Fortification").rstrip("/")
SRC = P / REQ.get("source", "SourceAssets/Fortification") / ASSET
MATSRC = P / "SourceAssets/Fortification/Materials"         # the rendered textures of Assets/SubstanceDesigner
OUT = P / REQ.get("out", "RenderTests/Fortification") / ASSET
FOLDER = REQ.get("folder", "Fortification")
OUT.mkdir(parents=True, exist_ok=True)
DEST = ROOT + "/" + ASSET
SHARED = ROOT + "/_Shared"
GAME = json.loads((SRC / "game.json").read_text(encoding="utf-8"))
CFG = json.loads((Path(__file__).resolve().parent / REQ.get("materials", "fort_materials.json")).read_text(encoding="utf-8"))
AT = u.AssetToolsHelpers.get_asset_tools()
ML = u.MaterialEditingLibrary
SM = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
EA = u.get_editor_subsystem(u.EditorActorSubsystem)
LE = u.get_editor_subsystem(u.LevelEditorSubsystem)
report = {"status": "running", "engine": u.SystemLibrary.get_engine_version(), "asset": ASSET, "map": MAP,
          "dest": DEST, "steps": [], "captures": [], "materials": {}}


def save_report():
    (OUT / "report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")


def step(msg):
    report["steps"].append(msg)
    print("HBGAME", msg)
    save_report()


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
    d.set_editor_property("vertex_color_import_option", u.VertexColorImportOption.REPLACE)   # the wear masks
    mesh = import_task(fbx, DEST, name, o)
    s = SM.get_lod_build_settings(mesh, 0)
    s.set_editor_property("recompute_normals", False)        # normals are authored in the generator
    s.set_editor_property("recompute_tangents", True)
    s.set_editor_property("use_mikk_t_space", True)
    s.set_editor_property("generate_lightmap_u_vs", False)
    s.set_editor_property("use_full_precision_u_vs", True)
    SM.set_lod_build_settings(mesh, 0, s)
    return mesh


def texture(material, suffix):
    name = "T_%s_%s" % (material, suffix)
    t = import_task(MATSRC / material / (name + ".png"), SHARED + "/Textures", name)
    if suffix == "N":
        t.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_NORMALMAP)
        t.set_editor_property("srgb", False)
        t.set_editor_property("flip_green_channel", False)    # rendered DirectX (checked against the height map)
    elif suffix == "ORM":
        t.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_MASKS)
        t.set_editor_property("srgb", False)
    else:
        t.set_editor_property("srgb", True)
    u.EditorAssetLibrary.save_loaded_asset(t)
    return t


def _expr(mat, cls, x, y, **props):
    e = ML.create_material_expression(mat, cls, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def _link(a, out, b, inp):
    if not ML.connect_material_expressions(a, out, b, inp):
        raise RuntimeError("cannot connect %s.%s -> %s.%s" % (a.get_name(), out, b.get_name(), inp))


def parent_material(defaults):
    """defaults: {"BC", "N", "ORM"} textures of one imported material; the sampler types must match their
    compression (ORM is TC_MASKS -> sampler Masks; an sRGB engine texture there fails to compile)."""
    mat = u.load_asset(SHARED + "/M_HB_Tile")
    if mat is None:
        mat = AT.create_asset("M_HB_Tile", SHARED, u.Material, u.MaterialFactoryNew())
    else:
        ML.delete_all_material_expressions(mat)
    E = u

    def scalar(name, default, x, y):
        return _expr(mat, E.MaterialExpressionScalarParameter, x, y, parameter_name=name, default_value=default)

    def mul(a, b, x, y, ao="", bo=""):
        m = _expr(mat, E.MaterialExpressionMultiply, x, y)
        _link(a, ao, m, "A")
        _link(b, bo, m, "B")
        return m

    def lerp(a, b, alpha, x, y, ao="", bo="", lo=""):
        m = _expr(mat, E.MaterialExpressionLinearInterpolate, x, y)
        _link(a, ao, m, "A")
        _link(b, bo, m, "B")
        _link(alpha, lo, m, "Alpha")
        return m

    def const(v, x, y):
        return _expr(mat, E.MaterialExpressionConstant, x, y, r=v)

    uv = _expr(mat, E.MaterialExpressionTextureCoordinate, -2300, 0, coordinate_index=0)
    suv = mul(uv, scalar("UVScale", 1.0, -2300, 160), -2100, 40)
    bc = _expr(mat, E.MaterialExpressionTextureSampleParameter2D, -1850, -100, parameter_name="BC", texture=defaults["BC"])
    nm = _expr(mat, E.MaterialExpressionTextureSampleParameter2D, -1850, 250, parameter_name="N", texture=defaults["N"],
               sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    orm = _expr(mat, E.MaterialExpressionTextureSampleParameter2D, -1850, 600, parameter_name="ORM", texture=defaults["ORM"],
                sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
    for t in (bc, nm, orm):
        _link(suv, "", t, "UVs")
    tint = _expr(mat, E.MaterialExpressionVectorParameter, -1850, -420, parameter_name="Tint",
                 default_value=u.LinearColor(0.5, 0.5, 0.5, 1))
    use = scalar("UseTex", 1.0, -1500, -520)
    # colour = tint map x 2 x Tint (or flat Tint)
    two = const(2.0, -1600, -200)
    tm = mul(mul(bc, two, -1450, -160, "RGB"), tint, -1300, -220)
    base = lerp(tint, tm, use, -1100, -300)
    vc = _expr(mat, E.MaterialExpressionVertexColor, -1300, 60)
    # A: brightness per piece
    var = scalar("Variation", 0.0, -1100, -60)
    one = const(1.0, -1100, 40)
    lo = _expr(mat, E.MaterialExpressionSubtract, -950, -60)
    _link(one, "", lo, "A")
    _link(var, "", lo, "B")
    hi = _expr(mat, E.MaterialExpressionAdd, -950, 40)
    _link(one, "", hi, "A")
    _link(var, "", hi, "B")
    base = mul(base, lerp(lo, hi, vc, -800, -20, lo="A"), -650, -260)
    # G: recess darker
    rs = scalar("Recess", 0.0, -1150, 180)
    om = _expr(mat, E.MaterialExpressionOneMinus, -980, 180)
    _link(rs, "", om, "")
    rec = lerp(one, om, vc, -800, 140, lo="G")
    base = mul(base, rec, -500, -200)
    # R: edge wear lighter
    ew = scalar("EdgeWear", 0.0, -1150, 300)
    lift = _expr(mat, E.MaterialExpressionAdd, -350, -60)
    _link(mul(base, const(1.45, -520, -20), -420, -120), "", lift, "A")
    _link(const(0.02, -520, 60), "", lift, "B")
    base = lerp(base, lift, mul(vc, ew, -800, 300, "R"), -200, -160)
    # B: ground dirt
    dirt = scalar("Dirt", 0.0, -1150, 420)
    dcol = _expr(mat, E.MaterialExpressionVectorParameter, -700, 480, parameter_name="DirtColour",
                 default_value=u.LinearColor(0.55, 0.47, 0.38, 1))
    dmask = mul(mul(vc, vc, -950, 420, "B", "B"), dirt, -800, 440)
    base = lerp(base, mul(base, dcol, -350, 200), dmask, -50, -100)
    ML.connect_material_property(base, "", u.MaterialProperty.MP_BASE_COLOR)
    rough = lerp(scalar("Roughness", 0.8, -1500, 760), orm, use, -1100, 700, bo="G")
    ML.connect_material_property(rough, "", u.MaterialProperty.MP_ROUGHNESS)
    if CFG.get("flat_normal"):
        # UseTex 0 also means no relief and no occlusion from the textures (the fortification table asks for
        # it; the buildings keep the sampled normal and AO on their flat slots, as before)
        flat = _expr(mat, E.MaterialExpressionConstant3Vector, -1500, 380, constant=u.LinearColor(0, 0, 1, 0))
        ML.connect_material_property(lerp(flat, nm, use, -1100, 330, bo="RGB"), "", u.MaterialProperty.MP_NORMAL)
        ML.connect_material_property(lerp(one, orm, use, -1100, 560, bo="R"), "", u.MaterialProperty.MP_AMBIENT_OCCLUSION)
    else:
        ML.connect_material_property(nm, "RGB", u.MaterialProperty.MP_NORMAL)
        ML.connect_material_property(orm, "R", u.MaterialProperty.MP_AMBIENT_OCCLUSION)
    em = mul(tint, scalar("Emissive", 0.0, -1500, 920), -1100, 900)
    ML.connect_material_property(em, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    ML.recompile_material(mat)
    u.EditorAssetLibrary.save_loaded_asset(mat)
    report["parent_expressions"] = ML.get_num_material_expressions(mat)
    return mat


def instance(name, mid, parent, textures):
    folder = DEST + "/Materials"
    mi = u.load_asset(folder + "/" + name)
    if mi is None:
        mi = AT.create_asset(name, folder, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    ML.set_material_instance_parent(mi, parent)
    slot = CFG["slots"].get(mid, {"material": None})
    col = GAME["colours_linear"].get(mid) or [0.5, 0.5, 0.5]
    mk = CFG["masks"]
    S, V = ML.set_material_instance_scalar_parameter_value, ML.set_material_instance_vector_parameter_value
    V(mi, "Tint", u.LinearColor(col[0], col[1], col[2], 1.0))
    V(mi, "DirtColour", u.LinearColor(mk["dirt_colour"][0], mk["dirt_colour"][1], mk["dirt_colour"][2], 1.0))
    info = {"material": slot.get("material"), "tint_linear": col}
    if slot.get("material"):
        m = slot["material"]
        for s in ("BC", "N", "ORM"):
            ML.set_material_instance_texture_parameter_value(mi, s, textures[m][s])
        scale = float(slot["uv_m"]) / float(textures[m]["tile_m"])
        S(mi, "UVScale", scale)
        S(mi, "UseTex", 1.0)
        for p, k in (("EdgeWear", "edge_wear"), ("Recess", "recess"), ("Dirt", "dirt"), ("Variation", "variation")):
            S(mi, p, float(mk[k]))
        info["uv_scale"] = scale
    else:
        S(mi, "UseTex", 0.0)
        S(mi, "Roughness", float(slot.get("roughness", 0.8)))
        S(mi, "Emissive", float(slot.get("emissive", 0.0)))
        for p in ("EdgeWear", "Recess", "Dirt", "Variation"):
            S(mi, p, 0.0)
    ML.update_material_instance(mi)
    u.EditorAssetLibrary.save_loaded_asset(mi)
    report["materials"][mid] = info
    return mi


def spawn(cls, label, loc, rot=None):
    a = EA.spawn_actor_from_class(cls, loc, rot or u.Rotator())
    a.set_actor_label(label)
    a.set_folder_path(FOLDER + "/" + ASSET)
    return a


def flat_instance(name, parent, colour, roughness):
    """An instance of M_HB_Tile without textures (the ground slab of a render set-up)."""
    mi = u.load_asset(SHARED + "/" + name)
    if mi is None:
        mi = AT.create_asset(name, SHARED, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    ML.set_material_instance_parent(mi, parent)
    ML.set_material_instance_vector_parameter_value(mi, "Tint", u.LinearColor(colour[0], colour[1], colour[2], 1.0))
    for p, v in (("UseTex", 0.0), ("Roughness", roughness), ("EdgeWear", 0.0), ("Recess", 0.0), ("Dirt", 0.0),
                 ("Variation", 0.0), ("Emissive", 0.0)):
        ML.set_material_instance_scalar_parameter_value(mi, p, v)
    ML.update_material_instance(mi)
    u.EditorAssetLibrary.save_loaded_asset(mi)
    return mi


def render_setup(look):
    """The lighting of a review map, from the request key "render" (the buildings' map has none: there the first
    asset brings a default sun and sky). The actors live in the outliner folder <folder>/_render and are replaced
    on every run, so the numbers of the request are what the map shows.
      {"sun": {"pitch": -40, "yaw": -35, "intensity": 5, "colour": [1, 0.95, 0.85]}, "sky_intensity": 1.0,
       "fog_density": 0.01, "exposure_ev": 0.0 (exposure compensation of an unbound post-process volume),
       "ground_colour": [r, g, b]}"""
    folder = FOLDER + "/_render"
    for a in EA.get_all_level_actors():
        if str(a.get_folder_path()) == folder:
            EA.destroy_actor(a)

    def add(cls, label, loc=u.Vector(0, 0, 0), rot=None):
        a = EA.spawn_actor_from_class(cls, loc, rot or u.Rotator())
        a.set_actor_label(label)
        a.set_folder_path(folder)
        return a

    s = look.get("sun", {})
    sun = add(u.DirectionalLight, "RENDER sun", u.Vector(0, 0, 3000),
              u.Rotator(roll=0.0, pitch=float(s.get("pitch", -42.0)), yaw=float(s.get("yaw", -35.0))))
    c = s.get("colour", [1.0, 1.0, 1.0])
    sun.light_component.set_editor_property("intensity", float(s.get("intensity", 6.0)))
    sun.light_component.set_editor_property("light_color", u.Color(r=int(c[0] * 255), g=int(c[1] * 255),
                                                                   b=int(c[2] * 255), a=255))
    sun.light_component.set_editor_property("atmosphere_sun_light", True)
    sky = add(u.SkyLight, "RENDER sky light", u.Vector(0, 0, 2500))
    sky.light_component.set_editor_property("real_time_capture", True)
    sky.light_component.set_editor_property("intensity", float(look.get("sky_intensity", 1.0)))
    add(u.SkyAtmosphere, "RENDER sky")
    if look.get("fog_density"):
        fog = add(u.ExponentialHeightFog, "RENDER fog")
        fog.component.set_editor_property("fog_density", float(look["fog_density"]))
    if "exposure_ev" in look:
        pp = add(u.PostProcessVolume, "RENDER post process")
        pp.set_editor_property("unbound", True)
        st = pp.get_editor_property("settings")
        st.set_editor_property("override_auto_exposure_bias", True)
        st.set_editor_property("auto_exposure_bias", float(look["exposure_ev"]))
        pp.set_editor_property("settings", st)
    report["render"] = look


jobs = []
state = {"i": 0, "next": 0.0, "pending": None}


def finish(status, error=None):
    report["status"] = status
    if error:
        report["error"] = error
    save_report()
    u.unregister_slate_post_tick_callback(handle)
    u.EditorPythonScripting.set_keep_python_script_alive(False)
    if REQ.get("quit", True):
        u.SystemLibrary.quit_editor()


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
            elif now - state["asked"] > 120:
                raise RuntimeError("screenshot timed out: %s" % job["file"])
            return
        if now < state["next"]:
            return
        if state["i"] >= len(jobs):
            LE.save_current_level()
            finish("pass")
            return
        job = jobs[state["i"]]
        u.EditorLevelLibrary.set_level_viewport_camera_info(job["cam"].get_actor_location(), job["cam"].get_actor_rotation())
        state.update(pending=job, start=time.time(), asked=now)
        u.AutomationLibrary.take_high_res_screenshot(job["size"][0], job["size"][1], str(job["file"]), camera=job["cam"], delay=2.0)
    except Exception:
        finish("fail", traceback.format_exc())


def main():
    if Path(u.Paths.project_dir()).resolve() != P.resolve():
        raise RuntimeError("wrong Unreal project: " + u.Paths.project_dir())
    textures, used = {}, []
    for m in sorted({v["material"] for v in CFG["slots"].values() if v.get("material")}):
        textures[m] = {sfx: texture(m, sfx) for sfx in ("BC", "N", "ORM")}
        textures[m]["tile_m"] = json.loads((MATSRC / m / "material.json").read_text(encoding="utf-8"))["tile_m"]
    step("textures imported: %s" % sorted(textures))
    parent = parent_material(textures[sorted(textures)[0]])
    step("M_HB_Tile built")
    mesh = import_mesh(SRC / ("SM_%s.fbx" % ASSET), "SM_%s" % ASSET)
    for i, slot in enumerate(mesh.get_editor_property("static_materials")):
        nm = str(slot.get_editor_property("imported_material_slot_name") or slot.get_editor_property("material_slot_name"))
        mid = nm.split("/")[-1]
        mid = mid[2:] if mid.startswith("M_") else mid
        mesh.set_material(i, instance("MI_%s_%s" % (ASSET, mid), mid, parent, textures))
        used.append(mid)
    u.EditorAssetLibrary.save_loaded_asset(mesh)
    ext = mesh.get_bounds().box_extent
    size = [round(2 * ext.x / 100, 3), round(2 * ext.y / 100, 3), round(2 * ext.z / 100, 3)]
    report["mesh"] = {"asset": mesh.get_path_name(), "triangles": mesh.get_num_triangles(0),
                      "expected_triangles": GAME["triangles"], "size_m": size, "expected_size_m_houdini_xyz": GAME["size_m"],
                      "centre_m": [round(v / 100, 3) for v in (mesh.get_bounds().origin.x, mesh.get_bounds().origin.y,
                                                                mesh.get_bounds().origin.z)],
                      "size_ok": max(abs(a - b) for a, b in zip(sorted(size), sorted(GAME["size_m"]))) < 0.03,
                      "slots": used, "textures": sorted(textures)}
    step("mesh imported: %d triangles, slots %s" % (report["mesh"]["triangles"], used))

    if not u.EditorAssetLibrary.does_asset_exist(MAP):
        if not LE.new_level(MAP):
            raise RuntimeError("cannot create " + MAP)
        report["map_created"] = True
    elif not LE.load_level(MAP):
        raise RuntimeError("cannot load " + MAP)
    for a in EA.get_all_level_actors():                       # re-run: replace our own actors only
        if str(a.get_folder_path()) == FOLDER + "/" + ASSET:
            EA.destroy_actor(a)
    look = REQ.get("render")
    if look:
        render_setup(look)
    kinds = set(a.get_class().get_name() for a in EA.get_all_level_actors())
    off = REQ.get("offset_m") or [0, 0]                       # the asset's spot in the map (run_game_batch.py)
    base = u.Vector(off[0] * 100.0, off[1] * 100.0, 0)
    report["offset_m"] = list(off)
    g = spawn(u.StaticMeshActor, "%s ground" % ASSET, base + u.Vector(0, 0, -28))   # top 3 cm under z = 0
    g.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Cube.Cube"))
    gm = float(REQ.get("ground_m", 60))
    g.set_actor_scale3d(u.Vector(gm, gm, 0.5))
    if look and look.get("ground_colour"):
        g.static_mesh_component.set_material(0, flat_instance("MI_Ground", parent, look["ground_colour"], 0.95))
    act = spawn(u.StaticMeshActor, "%s_GAME" % ASSET, base)
    act.static_mesh_component.set_static_mesh(mesh)
    if "DirectionalLight" not in kinds:
        s = spawn(u.DirectionalLight, "%s sun" % ASSET, base + u.Vector(0, 0, 2000), u.Rotator(roll=0.0, pitch=-42.0, yaw=-35.0))
        s.light_component.set_editor_property("intensity", 6.0)
        s.light_component.set_editor_property("atmosphere_sun_light", True)
    if "SkyLight" not in kinds:
        k = spawn(u.SkyLight, "%s sky light" % ASSET, base + u.Vector(0, 0, 1500))
        k.light_component.set_editor_property("real_time_capture", True)
    if "SkyAtmosphere" not in kinds:
        spawn(u.SkyAtmosphere, "%s sky" % ASSET, base)
    c = act.get_actor_location() + mesh.get_bounds().origin
    R = max(ext.x, ext.y, ext.z)
    lowc = c + u.Vector(0, 0, -0.15 * R)                     # aim a little below the centre: the ground stays in view
    cams = [("persp_a", c + u.Vector(2.9 * R, -4.0 * R, 1.7 * R), lowc, (1920, 1080), 45.0),
            ("persp_b", c + u.Vector(2.9 * R, 4.0 * R, 1.7 * R), lowc, (1920, 1080), 45.0),
            ("persp_c", c + u.Vector(-3.2 * R, -3.5 * R, 1.2 * R), lowc, (1920, 1080), 45.0),
            ("close_wall", c + u.Vector(1.25 * R, -1.5 * R, 0.1 * R), c + u.Vector(0, 0, -0.25 * R), (1920, 1080), 40.0),
            ("close_roof", c + u.Vector(1.2 * R, -1.5 * R, 1.5 * R), c + u.Vector(0, 0, 0.45 * R), (1920, 1080), 40.0)]
    for s in REQ.get("shots") or []:                         # extra cameras of the request
        cams.append((s["id"], base + u.Vector(*[v * 100.0 for v in s["eye"]]),
                     base + u.Vector(*[v * 100.0 for v in s["target"]]), (1920, 1080), float(s.get("fov", 40.0))))
    for cid, eye, tgt, sz, fov in cams:
        cam = spawn(u.CameraActor, "CAM_%s_%s" % (ASSET, cid), eye, u.MathLibrary.find_look_at_rotation(eye, tgt))
        cam.camera_component.set_editor_property("field_of_view", fov)
        jobs.append({"id": cid, "cam": cam, "file": OUT / ("%s_%s.png" % (ASSET, cid)), "size": sz})
    LE.save_current_level()
    step("level ready: %d cameras" % len(jobs))
    for cmd in ("Slate.bAllowThrottling 0", "r.ScreenPercentage 100", "r.Streaming.PoolSize 3000"):
        u.SystemLibrary.execute_console_command(None, cmd)
    perf = u.get_default_object(u.load_class(None, "/Script/UnrealEd.EditorPerformanceSettings"))
    perf.set_editor_property("bThrottleCPUWhenNotForeground", False)
    state["next"] = time.monotonic() + 40.0                   # let shaders / textures / lighting settle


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
