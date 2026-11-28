"""Viewport captures from the live Houdini GUI (no ROP, no Karma/Mantra): SceneViewer flipbook of the
current frame through the verification cameras that capture.py fits to the chosen building of the master hip.

Run inside a Houdini GUI session (main thread), e.g. from hbgui: gjob("<job>") where the job calls
    capture.capture_asset(hip, asset, out_dir)
Writes <out_dir>/<view>.png for persp/front/side (output 0 as saved, normally HIGH) plus persp_low.png
(output 0 switched to LOW), cutaway.png (front half clipped away, interior check), and capture.json with the geometry counts seen by the GUI, so they can be
compared with validate.json from hython (detects a stale HDA definition in the GUI session).
"""
import json
import os
import time

import hou


def _viewer():
    sv = hou.ui.paneTabOfType(hou.paneTabType.SceneViewer)
    if sv is None:
        raise RuntimeError("no Scene Viewer pane in this Houdini session")
    return sv


def _setup_viewport(sv, vp):
    """Smooth shaded, no grid / reference plane, so the capture shows only the asset with its Cd."""
    try:
        sv.referencePlane().setIsVisible(False)
    except Exception:
        pass
    s = vp.settings()
    for fn, val in (("setDisplayOrthoGrid", False), ("showsName", False)):
        try:
            getattr(s, fn)(val)
        except Exception:
            pass
    try:
        ds = s.displaySet(hou.displaySetType.DisplayModel)
        ds.setShadedMode(hou.glShadingType.Smooth)
    except Exception:
        pass


def _flip(sv, vp, cam, path, res):
    vp.setCamera(cam)
    vp.lockCameraToView(False)
    fb = sv.flipbookSettings().stash()
    seq = path.replace(".png", ".$F4.png")
    fb.frameRange((1, 1))
    fb.output(seq)
    fb.outputToMPlay(False)
    fb.useResolution(True)
    fb.resolution(res)
    sv.flipbook(vp, fb)
    produced = path.replace(".png", ".0001.png")
    for _ in range(50):                       # the file appears when the flipbook finishes
        if os.path.exists(produced):
            break
        time.sleep(0.1)
    if os.path.exists(produced):
        if os.path.exists(path):
            os.remove(path)
        os.replace(produced, path)
    return os.path.exists(path)


def _cutaway(geo, out, tmp, sv, vp, asset, out_dir, res):
    """Interior check: a temporary Clip SOP removes the half of the building nearest to the persp camera
    (vertical plane through the bbox centre, normal = horizontal view direction); flipbook through persp."""
    cam = hou.node("/obj/%s_cam_persp" % asset)
    if cam is None:
        return "no camera"
    bb = out.geometry().boundingBox()
    c = bb.center()
    eye = cam.worldTransform().extractTranslates()
    fwd = hou.Vector3(c[0] - eye[0], 0.0, c[2] - eye[2]).normalized()
    clip = geo.node("_capture_cutaway") or geo.createNode("clip", "_capture_cutaway")
    clip.setInput(0, out)
    tmp.setInput(0, clip)
    ok = False
    try:
        for name, val in (("origin", (c[0], c[1], c[2])), ("dir", (fwd[0], fwd[1], fwd[2]))):
            clip.parmTuple(name).set(val)
        p = clip.parm("clipop")
        labels = [x.lower() for x in p.menuLabels()]
        keep = [i for i, x in enumerate(labels) if "above" in x]
        p.set(p.menuItems()[keep[0]])
        clip.cook(force=True)
        ok = _flip(sv, vp, cam, os.path.join(out_dir, "cutaway.png").replace("\\", "/"), res)
    finally:
        tmp.setInput(0, out)
        clip.destroy()
    return ok


def _open(hip, asset):
    """Load the hip and return the object of the asset. The master hip (hip/building_master.hip) has ONE object,
    /obj/building: the building is chosen with the hip's own hou.session.bldg_apply and the cameras
    /obj/<asset>_cam_* are fitted to it. In memory only: a capture session never saves."""
    hou.hipFile.load(hip, suppress_save_prompt=True, ignore_load_warnings=True)
    hou.setFrame(1)
    geo = hou.node("/obj/" + asset)
    if geo is None:
        from hbuild import master, scene
        hou.takes.setCurrentTake(hou.takes.rootTake())
        geo = hou.node(master.OBJ)
        master.apply(geo.node("generator"), asset)
        scene.cameras(geo.node("OUT"), asset)
    return geo


def capture_asset(hip, asset, out_dir, hda=None, views=("persp", "front", "side"), res=(1600, 1200)):
    geo = _open(hip, asset)
    gen = geo.node("generator")
    out = geo.node("OUT")
    out.setDisplayFlag(True)
    sv = _viewer()
    sv.setPwd(geo)
    vp = sv.curViewport()
    _setup_viewport(sv, vp)
    os.makedirs(out_dir, exist_ok=True)
    rep = {"hip": hip, "asset": asset, "views": {}, "time": time.strftime("%Y-%m-%d %H:%M:%S")}
    out.cook(force=True)
    # display-only helper (not saved): drop vertex uv so the viewport shows plain Cd, no UV checker
    tmp = geo.node("_capture_display") or geo.createNode("attribdelete", "_capture_display")
    tmp.setInput(0, out)
    tmp.parm("vtxdel").set("uv")
    tmp.setDisplayFlag(True)
    g = out.geometry()
    rep["points"], rep["prims"] = len(g.points()), len(g.prims())
    rep["size"] = list(g.boundingBox().sizevec())
    rep["preview_quality"] = gen.evalParm("preview_quality")
    for v in views:
        cam = hou.node("/obj/%s_cam_%s" % (asset, v))
        if cam is None:
            rep["views"][v] = "no camera"
            continue
        rep["views"][v] = _flip(sv, vp, cam, os.path.join(out_dir, v + ".png").replace("\\", "/"), res)
    # LOW persp for comparison with the HIGH bevel
    q = gen.parm("preview_quality")
    old = q.eval()
    q.set(0)
    cam = hou.node("/obj/%s_cam_persp" % asset)
    if cam is not None:
        rep["views"]["persp_low"] = _flip(sv, vp, cam, os.path.join(out_dir, "persp_low.png").replace("\\", "/"), res)
    q.set(old)
    try:
        rep["views"]["cutaway"] = _cutaway(geo, out, tmp, sv, vp, asset, out_dir, res)
    except Exception as e:                    # never lose the other views over the interior check
        rep["views"]["cutaway"] = "error: %s" % e
    out.setDisplayFlag(True)
    tmp.destroy()
    with open(os.path.join(out_dir, "capture.json"), "w") as f:
        json.dump(rep, f, indent=1)
    return rep


def _flip_view(sv, vp, path, res):
    """Flipbook of the viewport as it is (no camera): used for the UV viewport."""
    fb = sv.flipbookSettings().stash()
    fb.frameRange((1, 1))
    fb.output(path.replace(".png", ".$F4.png"))
    fb.outputToMPlay(False)
    fb.useResolution(True)
    fb.resolution(res)
    sv.flipbook(vp, fb)
    produced = path.replace(".png", ".0001.png")
    for _ in range(50):
        if os.path.exists(produced):
            break
        time.sleep(0.1)
    if os.path.exists(produced):
        if os.path.exists(path):
            os.remove(path)
        os.replace(produced, path)
    return os.path.exists(path)


def _shading(vp, mode):
    try:
        vp.settings().displaySet(hou.displaySetType.DisplayModel).setShadedMode(mode)
    except Exception:
        pass


def capture_gameready(hip, asset, out_dir, hda=None, res=(1600, 1200)):
    """Game-ready previews of the HIGH output (output 2 of the generator), all from the live viewport:
      high_persp / high_front / high_side   shaded, palette colours
      high_wire                             smooth shaded + wireframe, perspective
      high_close                            perspective camera moved to 45 % of its distance (bevels, tiles)
      uv_checker                            the same geometry with a UV grid texture on UV0
      uv_layout                             the UV viewport (UV0), faces in their palette colours
      qa                                    OUT_QA of the generator: red = QA error faces, orange = buried
    Temporary nodes only; nothing is saved."""
    geo = _open(hip, asset)
    gen = geo.node("generator")
    sv = _viewer()
    sv.setPwd(geo)
    vp = sv.curViewport()
    _setup_viewport(sv, vp)
    os.makedirs(out_dir, exist_ok=True)
    rep = {"hip": hip, "asset": asset, "views": {}, "time": time.strftime("%Y-%m-%d %H:%M:%S")}
    P = lambda n: os.path.join(out_dir, n + ".png").replace("\\", "/")          # noqa: E731

    high = geo.createNode("null", "_gr_high")
    high.setInput(0, gen, 2)
    high.cook(force=True)
    g = high.geometry()
    rep["prims"], rep["points"] = len(g.prims()), len(g.points())
    rep["packed"] = sum(1 for p in g.prims() if isinstance(p, hou.PackedPrim))
    rep["size"] = list(g.boundingBox().sizevec())
    plain = geo.createNode("attribdelete", "_gr_plain")       # no vertex uv: the viewport shows plain Cd
    plain.setInput(0, high)
    plain.parm("vtxdel").set("uv")
    plain.setDisplayFlag(True)
    cams = {v: hou.node("/obj/%s_cam_%s" % (asset, v)) for v in ("persp", "front", "side")}
    for v, cam in cams.items():
        rep["views"]["high_" + v] = _flip(sv, vp, cam, P("high_" + v), res) if cam else "no camera"
    cam = cams["persp"]
    if cam:
        _shading(vp, hou.glShadingType.SmoothWire)
        rep["views"]["high_wire"] = _flip(sv, vp, cam, P("high_wire"), res)
        _shading(vp, hou.glShadingType.Smooth)
        # close-up: the perspective camera, moved towards the building's upper front corner
        bb = g.boundingBox()
        eye = hou.Vector3(cam.parmTuple("t").eval())
        tgt = hou.Vector3(bb.maxvec()[0] * 0.55, bb.minvec()[1] + bb.sizevec()[1] * 0.62, bb.maxvec()[2] * 0.75)
        close = hou.node("/obj").createNode("cam", "_gr_cam_close")
        pos = tgt + (eye - tgt) * 0.38
        close.parmTuple("t").set(pos)
        d = tgt - pos
        ln = d.length() or 1.0
        import math
        close.parmTuple("r").set((math.degrees(math.asin(d[1] / ln)), math.degrees(math.atan2(-d[0], -d[2])), 0.0))
        for nm in ("resx", "resy", "focal", "aperture"):
            close.parm(nm).set(cam.parm(nm).eval())
        rep["views"]["high_close"] = _flip(sv, vp, close, P("high_close"), res)
        _shading(vp, hou.glShadingType.SmoothWire)
        rep["views"]["high_close_wire"] = _flip(sv, vp, close, P("high_close_wire"), res)
        _shading(vp, hou.glShadingType.Smooth)
        # UV checker on the unpacked HIGH (tiles carry their own UVs)
        unp = geo.createNode("unpack", "_gr_unpack")
        unp.setInput(0, high)
        unp.parm("transfer_attributes").set("Cd")
        chk = geo.createNode("uvquickshade", "_gr_checker")
        chk.setInput(0, unp)
        chk.setDisplayFlag(True)
        chk.cook(force=True)
        rep["views"]["uv_checker"] = _flip(sv, vp, cam, P("uv_checker"), res)
        rep["views"]["uv_checker_close"] = _flip(sv, vp, close, P("uv_checker_close"), res)
        # UV layout: UV viewport of the same geometry
        unp.setDisplayFlag(True)
        try:
            vp.changeType(hou.geometryViewportType.UV)
            vp.frameAll()
            rep["views"]["uv_layout"] = _flip_view(sv, vp, P("uv_layout"), res)
        except Exception as e:
            rep["views"]["uv_layout"] = "error: %s" % e
        finally:
            vp.changeType(hou.geometryViewportType.Perspective)
        # QA colours
        qa = geo.createNode("object_merge", "_gr_qa")
        qa.parm("objpath1").set(gen.path() + "/OUT_QA")
        qa.setDisplayFlag(True)
        try:
            qa.cook(force=True)
            rep["views"]["qa"] = _flip(sv, vp, cam, P("qa"), res)
        except Exception as e:
            rep["views"]["qa"] = "error: %s" % e
    with open(os.path.join(out_dir, "capture_gameready.json"), "w") as f:
        json.dump(rep, f, indent=1)
    return rep


def capture_shots(hip, asset, out_dir, hda=None, shots=(), parms=None, output=2, texture=None, wire=False,
                  res=(1400, 1000)):
    """Close-ups for a review: any number of cameras given by position and aim point.
      shots    [{"name": "eave", "pos": [x, y, z], "aim": [x, y, z], "focal": 50}, ...] (metres)
      parms    generator parameters set in memory first, e.g. the game overrides
               {"gameready": 1, "roof_tiles": 0, "bevel_div": 1, "export_mode": 0} (export_mode 0 keeps the palette)
      output   generator output shown (2 = HIGH)
      texture  {mat_id: png}: these faces show the texture through their UVs (the roof texture on the roof courses);
               the other faces keep their colour
    Writes <out_dir>/<name>.png. Temporary nodes only; nothing is saved."""
    import math
    geo = _open(hip, asset)
    gen = geo.node("generator")
    for k, v in (parms or {}).items():
        gen.parm(k).set(v)
    src = geo.createNode("null", "_shot_src")
    src.setInput(0, gen, int(output))
    last = src
    if texture:
        mat = hou.node("/mat")
        m = geo.createNode("material", "_shot_mat")
        m.setInput(0, last)
        m.parm("num_materials").set(len(texture))
        for i, (mid, png) in enumerate(sorted(texture.items()), 1):
            sh = mat.createNode("principledshader::2.0", "SHOT_" + mid)
            sh.parm("basecolor_useTexture").set(1)
            sh.parm("basecolor_texture").set(png)
            sh.parmTuple("basecolor").set((1, 1, 1))
            sh.parm("rough").set(0.9)
            m.parm("group%d" % i).set("@mat_id=" + mid)
            m.parm("shop_materialpath%d" % i).set(sh.path())
        cd = geo.createNode("attribwrangle", "_shot_white")       # textured faces: no tint from Cd
        cd.setInput(0, m)
        cd.parm("class").set(3)
        cd.parm("snippet").set('string m = prim(0, "shop_materialpath", @primnum); if (len(m)) v@Cd = {1,1,1};')
        last = cd
    else:
        plain = geo.createNode("attribdelete", "_shot_plain")
        plain.setInput(0, last)
        plain.parm("vtxdel").set("uv")
        last = plain
    last.setDisplayFlag(True)
    last.cook(force=True)
    sv = _viewer()
    sv.setPwd(geo)
    vp = sv.curViewport()
    _setup_viewport(sv, vp)
    if wire:
        _shading(vp, hou.glShadingType.SmoothWire)
    os.makedirs(out_dir, exist_ok=True)
    rep = {"hip": hip, "asset": asset, "prims": len(last.geometry().prims()), "views": {}}
    obj = hou.node("/obj")
    for s in shots:
        cam = obj.createNode("cam", "shot_cam_" + s["name"])
        pos, aim = s["pos"], s["aim"]
        d = [aim[i] - pos[i] for i in range(3)]
        ln = math.sqrt(sum(c * c for c in d)) or 1.0
        cam.parmTuple("t").set(pos)
        cam.parmTuple("r").set((math.degrees(math.asin(d[1] / ln)), math.degrees(math.atan2(-d[0], -d[2])), 0.0))
        cam.parm("resx").set(res[0])
        cam.parm("resy").set(res[1])
        cam.parm("focal").set(float(s.get("focal", 50)))
        cam.parm("near").set(0.05)
        rep["views"][s["name"]] = _flip(sv, vp, cam, os.path.join(out_dir, s["name"] + ".png").replace("\\", "/"), res)
    return rep
