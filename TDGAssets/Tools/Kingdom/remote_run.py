"""Run the commands listed in Tools/Kingdom/_job.json from inside the Unreal editor (py "<this file>").
Lets a session without a shell on this machine drive hython. Output: RenderTests/Kingdom/_job_out.json."""
import json
import subprocess
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
P = HERE.parents[1]
ASSETS = P.parent / "Assets" / "Houdini"                 # <repo>/Assets/Houdini
OUT = P / "RenderTests/Kingdom"
OUT.mkdir(parents=True, exist_ok=True)
job = json.loads((HERE / "_job.json").read_text(encoding="utf-8"))
env = json.loads((ASSETS / "houdini_env.json").read_text(encoding="utf-8"))
subst = {"{hython}": env.get("hython", ""), "{assets}": str(ASSETS), "{render}": str(P), "{here}": str(HERE)}
res = {"id": job.get("id"), "started": time.time(), "runs": []}
flags = getattr(subprocess, "CREATE_NO_WINDOW", 0)
for cmd in job["cmds"]:
    c = []
    for a in cmd:
        for k, v in subst.items():
            a = a.replace(k, v)
        c.append(a)
    t0 = time.time()
    try:
        r = subprocess.run(c, capture_output=True, text=True, timeout=job.get("timeout", 1500),
                           cwd=str(ASSETS), creationflags=flags)
        res["runs"].append({"cmd": c, "rc": r.returncode, "seconds": round(time.time() - t0, 1),
                            "stdout": (r.stdout or "")[-job.get("tail", 6000):], "stderr": (r.stderr or "")[-3000:]})
    except Exception as e:
        res["runs"].append({"cmd": c, "error": repr(e), "seconds": round(time.time() - t0, 1)})
    (OUT / "_job_out.json").write_text(json.dumps(res, indent=1), encoding="utf-8")
res["done"] = True
(OUT / "_job_out.json").write_text(json.dumps(res, indent=1), encoding="utf-8")
print("KINGDOM remote job done", job.get("id"))
