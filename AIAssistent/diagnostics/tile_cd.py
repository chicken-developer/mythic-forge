import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys
sys.path.insert(0, _T)
from hbuild import polite
polite.apply()
import hou
hou.hipFile.load(_A + "/hip/med_general_store.hip", suppress_save_prompt=True, ignore_load_warnings=True)
gen = hou.node("/obj/med_general_store/generator")
for nm in ("roof_tiles_tile_pts", "roof_tiles_tile_copy", "roof_tiles_tile_cd", "high_tiles_merge"):
    g = gen.node(nm).geometry()
    pr = [p for p in g.prims() if isinstance(p, hou.PackedPrim)]
    print(nm, "pt attrs", [a.name() for a in g.pointAttribs()], "| prim attrs", [a.name() for a in g.primAttribs()][:12])
    if pr:
        p = pr[0]
        print("   packed prim Cd:", p.attribValue("Cd") if g.findPrimAttrib("Cd") else None, "| its point Cd:", p.points()[0].attribValue("Cd") if g.findPointAttrib("Cd") else None)
    elif g.findPointAttrib("Cd"):
        print("   point Cd sample:", g.points()[0].attribValue("Cd"))
print("col_roof", gen.parmTuple("col_roof").eval())
tc = gen.node("roof_tiles_tile_copy")
print({p.name(): p.eval() for p in tc.parms() if "attrib" in p.name() or p.name() in ("pack", "resettargetattribs")})
