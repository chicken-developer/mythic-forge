"""Viewport captures of the kits and the buildings in a Houdini GUI process (plain Python; one window per capture,
opened and closed again; the scenes are opened in memory and never saved):

    python tools/houdini/run_gui_capture.py [gallery] [kit:<kit_id>[/<variant>]] [<building_id> ...] [all]

  gallery            houdini/tests/kit_gallery.hip: the final mesh of every kit variant, side by side
  kit:<kit_id>       one kit variant of that scene, close (kit:window_m/2; variant 1 when none is named)
  <building_id>      houdini/hip/med_house_samples.hip (written by tools/houdini/qa_presets.py): that preset with Export
                     Mode 0 and Preview Detail = Kit meshes: the building as Houdini previews it, the body in palette
                     colours, kits as real meshes. Views: front and back, each from the side. `all` = every preset.
Writes houdini/tests/captures/<name>_<view>.png. Uses the repository's capture hook
(AIAssistent/tools/hgui/houdini_path/scripts/456.py) with this project's tools/houdini/gui/capture.py.
"""
import json
import os
import subprocess
import sys
import time

sys.path.insert(0, os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")))
import ktpaths  # noqa: E402
ROOT = ktpaths.ASSETS
HOOK = ktpaths.REPO_TOOLS + "/hgui"
ENV = ktpaths.ENV
HOUDINI = os.path.dirname(ENV["hython"]) + "/houdini.exe"
OUT = ktpaths.TESTS + "/captures"
JOBS = {
    "gallery": {"hip": ktpaths.TESTS + "/kit_gallery.hip", "object": "/obj/kit_gallery", "node": "OUT_GALLERY", "outputs": [0],
                "views": {"front": [0.25, 0.22, 1.0]}, "res": [2400, 900], "fill": 0.5},
}
for _file in sorted(os.listdir(ROOT + "/data/presets")):
    _bid = _file[:-5]
    JOBS[_bid] = {"hip": ktpaths.HIP + "/med_house_samples.hip", "object": "/obj/samples", "node": _bid, "outputs": [0, 1],
                  "parms": {"export_mode": 0, "preview_detail": 1, "allow_unapproved": 1},
                  "views": {"front": [0.6, 0.38, 1.0], "back": [-0.7, 0.42, -1.0]}, "res": [1600, 1200], "fill": 0.74}


def run(name):
    job = dict(JOBS[name], name=JOBS[name].get("file", name))
    os.makedirs(OUT, exist_ok=True)
    status, job_file = OUT + "/_status.json", OUT + "/_job.json"
    if os.path.exists(status):
        os.remove(status)
    with open(job_file, "w", encoding="utf-8") as f:
        json.dump({"hip": job["hip"], "asset": json.dumps(job), "out": OUT, "status": status, "hgui": ktpaths.TOOLS + "/houdini/gui"}, f)
    env = dict(os.environ, HB_CAPTURE_JOB=job_file, HOUDINI_PATH=HOOK + "/houdini_path;&", HOUDINI_PACKAGE_SKIP="1",
               HOUDINI_NO_START_PAGE_SPLASH="1", HB_CPU_SHARE=str(ENV.get("houdini_cpu_share", 0.7)))
    t0 = time.time()
    p = subprocess.Popen([HOUDINI, "-foreground", job["hip"]], env=env, cwd=ktpaths.HOUDINI)
    try:
        p.wait(timeout=420)
    except subprocess.TimeoutExpired:
        p.kill()
        print("timeout")
    st = json.load(open(status, encoding="utf-8")) if os.path.exists(status) else {}
    for f in (status, job_file):
        if os.path.exists(f):
            os.remove(f)
    rep = st.get("report") or {}
    print(json.dumps({"capture": name, "ok": st.get("ok"), "views": rep.get("views"), "prims": rep.get("prims"), "packed": rep.get("packed"),
                      "seconds": round(time.time() - t0), "error": (st.get("error") or "")[-500:]}), flush=True)
    return bool(st.get("ok"))


if __name__ == "__main__":
    for arg in sys.argv[1:]:
        if arg.startswith("kit:"):
            kit_id, _, variant = arg[4:].partition("/")
            node = "%s_v%02d" % (kit_id, int(variant or 1))
            JOBS[arg] = {"hip": ktpaths.TESTS + "/kit_gallery.hip", "object": "/obj/kit_gallery", "node": node, "outputs": [0],
                         "views": {"front": [0.45, 0.2, 1.0], "back": [-0.5, 0.25, -1.0]}, "res": [1200, 1500], "fill": 1.0, "file": "kit_" + node}
    names = [a for a in sys.argv[1:] if a in JOBS] + ([n for n in JOBS if n.startswith("med_")] if "all" in sys.argv[1:] else [])
    names = names or ["gallery"]
    sys.exit(0 if all([run(n) for n in names]) else 1)
