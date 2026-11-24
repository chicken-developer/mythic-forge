"""Geometry fingerprint of every hip/<asset>.hip (LOW output): prims, points, bbox, position hash."""
import glob, hashlib, json, os, sys
import hou
root, out = sys.argv[1], sys.argv[2]
res = {}
for hip in sorted(glob.glob(os.path.join(root, "hip", "*.hip"))):
    a = os.path.splitext(os.path.basename(hip))[0]
    if a.startswith("_"):
        continue
    hou.hipFile.load(hip.replace("\\", "/"), suppress_save_prompt=True, ignore_load_warnings=True)
    geo = hou.node("/obj/" + a)
    gen = geo.node("generator")
    n = geo.createNode("null", "_snap"); n.setInput(0, gen, 1)
    g = n.geometry()
    P = [round(v, 4) for v in g.pointFloatAttribValues("P")]
    bb = g.boundingBox()
    res[a] = dict(prims=len(g.prims()), points=len(g.points()), bbox=[round(v, 3) for v in list(bb.minvec()) + list(bb.maxvec())],
                  hash=hashlib.sha1(json.dumps(sorted(zip(P[0::3], P[1::3], P[2::3]))).encode()).hexdigest()[:12],
                  errors=list(gen.errors()), warnings=list(gen.warnings())[:3])
    print(a, res[a]["prims"], res[a]["hash"], flush=True)
json.dump(res, open(out, "w"), indent=1)
