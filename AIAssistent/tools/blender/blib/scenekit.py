"""scenekit: render settings, lights, cameras for the asset previews (Cycles on CPU)."""
import math
import os

import bpy
from mathutils import Vector


def threads():
    share = float(os.environ.get("HB_CPU_SHARE", "0.7"))
    return max(4, int((os.cpu_count() or 16) * share / 2))


def setup_cycles(scene, samples=128, res=(1600, 1200), denoise=True):
    scene.render.engine = "CYCLES"
    c = scene.cycles
    c.device = "CPU"
    c.samples = samples
    c.use_adaptive_sampling = True
    c.adaptive_threshold = 0.02
    c.use_denoising = denoise
    c.max_bounces = 6
    c.diffuse_bounces = 3
    c.glossy_bounces = 3
    c.sample_clamp_indirect = 6.0
    scene.render.threads_mode = "FIXED"
    scene.render.threads = min(threads(), 64)
    scene.render.resolution_x, scene.render.resolution_y = res
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGB"
    scene.render.film_transparent = False
    scene.view_settings.view_transform = "Khronos PBR Neutral"
    scene.view_settings.look = "None"
    scene.view_settings.exposure = 0.0
    scene.view_settings.gamma = 1.0


def setup_world(scene, sky=(0.86, 0.90, 1.0), strength=0.8, backdrop=(0.93, 0.90, 0.84)):
    w = bpy.data.worlds.new("PreviewWorld")
    scene.world = w
    w.use_nodes = True
    nt = w.node_tree
    nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputWorld")
    lp = nt.nodes.new("ShaderNodeLightPath")
    a = nt.nodes.new("ShaderNodeBackground")
    a.inputs["Color"].default_value = (*sky, 1)
    a.inputs["Strength"].default_value = strength
    b = nt.nodes.new("ShaderNodeBackground")
    b.inputs["Color"].default_value = (*backdrop, 1)
    b.inputs["Strength"].default_value = 1.0
    mix = nt.nodes.new("ShaderNodeMixShader")
    nt.links.new(lp.outputs["Is Camera Ray"], mix.inputs[0])
    nt.links.new(a.outputs[0], mix.inputs[1])
    nt.links.new(b.outputs[0], mix.inputs[2])
    nt.links.new(mix.outputs[0], out.inputs["Surface"])
    try:
        w.light_settings.distance = 1.2
    except Exception:
        pass
    return w


def add_sun(scene, direction=(-0.75, -0.35, 0.85), strength=3.8, color=(1.0, 0.94, 0.84), angle=3.0):
    """direction: from the scene towards the sun."""
    ld = bpy.data.lights.new("Sun", "SUN")
    ld.energy = strength
    ld.color = color
    ld.angle = math.radians(angle)
    ob = bpy.data.objects.new("Sun", ld)
    scene.collection.objects.link(ob)
    d = Vector(direction).normalized()
    ob.rotation_euler = d.to_track_quat("Z", "Y").to_euler()
    return ob


def add_backdrop(scene, color=(0.93, 0.90, 0.84), z=-0.10, size=120.0):
    me = bpy.data.meshes.new("Backdrop")
    s = size * 2                                # one triangle: no inner edge in wireframe renders
    me.from_pydata([(-s, -s, z), (s, -s, z), (0, 2 * s, z)], [], [(0, 1, 2)])
    mat = bpy.data.materials.new("Backdrop")
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = (*color, 1)
    bsdf.inputs["Roughness"].default_value = 1.0
    me.materials.append(mat)
    ob = bpy.data.objects.new("Backdrop", me)
    scene.collection.objects.link(ob)
    return ob


def camera(scene, name, target, azimuth, elevation, dist, lens=70.0, ortho=None):
    """azimuth: degrees, 0 = looking along +Y (camera on the -Y side), positive turns towards -X side."""
    cd = bpy.data.cameras.new(name)
    if ortho:
        cd.type = "ORTHO"
        cd.ortho_scale = ortho
    else:
        cd.lens = lens
    cd.clip_start, cd.clip_end = 0.1, 500.0
    ob = bpy.data.objects.new(name, cd)
    scene.collection.objects.link(ob)
    az, el = math.radians(azimuth), math.radians(elevation)
    d = Vector((-math.sin(az) * math.cos(el), -math.cos(az) * math.cos(el), math.sin(el)))
    t = Vector(target)
    ob.location = t + d * dist
    ob.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
    return ob


def render(scene, cam, path):
    scene.camera = cam
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    return path
