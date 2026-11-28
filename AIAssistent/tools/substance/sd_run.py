"""Run one job inside Substance 3D Designer (plain Python): start Designer with the hbuild job plugin, wait for
the job log to end, close the Designer that was started here.

  python tools/substance/sd_run.py <project_root> probe
  python tools/substance/sd_run.py <project_root> build <material> [--timeout 300] [--keep-open]

build: tools/substance/materials/<material>.json (graph description, see the plugin's docstring; "@sculpt/..."
paths are relative to the project root) -> substance/<material>.sbs (+ .sbsar when Designer can export it).
Designer has no headless mode; its window opens while the job runs. Location: env SD_EXE or the default below.
The plugin is found through SBS_DESIGNER_PYTHON_PATH set for this one process: nothing is installed.
"""
import argparse
import json
import os
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from hbuild import paths as HP                 # noqa: E402  (pure Python: where sculpts / graphs live)

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_EXE = r"C:\Program Files\Adobe\Adobe Substance 3D Designer\Adobe Substance 3D Designer.exe"

PROBE = {
    "definitions": ["sbs::compositing::uniform", "sbs::compositing::blend", "sbs::compositing::levels",
                    "sbs::compositing::normal", "sbs::compositing::gradient", "sbs::compositing::blur",
                    "sbs::compositing::hsl", "sbs::compositing::grayscaleconversion", "sbs::compositing::output",
                    "sbs::compositing::warp", "sbs::compositing::directionalwarp", "sbs::compositing::sharpen",
                    "sbs::compositing::transformation", "sbs::compositing::curve", "sbs::compositing::emboss",
                    "sbs::compositing::shuffle", "sbs::compositing::input_grayscale"],
    "library": {"hbao.sbs": ["hbao"], "curvature_smooth.sbs": ["curvature_smooth"], "slope_blur.sbs": ["slope_blur_grayscale"],
                "blur_hq.sbs": ["blur_hq_grayscale"], "histogram_scan.sbs": ["histogram_scan"],
                "noise_clouds_2_v2.sbs": [], "noise_perlin_noise_v2.sbs": [], "noise_clouds_2.sbs": ["clouds_2"],
                "noise_perlin_noise.sbs": ["perlin_noise"], "anisotropic_kuwahara.sbs": ["anisotropic_kuwahara_color"],
                "rgba_merge.sbs": ["rgba_merge"], "noise_grunge_map_002.sbs": ["grunge_map_002"],
                "noise_anisotropic_noise.sbs": ["anisotropic_noise"], "noise_fibers_1.sbs": [], "wood_fibers_1.sbs": [],
                "noise_wood_fibers_1.sbs": [], "quantize.sbs": ["quantize_grayscale"],
                "height_to_normal_world_units.sbs": ["height_to_normal_world_units"],
                "noise_bnw_spots_1.sbs": ["bnw_spots_1"], "noise_directional_noise_1.sbs": [],
                "noise_grunge_map_005.sbs": ["grunge_map_005"]},
}


def expand(obj, root):
    if isinstance(obj, dict):
        return {k: expand(v, root) for k, v in obj.items()}
    if isinstance(obj, list):
        return [expand(v, root) for v in obj]
    if isinstance(obj, str) and obj.startswith("@sculpt/"):          # the tile sculpts: <workspace>/ZBrush
        return os.path.join(HP.sculpt_dir(root), obj[len("@sculpt/"):]).replace("\\", "/")
    if isinstance(obj, str) and obj.startswith("@"):
        return os.path.join(root, obj[1:]).replace("\\", "/")
    return obj


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("root")
    ap.add_argument("mode", choices=("probe", "build"))
    ap.add_argument("material", nargs="?")
    ap.add_argument("--timeout", type=int, default=300)
    ap.add_argument("--keep-open", action="store_true")
    a = ap.parse_args()
    root = os.path.abspath(a.root)
    exe = os.environ.get("SD_EXE") or DEFAULT_EXE
    if not os.path.exists(exe):
        raise SystemExit("Substance 3D Designer not found: %s (set SD_EXE)" % exe)
    tmp = os.path.join(root, "temp", "substance")
    os.makedirs(tmp, exist_ok=True)
    name = a.material or "probe"
    job = {"mode": a.mode, "log": os.path.join(tmp, name + "_sd.log")}
    if a.mode == "probe":
        job.update(PROBE)
    else:
        with open(os.path.join(HERE, "materials", a.material + ".json"), encoding="utf-8") as f:
            desc = json.load(f)
        out = HP.substance_dir(root)                                # <workspace>/SubstanceDesigner
        os.makedirs(out, exist_ok=True)
        job.update(graph=expand(desc["graph"], root), sbs=os.path.join(out, a.material + ".sbs").replace("\\", "/"),
                   sbsar=os.path.join(out, a.material + ".sbsar").replace("\\", "/"))
    job_path = os.path.join(tmp, name + "_job.json")
    with open(job_path, "w", encoding="utf-8") as f:
        json.dump(job, f, indent=1)
    if os.path.exists(job["log"]):
        os.remove(job["log"])
    env = dict(os.environ)
    env["HBUILD_SD_JOB"] = job_path
    plug = os.path.join(HERE, "plugin")
    env["SBS_DESIGNER_PYTHON_PATH"] = plug + (os.pathsep + env["SBS_DESIGNER_PYTHON_PATH"] if env.get("SBS_DESIGNER_PYTHON_PATH") else "")
    proc = subprocess.Popen([exe], env=env, cwd=os.path.dirname(exe))
    t0, end = time.time(), None
    while time.time() - t0 < a.timeout:
        time.sleep(2)
        if os.path.exists(job["log"]):
            lines = open(job["log"], encoding="utf-8").read().strip().splitlines()
            if lines:
                ev = json.loads(lines[-1]).get("event")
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
                      "pid": proc.pid}))
    sys.exit(0 if end == "DONE" else 1)


main()
