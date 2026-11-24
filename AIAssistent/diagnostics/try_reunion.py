"""hython try_reunion.py <asset>: QA with the finished shell sent through a second union with itself."""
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
last = gen.node("bevel_weld_tinyfuse")
out = gen.node("OUT_BEVEL")
shared = open(V + "_weld_shared.vfl", encoding="utf-8").read()
bo = gen.createNode("boolean::2.0", "re_union"); bo.setInput(0, last); bo.parm("booleanop").set("union")
fu = gen.createNode("fuse::2.0", "re_fuse"); fu.setInput(0, bo); fu.parm("tol3d").set(0.001)
sk = gen.createNode("attribwrangle", "re_spike"); sk.setInput(0, fu); sk.parm("class").set(1); sk.parm("snippet").set(shared + open(V + "weld_spike.vfl", encoding="utf-8").read())
il = gen.createNode("attribwrangle", "re_inline"); il.setInput(0, sk); il.parm("class").set(0); il.parm("snippet").set(shared + open(V + "weld_inline.vfl", encoding="utf-8").read())
sp = gen.createNode("attribwrangle", "re_split"); sp.setInput(0, il); sp.parm("class").set(1); sp.parm("snippet").set(shared + open(V + "weld_split.vfl", encoding="utf-8").read())
i2 = gen.createNode("attribwrangle", "re_inline2"); i2.setInput(0, sp); i2.parm("class").set(0); i2.parm("snippet").set(shared + open(V + "weld_inline.vfl", encoding="utf-8").read())
out.setInput(0, i2)
rep = meshqa.check(gen)
s = rep["stats"]
e = ["runaway", "open", "nonmanifold", "zero_area", "concave", "zfight", "backtoback", "unbevelled", "no_material", "zero_uv"]
print(asset, "REUNION VISIBLE", sum(s["qa_" + k] for k in e), {k: s["qa_" + k] for k in e if s["qa_" + k]}, "| coarse", s.get("qa_coarse"),
      "hidden", s.get("qa_hidden"), {k[10:]: v for k, v in s.items() if k.startswith("qa_hidden_") and v}, "thin", s.get("qa_thin"), "share", s.get("bevel_share"),
      "warn", [w[:50] for w in bo.warnings()][:1])
