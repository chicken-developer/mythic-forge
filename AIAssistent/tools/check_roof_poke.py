"""Find geometry that pokes through a pitched roof (hython).

  hython tools/check_roof_poke.py <project_root> [asset ...]

For every building (master hip, preset <asset>): takes the LOW output of the generator, shoots a vertical ray at every
point of every non-roof primitive and measures how far it sits ABOVE the upper face of a roof slab (parts
slope / hip) right over it. Points 1 mm .. 0.6 m above count as poking through (further up = standing on the
roof on purpose, e.g. chimneys). Not counted since 2026-11-29: what is on the wall a lean-to leans against, at or
above the lean-to's high edge (sills and timber of the storey above it; before, these were listed although nothing
of them passed through the roof). LIMIT: the check looks at points, on the welded LOW output. It does not see a
roof that cuts ACROSS a part (points under it and points over its high edge), e.g. the lean-to of med_tavern that
ran through the timber plate of the storey above until 2026-11-29: measure such a joint, or look at a capture.
Prints one JSON line: {asset: {part: [prims, max_excess_m, sample_xyz]}}.
"""
import json
import os
import sys

import hou
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from hbuild import master as MASTER                          # noqa: E402  (hip/building_master.hip)

SKIP = ("slope hip soffit verge ridge_beam chimney chimney_cap dormer_* tower_* pinnacle* canopy awning* "
        "core_top parapet coping")

VEX = r'''
float lim = 0.6;
vector down = {0, -1, 0};
string own = s@part;
string skip[] = split(chs("skip"));
foreach (string sk; skip) if (match(sk, own)) return;
float worst = 0;
vector where = 0;
foreach (int pt; primpoints(0, @primnum)) {
    vector P = point(0, "P", pt);
    vector hp[]; int hpr[]; vector huv[];
    int n = intersect_all(1, "", P - down * (lim + 1.0), down * (2 * lim + 2.0), hp, hpr, huv, 0.0001, 0.00001);
    float top = -1e30;
    int best = -1;
    for (int i = 0; i < n; i++) {
        vector nn = prim_normal(1, hpr[i], huv[i].x, huv[i].y);
        if (nn.y <= 0.05) continue;
        if (hp[i].y > top) { top = hp[i].y; best = hpr[i]; }
    }
    if (best < 0) continue;
    // A lean-to: what is ON the wall it leans against, at or above its high edge, is not poking through it (the
    // same rule as the generator's roof clip, output_roof_clip): the high edge is not a ridge (no other upper
    // roof face reaches further than `reach` from it) and the point is within `reach` of the high edge line.
    float reach = chf("reach");
    int vp[] = primpoints(1, best);
    float ymax = -1e30;
    foreach (int q; vp) ymax = max(ymax, vector(point(1, "P", q)).y);
    if (P.y >= ymax - 0.02) {
        vector hi[];
        foreach (int q; vp) { vector pq = point(1, "P", q); if (pq.y >= ymax - 0.01) append(hi, pq); }
        if (len(hi) >= 2) {
            vector edir = normalize(hi[1] - hi[0]);
            int shared = 0;
            foreach (vector pq; hi) foreach (int o; pcfind(1, "P", pq, 0.01, 16)) foreach (int op; pointprims(1, o)) {
                if (op == best) continue;
                vector on = prim_normal(1, op, 0.5, 0.5);
                if (on.y <= 0.05) continue;
                foreach (int r; primpoints(1, op)) {
                    vector dd = vector(point(1, "P", r)) - pq;
                    dd -= edir * dot(dd, edir);
                    if (length(dd) > reach) shared = 1;
                }
            }
            vector e2 = normalize(set(edir.x, 0, edir.z));
            vector dq = P - hi[0];
            dq.y = 0;
            dq -= e2 * dot(dq, e2);
            if (!shared && length(dq) <= reach) continue;
        }
    }
    float ex = P.y - top;
    if (ex > 0.001 && ex < lim && ex > worst) { worst = ex; where = P; }
}
f@poke = worst;
v@poke_at = where;
'''


def check(root, asset):
    geo, _gen = MASTER.load(root, asset)             # the master hip, this building chosen
    gen = geo.node("generator")
    sel = geo.createNode("null", "_poke_low")
    sel.setInput(0, gen, 1)                     # output 1 = LOW
    rf = geo.createNode("attribwrangle", "_poke_roofs")      # rays only against the roof faces
    rf.setInput(0, sel)
    rf.parm("class").set(1)
    rf.parm("snippet").set('if (s@part != "slope" && s@part != "hip") removeprim(0, @primnum, 1);')
    w = geo.createNode("attribwrangle", "_poke_check")
    w.setInput(0, sel)
    w.setInput(1, rf)
    w.parm("class").set(1)
    w.parm("snippet").set(VEX)
    tg = hou.StringParmTemplate("skip", "skip", 1)
    ptg = w.parmTemplateGroup()
    ptg.append(tg)
    w.setParmTemplateGroup(ptg)
    w.parm("skip").set(gen.evalParm("roof_clip_skip") if gen.parm("roof_clip_skip") else SKIP)
    ptg = w.parmTemplateGroup()
    ptg.append(hou.FloatParmTemplate("reach", "reach", 1))
    w.setParmTemplateGroup(ptg)
    w.parm("reach").set(gen.evalParm("roof_clip_shared") if gen.parm("roof_clip_shared") else 0.3)
    g = w.geometry()
    res = {}
    for p in g.prims():
        e = p.attribValue("poke")
        if e > 0.001:
            part = p.attribValue("part")
            r = res.setdefault(part, [0, 0.0, None])
            r[0] += 1
            if e > r[1]:
                r[1] = round(e, 4)
                r[2] = [round(x, 2) for x in p.attribValue("poke_at")]
    return res


def main():
    root = sys.argv[1]
    names = sys.argv[2:] or MASTER.names(root)
    out = {}
    for n in names:
        try:
            out[n] = check(root, n)
        except Exception as e:
            out[n] = {"error": str(e)}
    print(json.dumps(out))


if __name__ == "__main__":
    main()
