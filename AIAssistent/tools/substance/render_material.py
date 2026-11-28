"""Build and render one material: Designer graph -> .sbs/.sbsar -> textures (hython: Pillow comes with Houdini).

  hython tools/substance/render_material.py <project_root> <material> [--size 2048] [--skip-build]

1. tools/substance/sd_run.py build <material>   (Designer builds substance/<material>.sbs from
                                                 tools/substance/materials/<material>.json and exports the .sbsar)
2. sbscooker (only when Designer did not export the .sbsar) and sbsrender -> temp/substance/<material>/*.png
3. packs the engine textures into <repo>/TDGAssets/SourceAssets/HBuildGame/Materials/<material>/:
     T_<material>_BC.png   base colour TINT MAP, sRGB (engine: colour = map x 2 x preset colour)
     T_<material>_N.png    normal, DirectX
     T_<material>_ORM.png  R ambient occlusion, G roughness, B height
   and material.json (size, metres per tile, mean colour of the tint map, sha256)
"""
import argparse
import hashlib
import json
import os
import subprocess
import sys

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
from hbuild import paths as HP                 # noqa: E402  (pure Python: where the graphs live)
SD = os.environ.get("SD_DIR") or r"C:\Program Files\Adobe\Adobe Substance 3D Designer"
PY = sys.executable if os.path.basename(sys.executable).lower().startswith("python") else \
    os.path.join(os.path.dirname(os.path.dirname(sys.executable)), "python313", "python.exe")


def clean_env():
    """The environment without Houdini's additions. Designer started from inside hython inherits Houdini's
    Python / Qt variables and library path and dies at start-up (exit code 0xC0000409, no log)."""
    drop = ("HOUDINI", "PYTHON", "QT_", "HFS")
    exact = {"HH", "HHP", "HB", "HDSO", "HD", "HG", "HT", "HTB", "HSB", "HIH", "HIP", "HIPNAME", "HIPFILE", "JOB"}
    env = {k: v for k, v in os.environ.items() if not k.upper().startswith(drop) and k.upper() not in exact}
    env["PATH"] = os.pathsep.join(p for p in env.get("PATH", "").split(os.pathsep)
                                  if "houdini" not in p.lower() and "sidefx" not in p.lower())
    return env


def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        raise SystemExit("FAILED %s\n%s\n%s" % (" ".join(cmd)[:300], r.stdout[-1500:], r.stderr[-1500:]))
    return r.stdout


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("root")
    ap.add_argument("material")
    ap.add_argument("--size", type=int, default=2048)
    ap.add_argument("--skip-build", action="store_true")
    a = ap.parse_args()
    root = os.path.abspath(a.root)
    with open(os.path.join(HERE, "materials", a.material + ".json"), encoding="utf-8") as f:
        desc = json.load(f)
    sbs = os.path.join(HP.substance_dir(root), a.material + ".sbs")
    sbsar = os.path.join(HP.substance_dir(root), a.material + ".sbsar")
    if not a.skip_build:
        for p in (sbs, sbsar):
            if os.path.exists(p):
                os.remove(p)
        r = subprocess.run([PY, "-X", "utf8", os.path.join(HERE, "sd_run.py"), root, "build", a.material],
                           capture_output=True, text=True, env=clean_env())
        print("designer:", r.stdout.strip()[-300:])
        log = os.path.join(root, "temp", "substance", a.material + "_sd.log")
        issues = [l.strip()[:400] for l in open(log, encoding="utf-8") if '"event": "DONE"' not in l and '"event": "saved"' not in l
                  and '"event": "sbsar"' not in l]
        if issues:
            print("designer log issues:\n  " + "\n  ".join(issues[:12]))
        if r.returncode != 0 or not os.path.exists(sbs):
            raise SystemExit("Designer did not build %s" % sbs)
    if not os.path.exists(sbsar):
        run([os.path.join(SD, "sbscooker.exe"), "--inputs", sbs, "--output-path", os.path.dirname(sbsar),
             "--output-name", a.material])
    tmp = os.path.join(root, "temp", "substance", a.material)
    os.makedirs(tmp, exist_ok=True)
    for f in os.listdir(tmp):
        os.remove(os.path.join(tmp, f))
    log2 = int(round(np.log2(a.size)))
    run([os.path.join(SD, "sbsrender.exe"), "render", "--input", sbsar, "--set-value", "$outputsize@%d,%d" % (log2, log2),
         "--output-path", tmp, "--output-name", "{outputNodeName}", "--output-format", "png", "--output-bit-depth", "16",
         "--no-report"])
    got = sorted(os.listdir(tmp))

    def load(name, mode):
        p = os.path.join(tmp, name + ".png")
        if not os.path.exists(p):
            raise SystemExit("sbsrender did not write %s (have %s)" % (name, got))
        im = np.array(Image.open(p)).astype(np.float64)
        im /= 65535.0 if im.max() > 255 else 255.0
        if mode == "L" and im.ndim == 3:
            im = im[..., 0]
        if mode == "RGB":
            im = im[..., :3] if im.ndim == 3 else np.dstack([im] * 3)
        return im

    unreal = os.environ.get("HB_UNREAL_PROJECT") or os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(HERE))), "TDGAssets")
    dest = os.path.join(unreal, "SourceAssets", "HBuildGame", "Materials", a.material)
    os.makedirs(dest, exist_ok=True)
    bc, nm = load("basecolor", "RGB"), load("normal", "RGB")
    orm = np.dstack([load("ambientocclusion", "L"), load("roughness", "L"), load("height", "L")])
    files = {}
    for suffix, arr in (("BC", bc), ("N", nm), ("ORM", orm)):
        p = os.path.join(dest, "T_%s_%s.png" % (a.material, suffix))
        Image.fromarray((np.clip(arr, 0, 1) * 255.0 + 0.5).astype(np.uint8)).save(p)
        files[suffix] = {"path": p.replace("\\", "/"), "sha256": hashlib.sha256(open(p, "rb").read()).hexdigest()}
    # a small sheet to look at: tint map | normal | AO | roughness | height
    sheet = np.hstack([bc, nm, np.dstack([orm[..., 0]] * 3), np.dstack([orm[..., 1]] * 3), np.dstack([orm[..., 2]] * 3)])
    Image.fromarray((np.clip(sheet, 0, 1) * 255).astype(np.uint8)).resize((2560, 512), Image.LANCZOS).save(
        os.path.join(dest, "preview.png"))
    rep = {"material": a.material, "size": a.size, "tile_m": desc.get("surface_cm", 200.0) / 100.0,
           "sculpt": desc.get("sculpt"), "tint_map_mean_srgb": [round(float(v), 4) for v in bc.reshape(-1, 3).mean(0)],
           "normal_mean": [round(float(v), 4) for v in nm.reshape(-1, 3).mean(0)],
           "orm_mean": [round(float(v), 4) for v in orm.reshape(-1, 3).mean(0)], "files": files,
           "sbs": sbs.replace("\\", "/"), "outputs_rendered": got}
    with open(os.path.join(dest, "material.json"), "w", encoding="utf-8") as f:
        json.dump(rep, f, indent=1)
    print(json.dumps({"ok": True, "material": a.material, "dest": dest.replace("\\", "/"), "tint_mean": rep["tint_map_mean_srgb"],
                      "normal_mean": rep["normal_mean"], "orm_mean": rep["orm_mean"]}))


main()
