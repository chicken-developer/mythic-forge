"""Bake, export and render stages of the bakery pipeline (see run.py)."""
import json
import math
import os
import shutil
import time

import bpy
import numpy as np

from bakery import model
from bakery.run import GAME_BLEND, OUT, REPO, SETS, SRC_BLEND, TMP, VIEWS, log, render_views
from blib import bakekit, scenekit

TEX_DIR = os.path.join(OUT, "textures")
REN_DIR = os.path.join(OUT, "renders")
EXP_DIR = os.path.join(OUT, "export")
REPORT = os.path.join(REPO, "AIAssistent", "docs", "blender_bakery_report.json")
MAPS = ("BC", "N", "N_DX", "ORM", "E")


def _opt(opts, key, default):
    return type(default)(opts[opts.index(key) + 1]) if key in opts else default


def _box_object(scene, name, lo, hi):
    x0, y0, z0 = lo
    x1, y1, z1 = hi
    v = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0), (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
    f = [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
    me = bpy.data.meshes.new(name)
    me.from_pydata(v, [], f)
    ob = bpy.data.objects.new(name, me)
    scene.collection.objects.link(ob)
    return ob


def _collision(scene, base):
    m = model
    obs = [_box_object(scene, f"UCX_{base}_00", (-m.HX - 0.08, -m.HY - 0.08, 0.0), (m.HX + 0.08, m.HY + 0.08, m.WALL_TOP))]
    zt, ze = m.ZR + 0.22, m.zu(m.SE)
    v = []
    for x in (-m.RX - 0.08, m.RX + 0.08):
        v += [(x, -m.SE, ze), (x, m.SE, ze), (x, 0.0, zt)]
    f = [(0, 2, 1), (3, 4, 5), (0, 1, 4, 3), (1, 2, 5, 4), (2, 0, 3, 5)]
    me = bpy.data.meshes.new(f"UCX_{base}_01")
    me.from_pydata(v, [], f)
    ob = bpy.data.objects.new(f"UCX_{base}_01", me)
    scene.collection.objects.link(ob)
    obs.append(ob)
    for o in obs:
        o.display_type = "WIRE"
        o.hide_render = True
    return obs


def stage_bake(opts):
    scale = _opt(opts, "--scale", 1.0)
    bpy.ops.wm.open_mainfile(filepath=SRC_BLEND)
    scene = bpy.context.scene
    scenekit.setup_cycles(scene, samples=64, denoise=False)
    scenekit.setup_world(scene)
    os.makedirs(TEX_DIR, exist_ok=True)
    for _, name, _, _ in SETS:
        bakekit.triangulate(bpy.data.objects[name])
    report, paths_of = {}, {}
    for group, name, tex, pad in SETS:
        size = int(tex * scale)
        ob = bpy.data.objects[name]
        t = time.time()
        maps = bakekit.bake_object(scene, ob, size)
        out, cov = bakekit.compose(maps, ao_mix=0.5, dilate=max(4, int(12 * scale)))
        paths = {}
        for key in MAPS:
            p = os.path.join(TEX_DIR, f"T_{name}_{key}.png")
            if key == "E" and float(maps["emit"].max()) < 1e-3:      # nothing glows in this set: no map
                if os.path.exists(p):
                    os.remove(p)
                continue
            paths[key] = p
            bakekit.write_png(p, out[key])
        paths_of[name] = paths
        report[name] = dict(texture_px=size, uv_coverage=round(cov, 3), bake_seconds=round(time.time() - t, 1),
                            maps=[os.path.basename(p) for p in paths.values()])
        log("baked", name, report[name])
    ground = bpy.data.objects.get("Preview_Ground")
    if ground:
        bpy.data.objects.remove(ground)
    for group, name, tex, pad in SETS:
        ob = bpy.data.objects[name]
        mat = bakekit.game_material("M_" + name, paths_of[name])
        bakekit.finalize_mesh(ob, mat, "SM_" + name)
        report[name]["mesh"] = bakekit.mesh_stats(ob, int(tex * scale))
    _collision(scene, "SM_Bakery_Building")
    bpy.data.orphans_purge(do_local_ids=True, do_linked_ids=True, do_recursive=True)
    bpy.ops.wm.save_as_mainfile(filepath=GAME_BLEND)
    bpy.ops.file.make_paths_relative()
    bpy.ops.wm.save_mainfile()
    try:
        with open(os.path.join(TMP, "build_info.json"), encoding="utf-8") as f:
            report["source"] = json.load(f)
    except OSError:
        pass
    with open(REPORT, "w", encoding="utf-8", newline="\n") as f:
        json.dump(report, f, indent=1)
    log("report", REPORT)


def stage_export(opts):
    bpy.ops.wm.open_mainfile(filepath=GAME_BLEND)
    scene = bpy.context.scene
    os.makedirs(EXP_DIR, exist_ok=True)
    sm = [o for o in scene.objects if o.name.startswith("SM_")]
    ucx = [o for o in scene.objects if o.name.startswith("UCX_")]

    def select(obs):
        for o in scene.objects:
            o.select_set(False)
        for o in obs:
            o.hide_set(False)
            o.select_set(True)
        bpy.context.view_layer.objects.active = obs[0]

    select(sm + ucx)
    fbx = os.path.join(EXP_DIR, "SM_Bakery.fbx")
    bpy.ops.export_scene.fbx(filepath=fbx, use_selection=True, object_types={"MESH"}, apply_unit_scale=True,
                             apply_scale_options="FBX_SCALE_UNITS", mesh_smooth_type="FACE", use_tspace=True,
                             use_triangles=True, use_mesh_modifiers=True, bake_anim=False, path_mode="AUTO",
                             embed_textures=False, axis_forward="-Z", axis_up="Y")
    select(sm)
    glb = os.path.join(EXP_DIR, "SM_Bakery.glb")
    bpy.ops.export_scene.gltf(filepath=glb, export_format="GLB", use_selection=True, export_apply=True,
                              export_tangents=True, export_yup=True, export_animations=False)
    for p in (fbx, glb):
        log("exported", p, f"{os.path.getsize(p) / 1e6:.2f} MB")


# ------------------------------------------------------------------ previews
def _resize(a, h, w):
    H, W = a.shape[:2]
    ys, xs = (np.arange(h) + 0.5) * H / h - 0.5, (np.arange(w) + 0.5) * W / w - 0.5
    y0, x0 = np.clip(np.floor(ys).astype(int), 0, H - 1), np.clip(np.floor(xs).astype(int), 0, W - 1)
    y1, x1 = np.clip(y0 + 1, 0, H - 1), np.clip(x0 + 1, 0, W - 1)
    fy, fx = np.clip(ys - y0, 0, 1)[:, None, None], np.clip(xs - x0, 0, 1)[None, :, None]
    if H > 2 * h:                                  # box filter first when shrinking a lot
        k = H // h
        a = a[:H - H % k, :W - W % k].reshape(H // k, k, W // k, k, -1).mean(axis=(1, 3))
        return _resize(a, h, w)
    return (a[y0][:, x0] * (1 - fy) * (1 - fx) + a[y0][:, x1] * (1 - fy) * fx + a[y1][:, x0] * fy * (1 - fx)
            + a[y1][:, x1] * fy * fx)


def _fit(a, h, w, bg=(0.93, 0.90, 0.84)):
    H, W = a.shape[:2]
    s = min(h / H, w / W)
    r = _resize(a, max(1, int(H * s)), max(1, int(W * s)))
    out = np.empty((h, w, 3), np.float32)
    out[:] = bg
    y, x = (h - r.shape[0]) // 2, (w - r.shape[1]) // 2
    out[y:y + r.shape[0], x:x + r.shape[1]] = r
    return out


def _grid(images, cols, cell, gap=12, bg=(0.93, 0.90, 0.84)):
    rows = math.ceil(len(images) / cols)
    ch, cw = cell
    out = np.empty((rows * ch + (rows + 1) * gap, cols * cw + (cols + 1) * gap, 3), np.float32)
    out[:] = bg
    for i, im in enumerate(images):
        r, c = rows - 1 - i // cols, i % cols      # arrays are bottom row first
        y, x = gap + r * (ch + gap), gap + c * (cw + gap)
        out[y:y + ch, x:x + cw] = _fit(im, ch, cw, bg)
    return out


def _uv_layout(ob, bc_path, size=2048):
    me = ob.data
    img = bakekit.read_image(bc_path)
    img = _resize(img, size, size) * 0.55 + 0.05
    uv = np.empty(len(me.loops) * 2, np.float32)
    me.attributes["UVMap"].data.foreach_get("vector", uv)
    t = uv.reshape(-1, 3, 2) * size
    for i, j in ((0, 1), (1, 2), (2, 0)):
        a, b = t[:, i], t[:, j]
        n = int(np.ceil(np.abs(b - a).max())) + 1
        s = np.linspace(0, 1, min(n, 600))[None, :, None]
        p = (a[:, None, :] * (1 - s) + b[:, None, :] * s).reshape(-1, 2)
        x, y = np.clip(p[:, 0].astype(int), 0, size - 1), np.clip(p[:, 1].astype(int), 0, size - 1)
        img[y, x] = (0.35, 1.0, 0.75)
    return img


def stage_render(opts):
    bpy.ops.wm.open_mainfile(filepath=GAME_BLEND)
    scene = bpy.context.scene
    os.makedirs(REN_DIR, exist_ok=True)
    with bpy.data.libraries.load(SRC_BLEND) as (src, dst):
        dst.objects = [n for n in src.objects if n == "Preview_Ground"]
    for o in dst.objects:
        if o is not None:
            scene.collection.objects.link(o)
    views = [v for v in VIEWS if v in opts] or [v for v in VIEWS if v != "close"] + ["close"]
    samples = _opt(opts, "--samples", 192)
    prefix = os.path.join(REN_DIR, "bakery")
    render_views(scene, prefix, views, samples=samples)
    if "--no-extras" in opts:
        return
    # wireframe on the hero camera
    wire = bpy.data.materials.new("PreviewWire")
    wire.use_nodes = True
    nt = wire.node_tree
    bsdf = nt.nodes.get("Principled BSDF")
    wf = nt.nodes.new("ShaderNodeWireframe")
    wf.use_pixel_size = True
    wf.inputs["Size"].default_value = 1.1
    mix = nt.nodes.new("ShaderNodeMix")
    mix.data_type = "RGBA"
    mix.inputs[6].default_value = (0.78, 0.76, 0.72, 1)
    mix.inputs[7].default_value = (0.05, 0.07, 0.10, 1)
    nt.links.new(wf.outputs[0], mix.inputs[0])
    nt.links.new(mix.outputs[2], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = 1.0
    bpy.context.view_layer.material_override = wire
    g = bpy.data.objects.get("Preview_Ground")
    if g:
        g.hide_render = True
    scene.cycles.samples = 64
    scene.camera = bpy.data.objects["Cam_hero"]
    target, az, el, dist, lens, ortho, res = VIEWS["hero"]
    scene.render.resolution_x, scene.render.resolution_y = res
    scenekit.render(scene, scene.camera, prefix + "_wire.png")
    bpy.context.view_layer.material_override = None
    # UV layouts, texture sheet, overview, comparison with the concept
    sheets = []
    for _, name, tex, _ in SETS:
        ob = bpy.data.objects["SM_" + name]
        lay = _uv_layout(ob, os.path.join(TEX_DIR, f"T_{name}_BC.png"))
        bakekit.write_png(os.path.join(REN_DIR, f"uv_{name}.png"), lay)
        row = [bakekit.read_image(p) for p in (os.path.join(TEX_DIR, f"T_{name}_{k}.png")
                                               for k in ("BC", "N", "ORM", "E")) if os.path.exists(p)]
        row += [np.zeros((8, 8, 3), np.float32)] * (4 - len(row))
        sheets += [lay] + row
    bakekit.write_png(os.path.join(REN_DIR, "bakery_textures.png"), _grid(sheets, 5, (640, 640)))
    order = [v for v in ("hero", "back", "front", "left", "rear", "top") if v in views]
    ims = [bakekit.read_image(f"{prefix}_{v}.png") for v in order] + [bakekit.read_image(prefix + "_wire.png")]
    bakekit.write_png(os.path.join(REN_DIR, "bakery_overview.png"), _grid(ims, 3, (720, 900)))
    ref = os.path.join(OUT, "ref", "bakery_concept.webp")
    if os.path.exists(ref) and "hero" in views:
        r = bakekit.read_image(ref)
        H, W = r.shape[:2]
        crop = r[int(H * 0.39):int(H * 0.955), 0:int(W * 0.47)]
        bakekit.write_png(os.path.join(REN_DIR, "bakery_vs_concept.png"),
                          _grid([crop, bakekit.read_image(prefix + "_hero.png")], 2, (1000, 1250)))
    log("renders in", REN_DIR)
