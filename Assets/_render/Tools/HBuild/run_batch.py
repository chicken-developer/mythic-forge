"""Import several baked hbuild assets into TDKProps, one editor run per asset (plain Python, not Unreal's).

  python Tools/HBuild/run_batch.py <UnrealEditor.exe> <asset> [<asset> ...]

For every asset: writes RenderTests/HBuild/request.json, starts the editor with import_render.py, waits for it
to quit and reads RenderTests/HBuild/<asset>/report.json. One asset per editor run because import_render.py
quits the editor when its captures are done; the runs are sequential because they all save the same map.
request.json is put back as it was at the end. Prints one line per asset and a JSON summary; exit code 1 if an
asset did not pass. Each asset's spot in the map comes from Tools/HBuild/layout.json.
"""
import json
import subprocess
import sys
import time
from pathlib import Path

P = Path(__file__).resolve().parents[2]                     # .../Assets/_render
REQ = P / "RenderTests/HBuild/request.json"
SCRIPT = Path(__file__).resolve().parent / "import_render.py"
TIMEOUT = 900


def main():
    editor, assets = sys.argv[1], sys.argv[2:]
    keep = REQ.read_text(encoding="utf-8")
    req = json.loads(keep)
    res = {}
    try:
        for a in assets:
            t0 = time.time()
            REQ.write_text(json.dumps(dict(req, asset=a, quit=True)), encoding="utf-8")
            rep = P / "RenderTests/HBuild" / a / "report.json"
            if rep.exists():
                rep.unlink()                                 # a stale report must not count as this run's result
            try:
                rc = subprocess.run([editor, str(P / "TDKProps.uproject"), "-ExecutePythonScript=%s" % SCRIPT,
                                     "-nosplash", "-unattended", "-nopause"], timeout=TIMEOUT).returncode
            except subprocess.TimeoutExpired:
                rc = "timeout"
            d = json.loads(rep.read_text(encoding="utf-8")) if rep.exists() else {}
            res[a] = {"rc": rc, "status": d.get("status", "no report"), "captures": len(d.get("captures", [])),
                      "low": (d.get("low") or {}).get("triangles"), "high": (d.get("high") or {}).get("triangles"),
                      "tris_ok": all((d.get(k) or {}).get("triangles") == (d.get(k) or {}).get("expected_triangles")
                                     and (d.get(k) or {}).get("triangles") for k in ("low", "high")),
                      "size_ok": all((d.get(k) or {}).get("size_ok") for k in ("low", "high")),
                      "offset_m": d.get("offset_m"), "placed_on": d.get("placed_on"),
                      "atlas": d.get("atlas_variant"), "derivatives": d.get("atlas_derivatives"),
                      "error": (d.get("error") or "")[-600:], "seconds": round(time.time() - t0)}
            print(a, json.dumps(res[a]), flush=True)
    finally:
        REQ.write_text(keep, encoding="utf-8")
    print(json.dumps(res))
    return 0 if all(r["status"] == "pass" for r in res.values()) else 1


if __name__ == "__main__":
    sys.exit(main())
