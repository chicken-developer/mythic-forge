"""Export the game mesh of several hbuild assets and import them into TDKProps (plain Python, not Unreal's).

  python Tools/HBuild/run_game_batch.py [--assets med_tavern,med_food_shop] [--skip-export] [--editor <UnrealEditor.exe>]

For every asset, one after the other (Houdini and Unreal never run together):
  1. hython <repo>/AIAssistent/tools/master_hip.py <repo>/Assets/Houdini export <asset>
                                                                            -> SourceAssets/HBuildGame/<asset>/
  2. UnrealEditor.exe TDKProps.uproject -ExecutePythonScript=import_game.py -> /Game/HBuildGame/<asset>, the asset
     on its own spot in /Game/HBuildGame/Maps/L_HBuildGame_Review, captures in RenderTests/HBuildGame/<asset>/
Default assets: every preset in <repo>/Assets/presets with "gameready": 1. Each asset's spot is its place in that
sorted list on a grid (game_layout.json: columns, spacing_m), so a rerun of one asset lands where it stood.
The editor often returns a crash code on quit after a passed run: the report decides, not the exit code.
Prints one line per asset and a JSON summary; exit code 1 if an asset did not pass.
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
ASSETS = REPO / "Assets" / "Houdini"                         # project root of the hbuild tools (hip, hda, presets)
TOOLS = REPO / "AIAssistent" / "tools"
REQ = P / "RenderTests/HBuildGame/request.json"
SCRIPT = HERE / "import_game.py"
LAYOUT = json.loads((HERE / "game_layout.json").read_text(encoding="utf-8"))
EDITOR = "C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor.exe"


def gameready_assets():
    out = []
    for f in sorted((ASSETS / "presets").glob("*.json")):
        parms = json.loads(f.read_text(encoding="utf-8")).get("parms", {})
        if parms.get("gameready"):
            out.append(f.stem)
    return out


def spot(index):
    c, s = LAYOUT["columns"], LAYOUT["spacing_m"]
    return [(index % c) * s, (index // c) * s]


def arg(name, default=None):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else default


def main():
    every = gameready_assets()
    assets = arg("--assets").split(",") if arg("--assets") else every
    editor = arg("--editor", os.environ.get("UE_EDITOR", EDITOR))
    env = json.loads((ASSETS / "houdini_env.json").read_text(encoding="utf-8"))
    hython = env.get("hython", "hython")
    henv = dict(os.environ, HB_MEM_GB="16", HB_CPU_SHARE="0.7", HOUDINI_MAXTHREADS="88")
    keep = REQ.read_text(encoding="utf-8")
    req = json.loads(keep)
    res = {}
    try:
        for a in assets:
            t0 = time.time()
            r = {"offset_m": spot(every.index(a))}
            if "--skip-export" not in sys.argv:
                # the master hip's own ROP with this building chosen (take "game"); it writes game.json
                e = subprocess.run([hython, str(TOOLS / "master_hip.py"), str(ASSETS), "export", a], capture_output=True,
                                   text=True, env=henv, timeout=1500)
                gj = P / "SourceAssets" / "HBuildGame" / a / "game.json"
                if e.returncode == 0 and gj.exists() and gj.stat().st_mtime >= t0:
                    g = dict(json.loads(gj.read_text(encoding="utf-8")), ok=True)
                    g["budget"] = g.get("triangle_budget")
                else:
                    g = {"ok": False, "error": ((e.stderr or "") + (e.stdout or ""))[-400:]}
                r.update(export_ok=bool(g.get("ok")), triangles=g.get("triangles"), budget=g.get("budget"),
                         qa=g.get("qa"), export_error=g.get("error"))
                if not g.get("ok"):
                    res[a] = dict(r, status="export failed")
                    print(a, json.dumps(res[a]), flush=True)
                    continue
            REQ.write_text(json.dumps(dict(req, asset=a, quit=True, offset_m=r["offset_m"])), encoding="utf-8")
            rep = P / "RenderTests/HBuildGame" / a / "report.json"
            if rep.exists():
                rep.unlink()                                 # a stale report must not count as this run's result
            try:
                rc = subprocess.run([editor, str(P / "TDKProps.uproject"), "-ExecutePythonScript=%s" % SCRIPT,
                                     "-nosplash", "-unattended", "-nopause"], timeout=1200).returncode
            except subprocess.TimeoutExpired:
                rc = "timeout"
            d = json.loads(rep.read_text(encoding="utf-8")) if rep.exists() else {}
            m = d.get("mesh") or {}
            r.update(rc=rc, status=d.get("status", "no report"), captures=len(d.get("captures", [])),
                     unreal_triangles=m.get("triangles"), tris_ok=bool(m) and m.get("triangles") == m.get("expected_triangles"),
                     size_ok=m.get("size_ok"), error=(d.get("error") or "")[-400:], seconds=round(time.time() - t0))
            res[a] = r
            print(a, json.dumps(r), flush=True)
    finally:
        REQ.write_text(keep, encoding="utf-8")
    print(json.dumps(res))
    return 0 if all(r.get("status") == "pass" for r in res.values()) else 1


if __name__ == "__main__":
    sys.exit(main())
