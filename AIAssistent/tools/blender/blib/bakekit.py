"""bakekit: bake the procedural source materials of one object into a PBR texture set.

Passes (Cycles, CPU): colour / roughness+metallic+coverage / emission as EMIT bakes of the
named reroutes, tangent-space normal (bevel shader + bump), ambient occlusion of the
assembled scene. Instance faces (attribute ``inst``) are moved out of 0-1 while baking.
"""
import time

import bmesh
import bpy
import numpy as np


def log(*a):
    print("[bake]", *a, flush=True)


def triangulate(ob):
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bmesh.ops.triangulate(bm, faces=bm.faces[:], quad_method="FIXED", ngon_method="BEAUTY")
    bm.to_mesh(ob.data)
    bm.free()
    ob.data.update()


def _loop_poly(me):
    n = len(me.polygons)
    tot = np.empty(n, np.int32)
    me.polygons.foreach_get("loop_total", tot)
    return np.repeat(np.arange(n), tot)


def shift_instances(me, du):
    """Move the UVs of instance faces by du (they share texels with their prototype)."""
    if "inst" not in me.attributes:
        return 0
    inst = np.empty(len(me.polygons), np.int32)
    me.attributes["inst"].data.foreach_get("value", inst)
    mask = inst[_loop_poly(me)] == 1
    uv = np.empty(len(me.loops) * 2, np.float32)
    me.attributes["UVMap"].data.foreach_get("vector", uv)
    uv = uv.reshape(-1, 2)
    uv[mask, 0] += du
    me.attributes["UVMap"].data.foreach_set("vector", uv.ravel())
    me.update()
    return int(mask.sum())


def _route(me, node):
    for m in me.materials:
        nt = m.node_tree
        out = nt.nodes["MAT_OUT"]
        if node is None:
            nt.links.new(nt.nodes["BSDF"].outputs[0], out.inputs["Surface"])
        else:
            em = nt.nodes["BAKE_EMIT"]
            nt.links.new(nt.nodes[node].outputs[0], em.inputs["Color"])
            nt.links.new(em.outputs[0], out.inputs["Surface"])


def _target(me, img):
    for m in me.materials:
        nt = m.node_tree
        n = nt.nodes["BAKE_IMG"]
        n.image = img
        for x in nt.nodes:
            x.select = False
        n.select = True
        nt.nodes.active = n


def bake_object(scene, ob, size, samples=None):
    samples = dict(color=48, rm=2, emit=2, normal=64, ao=128, **(samples or {}))
    me = ob.data
    for o in scene.objects:
        o.select_set(False)
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    moved = shift_instances(me, 2.0)
    bk = scene.render.bake
    bk.margin = 0
    bk.use_clear = True
    bk.use_selected_to_active = False
    bk.normal_space = "TANGENT"
    bk.normal_r, bk.normal_g, bk.normal_b = "POS_X", "POS_Y", "POS_Z"
    bk.target = "IMAGE_TEXTURES"
    out = {}
    for name, kind, node in (("color", "EMIT", "OUT_color"), ("rm", "EMIT", "OUT_rm"), ("emit", "EMIT", "OUT_emit"),
                             ("normal", "NORMAL", None), ("ao", "AO", None)):
        img = bpy.data.images.new(f"bake_{ob.name}_{name}", size, size, alpha=False, float_buffer=True, is_data=True)
        _route(me, node)
        _target(me, img)
        scene.cycles.samples = samples[name]
        t = time.time()
        bpy.ops.object.bake(type=kind, margin=0, use_clear=True)
        arr = np.empty(size * size * 4, np.float32)
        img.pixels.foreach_get(arr)
        out[name] = arr.reshape(size, size, 4)[:, :, :3].copy()
        bpy.data.images.remove(img)
        log(ob.name, name, f"{time.time() - t:.1f}s")
    _route(me, None)
    shift_instances(me, -2.0)
    out["instance_loops"] = moved
    return out


def dilation_index(mask, iters):
    H, W = mask.shape
    idx = np.arange(H * W, dtype=np.int32).reshape(H, W)
    m = mask.copy()
    for _ in range(iters):
        newm = m.copy()
        for ax, sh in ((0, 1), (0, -1), (1, 1), (1, -1)):
            nm, ni = np.roll(m, sh, ax), np.roll(idx, sh, ax)
            take = (~newm) & nm
            idx[take] = ni[take]
            newm |= take
        m = newm
    return idx, m


def lin2srgb(x):
    x = np.clip(x, 0.0, 1.0)
    return np.where(x <= 0.0031308, x * 12.92, 1.055 * np.power(x, 1 / 2.4) - 0.055)


def srgb2lin(x):
    x = np.clip(x, 0.0, 1.0)
    return np.where(x <= 0.04045, x / 12.92, np.power((x + 0.055) / 1.055, 2.4))


def write_png(path, arr):
    """arr: float (H, W, C) in 0..1, bottom row first (Blender order), already display-encoded."""
    import OpenImageIO as oiio

    a = np.ascontiguousarray(np.flipud((np.clip(arr, 0, 1) * 255.0 + 0.5).astype(np.uint8)))
    H, W, C = a.shape
    spec = oiio.ImageSpec(W, H, C, "uint8")
    o = oiio.ImageOutput.create(path)
    if o is None or not o.open(path, spec):
        raise RuntimeError("cannot write " + path)
    o.write_image(a)
    o.close()


def read_image(path):
    """-> float (H, W, 3) display-encoded, bottom row first."""
    img = bpy.data.images.load(path)
    w, h = img.size
    arr = np.empty(w * h * 4, np.float32)
    img.pixels.foreach_get(arr)
    bpy.data.images.remove(img)
    return arr.reshape(h, w, 4)[:, :, :3]


def compose(maps, ao_mix=0.5, dilate=12):
    """Raw bake arrays -> dict of display-ready arrays (BC, N, N_DX, ORM, E) + coverage."""
    mask = maps["rm"][:, :, 2] > 0.5
    idx, grown = dilation_index(mask, dilate)
    flat = idx.ravel()

    def fill(a, bg):
        H, W, C = a.shape
        r = a.reshape(-1, C)[flat].reshape(H, W, C)
        r[~grown] = bg
        return r

    ao = np.clip(maps["ao"][:, :, 0], 0, 1)
    col = np.clip(maps["color"], 0, 1) * (1.0 - ao_mix + ao_mix * ao)[:, :, None]
    mean = col[mask].mean(axis=0) if mask.any() else np.zeros(3)
    n = maps["normal"]
    orm = np.stack([ao, maps["rm"][:, :, 0], maps["rm"][:, :, 1]], axis=2)
    n_gl = fill(n, (0.5, 0.5, 1.0))
    n_dx = n_gl.copy()
    n_dx[:, :, 1] = 1.0 - n_dx[:, :, 1]
    return dict(BC=lin2srgb(fill(col, mean)), N=n_gl, N_DX=n_dx, ORM=fill(orm, (1.0, 0.8, 0.0)),
                E=lin2srgb(fill(maps["emit"], (0, 0, 0)))), float(mask.mean())


def game_material(name, paths, emit_strength=8.0):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    bsdf = nt.nodes.new("ShaderNodeBsdfPrincipled")
    nt.links.new(bsdf.outputs[0], out.inputs["Surface"])

    def tex(key, space, x, y):
        n = nt.nodes.new("ShaderNodeTexImage")
        n.image = bpy.data.images.load(paths[key], check_existing=True)
        n.image.colorspace_settings.name = space
        n.label = key
        n.location = (x, y)
        return n

    bsdf.location, out.location = (0, 0), (320, 0)
    bc = tex("BC", "sRGB", -700, 300)
    nt.links.new(bc.outputs["Color"], bsdf.inputs["Base Color"])
    orm = tex("ORM", "Non-Color", -700, 0)
    sep = nt.nodes.new("ShaderNodeSeparateColor")
    sep.location = (-380, 0)
    nt.links.new(orm.outputs["Color"], sep.inputs[0])
    nt.links.new(sep.outputs["Green"], bsdf.inputs["Roughness"])
    nt.links.new(sep.outputs["Blue"], bsdf.inputs["Metallic"])
    nm = tex("N", "Non-Color", -700, -300)
    nmap = nt.nodes.new("ShaderNodeNormalMap")
    nmap.location = (-380, -300)
    nt.links.new(nm.outputs["Color"], nmap.inputs["Color"])
    nt.links.new(nmap.outputs[0], bsdf.inputs["Normal"])
    if "E" in paths:
        em = tex("E", "sRGB", -700, -600)
        nt.links.new(em.outputs["Color"], bsdf.inputs["Emission Color"])
        bsdf.inputs["Emission Strength"].default_value = emit_strength
    # occlusion for the glTF exporter
    grp = bpy.data.node_groups.get("glTF Material Output")
    if grp is None:
        grp = bpy.data.node_groups.new("glTF Material Output", "ShaderNodeTree")
        grp.interface.new_socket("Occlusion", in_out="INPUT", socket_type="NodeSocketFloat")
    g = nt.nodes.new("ShaderNodeGroup")
    g.node_tree = grp
    g.location = (0, -700)
    nt.links.new(sep.outputs["Red"], g.inputs["Occlusion"])
    return mat


def finalize_mesh(ob, mat, new_name):
    me = ob.data
    for a in ("lp", "pc", "inst"):
        if a in me.attributes:
            me.attributes.remove(me.attributes[a])
    me.materials.clear()
    me.materials.append(mat)
    me.polygons.foreach_set("material_index", np.zeros(len(me.polygons), np.int32))
    me.update()
    ob.name = new_name
    me.name = new_name


def mesh_stats(ob, tex):
    me = ob.data
    n = len(me.polygons)
    co = np.empty(len(me.vertices) * 3, np.float32)
    me.vertices.foreach_get("co", co)
    co = co.reshape(-1, 3)
    lv = np.empty(len(me.loops), np.int32)
    me.loops.foreach_get("vertex_index", lv)
    tri = lv.reshape(-1, 3) if len(lv) == n * 3 else None
    uv = np.empty(len(me.loops) * 2, np.float32)
    me.attributes["UVMap"].data.foreach_get("vector", uv)
    uv = uv.reshape(-1, 2)
    st = dict(triangles=n, vertices=len(me.vertices), uv_min=[float(uv[:, 0].min()), float(uv[:, 1].min())],
              uv_max=[float(uv[:, 0].max()), float(uv[:, 1].max())],
              size_m=[round(float(x), 3) for x in (co.max(0) - co.min(0))])
    if tri is not None:
        a, b, c = co[tri[:, 0]], co[tri[:, 1]], co[tri[:, 2]]
        area = 0.5 * np.linalg.norm(np.cross(b - a, c - a), axis=1)
        t = uv.reshape(-1, 3, 2)
        uva = 0.5 * np.abs((t[:, 1, 0] - t[:, 0, 0]) * (t[:, 2, 1] - t[:, 0, 1]) -
                           (t[:, 2, 0] - t[:, 0, 0]) * (t[:, 1, 1] - t[:, 0, 1]))
        ok = area > 1e-8
        td = np.sqrt(uva[ok] / area[ok]) * tex
        st.update(degenerate_tris=int((area < 1e-9).sum()), zero_uv_tris=int((uva < 1e-12).sum()),
                  surface_m2=round(float(area.sum()), 2),
                  texel_density_px_per_m=dict(median=round(float(np.median(td)), 1),
                                              p05=round(float(np.percentile(td, 5)), 1),
                                              p95=round(float(np.percentile(td, 95)), 1)))
    bm = bmesh.new()
    bm.from_mesh(me)
    st["open_edges"] = sum(1 for e in bm.edges if len(e.link_faces) == 1)
    st["nonmanifold_edges"] = sum(1 for e in bm.edges if len(e.link_faces) > 2)
    st["loose_verts"] = sum(1 for v in bm.verts if not v.link_faces)
    st["sharp_edges"] = sum(1 for e in bm.edges if not e.smooth)
    bm.free()
    return st
