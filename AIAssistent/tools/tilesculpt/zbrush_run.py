"""Start ZBrush with zbrush_job.py, wait for its log to end, close the ZBrush it started (plain Python).

  python tools/tilesculpt/zbrush_run.py <project_root> probe
  python tools/tilesculpt/zbrush_run.py <project_root> sculpt <tile> [--timeout 900] [--keep-open]

ZBrush has no headless mode: its window opens while the job runs. `--keep-open` leaves it running so the result
can be looked at / sculpted further; otherwise only the process started here is ended (by its pid).
Paths: sculpt/<tile>/<tile>_blockout.obj -> sculpt/<tile>/<tile>_high.obj + sculpt/<tile>/<tile>.ZTL,
log temp/sculpt/<tile>_zbrush.log (JSON lines). ZBrush location: env ZBRUSH_EXE or tools/tilesculpt/tiles.json "zbrush_exe".
"""
import argparse
import json
import os
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from hbuild import paths as HP                 # noqa: E402  (pure Python: where the sculpts live)

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_EXE = r"C:\Program Files\Maxon ZBrush 2027\ZBrush.exe"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("root")
    ap.add_argument("mode", choices=("probe", "sculpt"))
    ap.add_argument("tile", nargs="?")
    ap.add_argument("--timeout", type=int, default=900)
    ap.add_argument("--keep-open", action="store_true")
    a = ap.parse_args()
    root = os.path.abspath(a.root)
    with open(os.path.join(HERE, "tiles.json"), encoding="utf-8") as f:
        cfg = json.load(f)
    exe = os.environ.get("ZBRUSH_EXE") or cfg.get("zbrush_exe") or DEFAULT_EXE
    if not os.path.exists(exe):
        raise SystemExit("ZBrush not found: %s (set ZBRUSH_EXE)" % exe)
    tmp = os.path.join(root, "temp", "sculpt")
    os.makedirs(tmp, exist_ok=True)
    name = a.tile or "probe"
    job = {"mode": a.mode, "log": os.path.join(tmp, name + "_zbrush.log")}
    if a.mode == "sculpt":
        d = os.path.join(HP.sculpt_dir(root), a.tile)         # <workspace>/ZBrush/<tile>
        job.update(blockout=os.path.join(d, a.tile + "_blockout.obj"), high=os.path.join(d, a.tile + "_high.obj"),
                   ztl=os.path.join(d, a.tile + ".ZTL"), settings=cfg["tiles"][a.tile]["zbrush"])
        if not os.path.exists(job["blockout"]):
            raise SystemExit("no blockout: run tools/tilesculpt/blockout.py first (%s)" % job["blockout"])
        for k in ("high", "ztl"):
            if os.path.exists(job[k]):
                os.replace(job[k], job[k] + ".prev")          # keep the previous result, one generation
    job_path = os.path.join(tmp, name + "_job.json")
    with open(job_path, "w", encoding="utf-8") as f:
        json.dump(job, f, indent=1)
    if os.path.exists(job["log"]):
        os.remove(job["log"])
    proc = subprocess.Popen([exe, "-script", os.path.join(HERE, "zbrush_job.py"), job_path], cwd=os.path.dirname(exe))
    t0, last, end = time.time(), "", None
    while time.time() - t0 < a.timeout:
        time.sleep(2)
        if os.path.exists(job["log"]):
            lines = open(job["log"], encoding="utf-8").read().strip().splitlines()
            if lines and lines[-1] != last:
                last = lines[-1]
                ev = json.loads(last).get("event")
                if ev in ("DONE", "ERROR"):
                    end = ev
                    break
        if proc.poll() is not None:
            end = "EXITED rc=%s" % proc.returncode
            break
    if end is None:
        end = "TIMEOUT"
    if not a.keep_open and proc.poll() is None:
        time.sleep(1)
        subprocess.run(["taskkill", "/PID", str(proc.pid), "/T", "/F"], capture_output=True)
    print(json.dumps({"ok": end == "DONE", "end": end, "seconds": round(time.time() - t0, 1), "log": job["log"],
                      "pid": proc.pid, "left_open": bool(a.keep_open and proc.poll() is None)}))
    sys.exit(0 if end == "DONE" else 1)


main()
