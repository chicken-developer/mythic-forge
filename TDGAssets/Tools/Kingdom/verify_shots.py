"""Close-up captures of a few placed buildings (awning, dormer, interiors) to check the building fixes.
Run inside the Unreal editor with L_Kingdom_Main open. Output: RenderTests/Kingdom/verify_*.png, verify.json.
Temporary cameras are removed again; the level is not saved."""
import json
import time
import traceback
from pathlib import Path

import unreal as u

HERE = Path(__file__).resolve().parent
P = HERE.parents[1]
OUT = P / "RenderTests/Kingdom"
EA = u.get_editor_subsystem(u.EditorActorSubsystem)
placed = json.loads((OUT / "placed_buildings.json").read_text(encoding="utf-8"))
rep = {"status": "running", "shots": []}
jobs, cams = [], []
state = {"i": 0, "next": time.monotonic() + 3.0, "pending": None}


def first(mesh, skip=0):
    hits = [b for b in placed if b["mesh"] == mesh]
    return hits[min(skip, len(hits) - 1)] if hits else None


def cam(name, b, eye, tgt, fov=60.0):
    """eye / tgt: (along facade t, out of facade f, up) in metres from the building centre at ground level."""
    def w(p):
        return u.Vector((b["x"] + b["tx"] * p[0] + b["fx"] * p[1]) * 100.0, (b["y"] + b["ty"] * p[0] + b["fy"] * p[1]) * 100.0,
                        (b["z"] + p[2]) * 100.0)
    e, t = w(eye), w(tgt)
    a = EA.spawn_actor_from_class(u.CameraActor, e, u.MathLibrary.find_look_at_rotation(e, t))
    a.set_actor_label("KD_VERIFY_" + name)
    a.camera_component.set_editor_property("field_of_view", fov)
    cams.append(a)
    jobs.append({"id": name, "cam": a, "file": OUT / ("verify_%s.png" % name)})


def plan():
    for mesh, tag in (("med_food_shop", "foodshop"), ("med_general_store", "store"), ("med_normal_house_c", "house_c")):
        b = first(mesh)
        if b:
            d = b["d"]
            cam(tag + "_awning", b, (2.5, d / 2 + 5.0, 2.6), (0.0, d / 2 + 0.5, 2.3), 45.0)
            cam(tag + "_floor", b, (b["w"] / 4, 0.0, 1.7), (-b["w"] / 4, 0.5, 0.0), 80.0)
    for mesh, tag in (("med_food_shop", "foodshop"), ("med_merchant_house", "merchant")):
        b = first(mesh)
        if b:
            cam(tag + "_dormer", b, (3.0, b["d"] / 2 + 5.0, 9.5 if tag == "merchant" else 7.0), (0.0, 1.0, 8.0 if tag == "merchant" else 5.2), 40.0)
    for mesh, tag, up in (("med_tavern", "tavern", 3.2), ("med_weapon_guild", "weapon", 3.4), ("med_artisan_house", "artisan", 3.0)):
        b = first(mesh)
        if b:
            cam(tag + "_upper_room", b, (0.0, -b["d"] / 2 + 2.2, up + 1.5), (0.0, b["d"] / 2, up + 2.4), 90.0)
            cam(tag + "_roof", b, (7.0, b["d"] / 2 + 9.0, up + 9.0), (0.0, 1.0, up + 4.0), 45.0)


def done(status):
    rep["status"] = status
    for a in cams:
        try:
            EA.destroy_actor(a)
        except Exception:
            pass
    (OUT / "verify.json").write_text(json.dumps(rep, indent=1), encoding="utf-8")
    u.unregister_slate_post_tick_callback(handle)


def tick(delta):
    try:
        now = time.monotonic()
        if state["pending"] is not None:
            job = state["pending"]
            if job["file"].exists() and job["file"].stat().st_mtime >= state["start"]:
                rep["shots"].append(job["id"])
                state.update(pending=None, i=state["i"] + 1, next=now + 0.7)
            elif now - state["asked"] > 120:
                raise RuntimeError("screenshot timed out: %s" % job["file"])
            return
        if now < state["next"]:
            return
        if state["i"] >= len(jobs):
            done("pass")
            return
        job = state["pending"] = jobs[state["i"]]
        state.update(start=time.time(), asked=now)
        u.AutomationLibrary.take_high_res_screenshot(1280, 720, str(job["file"]), camera=job["cam"], delay=1.0)
    except Exception:
        rep["error"] = traceback.format_exc()
        done("fail")


try:
    plan()
    (OUT / "verify.json").write_text(json.dumps(rep, indent=1), encoding="utf-8")
    handle = u.register_slate_post_tick_callback(tick)
except Exception:
    rep["status"] = "fail"
    rep["error"] = traceback.format_exc()
    (OUT / "verify.json").write_text(json.dumps(rep, indent=1), encoding="utf-8")
