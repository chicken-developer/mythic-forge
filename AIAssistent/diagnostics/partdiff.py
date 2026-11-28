"""hython partdiff.py <master hip A> <master hip B> <building>: parts whose face count or bounds differ."""
import sys, hou, collections
def parts(hip, asset):
    hou.hipFile.load(hip, suppress_save_prompt=True, ignore_load_warnings=True)
    hou.session.bldg_apply(None, asset)              # each hip brings its own bldg_apply
    geo = hou.node("/obj/building"); n = geo.createNode("null", "_d"); n.setInput(0, geo.node("generator"), 1)
    g = n.geometry(); d = collections.defaultdict(lambda: [0, [1e9]*3, [-1e9]*3])
    for pr, s in zip(g.prims(), g.primStringAttribValues("part")):
        e = d[s]; e[0] += 1
        for v in pr.vertices():
            p = v.point().position()
            for i in range(3):
                e[1][i] = min(e[1][i], round(p[i], 3)); e[2][i] = max(e[2][i], round(p[i], 3))
    return dict(d)
a = parts(sys.argv[1], sys.argv[3]); b = parts(sys.argv[2], sys.argv[3])
for k in sorted(set(a) | set(b)):
    if a.get(k) != b.get(k): print(k, a.get(k), b.get(k))
