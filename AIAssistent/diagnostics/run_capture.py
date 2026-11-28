"""python run_capture.py [--gameready] <asset> ... : real Houdini GUI viewport captures (tools/hgui/capture_batch.py)."""
import json, os, sys
AI = os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace("\\", "/")     # AIAssistent
ROOT = os.path.dirname(AI) + "/Assets/Houdini"                                            # project root of the Houdini tools
sys.path.insert(0, AI + "/tools/hgui")
import capture_batch
args = sys.argv[1:]
mode = "gameready" if "--gameready" in args else None
res = capture_batch.run(ROOT, [a for a in args if not a.startswith("--")], "E:/SideFX/Houdini 22.0.368/bin/houdini.exe",
                        log=lambda s: print(s, flush=True), mode=mode, timeout=420)
print(json.dumps(res)[:3000])
