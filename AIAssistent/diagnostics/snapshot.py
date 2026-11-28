"""Geometry fingerprint of every building of the master hip (LOW output): prims, points, bbox, position hash."""
import glob, hashlib, json, os, sys
import hou
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "tools"))
from hbuild import master as MASTER                          # noqa: E402  (hip/building_master.hip)
root, out = sys.argv[1], sys.argv[2]
res = {}
for a in MASTER.names(root):
    geo, gen = MASTER.load(root, a)                  # the master hip, this building chosen
    n = geo.createNode("null", "_snap"); n.setInput(0, gen, 1)
    g = n.geometry()
    P = [round(v, 4) for v in g.pointFloatAttribValues("P")]
    bb = g.boundingBox()
    res[a] = dict(prims=len(g.prims()), points=len(g.points()), bbox=[round(v, 3) for v in list(bb.minvec()) + list(bb.maxvec())],
                  hash=hashlib.sha1(json.dumps(sorted(zip(P[0::3], P[1::3], P[2::3]))).encode()).hexdigest()[:12],
                  errors=list(gen.errors()), warnings=list(gen.warnings())[:3])
    print(a, res[a]["prims"], res[a]["hash"], flush=True)
json.dump(res, open(out, "w"), indent=1)
