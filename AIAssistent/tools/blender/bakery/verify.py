"""Re-import the exported FBX and GLB into empty scenes and report what an engine would get.

    blender -b --factory-startup --python AIAssistent/tools/blender/bakery/verify.py

Writes Assets/temp/blender/bakery/verify.json and a render of the re-imported GLB.
"""
import json
import os
import sys

import bpy

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))

from bakery.run import OUT, TMP, VIEWS  # noqa: E402
from blib import scenekit  # noqa: E402


def stats():
    out = {}
    for o in bpy.context.scene.objects:
        if o.type != "MESH":
            continue
        me = o.data
        dim = [round(d, 3) for d in o.dimensions]
        out[o.name] = dict(triangles=sum(len(p.vertices) - 2 for p in me.polygons), vertices=len(me.vertices),
                           uv_layers=[u.name for u in me.uv_layers], materials=[m.name for m in me.materials if m],
                           dimensions_m=dim, scale=[round(s, 4) for s in o.scale],
                           location=[round(v, 3) for v in o.location])
    return out


def main():
    rep = {}
    fbx = os.path.join(OUT, "export", "SM_Bakery.fbx")
    glb = os.path.join(OUT, "export", "SM_Bakery.glb")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    try:
        bpy.ops.wm.fbx_import(filepath=fbx)
        rep["fbx_importer"] = "wm.fbx_import"
    except Exception as e:  # older importer
        bpy.ops.import_scene.fbx(filepath=fbx)
        rep["fbx_importer"] = "import_scene.fbx (" + type(e).__name__ + ")"
    rep["fbx"] = stats()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=glb)
    rep["glb"] = stats()
    rep["glb_images"] = {i.name: list(i.size) for i in bpy.data.images if i.size[0]}
    scene = bpy.context.scene
    scenekit.setup_cycles(scene, samples=48)
    scenekit.setup_world(scene)
    scenekit.add_sun(scene)
    scenekit.add_backdrop(scene, z=0.0)
    target, az, el, dist, lens, ortho, res = VIEWS["hero"]
    cam = scenekit.camera(scene, "Cam", target, az, el, dist, lens, ortho)
    scene.render.resolution_x, scene.render.resolution_y = res[0] // 2, res[1] // 2
    scenekit.render(scene, cam, os.path.join(TMP, "verify_glb_hero.png"))
    with open(os.path.join(TMP, "verify.json"), "w", encoding="utf-8") as f:
        json.dump(rep, f, indent=1)
    print("[verify]", json.dumps(rep, indent=1))


main()
