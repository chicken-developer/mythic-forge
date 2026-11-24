"""hython far_points.py <asset> [node]: points of the HIGH shell farther from the LOW surface than a bevel can move them."""
import os as _os
_AI = _os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))).replace("\\", "/")   # AIAssistent
_T = _AI + "/tools"                                   # the pipeline tools
_A = _os.path.dirname(_AI) + "/Assets"                # the 3D workspace (project root of the tools)
import sys
sys.path.insert(0, _T)
from hbuild import polite
polite.apply()
import hou, numpy as np
asset = sys.argv[1]
node = sys.argv[2] if len(sys.argv) > 2 else "OUT_BEVEL"
hou.hipFile.load(_A + "/hip/%s.hip" % asset, suppress_save_prompt=True, ignore_load_warnings=True)
geo = hou.node("/obj/" + asset)
gen = geo.node("generator")
a = geo.createNode("object_merge", "a"); a.parm("objpath1").set(gen.path() + "/" + node)
b = geo.createNode("object_merge", "b"); b.parm("objpath1").set(gen.path() + "/output_weld_inflate")
w = geo.createNode("attribwrangle", "d"); w.setInput(0, a); w.setInput(1, b)
w.parm("snippet").set("f@far = xyzdist(1, @P);")
g = w.geometry()
far = np.array(g.pointFloatAttribValues("far"))
P = np.array(g.pointFloatAttribValues("P")).reshape(-1, 3)
bw = gen.parm("bevel_w").eval()
print(asset, node, "points", len(far), "farther than %.3f: %d, than 0.10: %d, max %.3f" % (2 * bw, int((far > 2 * bw).sum()), int((far > 0.1).sum()), far.max()))
for i in np.argsort(-far)[:8]:
    if far[i] > 2 * bw:
        print("   %.3f m at %s" % (far[i], np.round(P[i], 3).tolist()))
