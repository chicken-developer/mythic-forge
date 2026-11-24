"""Saw-tooth shadow diagnosis (run in the Unreal editor: -ExecutePythonScript=<this file>). Saves nothing.

Request: RenderTests/HBuild/diag_request.json  {"asset": "med_forgehouse", "camera": "high_a"}
Loads /Game/Levels/NewMap and takes the same view through CAM_<asset>_<camera> several times, each time with one
thing changed IN MEMORY ONLY (console variables, Nanite on the HIGH mesh), into Assets/temp/diag/<asset>_<n>_<label>.png
plus diag.json. Nothing is saved and the editor quits when done, so the map and the assets stay as they were.
"""
from pathlib import Path
import json
import time
import traceback
import unreal as u

P = Path(__file__).resolve().parents[2]
REQ = json.loads((P / "RenderTests/HBuild/diag_request.json").read_text(encoding="utf-8"))
ASSET, CAMID = REQ["asset"], REQ.get("camera", "high_a")
OUT = P.parent / "Assets" / "temp" / "diag"
OUT.mkdir(parents=True, exist_ok=True)
LE = u.get_editor_subsystem(u.LevelEditorSubsystem)
EA = u.get_editor_subsystem(u.EditorActorSubsystem)
SM = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
rep = {"asset": ASSET, "steps": [], "status": "running"}


def cmd(c):
    u.SystemLibrary.execute_console_command(None, c)


def nanite(on):
    for suffix in ("HIGH", "LOW"):
        m = u.load_asset("/Game/HBuild/%s/SM_%s_%s" % (ASSET, ASSET, suffix))
        ns = m.get_editor_property("nanite_settings")
        ns.set_editor_property("enabled", on)
        SM.set_nanite_settings(m, ns, True)            # in memory; this script never saves


STEPS = [
    ("baseline", lambda: None),
    ("vsm_bias_m3", lambda: cmd("r.Shadow.Virtual.ResolutionLodBiasDirectional -3")),
    ("vsm_off_csm", lambda: (cmd("r.Shadow.Virtual.ResolutionLodBiasDirectional -1.5"), cmd("r.Shadow.Virtual.Enable 0"))),
    ("rt_shadows", lambda: (cmd("r.Shadow.Virtual.Enable 1"), cmd("r.RayTracing.Shadows 1"))),
    ("nanite", lambda: (cmd("r.RayTracing.Shadows 0"), nanite(True))),
]
state = {"i": -1, "next": 0.0, "pending": None, "asked": 0.0, "start": 0.0}
cam = None


def finish(status, err=None):
    rep["status"] = status
    if err:
        rep["error"] = err
    (OUT / ("%s_diag.json" % ASSET)).write_text(json.dumps(rep, indent=1), encoding="utf-8")
    u.unregister_slate_post_tick_callback(handle)
    u.EditorPythonScripting.set_keep_python_script_alive(False)
    u.SystemLibrary.quit_editor()


def tick(delta):
    try:
        now = time.monotonic()
        if state["pending"] is not None:
            f = state["pending"]
            if f.exists() and f.stat().st_mtime >= state["start"]:
                rep["steps"].append(f.name)
                state.update(pending=None, next=now + 1.0)
            elif now - state["asked"] > 150:
                raise RuntimeError("screenshot timed out: %s" % f)
            return
        if now < state["next"]:
            return
        if state.get("shoot"):
            f = OUT / ("%s_%d_%s.png" % (ASSET, state["i"], STEPS[state["i"]][0]))
            state.update(pending=f, start=time.time(), asked=now, shoot=False)
            u.AutomationLibrary.take_high_res_screenshot(1920, 1080, str(f), camera=cam, delay=1.0)
            return
        state["i"] += 1
        if state["i"] >= len(STEPS):
            finish("pass")
            return
        STEPS[state["i"]][1]()
        u.EditorLevelLibrary.set_level_viewport_camera_info(cam.get_actor_location(), cam.get_actor_rotation())
        state.update(shoot=True, next=now + (25.0 if STEPS[state["i"]][0] == "nanite" else 8.0))
    except Exception:
        finish("fail", traceback.format_exc())


try:
    if not LE.load_level("/Game/Levels/NewMap"):
        raise RuntimeError("cannot load map")
    for a in EA.get_all_level_actors():
        if a.get_actor_label() == "CAM_%s_%s" % (ASSET, CAMID):
            cam = a
    if cam is None:
        raise RuntimeError("camera not found")
    for c in ("Slate.bAllowThrottling 0", "r.ScreenPercentage 100"):
        cmd(c)
    perf = u.get_default_object(u.load_class(None, "/Script/UnrealEd.EditorPerformanceSettings"))
    perf.set_editor_property("bThrottleCPUWhenNotForeground", False)
    state["next"] = time.monotonic() + 30.0
    u.EditorPythonScripting.set_keep_python_script_alive(True)
    handle = u.register_slate_post_tick_callback(tick)
except Exception:
    rep["status"] = "fail"
    rep["error"] = traceback.format_exc()
    (OUT / ("%s_diag.json" % ASSET)).write_text(json.dumps(rep, indent=1), encoding="utf-8")
    u.SystemLibrary.quit_editor()
