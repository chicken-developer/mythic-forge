"""Viewport captures of a piece of the fortification hip, from the live Houdini GUI (SceneViewer flipbook).

Run inside a Houdini GUI session through the hook tools/hgui/houdini_path/scripts/456.py (mode "fort"); the
launcher is AIAssistent/diagnostics/run_fort_capture.py. The hip is opened in memory; nothing is saved.

  capture(hip, piece, out_dir, views=..., shots=..., parms=..., wire=False)
      views   names of the automatic cameras, fitted to the bounding box of the piece:
              persp (three quarters, from outside), inside (three quarters, from the city side), front, side, top
      shots   extra cameras: [{"name": "arch", "pos": [x, y, z], "aim": [x, y, z], "focal": 50}] (metres)
      parms   generator parameters set in memory first, e.g. {"bevel": 0}
      wire    smooth shaded + wireframe
      network true: also network.png, a screenshot of the network editor showing the whole generator network
Writes <out_dir>/<name>.png and capture.json (points, primitives, size seen by the GUI).
"""
import json
import math
import os
import time

import hou

import capture as C                                       # the viewport helpers of the building captures

OBJ = "/obj/fortification"
# direction from the centre of the piece to the camera (front of a piece = +Z, outside)
VIEWS = {
    "persp": (0.62, 0.42, 0.78),
    "inside": (-0.55, 0.5, -0.8),
    "front": (0.0, 0.08, 1.0),
    "side": (1.0, 0.08, 0.0),
    "top": (0.0, 1.0, 0.001),
}


def _camera(name, pos, aim, focal, res):
    cam = hou.node("/obj").createNode("cam", name)
    d = [aim[i] - pos[i] for i in range(3)]
    ln = math.sqrt(sum(c * c for c in d)) or 1.0
    cam.parmTuple("t").set(pos)
    cam.parmTuple("r").set((math.degrees(math.asin(d[1] / ln)), math.degrees(math.atan2(-d[0], -d[2])), 0.0))
    cam.parm("resx").set(res[0])
    cam.parm("resy").set(res[1])
    cam.parm("focal").set(float(focal))
    cam.parm("near").set(0.1)
    cam.parm("far").set(max(ln * 6, 2000.0))
    return cam


def capture(hip, piece, out_dir, hda=None, views=("persp", "inside", "front", "side"), shots=(), parms=None,
            wire=False, res=(1600, 1200), network=False):
    hou.hipFile.load(hip, suppress_save_prompt=True, ignore_load_warnings=True)
    hou.setFrame(1)
    geo = hou.node(OBJ)
    gen = geo.node("generator")
    hou.session.fort_apply(gen, piece)
    for k, v in (parms or {}).items():
        gen.parm(k).set(v)
    out = geo.node("OUT")
    out.cook(force=True)
    plain = geo.createNode("attribdelete", "_capture_display")     # no vertex uv: the viewport shows plain Cd
    plain.setInput(0, out)
    plain.parm("vtxdel").set("uv")
    plain.setDisplayFlag(True)
    plain.cook(force=True)
    for other in ("/obj/fortification_ring", "/obj/fortification_game_fbx"):
        if hou.node(other):
            hou.node(other).setDisplayFlag(False)
    sv = C._viewer()
    sv.setPwd(geo)
    vp = sv.curViewport()
    C._setup_viewport(sv, vp)
    if wire:
        C._shading(vp, hou.glShadingType.SmoothWire)
    os.makedirs(out_dir, exist_ok=True)
    g = out.geometry()
    bb = g.boundingBox()
    c, size = bb.center(), bb.sizevec()
    radius = 0.5 * math.sqrt(sum(v * v for v in size)) or 1.0
    rep = {"hip": hip, "piece": piece, "points": len(g.points()), "prims": len(g.prims()),
           "size": [round(v, 3) for v in size], "views": {}, "time": time.strftime("%Y-%m-%d %H:%M:%S")}
    focal = 50.0
    half = math.atan(0.5 * 41.4214 / focal * min(1.0, float(res[1]) / res[0]))     # the narrower half angle
    for v in views:
        d = VIEWS.get(v)
        if d is None:
            rep["views"][v] = "unknown view"
            continue
        ln = math.sqrt(sum(x * x for x in d))
        dist = radius / math.sin(half) * 1.04
        pos = [c[i] + d[i] / ln * dist for i in range(3)]
        cam = _camera("fort_cam_" + v, pos, list(c), focal, res)
        rep["views"][v] = C._flip(sv, vp, cam, os.path.join(out_dir, v + ".png").replace("\\", "/"), res)
    for s in shots:
        cam = _camera("fort_shot_" + s["name"], s["pos"], s["aim"], s.get("focal", 50), res)
        rep["views"][s["name"]] = C._flip(sv, vp, cam, os.path.join(out_dir, s["name"] + ".png").replace("\\", "/"), res)
    if network:
        rep["views"]["network"] = network_shot(gen, os.path.join(out_dir, "network.png").replace("\\", "/"))
    with open(os.path.join(out_dir, "capture.json"), "w", encoding="utf-8") as f:
        json.dump(rep, f, indent=1)
    return rep


def network_shot(node, path):
    """Screenshot of the network editor showing the whole network inside `node` (the real editor, boxes and
    sticky notes as the artist sees them). A floating network editor is opened for it and that window alone is
    grabbed through Qt (never the desktop)."""
    from hutil.Qt import QtWidgets
    main = hou.qt.mainWindow()
    before = set(id(w) for w in QtWidgets.QApplication.topLevelWidgets())
    ne = hou.ui.curDesktop().createFloatingPaneTab(hou.paneTabType.NetworkEditor, (40, 40), (1800, 2300))
    ne.setPwd(node)
    lo, hi = [1e9, 1e9], [-1e9, -1e9]
    for it in list(node.children()) + list(node.networkBoxes()) + list(node.stickyNotes()):
        p = it.position()
        z = it.size() if hasattr(it, "size") else hou.Vector2(1.2, 0.4)
        lo = [min(lo[0], p[0]), min(lo[1], p[1])]
        hi = [max(hi[0], p[0] + z[0]), max(hi[1], p[1] + z[1])]
    pad = 1.5
    ne.setVisibleBounds(hou.BoundingRect(lo[0] - pad, lo[1] - pad, hi[0] + pad, hi[1] + pad))
    app = QtWidgets.QApplication.instance()
    for _ in range(40):                                   # let the editor draw
        app.processEvents()
        time.sleep(0.05)
    new = [w for w in QtWidgets.QApplication.topLevelWidgets()
           if id(w) not in before and w is not main and w.isVisible() and w.width() > 800]
    if not new:
        return "no floating network editor window"
    win = max(new, key=lambda w: w.width() * w.height())
    return bool(win.grab().save(path))
