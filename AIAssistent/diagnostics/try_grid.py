"""hython try_grid.py <asset> "k=v,k=v" ["k=v" ...]: QA blocking counters for several parm variants of one preset
(one process, parms reset between variants, nothing saved). "-" = the preset as it is."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys
sys.path.insert(0, _T)
from hbuild import polite, meshqa
polite.apply()
import hou
asset = sys.argv[1]
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
gen = hou.node("/obj/%s/generator" % asset)
E = ["runaway", "far", "open", "nonmanifold", "zero_area", "concave", "zfight", "backtoback", "no_material", "zero_uv"]
for variant in sys.argv[2:]:
    kvs = [kv.split("=", 1) for kv in variant.split(",") if "=" in kv]
    old = {}
    for k, v in kvs:
        p = gen.parm(k)
        old[k] = p.eval()
        if isinstance(old[k], str):
            p.set(v)
        else:
            p.set(float(v) if isinstance(old[k], float) else int(v))
    try:
        s = meshqa.check(gen)["stats"]
        print("GRID %-24s %-44s blocking %3d %s unbev %d share %s hidden %s" % (
            asset, variant, sum(s.get("qa_" + k, 0) for k in E), {k: s["qa_" + k] for k in E if s.get("qa_" + k)},
            s["qa_unbevelled"], s.get("bevel_share"), s.get("qa_hidden")), flush=True)
    except Exception as ex:
        print("GRID", asset, variant, "ERROR", str(ex)[:200], flush=True)
    for k, v in old.items():
        gen.parm(k).set(v)
