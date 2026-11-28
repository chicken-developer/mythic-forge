"""Job watcher for the Kingdom tools. Start it once in the Unreal editor:  py "<this file>"
It then runs whatever is written to Tools/Kingdom/_job.json (checked every 2 s), so a session without a shell
or window access on this machine can drive the editor through files:
  {"id": "x", "py": ["build_kingdom_map.py"]}            scripts in this folder, run inside the editor
  {"id": "x", "cmds": [["{hython}", "script.py", ...]]}   external commands ({hython} {assets} {render} {here})
State: RenderTests/Kingdom/_watch.json. Stop:  py "<this file>" stop   (or close the editor).
"""
import builtins
import json
import subprocess
import sys
import time
import traceback
from pathlib import Path

import unreal as u

HERE = Path(__file__).resolve().parent
P = HERE.parents[1]
ASSETS = P.parent / "Assets" / "Houdini"                 # <repo>/Assets/Houdini
OUT = P / "RenderTests/Kingdom"
OUT.mkdir(parents=True, exist_ok=True)
JOB = HERE / "_job.json"
STATE = {"last_id": None, "next": 0.0, "started": time.time()}


def write(state, **kw):
    d = {"alive": time.time(), "state": state, "last_id": STATE["last_id"], "started": STATE["started"]}
    d.update(kw)
    (OUT / "_watch.json").write_text(json.dumps(d, indent=1), encoding="utf-8")


def run_job(job):
    res = {"id": job.get("id"), "runs": []}
    for name in job.get("py", []):
        path = HERE / name
        t0 = time.time()
        try:
            exec(compile(path.read_text(encoding="utf-8"), str(path), "exec"), {"__file__": str(path), "__name__": "__main__"})
            res["runs"].append({"py": name, "ok": True, "seconds": round(time.time() - t0, 1)})
        except Exception:
            res["runs"].append({"py": name, "ok": False, "error": traceback.format_exc()[-3000:]})
    if job.get("cmds"):
        env = json.loads((ASSETS / "houdini_env.json").read_text(encoding="utf-8"))
        subst = {"{hython}": env.get("hython", ""), "{assets}": str(ASSETS), "{render}": str(P), "{here}": str(HERE)}
        for cmd in job["cmds"]:
            c = []
            for a in cmd:
                for k, v in subst.items():
                    a = a.replace(k, v)
                c.append(a)
            t0 = time.time()
            try:
                r = subprocess.run(c, capture_output=True, text=True, timeout=job.get("timeout", 1500), cwd=str(ASSETS),
                                   creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
                res["runs"].append({"cmd": c, "rc": r.returncode, "seconds": round(time.time() - t0, 1),
                                    "stdout": (r.stdout or "")[-job.get("tail", 6000):], "stderr": (r.stderr or "")[-3000:]})
            except Exception as e:
                res["runs"].append({"cmd": c, "error": repr(e)})
    res["done"] = True
    (OUT / "_job_out.json").write_text(json.dumps(res, indent=1), encoding="utf-8")


def tick(delta):
    now = time.time()
    if now < STATE["next"]:
        return
    STATE["next"] = now + 2.0
    try:
        job = json.loads(JOB.read_text(encoding="utf-8")) if JOB.exists() else {}
        jid = job.get("id")
        if jid and jid != STATE["last_id"]:
            STATE["last_id"] = jid
            write("running", job=jid)
            run_job(job)
            write("idle", finished=jid)
        elif int(now) % 10 < 2:
            write("idle")
    except Exception:
        write("error", error=traceback.format_exc()[-2000:])


old = getattr(builtins, "_kd_watch_handle", None)
if old is not None:
    try:
        u.unregister_slate_post_tick_callback(old)
    except Exception:
        pass
    builtins._kd_watch_handle = None
if "stop" in sys.argv[1:]:
    write("stopped")
    print("KINGDOM watcher stopped")
else:
    # a job that is already waiting is run; without this line it would be treated as done
    builtins._kd_watch_handle = u.register_slate_post_tick_callback(tick)
    write("idle")
    print("KINGDOM watcher started")
