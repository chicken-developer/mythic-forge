"""python run_fort_capture.py <piece> [<piece> ...] | <job.json>: viewport captures of pieces of the fortification
hip in a Houdini GUI process (one window per piece, opened and closed again).

  python run_fort_capture.py fort_gate_main fort_watchtower        the automatic views, into
                                                                    Assets/Houdini/renders/fortification/<piece>/
  python run_fort_capture.py job.json                               one piece with its own cameras:
      {"piece": "fort_gate_main", "out": "<folder>", "hip": "<optional: a work copy>",
       "views": ["persp", "inside", "front", "side", "top"], "wire": false, "parms": {"bevel": 0},
       "shots": [{"name": "arch", "pos": [6, 4, 14], "aim": [0, 4, 3], "focal": 50}]}
Positions are metres in the frame of the piece (front = +Z = outside, up = +Y). The hip is opened in memory;
nothing is saved (tools/hgui/houdini_path/scripts/456.py, mode "fort", tools/hgui/fort_capture.py).
"""
import json, os, subprocess, sys, time
AI = os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace("\\", "/")     # AIAssistent
ROOT = os.path.dirname(AI) + "/Assets/Houdini"                                            # project root of the tools
HGUI = AI + "/tools/hgui"
HOUDINI = "E:/SideFX/Houdini 22.0.368/bin/houdini.exe"


def run(job):
    out = job["out"].replace("\\", "/")
    os.makedirs(out, exist_ok=True)
    status = out + "/_status.json"
    if os.path.exists(status):
        os.remove(status)
    cj = dict(job, hip=job.get("hip") or ROOT + "/hip/fortification_master.hip", asset=job["piece"], out=out,
              status=status, hgui=HGUI, mode="fort")
    cjf = out + "/_job.json"
    json.dump(cj, open(cjf, "w", encoding="utf-8"))
    env = dict(os.environ, HB_CAPTURE_JOB=cjf, HOUDINI_PATH=HGUI + "/houdini_path;&", HOUDINI_PACKAGE_SKIP="1",
               HOUDINI_NO_START_PAGE_SPLASH="1")
    t0 = time.time()
    # started in the project root: a working directory full of .py files crashed Houdini at start-up
    p = subprocess.Popen([HOUDINI, "-foreground", cj["hip"]], env=env, cwd=ROOT)
    try:
        p.wait(timeout=420)
    except subprocess.TimeoutExpired:
        p.kill()
        print("timeout")
    st = json.load(open(status, encoding="utf-8")) if os.path.exists(status) else {}
    for f in (status, cjf):
        if os.path.exists(f):
            os.remove(f)
    print(json.dumps({"piece": job["piece"], "ok": st.get("ok"), "views": (st.get("report") or {}).get("views"),
                      "prims": (st.get("report") or {}).get("prims"), "seconds": round(time.time() - t0),
                      "error": (st.get("error") or "")[-600:]}), flush=True)
    return bool(st.get("ok"))


if __name__ == "__main__":
    args = sys.argv[1:]
    if not args:
        raise SystemExit(__doc__)
    ok = True
    if args[0].endswith(".json"):
        ok = run(json.load(open(args[0], encoding="utf-8")))
    else:
        for piece in args:
            ok = run({"piece": piece, "out": ROOT + "/renders/fortification/" + piece}) and ok
    sys.exit(0 if ok else 1)
