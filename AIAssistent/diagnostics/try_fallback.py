"""hython try_fallback.py <asset> <solid> [<solid> ...]: QA counters when the listed parts skip the per-part union
(every piece its own solid, as part_fallback does for parts the Boolean cannot weld). Nothing is saved."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys
sys.path.insert(0, _T)
from hbuild import polite, meshqa
polite.apply()
import hou
asset, solids = sys.argv[1], sys.argv[2:]
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
gen = hou.node("/obj/%s/generator" % asset)
gen.allowEditingOfContents()
sw = gen.node("bevel_part_select")
old = sw.parm("input").expression()
extra = " || ".join('strcmp(prims("../bevel_part_begin", 0, "solid"), "%s") == 0' % s for s in solids)
sw.parm("input").setExpression("(%s) || %s" % (old, extra) if solids and solids[0] != "-" else old)
rep = meshqa.check(gen)
s = rep["stats"]
e = ["runaway", "far", "open", "nonmanifold", "zero_area", "concave", "zfight", "backtoback"]
print(asset, solids, "BLOCKING", sum(s.get("qa_" + k, 0) for k in e), {k: s["qa_" + k] for k in e if s.get("qa_" + k)},
      "unbev", s["qa_unbevelled"], "| hidden", s.get("qa_hidden"), "thin", s.get("qa_thin"), "share", s.get("bevel_share"))
