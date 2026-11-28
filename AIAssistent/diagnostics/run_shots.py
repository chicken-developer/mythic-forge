"""python run_shots.py <job.json>: close-up viewport captures of one building in a Houdini GUI process.

Use it to look at a reported defect from the camera that shows it, before and after a change of the master hip.
job.json:
  {"building": "med_tavern", "out": "<folder for the png files>",
   "hip": "<optional: another master hip, e.g. a work copy>",
   "parms": {"gameready": 1, "roof_tiles": 0, "bevel_div": 1, "export_mode": 0},
   "output": 2, "wire": false,
   "texture": {"roof": "<repo>/TDGAssets/SourceAssets/HBuildGame/Materials/roof_shingles/T_roof_shingles_BC.png"},
   "shots": [{"name": "eave", "pos": [8.6, 4.0, -7.6], "aim": [5.2, 5.0, -4.2], "focal": 75}]}
Positions are metres in the building's own frame (front = +Z, up = +Y). The hip is opened in memory; nothing is
saved. One Houdini window opens and closes (tools/hgui/houdini_path/scripts/456.py, mode "shots").
"""
import json, os, subprocess, sys, time
AI = os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace("\\", "/")     # AIAssistent
ROOT = os.path.dirname(AI) + "/Assets/Houdini"                                            # project root of the tools
HGUI = AI + "/tools/hgui"
job = json.load(open(sys.argv[1], encoding="utf-8"))
out = job["out"].replace("\\", "/")
os.makedirs(out, exist_ok=True)
status = out + "/_status.json"
if os.path.exists(status):
    os.remove(status)
cj = dict(job, hip=job.get("hip") or ROOT + "/hip/building_master.hip", asset=job["building"], out=out, status=status,
          hgui=HGUI, mode="shots")
cjf = out + "/_job.json"
json.dump(cj, open(cjf, "w", encoding="utf-8"))
env = dict(os.environ, HB_CAPTURE_JOB=cjf, HOUDINI_PATH=HGUI + "/houdini_path;&", HOUDINI_PACKAGE_SKIP="1",
           HOUDINI_NO_START_PAGE_SPLASH="1")
t0 = time.time()
# started in the project root: a working directory full of .py files crashed Houdini at start-up
p = subprocess.Popen(["E:/SideFX/Houdini 22.0.368/bin/houdini.exe", "-foreground", cj["hip"]], env=env, cwd=ROOT)
try:
    p.wait(timeout=420)
except subprocess.TimeoutExpired:
    p.kill()
    print("timeout")
st = json.load(open(status, encoding="utf-8")) if os.path.exists(status) else {}
print(json.dumps({"building": job["building"], "ok": st.get("ok"), "views": (st.get("report") or {}).get("views"),
                  "seconds": round(time.time() - t0), "error": (st.get("error") or "")[-600:]}))
