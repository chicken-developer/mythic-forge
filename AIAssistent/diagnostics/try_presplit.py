"""hython try_presplit.py <asset>: QA with the concave polygons of the bevelled solids split before the final union."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys
sys.path.insert(0, _T)
from hbuild import polite, meshqa
polite.apply()
import hou
V = _T + "/hbuild/generators/building/vex/"
asset = sys.argv[1]
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
gen = hou.node("/obj/%s/generator" % asset)
gen.allowEditingOfContents()
snip = open(V + "_weld_shared.vfl", encoding="utf-8").read() + open(V + "weld_split.vfl", encoding="utf-8").read()
for tag in ("a", "b"):
    inf, un = gen.node("bevel_inflate_" + tag), gen.node("bevel_union_" + tag)
    w = gen.createNode("attribwrangle", "bevel_presplit_" + tag)
    w.parm("class").set(1)
    w.parm("snippet").set(snip)
    w.setInput(0, inf)
    un.setInput(0, w)
rep = meshqa.check(gen)
s = rep["stats"]
e = ["runaway", "open", "nonmanifold", "zero_area", "concave", "zfight", "backtoback", "unbevelled", "no_material", "zero_uv"]
print(asset, "PRESPLIT VISIBLE", sum(s["qa_" + k] for k in e), {k: s["qa_" + k] for k in e if s["qa_" + k]},
      "| hidden", s.get("qa_hidden"), {k[10:]: v for k, v in s.items() if k.startswith("qa_hidden_") and v},
      "| thin", s.get("qa_thin"), "share", s.get("bevel_share"), "select", gen.node("bevel_union_select").parm("input").eval(),
      "warn", [w[:60] for w in gen.node("bevel_union_a").warnings()][:1])
