"""hython try_snippet.py <asset> <node> <old> <new>: QA counters with one text replacement in an inner wrangle
(unlocked copy in memory, nothing saved). <old>/<new> may be @file paths."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys

sys.path.insert(0, _T)
from hbuild import polite, meshqa

polite.apply()
import hou


def arg(a):
    return open(a[1:], encoding="utf-8").read() if a.startswith("@") else a


asset, node, old, new = sys.argv[1], sys.argv[2], arg(sys.argv[3]), arg(sys.argv[4])
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
gen = hou.node("/obj/%s/generator" % asset)
gen.allowEditingOfContents()
for nm in node.split(","):
    p = gen.node(nm).parm("snippet")
    s = p.eval()
    assert old in s, "text not found in " + nm
    p.set(s.replace(old, new))
rep = meshqa.check(gen)
s = rep["stats"]
e = ["runaway", "open", "nonmanifold", "zero_area", "concave", "zfight", "backtoback", "unbevelled", "no_material", "zero_uv"]
print(asset, "VISIBLE", sum(s["qa_" + k] for k in e), {k: s["qa_" + k] for k in e if s["qa_" + k]}, "| coarse", s.get("qa_coarse"),
      "hidden", s.get("qa_hidden"), "thin", s.get("qa_thin"), "share", s.get("bevel_share"))
