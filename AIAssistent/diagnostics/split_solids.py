"""hython split_solids.py <asset>: the parts whose pieces went on unwelded (solid names <part>_<piece>)."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys, re
from collections import Counter
sys.path.insert(0, _T)
from hbuild import polite
polite.apply()
import hou
asset = sys.argv[1]
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
n = hou.node("/obj/%s/generator/bevel_part_end" % asset)
n.cook(force=True)
c = Counter()
for s in set(p.attribValue("solid") for p in n.geometry().prims()):
    m = re.match(r"(.*)_(\d+)$", s)
    if m:
        c[m.group(1)] += 1
print(asset, "split parts:", dict(c))
