"""hython try_piecevary.py <asset> <part patterns> [scale]: QA counters when the pieces of the listed parts grow by
their own extra distance (0 .. scale x weld_inflate per piece) before the per-part union. Nothing is saved."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys
sys.path.insert(0, _T)
from hbuild import polite, meshqa
polite.apply()
import hou
asset, pats = sys.argv[1], sys.argv[2]
scale = float(sys.argv[3]) if len(sys.argv) > 3 else 1.0
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
gen = hou.node("/obj/%s/generator" % asset)
gen.allowEditingOfContents()
src = open(_T + "/hbuild/generators/building/vex/weld_inflate.vfl", encoding="utf-8").read()
vary = ('{ int pps[] = pointprims(0, @ptnum); if (len(pps) == 0) return; string part = prim(0, "solid", pps[0]); int hit = 0; '
        'foreach (string pat; split("%s")) if (match(pat, part)) hit = 1; if (!hit) return; '
        'int pc = prim(0, "piece", pps[0]); d *= %g * rand(pc * 7.13 + 1.7); }' % (pats, scale))
assert "/*vary*/" in src
w = gen.createNode("attribwrangle", "t_piecevary")
w.parm("class").set(2)                              # points
w.parm("snippet").set(src.replace("/*vary*/", vary))
winf = gen.node("output_weld_inflate")
pb = gen.node("bevel_part_begin")
w.setInput(0, winf)
pb.setInput(0, w)
rep = meshqa.check(gen)
s = rep["stats"]
e = ["runaway", "far", "open", "nonmanifold", "zero_area", "concave", "zfight", "backtoback"]
print(asset, pats, scale, "BLOCKING", sum(s.get("qa_" + k, 0) for k in e), {k: s["qa_" + k] for k in e if s.get("qa_" + k)},
      "unbev", s["qa_unbevelled"], "| hidden", s.get("qa_hidden"))
