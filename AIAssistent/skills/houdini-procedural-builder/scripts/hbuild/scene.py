"""Asset scene for verification: /obj/<asset>/<generator HDA> + cameras + one OpenGL ROP for all views.

Nothing here deletes what is already in a hip: an existing instance, camera or ROP is reused, missing
ones are added. Houdini 22.0.368 hython crashes (segmentation fault) on the second OpenGL ROP render in
one process, so all views are rendered by ONE ROP in ONE render call (one frame per view, the camera
and file name chosen per frame by expression), and a process renders at most once (render() refuses a
second call; hb.py runs one asset per process for regress).
"""
import math
import os

VIEWS = ("front", "side", "persp", "top")
_RENDERED = []


def instance(hda_type, asset, node_name="generator"):
    """Return (geo, node, out) for /obj/<asset>/<node_name>; creates only what is missing."""
    import hou
    obj = hou.node("/obj")
    geo = obj.node(asset)
    created = geo is None
    if created:
        geo = obj.createNode("geo", asset)
        for c in geo.children():
            c.destroy()
    node = geo.node(node_name)
    if node is None:
        node = geo.createNode(hda_type, node_name)
        node.setPosition((0, 0))
    out = geo.node("OUT")
    if out is None:
        out = geo.createNode("null", "OUT")
        out.setInput(0, node)
        out.setPosition((node.position()[0], node.position()[1] - 1.5))
        out.setDisplayFlag(True)
        out.setRenderFlag(True)
    return geo, node, out


def _cam(obj, name, pos, rot, res, ortho_width=None, existing=None):
    cam = existing or obj.createNode("cam", name)
    cam.parmTuple("t").set(pos)
    cam.parmTuple("r").set(rot)
    cam.parm("resx").set(res[0])
    cam.parm("resy").set(res[1])
    if ortho_width:
        cam.parm("projection").set("ortho")
        cam.parm("orthowidth").set(ortho_width)
    return cam


def look_at_rot(pos, target):
    """Euler (XYZ order) for a Houdini camera at pos looking at target (camera looks down -Z)."""
    d = [target[i] - pos[i] for i in range(3)]
    ln = math.sqrt(sum(c * c for c in d)) or 1.0
    rx = math.degrees(math.asin(d[1] / ln))
    ry = math.degrees(math.atan2(-d[0], -d[2]))
    return (rx, ry, 0.0)


def cameras(asset_out, prefix, res=(1280, 960), persp_dir=(1.0, 0.65, 1.3), reframe=False):
    """Front (+Z), side (+X), top and 3/4 perspective cameras /obj/<prefix>_cam_<view>.
    Existing cameras are reused as they are (the user may have tuned them); reframe=True re-aims them."""
    import hou
    obj = hou.node("/obj")
    have = {v: obj.node("%s_cam_%s" % (prefix, v)) for v in VIEWS}
    if all(have.values()) and not reframe:
        return have
    bb = asset_out.geometry().boundingBox()
    mn, mx = bb.minvec(), bb.maxvec()
    c = [(mn[i] + mx[i]) / 2 for i in range(3)]
    size = [mx[i] - mn[i] for i in range(3)]
    aspect = res[0] / float(res[1])
    pad = 1.15
    dist = max(size) * 3 + 10
    n = math.sqrt(sum(v * v for v in persp_dir))
    r = math.sqrt(sum(s * s for s in size)) * 1.25
    ppos = tuple(c[i] + persp_dir[i] / n * r for i in range(3))
    spec = {
        "front": ((c[0], c[1], mx[2] + dist), (0, 0, 0), max(size[0], size[1] * aspect) * pad),
        "side": ((mx[0] + dist, c[1], c[2]), (0, 90, 0), max(size[2], size[1] * aspect) * pad),
        "top": ((c[0], mx[1] + dist, c[2]), (-90, 0, 0), max(size[0], size[2] * aspect) * pad),
        "persp": (ppos, look_at_rot(ppos, c), None),
    }
    cams = {}
    for v in VIEWS:
        if have[v] is not None and not reframe:
            cams[v] = have[v]
            continue
        pos, rot, ow = spec[v]
        cams[v] = _cam(obj, "%s_cam_%s" % (prefix, v), pos, rot, res, ow, existing=have[v])
    return cams


def views_rop(prefix, cams, out_dir, views=VIEWS):
    """/out/<prefix>_gl_views: one OpenGL ROP, frame i renders views[i-1] to <out_dir>/<view>.png."""
    import hou
    out = hou.node("/out")
    name = "%s_gl_views" % prefix
    rop = out.node(name) or out.createNode("opengl", name)
    vs = " ".join(views)
    cam_prefix = cams[views[0]].path().rsplit("_cam_", 1)[0] + "_cam_"
    rop.parm("camera").setExpression('"%s" + arg("%s", $F - 1)' % (cam_prefix, vs), hou.exprLanguage.Hscript)
    rop.parm("picture").set('%s/`arg("%s", $F - 1)`.png' % (out_dir.replace("\\", "/"), vs))
    if rop.parm("trange") is not None:
        rop.parm("trange").set(1)
    return rop


def render(rop, views=VIEWS):
    """Render all views with one call. A second call in the same process is refused (H22 crash)."""
    if _RENDERED:
        raise RuntimeError("this hython process already rendered once (Houdini 22.0.368 crashes on a second "
                           "OpenGL render): run the next render in a new process")
    _RENDERED.append(rop.path())
    rop.render(frame_range=(1, len(views)))


def rendered_files(out_dir, views=VIEWS):
    return [os.path.join(out_dir, v + ".png").replace("\\", "/") for v in views
            if os.path.exists(os.path.join(out_dir, v + ".png"))]
