"""Bakery pipeline. Run with Blender:

    blender -b --factory-startup --python AIAssistent/tools/blender/bakery/run.py -- <stage> [options]

Stages: build (source mesh + procedural materials), bake (texture sets + game-ready blend),
export (FBX / GLB), render (previews), all.
Final results go to Assets/Blender/test, scratch to Assets/Blender/temp/bakery.
"""
import json
import math
import os
import sys
import time

import bpy

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
REPO = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
OUT = os.path.join(REPO, "Assets", "Blender", "test")
TMP = os.path.join(REPO, "Assets", "Blender", "temp", "bakery")
SRC_BLEND = os.path.join(TMP, "bakery_source.blend")
GAME_BLEND = os.path.join(OUT, "bakery_gameready.blend")

SETS = (("building", "Bakery_Building", 4096, 12), ("props", "Bakery_Props", 2048, 8))

VIEWS = {
    # name: (target, azimuth, elevation, distance, lens, ortho scale, resolution)
    "hero": ((-0.55, -0.9, 2.55), 45.0, 25.0, 25.0, 70.0, None, (1600, 1280)),
    "back": ((0.0, 0.4, 2.5), 218.0, 24.0, 25.0, 70.0, None, (1600, 1280)),
    "front": ((0.0, 0.0, 3.1), 0.0, 3.0, 40.0, 50.0, 11.5, (1400, 1050)),
    "left": ((0.0, -0.6, 3.1), 90.0, 3.0, 40.0, 50.0, 11.5, (1400, 1050)),
    "rear": ((0.0, 0.0, 3.1), 180.0, 3.0, 40.0, 50.0, 11.5, (1400, 1050)),
    "top": ((0.0, -0.8, 0.0), 0.0, 89.9, 40.0, 50.0, 12.5, (1400, 1050)),
    "close": ((-3.1, -1.4, 1.55), 62.0, 9.0, 7.5, 50.0, None, (1600, 1200)),
}


def log(*a):
    print("[bakery]", *a, flush=True)


def stage_build(opts):
    from bakery import model
    from blib import materials

    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    mats = materials.build_all()
    A = model.assemble()
    info = {}
    for group, name, tex, pad in SETS + (("preview", "Preview_Ground", 1024, 4),):
        t = time.time()
        ob, inf = A.build(group, name, mats, tex, pad, scene.collection)
        me = ob.data
        inf["tris"] = sum(len(p.vertices) - 2 for p in me.polygons)
        inf["verts"] = len(me.vertices)
        inf["seconds"] = round(time.time() - t, 1)
        info[group] = inf
        log(group, json.dumps(inf))
    os.makedirs(TMP, exist_ok=True)
    with open(os.path.join(TMP, "build_info.json"), "w", encoding="utf-8") as f:
        json.dump(info, f, indent=1)
    bpy.ops.wm.save_as_mainfile(filepath=SRC_BLEND)
    if "--preview" in opts:
        views = [v for v in VIEWS if v in opts] or ["hero"]
        render_views(scene, os.path.join(TMP, "src"), views, samples=48, scale=0.75)


def render_views(scene, prefix, views, samples=160, scale=1.0, clay=False):
    from blib import scenekit

    scenekit.setup_cycles(scene, samples=samples)
    scenekit.setup_world(scene)
    scenekit.add_sun(scene)
    scenekit.add_backdrop(scene)
    out = []
    for name in views:
        target, az, el, dist, lens, ortho, res = VIEWS[name]
        cam = scenekit.camera(scene, "Cam_" + name, target, az, el, dist, lens, ortho)
        scene.render.resolution_x, scene.render.resolution_y = int(res[0] * scale), int(res[1] * scale)
        t = time.time()
        path = scenekit.render(scene, cam, f"{prefix}_{name}.png")
        log("render", name, round(time.time() - t, 1), "s", path)
        out.append(path)
    return out


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    stage = argv[0] if argv else "build"
    opts = argv[1:]
    if stage in ("build", "all"):
        stage_build(opts)
    if stage in ("bake", "all"):
        from bakery import stages
        stages.stage_bake(opts)
    if stage in ("export", "all"):
        from bakery import stages
        stages.stage_export(opts)
    if stage in ("render", "all"):
        from bakery import stages
        stages.stage_render(opts)


if __name__ == "__main__":
    main()
