"""A close render of a sculpt scene (the stone only, lit by a sun, EEVEE without a window), for judging the sculpt by eye:

    blender -b --factory-startup --python tools/blender/kit_look.py -- <sculpt scene .blend> <out .png> [decimate ratio]

The camera looks at the lowest 1.6 m of the piece from 2.7 m. With a ratio, Blender's Decimate is put on top of the
stack for the picture only (the pipeline reduces in Maya). Nothing is saved.
"""
import bpy, sys, math
from mathutils import Vector
a = sys.argv[sys.argv.index("--") + 1:]
bpy.ops.wm.open_mainfile(filepath=a[0])
sc = bpy.context.scene
obj = next(o for o in sc.objects if o.type == "MESH")
if len(a) > 2:
    d = obj.modifiers.new("look_decimate", "DECIMATE"); d.ratio = float(a[2])
mat = bpy.data.materials.new("look"); mat.diffuse_color = (0.6, 0.65, 0.72, 1)
obj.data.materials.clear(); obj.data.materials.append(mat)
pts = [obj.matrix_world @ Vector(c) for c in obj.bound_box]
lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts))); hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
c = (lo + hi) * 0.5; c.z = min(hi.z, 1.6) * 0.5 + 0.2
cam_d = bpy.data.cameras.new("cam"); cam = bpy.data.objects.new("cam", cam_d); sc.collection.objects.link(cam)
cam.location = c + Vector((0.9, -2.6, 0.5))
cam.rotation_euler = (c - cam.location).to_track_quat("-Z", "Y").to_euler()
sc.camera = cam
sun_d = bpy.data.lights.new("sun", "SUN"); sun_d.energy = 4.0; sun = bpy.data.objects.new("sun", sun_d); sc.collection.objects.link(sun)
sun.rotation_euler = (math.radians(62), 0, math.radians(55))
w = bpy.data.worlds.new("w"); sc.world = w; w.color = (0.25, 0.28, 0.33)
for eng in ("BLENDER_EEVEE", "BLENDER_EEVEE_NEXT", "BLENDER_WORKBENCH"):
    try:
        sc.render.engine = eng; break
    except Exception: pass
sc.render.resolution_x, sc.render.resolution_y = 1100, 1100
sc.render.filepath = a[1]
bpy.ops.render.render(write_still=True)
print("LOOK", sc.render.engine, a[1])
