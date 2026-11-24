"""hython try_bypass.py <asset> node[,node...] [parm=value ...]: QA counters with some inner nodes bypassed
(unlocked copy in memory, nothing saved)."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys

sys.path.insert(0, _T)
from hbuild import polite, meshqa

print("limits:", polite.apply(), flush=True)
import hou

asset = sys.argv[1]
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
gen = hou.node("/obj/%s/generator" % asset)
gen.allowEditingOfContents()
for name in [n for n in sys.argv[2].split(",") if n and n != "-"]:
    gen.node(name).bypass(True)
for kv in sys.argv[3:]:
    k, v = kv.split("=", 1)
    if "/" in k:                                   # inner node parm: node/parm=value
        nd, pm = k.split("/")
        try:
            gen.node(nd).parm(pm).set(float(v) if "." in v else int(v))
        except ValueError:
            gen.node(nd).parm(pm).set(v)
    else:
        try:
            gen.parm(k).set(float(v) if "." in v else int(v))
        except ValueError:
            gen.parm(k).set(v)
rep = meshqa.check(gen)
s = rep["stats"]
e = ["runaway", "open", "nonmanifold", "zero_area", "concave", "zfight", "backtoback", "unbevelled", "no_material", "zero_uv"]
print(asset, sys.argv[2:], "VISIBLE", sum(s["qa_" + k] for k in e), {k: s["qa_" + k] for k in e if s["qa_" + k]},
      "| hidden", s.get("qa_hidden"), {k[10:]: v for k, v in s.items() if k.startswith("qa_hidden_") and v},
      "| thin", s.get("qa_thin"))
