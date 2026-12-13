"""Export the game mesh of the fortification pieces and import them into TDKProps (plain Python, not Unreal's).

  python Tools/HBuild/run_fort_batch.py [--pieces fort_gate_main,fort_watchtower] [--skip-export] [--editor <UnrealEditor.exe>]

For every piece, one after the other (Houdini and Unreal never run together):
  1. hython <repo>/AIAssistent/tools/fort_hip.py <repo>/Assets/Houdini export <piece>
                                                               -> SourceAssets/Fortification/<piece>/
  2. UnrealEditor.exe TDKProps.uproject -ExecutePythonScript=import_game.py with the request keys of the
     fortification (source, out, materials = fort_materials.json, folder, ground_m, shots)
                                                               -> /Game/Fortification/<piece>, the piece on its spot
     in /Game/Fortification/Maps/L_Fortification_Review, captures in RenderTests/Fortification/<piece>/
Pieces, spots and extra cameras: fort_layout.json. The textures come from SourceAssets/HBuildGame/Materials (render
them first: hython AIAssistent/tools/substance/render_material.py <Assets/Houdini> castle_stone|castle_trim|castle_paving).
The editor often returns a crash code on quit after a passed run: the report decides, not the exit code.
Prints one line per piece and a JSON summary; exit code 1 if a piece did not pass.
"""
import json
import os
import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
P = HERE.parents[1]                                          # <repo>/TDGAssets
REPO = P.parent
ASSETS = REPO / "Assets" / "Houdini"                         # project root of the hbuild tools
TOOLS = REPO / "AIAssistent" / "tools"
REQ = P / "RenderTests/HBuildGame/request.json"              # the one request file import_game.py reads
SCRIPT = HERE / "import_game.py"
LAYOUT = json.loads((HERE / "fort_layout.json").read_text(encoding="utf-8"))
EDITOR = "C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor.exe"
SOURCE, OUT = "SourceAssets/Fortification", "RenderTests/Fortification"


def arg(name, default=None):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else default


def main():
    pieces = arg("--pieces").split(",") if arg("--pieces") else list(LAYOUT["pieces"])
    editor = arg("--editor", os.environ.get("UE_EDITOR", EDITOR))
    env = json.loads((ASSETS / "houdini_env.json").read_text(encoding="utf-8"))
    hython = env.get("hython", "hython")
    henv = dict(os.environ, HB_MEM_GB="16", HB_CPU_SHARE="0.7")
    keep = REQ.read_text(encoding="utf-8") if REQ.exists() else None
    res = {}
    try:
        for a in pieces:
            t0 = time.time()
            spot = LAYOUT["pieces"][a]
            r = {"offset_m": spot["offset_m"]}
            if "--skip-export" not in sys.argv:
                e = subprocess.run([hython, str(TOOLS / "fort_hip.py"), str(ASSETS), "export", a], capture_output=True,
                                   text=True, env=henv, timeout=1500)
                gj = P / SOURCE / a / "game.json"
                ok = e.returncode == 0 and gj.exists() and gj.stat().st_mtime >= t0
                r.update(export_ok=ok, triangles=json.loads(gj.read_text(encoding="utf-8")).get("triangles") if ok else None)
                if not ok:
                    res[a] = dict(r, status="export failed", error=((e.stderr or "") + (e.stdout or ""))[-400:])
                    print(a, json.dumps(res[a]), flush=True)
                    continue
            req = {"asset": a, "map": LAYOUT["map"], "dest_root": LAYOUT["dest_root"], "quit": True,
                   "offset_m": spot["offset_m"], "ground_m": spot.get("ground_m", 60), "shots": spot.get("shots", []),
                   "source": SOURCE, "out": OUT, "materials": "fort_materials.json", "folder": "Fortification",
                   "render": LAYOUT.get("render")}
            REQ.write_text(json.dumps(req), encoding="utf-8")
            rep = P / OUT / a / "report.json"
            if rep.exists():
                rep.unlink()                                 # a stale report must not count as this run's result
            try:
                rc = subprocess.run([editor, str(P / "TDKProps.uproject"), "-ExecutePythonScript=%s" % SCRIPT,
                                     "-nosplash", "-unattended", "-nopause"], timeout=1500).returncode
            except subprocess.TimeoutExpired:
                rc = "timeout"
            d = json.loads(rep.read_text(encoding="utf-8")) if rep.exists() else {}
            m = d.get("mesh") or {}
            r.update(rc=rc, status=d.get("status", "no report"), captures=len(d.get("captures", [])),
                     unreal_triangles=m.get("triangles"), tris_ok=bool(m) and m.get("triangles") == m.get("expected_triangles"),
                     size_ok=m.get("size_ok"), slots=m.get("slots"), error=(d.get("error") or "")[-600:],
                     seconds=round(time.time() - t0))
            res[a] = r
            print(a, json.dumps(r), flush=True)
    finally:
        if keep is not None:
            REQ.write_text(keep, encoding="utf-8")
    print(json.dumps(res))
    return 0 if all(r.get("status") == "pass" for r in res.values()) else 1


if __name__ == "__main__":
    sys.exit(main())
