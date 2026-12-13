"""Unreal side of the kt building pipeline, started from plain Python. Houdini and Unreal never run together.

  python TDGAssets/Tools/KT/run_unreal.py [--presets a.json,b.json] [--settle 120] [--keep-open] [--render-only]
                                          [--blueprints-only]

  --blueprints-only: keep the buildings the last full run baked; make their Blueprints (BP_KT_<id>) and
                 SourceAssets/KinhThanh/buildings.json again, no renders.

  --render-only: keep the buildings the last full run baked; redo only the material instances, the sky and the renders.
  --uv-check:    every material shows a checkerboard read from UV0 (squares of 0.25 m at the standard's 2 m per UV unit);
                 the renders are named RenderTests/KinhThanh/uv_check_*.png. Run without it afterwards: the material instances keep
                 the mode of the last run.

  1. collapses the expanded HDAs of Assets/Houdini/otls into TDGAssets/SourceAssets/KinhThanh/hda/*.hda (hotl -l): Unreal imports
     a library file, the expanded folders stay the source
  2. writes TDGAssets/Saved/KinhThanh/request.json
  3. runs Tools/KT/build_samples.py in the Unreal editor: materials, kit import, map, Houdini Engine cook and bake
     of every preset, final renders. HOUDINI_OTLSCAN_PATH points Houdini Engine at Assets/Houdini/otls, so the archetype finds
     its components.
Results: TDGAssets/RenderTests/KinhThanh/*.png and unreal_report.json, the Blueprints and SourceAssets/KinhThanh/buildings.json.
"""
import json
import os
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
ENV = json.loads((REPO / "AIAssistent/tools/kt/env.json").read_text(encoding="utf-8"))
OTLS = REPO / "Assets" / "Houdini" / "otls"
PROJECT = REPO / "TDGAssets"
WORK = PROJECT / "Saved" / "KinhThanh"
ARCHETYPE = "kt_med_house.hda"


def arg(name, default=None):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else default


def main():
    hda_dir = PROJECT / "SourceAssets" / "KinhThanh" / "hda"
    hda_dir.mkdir(parents=True, exist_ok=True)
    WORK.mkdir(parents=True, exist_ok=True)
    for folder in sorted(OTLS.glob("*.hda")):
        target = hda_dir / folder.name
        if target.exists():
            target.unlink()
        subprocess.run([ENV["hotl"], "-l", str(folder), str(target)], check=True)
    print("collapsed:", sorted(f.name for f in hda_dir.glob("*.hda")), flush=True)
    presets = arg("--presets")
    presets = presets.split(",") if presets else sorted(p.name for p in (REPO / "Assets/data/presets").glob("*.json"))
    request = {"hda": str(hda_dir / ARCHETYPE).replace("\\", "/"), "presets": presets, "quit": "--keep-open" not in sys.argv,
               "settle_seconds": float(arg("--settle", 120)), "render_only": "--render-only" in sys.argv, "uv_check": "--uv-check" in sys.argv,
               "blueprints_only": "--blueprints-only" in sys.argv}
    (WORK / "request.json").write_text(json.dumps(request, indent=1), encoding="utf-8")
    report = WORK / "report.json"
    if report.exists():
        report.unlink()
    env = dict(os.environ, HOUDINI_OTLSCAN_PATH="%s;&" % str(OTLS).replace("\\", "/"))
    try:
        rc = subprocess.run([ENV["unreal_editor"], str(PROJECT / "TDKProps.uproject"),
                             "-ExecutePythonScript=%s" % (HERE / "build_samples.py"), "-nosplash", "-unattended", "-nopause"],
                            timeout=float(arg("--timeout", 3600)), env=env).returncode
    except subprocess.TimeoutExpired:
        rc = "timeout"
    d = json.loads(report.read_text(encoding="utf-8")) if report.exists() else {}
    print(json.dumps({"rc": rc, "status": d.get("status", "no report"), "steps": d.get("steps"), "notes": d.get("notes"),
                      "captures": [c["id"] for c in d.get("captures", [])], "error": (d.get("error") or "")[-1500:]}, indent=1), flush=True)
    return 0 if d.get("status") == "pass" else 1


if __name__ == "__main__":
    sys.exit(main())
