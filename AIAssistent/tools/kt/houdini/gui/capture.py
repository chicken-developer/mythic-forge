"""Viewport captures of TestNewPipelineP2 scenes from the live Houdini GUI (SceneViewer flipbook; no ROP, no render).

Loaded by the repository's capture hook (AIAssistent/tools/hgui/houdini_path/scripts/456.py), which calls
capture_asset(hip, asset, out_dir): `asset` is a JSON text here,
    {"name": "normal", "object": "/obj/samples", "node": "sky_rotunda_normal", "outputs": [0, 1],
     "parms": {"export_mode": 0, "preview_detail": 1}, "views": {"persp": [0.6, 0.35, 0.75]}, "res": [1600, 1200]}
The scene is opened in memory, the node's parameters are set, its outputs merged and shown; nothing is saved.
Writes <out_dir>/<name>_<view>.png and <name>.json (what the GUI saw).
"""
import importlib.util
import json
import math
import os
import time

import hou

HERE = os.path.dirname(os.path.abspath(__file__))
_spec = importlib.util.spec_from_file_location(
    "hb_capture", os.path.normpath(os.path.join(HERE, "..", "..", "..", "hgui", "capture.py")))
HB = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(HB)


def _camera(name, pos, aim, focal, res):
    cam = hou.node("/obj").createNode("cam", name)
    d = [aim[i] - pos[i] for i in range(3)]
    ln = math.sqrt(sum(c * c for c in d)) or 1.0
    cam.parmTuple("t").set(pos)
    cam.parmTuple("r").set((math.degrees(math.asin(d[1] / ln)), math.degrees(math.atan2(-d[0], -d[2])), 0.0))
    cam.parm("resx").set(res[0])
    cam.parm("resy").set(res[1])
    cam.parm("focal").set(float(focal))
    cam.parm("near").set(0.05)
    cam.parm("far").set(max(ln * 6, 2000.0))
    return cam


def capture_asset(hip, asset, out_dir, hda=None, views=None, res=(1600, 1200)):
    job = json.loads(asset)
    res = tuple(job.get("res", res))
    hou.hipFile.load(hip, suppress_save_prompt=True, ignore_load_warnings=True)
    hou.setFrame(1)
    obj = hou.node(job["object"])
    node = obj.node(job["node"])
    for k, v in job.get("parms", {}).items():
        node.parm(k).set(v)
    show = obj.createNode("merge", "_capture_show")
    for index in job.get("outputs", [0]):
        show.setNextInput(node, index)
    plain = obj.createNode("attribdelete", "_capture_display")      # no vertex uv: the viewport shows plain Cd
    plain.setInput(0, show)
    plain.parm("vtxdel").set("uv")
    plain.setDisplayFlag(True)
    plain.cook(force=True)
    for other in hou.node("/obj").children():
        if other != obj and other.type().name() == "geo":
            other.setDisplayFlag(False)
    sv = HB._viewer()
    sv.setPwd(obj)
    vp = sv.curViewport()
    HB._setup_viewport(sv, vp)
    os.makedirs(out_dir, exist_ok=True)
    g = plain.geometry()
    box = g.boundingBox()
    c, size = box.center(), box.sizevec()
    radius = 0.5 * math.sqrt(sum(v * v for v in size)) or 1.0
    rep = {"hip": hip, "node": node.path(), "parms": job.get("parms", {}), "points": len(g.points()), "prims": len(g.prims()),
           "packed": sum(1 for p in g.prims() if p.type() == hou.primType.PackedGeometry), "size": [round(v, 3) for v in size],
           "views": {}, "time": time.strftime("%Y-%m-%d %H:%M:%S")}
    focal = 50.0
    half = math.atan(0.5 * 41.4214 / focal * min(1.0, float(res[1]) / res[0]))
    for name, d in (job.get("views") or {"persp": [0.6, 0.35, 0.75]}).items():
        ln = math.sqrt(sum(x * x for x in d))
        fill = float(job.get("fill", 1.04))
        pos = [c[i] + d[i] / ln * radius / math.sin(half) * fill for i in range(3)]
        aim = [c[i] + job.get("aim_offset", [0, 0, 0])[i] for i in range(3)]
        cam = _camera("tnp_cam_" + name, pos, aim, focal, res)
        rep["views"][name] = HB._flip(sv, vp, cam, os.path.join(out_dir, "%s_%s.png" % (job["name"], name)).replace("\\", "/"), res)
    with open(os.path.join(out_dir, job["name"] + ".json"), "w", encoding="utf-8") as f:
        json.dump(rep, f, indent=1)
    return rep
