"""Runs INSIDE ZBrush (embedded Python 3.11, module zbrush.commands). Started by zbrush_run.py:

  ZBrush.exe -script <this file> <job.json>

job.json: {"mode": "probe" | "sculpt", "log": <path>, "blockout": <obj>, "high": <obj>, "ztl": <path>,
           "settings": {"divide": 3, "noise": 4, ...}}
Everything it does and every failure goes into the log file (one JSON object per line); the last line is
{"event": "DONE"} or {"event": "ERROR"}. ZBrush is not closed from here: the launcher ends the process it
started once it sees that line.

The Python API is GUI-centred: there are no brush strokes, a "sculpt" is a sequence of palette buttons and
sliders (Geometry, Masking, Deformation). An artist can open the saved .ZTL afterwards and sculpt by hand; the
bake only needs the blocks to stay separate pieces.
"""
import json
import os
import sys
import time
import traceback

import zbrush.commands as zbc

ARGS = sys.argv[sys.argv.index("-script") + 2:] if "-script" in sys.argv else sys.argv[1:]
JOB = json.load(open(ARGS[0], encoding="utf-8"))
LOG = JOB["log"]
T0 = time.time()


def log(event, **kw):
    kw.update(event=event, t=round(time.time() - T0, 1))
    with open(LOG, "a", encoding="utf-8") as f:
        f.write(json.dumps(kw) + "\n")


def state(path):
    try:
        if not zbc.exists(path):
            return None
        return {"enabled": bool(zbc.is_enabled(path)), "value": zbc.get(path)}
    except Exception as e:                                   # noqa: BLE001
        return {"error": str(e)[:120]}


def mesh():
    try:
        return {"points": zbc.query_mesh3d(0), "polys": zbc.query_mesh3d(1), "bbox": zbc.query_mesh3d(2)}
    except Exception as e:                                   # noqa: BLE001
        return {"error": str(e)[:120]}


def press(path):
    if not zbc.exists(path):
        log("missing", item=path)
        return False
    if not zbc.is_enabled(path):
        log("disabled", item=path)
        return False
    zbc.press(path)
    return True


def setv(path, value):
    if not zbc.exists(path):
        log("missing", item=path)
        return False
    if not zbc.is_enabled(path):
        log("disabled", item=path)
        return False
    zbc.set(path, value)
    return True


PROBE = [
    "Tool:Import", "Tool:Export", "Tool:Save As", "Tool:Load Tool", "Tool:Make PolyMesh3D", "Tool:PolyMesh3D",
    "Transform:Edit", "Transform:Draw", "Tool:Geometry:Divide", "Tool:Geometry:SDiv", "Tool:Geometry:Smt",
    "Tool:Geometry:Del Lower", "Tool:Geometry:DynaMesh:DynaMesh", "Tool:Geometry:DynaMesh:Resolution",
    "Tool:Geometry:DynaMesh:Groups", "Tool:Geometry:DynaMesh:Blur", "Tool:Geometry:DynaMesh:Polish",
    "Tool:Deformation:Noise", "Tool:Deformation:Smooth", "Tool:Deformation:Polish", "Tool:Deformation:Inflate",
    "Tool:Deformation:Inflate Balloon", "Tool:Deformation:Polish By Features", "Tool:Deformation:Polish Crisp Edges",
    "Tool:Deformation:Relax", "Tool:Deformation:Size", "Tool:Deformation:Offset",
    "Tool:Masking:Inverse", "Tool:Masking:Clear", "Tool:Masking:BlurMask", "Tool:Masking:SharpenMask",
    "Tool:Masking:GrowMask", "Tool:Masking:ShrinkMask", "Tool:Masking:MaskAll",
    "Tool:Masking:Mask By Cavity:Mask By Cavity", "Tool:Masking:Mask By Cavity", "Tool:Masking:Mask By Cavity:Blur",
    "Tool:Masking:Mask By Cavity:Intensity", "Tool:Masking:Mask By Smoothness:Mask By Smoothness",
    "Tool:Masking:Mask By Smoothness:Range", "Tool:Masking:Mask By Smoothness:Falloff",
    "Tool:Masking:Mask PeaksAndValleys", "Tool:Masking:Mask By Smoothness:Mask PeaksAndValleys",
    "Tool:Masking:Mask Ambient Occlusion", "Tool:Masking:Mask By AO:Mask Ambient Occlusion",
    "Tool:Polygroups:Auto Groups", "Tool:Polygroups:Group Visible", "Tool:Surface:Noise", "Tool:Surface:Apply To Mesh",
    "Tool:Morph Target:StoreMT", "Tool:Layers:New", "Tool:SubTool:Duplicate", "Tool:Export:Grp", "Tool:Export:Qud",
    "Tool:Export:Txr", "Tool:Export:Mrg", "Tool:Export:Scale", "Tool:Import:Mrg", "Tool:Import:Add",
    "File:Save As", "File:Open", "File:Quit", "Preferences:Quick Info", "Zplugin:FBX ExportImport:Export",
    "Zplugin:Decimation Master:Pre-process Current", "Zplugin:Decimation Master:Decimate Current",
    "Zplugin:Decimation Master:% of decimation", "Tool:Display Properties:Double", "Tool:Geometry:Position:X Position",
]


def probe():
    log("env", exe=sys.executable, version=sys.version.split()[0], argv=sys.argv, cwd=os.getcwd())
    try:
        log("tools", count=zbc.get_tool_count(), active=zbc.get_active_tool_path(), mesh=mesh())
    except Exception as e:                                   # noqa: BLE001
        log("tools_error", error=str(e))
    log("items", items={p: state(p) for p in PROBE})


def sculpt():
    s = JOB["settings"]
    blockout, high, ztl = JOB["blockout"], JOB["high"], JOB["ztl"]
    log("start", active=zbc.get_active_tool_path(), tools=zbc.get_tool_count())
    # a polymesh tool to import into
    if state("Tool:Import") is None or not zbc.is_enabled("Tool:Import"):
        for p in ("Tool:PolyMesh3D", "Tool:Make PolyMesh3D"):
            press(p)
    zbc.set_next_filename(blockout)
    if not press("Tool:Import"):
        raise RuntimeError("Tool:Import is not available")
    log("imported", mesh=mesh(), active=zbc.get_active_tool_path())
    press("Tool:Polygroups:Auto Groups")                     # one polygroup per block

    def work():
        # smooth subdivision: the block edges round over one blockout cell
        for _ in range(int(s.get("divide", 3))):
            press("Tool:Geometry:Divide")
        log("divided", mesh=mesh(), sdiv=state("Tool:Geometry:SDiv"))
        # the sculpt recipe from tiles.json: palette buttons and sliders, in order
        for op in s.get("ops", []):
            ok = press(op[1]) if op[0] == "press" else setv(op[1], op[2])
            log("op", op=op, ok=ok)
        log("sculpted", mesh=mesh())

    zbc.freeze(work)
    zbc.set_next_filename(high)
    if not press("Tool:Export"):
        raise RuntimeError("Tool:Export is not available")
    log("exported", high=high, exists=os.path.exists(high), size=os.path.getsize(high) if os.path.exists(high) else 0)
    zbc.set_next_filename(ztl)
    ok = press("Tool:Save As")
    log("saved", ztl=ztl, pressed=ok, exists=os.path.exists(ztl))


try:
    open(LOG, "w").close()
    {"probe": probe, "sculpt": sculpt}[JOB["mode"]]()
    log("DONE")
except Exception:                                            # noqa: BLE001
    log("ERROR", trace=traceback.format_exc()[-1500:])
