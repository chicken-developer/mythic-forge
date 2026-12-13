"""Sculpt step of the kit modules (standard, 7.3), in Blender for the time being (ZBrush is the standard's tool; its
licence did not start on 2026-12-06 and the owner asked for Blender instead). Runs without a window:

    blender -b --factory-startup --python tools/blender/kit_sculpt.py -- [kit_id ...]

For every variant of every kit of the manifest (or the named kits) that has a 'sculpt_base' file:
  reads   'sculpt_base' (Maya's cleaned solids of the sculpted materials, with their UVs)
  does    crease 1 on the edges sharper than standards.kit.hard_angle_deg (the form holds under subdivision),
          a vertex group that fades to 0 at the joining borders (the foot; for a kit with fit = width also its
          sides and its top), Catmull-Clark subdivision, displacement by procedural noise along the normal (through
          that group), and the bed joints of the masonry (a level groove every course, a generated image as texture). All as MODIFIERS: nothing is applied in the scene. No decimation here: Blender's Decimate
          stretched the UVs (see data/kit/kit_sculpt.json), Maya reduces the mesh in tools/maya/kit_finish.py.
  writes  'sculpt_scene' (.blend): the base mesh with its modifier stack. An artist opens it, changes the stack or
          adds a Multires and sculpts by hand, then runs this tool with --export-only.
          'high' (.obj, cm): the stack applied, with its UVs: the full sculpt, which tools/maya/kit_finish.py
          reduces and puts into the kit in place of the stone solids. A derived file (not in git).
  writes  kit/export/kit_sculpt_report.json. Exit 1 when a result leaves the bounds of its base by more than
          the tolerance of data/kit/kit_sculpt.json.
--export-only: open each existing 'sculpt_scene' and write 'high' from it, without rebuilding the scene.
"""
import hashlib
import json
import math
import os
import sys
import time

import bmesh
import bpy
from mathutils import Vector

sys.path.insert(0, os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")))
import ktpaths  # noqa: E402
ROOT = ktpaths.ASSETS
ARGS = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
EXPORT_ONLY = "--export-only" in ARGS
WANTED = [a for a in ARGS if not a.startswith("-")]
AXES = {"forward_axis": "NEGATIVE_Z", "up_axis": "Y"}        # the files are Y up, like Maya and Houdini


def load(*parts):
    with open(os.path.join(ROOT, "data", *parts), encoding="utf-8") as f:
        return json.load(f)


def path_of(kit, key, variant):
    return os.path.join(ROOT, kit[key].format(v=variant)).replace(os.sep, "/")


def bounds(obj, evaluated=False):
    if evaluated:
        graph = bpy.context.evaluated_depsgraph_get()
        mesh = obj.evaluated_get(graph).to_mesh()
        points = [obj.matrix_world @ v.co for v in mesh.vertices]
        count = (len(mesh.vertices), len(mesh.polygons))
        obj.evaluated_get(graph).to_mesh_clear()
    else:
        points = [obj.matrix_world @ v.co for v in obj.data.vertices]
        count = (len(obj.data.vertices), len(obj.data.polygons))
    lo = Vector((min(p.x for p in points), min(p.y for p in points), min(p.z for p in points)))
    hi = Vector((max(p.x for p in points), max(p.y for p in points), max(p.z for p in points)))
    return lo, hi, count


def crease_hard_edges(mesh, hard_angle_deg):
    """Crease 1 on every edge sharper than the standards' hard angle: the subdivision keeps the solid's form there
    (an unbevelled corner would be rounded by a whole polygon otherwise). Returns how many."""
    bm = bmesh.new()
    bm.from_mesh(mesh)
    layer = bm.edges.layers.float.get("crease_edge") or bm.edges.layers.float.new("crease_edge")
    limit, count = math.radians(hard_angle_deg), 0
    for edge in bm.edges:
        if len(edge.link_faces) == 2 and edge.calc_face_angle(0.0) > limit:
            edge[layer] = 1.0
            count += 1
    bm.to_mesh(mesh)
    bm.free()
    return count


def build(kit, variant, cfg, hard_angle_deg):
    """A new scene: the sculpt base and its modifier stack."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.wm.obj_import(filepath=path_of(kit, "sculpt_base", variant), global_scale=0.01, **AXES)     # cm -> m
    objs = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    if len(objs) != 1:
        raise RuntimeError("%d meshes in the sculpt base, one expected" % len(objs))
    obj = objs[0]
    obj.name = "%s_%02d_sculpt" % (kit["kit_id"], variant)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    # the import leaves the scale (cm -> m) and the axis turn on the object: a Displace modifier works in the object's
    # own units, so its strength in metres would be a hundredth. Applied: local coordinates are metres, Z up.
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    for poly in obj.data.polygons:
        poly.use_smooth = True
    if obj.data.has_custom_normals:             # Maya's normals would shade the sculpt as if it were the flat base
        bpy.ops.mesh.customdata_custom_splitnormals_clear()
    obj["creased_edges"] = crease_hard_edges(obj.data, hard_angle_deg)
    # the joining borders: Blender is Z up here, the kit's width is X, its height Z
    fade = float(cfg["border_fade"])
    width, height = float(kit["width"]), float(kit["height"])
    group = obj.vertex_groups.new(name="sculpt")
    fitted = kit.get("fit") == "width"
    for v in obj.data.vertices:
        p = obj.matrix_world @ v.co
        d = p.z
        if fitted:
            d = min(d, width * 0.5 - abs(p.x), height - p.z)
        group.add([v.index], max(0.0, min(1.0, d / fade)), "REPLACE")
    sub = obj.modifiers.new("subdivision", "SUBSURF")
    sub.subdivision_type = "CATMULL_CLARK"
    sub.levels = sub.render_levels = int(cfg["subdivision"])
    sub.uv_smooth = "PRESERVE_BOUNDARIES"
    sub.use_creases = True
    # the noise is read in the frame of an empty: every kit variant gets its own piece of it, always the same one
    seed = int(hashlib.md5(("%s/%02d" % (kit["kit_id"], variant)).encode()).hexdigest()[:6], 16)
    origin = bpy.data.objects.new("noise_origin", None)
    origin.location = ((seed % 97) * 3.1, ((seed // 97) % 89) * 2.7, ((seed // 8633) % 83) * 1.9)
    bpy.context.scene.collection.objects.link(origin)
    for layer in cfg["displace"]:
        tex = bpy.data.textures.new("noise_" + layer["name"], "CLOUDS")
        tex.noise_scale = float(layer["noise_scale"])
        tex.noise_depth = int(layer["depth"])
        mod = obj.modifiers.new("displace_" + layer["name"], "DISPLACE")
        mod.texture = tex
        mod.texture_coords = "OBJECT"
        mod.texture_coords_object = origin
        mod.direction = "NORMAL"
        mod.mid_level = 0.5
        mod.strength = float(layer["strength"])
        mod.vertex_group = "sculpt"
    joints = cfg.get("joints")
    if joints:                                                # bed joints: a groove every course, level, from the foot up
        course, rows = float(joints["course_m"]), 512
        img = bpy.data.images.new("bed_joint", 4, rows, alpha=False, float_buffer=True, is_data=True)
        half = 0.5 * float(joints["width_m"]) / course         # half the groove, as a share of the course
        column = []
        for r in range(rows):                                  # the groove lies in the middle of the tile (v = 0.5 is height 0)
            d = abs((r + 0.5) / rows - 0.5)
            column.append(1.0 if d >= half else 0.5 - 0.5 * math.cos(math.pi * d / half))
        img.pixels.foreach_set([c for v in column for _ in range(4) for c in (v, v, v, 1.0)])
        img.pack()
        tex = bpy.data.textures.new("bed_joint", "IMAGE")
        tex.image = img
        tex.extension = "REPEAT"
        frame = bpy.data.objects.new("joint_frame", None)      # its local Y is the height; one tile = two local units
        frame.rotation_euler = (math.radians(90.0), 0.0, 0.0)
        frame.scale = (course * 0.5,) * 3
        bpy.context.scene.collection.objects.link(frame)
        mod = obj.modifiers.new("joints", "DISPLACE")
        mod.texture = tex
        mod.texture_coords = "OBJECT"
        mod.texture_coords_object = frame
        mod.direction = "NORMAL"
        mod.mid_level = 1.0
        mod.strength = float(joints["depth_m"])
        mod.vertex_group = "sculpt"
    return obj


def export(obj, kit, variant):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    target = path_of(kit, "high", variant)
    bpy.ops.wm.obj_export(filepath=target, export_selected_objects=True, apply_modifiers=True, global_scale=100.0, export_uv=True,
                          export_normals=False, export_materials=False, export_triangulated_mesh=False, **AXES)
    return target


def main():
    cfg = load("kit", "kit_sculpt.json")
    hard_angle = float(load("standards", "standards.json")["kit"]["hard_angle_deg"])
    report_file = os.path.join(ROOT, "kit", "export", "kit_sculpt_report.json")
    report = json.load(open(report_file, encoding="utf-8")) if os.path.exists(report_file) and WANTED else {}
    failed = False
    for kit in load("kit", "kit_manifest.json")["kits"]:
        if WANTED and kit["kit_id"] not in WANTED:
            continue
        for variant in range(1, int(kit["variants"]) + 1):
            key = "%s/%02d" % (kit["kit_id"], variant)
            if not os.path.exists(path_of(kit, "sculpt_base", variant)):
                continue                                    # no solid of a sculpted material in this kit
            t0 = time.time()
            scene = path_of(kit, "sculpt_scene", variant)
            try:
                if EXPORT_ONLY:
                    bpy.ops.wm.open_mainfile(filepath=scene)
                    obj = next(o for o in bpy.context.scene.objects if o.type == "MESH")
                else:
                    obj = build(kit, variant, cfg, hard_angle)
                    bpy.ops.wm.save_as_mainfile(filepath=scene, compress=True)
                lo, hi, base_count = bounds(obj)
                slo, shi, high_count = bounds(obj, evaluated=True)
                drift = max(max(abs(a - b) for a, b in zip(lo, slo)), max(abs(a - b) for a, b in zip(hi, shi)))
                high = export(obj, kit, variant)
                rep = {"tool": "blender %s" % bpy.app.version_string, "base_vertices": base_count[0], "base_polygons": base_count[1],
                       "high_vertices": high_count[0], "high_polygons": high_count[1], "bounds_drift_m": round(drift, 4),
                       "creased_edges": int(obj.get("creased_edges", 0)),
                       "modifiers": [m.name for m in obj.modifiers], "sculpt_scene": os.path.relpath(scene, ROOT).replace(os.sep, "/"),
                       "high": os.path.relpath(high, ROOT).replace(os.sep, "/"), "high_mb": round(os.path.getsize(high) / 1e6, 2),
                       "seconds": round(time.time() - t0, 1), "failures": []}
                if drift > float(cfg["bounds_tolerance"]):
                    rep["failures"].append("the sculpt leaves the bounds of its base by %.1f mm" % (drift * 1000))
            except Exception as error:                      # noqa: BLE001
                rep = {"failures": ["sculpt failed: %s" % str(error)[:300]]}
            report[key] = rep
            failed = failed or bool(rep["failures"])
            print("SCULPT %-20s base %5s polygons -> %7s polygons, bounds drift %s m, %s s  %s" % (
                key, rep.get("base_polygons"), rep.get("high_polygons"), rep.get("bounds_drift_m"), rep.get("seconds"),
                "ok" if not rep["failures"] else "FAIL " + "; ".join(rep["failures"])), flush=True)
            with open(report_file, "w", encoding="utf-8", newline="\n") as f:
                json.dump(report, f, indent=1)
    sys.exit(1 if failed else 0)


main()
