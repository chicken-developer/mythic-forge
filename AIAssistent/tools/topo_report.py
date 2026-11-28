"""Topology report: the counters of hbuild/topoqa.py (rules: skills/design-hda-building/references/topology-rules.md).

  hython tools/topo_report.py <project_root> [preset ...] [--out docs/topology_qa.json]
        every presets/<name>.json (or the named ones): the master hip with that building chosen (nothing is
        saved), checked at two stages: "pieces" = the separate parts before the weld (output_piece_prim: what goes into
        the Booleans) and "high" = the final HIGH mesh with the generator's QA attributes (OUT_QA).
        Results are merged into the JSON, so presets can be measured one process at a time.
  hython tools/topo_report.py --hip <file.hip> --sop <path> [--sop <path> ...] [--set parm=value ...]
        any SOP of any scene (read only). --set changes parameters of the parent HDA of the first --sop before
        the check, in memory (e.g. native_w=0 on the pilot hip).
  hython tools/topo_report.py --selftest
        known shapes with known answers (box, UV sphere, tube, point on an edge, needle triangle, bevelled box,
        pinched bevel strip, flat n-gon); exit code 1 when one differs.

Counters are listed, not judged: no gate reads them. HB_CPU_SHARE / HB_MEM_GB as for the other tools.
"""
import glob
import json
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import hou                                                   # noqa: E402
from hbuild import polite, topoqa                            # noqa: E402

STAGES = (("pieces", "output_piece_prim"), ("high", "OUT_QA"))


def selftest():
    geo = hou.node("/obj").createNode("geo", "_topo_selftest")

    def wr(name, code):
        n = geo.createNode("attribwrangle", name)
        n.parm("class").set(0)
        n.parm("snippet").set(code)
        return n

    def sop(typ, name, **parms):
        n = geo.createNode(typ, name)
        for k, v in parms.items():
            n.parm(k).set(v)
        return n

    box = sop("box", "box")
    bev = sop("polybevel::3.0", "bevel_box", offset=0.02, divisions=2)
    bev.setInput(0, box)
    cases = [
        ("box", box, {"topo_faces": 6, "topo_tris": 12, "topo_inline": 0}),
        ("uv sphere 13 x 24", sop("sphere", "uvsphere", type="polymesh", rows=13, cols=24),
         {"topo_pole_curved": 2, "topo_curved_tri": 48}),
        ("tube 16, capped", sop("tube", "tube", type="poly", cols=16, cap=1),
         {"topo_curved_faces": 16, "topo_curved_ngon": 0, "topo_pole_curved": 0}),
        ("quad + point on an edge", wr("inline_point", '''vector Q[] = array({0,0,0},{0.5,0,0},{1,0,0},{1,1,0},{0,1,0});
int p[];
foreach (vector q; Q) append(p, addpoint(0, q));
addprim(0, "poly", p);'''), {"topo_inline": 1, "topo_redundant": 1}),
        ("needle triangle + plain one", wr("sliver", '''vector A[] = array({0,0,0},{5,0,0},{5,0.004,0});
vector B[] = array({0,1,0},{5,1,0},{5,1.5,0});
int p[], r[];
foreach (vector q; A) append(p, addpoint(0, q));
foreach (vector q; B) append(r, addpoint(0, q));
addprim(0, "poly", p);
addprim(0, "poly", r);'''), {"topo_sliver": 1, "topo_long_tri": 1}),
        ("bevelled box", bev, {"topo_bevel_faces": 48, "topo_bevel_taper": 0, "topo_curved_tri": 0, "topo_sliver": 0}),
        # a strip narrowing from 2 cm to 0.5 cm between a floor (+Y) and a wall (+Z): a concave corner
        ("tapered strip, concave corner", wr("pinched_strip", '''vector P[] = array({0,0,1},{1,0,1},{1,0,0},{0,0,0}, {0,0.02,0},{1,0.005,0}, {0,1,0},{1,1,0});
int p[];
foreach (vector q; P) append(p, addpoint(0, q));
addprim(0, "poly", array(p[3], p[2], p[1], p[0]));
addprim(0, "poly", array(p[4], p[5], p[2], p[3]));
addprim(0, "poly", array(p[6], p[7], p[5], p[4]));'''), {"topo_bevel_taper": 1, "topo_bevel_pinch": 1}),
        ("flat 12-gon", sop("circle", "fan", type="poly", divs=12), {"topo_curved_ngon": 0, "topo_pole_curved": 0}),
    ]
    ok = True
    for label, node, want in cases:
        rep = topoqa.check(node)
        bad = {k: (rep["stats"].get(k), v) for k, v in want.items() if rep["stats"].get(k) != v}
        good = not bad and not rep["errors"]
        ok = ok and good
        print(("PASS " if good else "FAIL ") + topoqa.line(label, rep), flush=True)
        if bad:
            print("     got / want:", bad)
        if rep["errors"]:
            print("     errors:", str(rep["errors"][:1])[:400])
    geo.destroy()
    print("selftest:", "all pass" if ok else "FAILED")
    return 0 if ok else 1


def show(label, rep):
    print(topoqa.line(label, rep), flush=True)
    for k, v in rep["by_part"].items():
        print("      %-18s rule %-4s %s" % (k, topoqa.RULE.get(k, ""), v))
    if rep["errors"]:
        print("      errors:", str(rep["errors"][:2])[:400])


def run_sops(args):
    hip, sops, sets = None, [], []
    i = 0
    while i < len(args):
        if args[i] == "--hip":
            hip = args[i + 1]
        elif args[i] == "--sop":
            sops.append(args[i + 1])
        elif args[i] == "--set":
            sets.append(args[i + 1])
        i += 2
    hou.hipFile.load(hip, suppress_save_prompt=True, ignore_load_warnings=True)
    first = hou.node(sops[0])
    for s in sets:
        k, v = s.split("=", 1)
        p = first.parent().parm(k)
        if p is None:
            raise SystemExit("no parm %s on %s" % (k, first.parent().path()))
        p.set(type(p.eval())(float(v)) if not isinstance(p.eval(), str) else v)
    for path in sops:
        node = hou.node(path)
        if node is None:
            raise SystemExit("no node " + path)
        show(path + (" [%s]" % ",".join(sets) if sets else ""), topoqa.check(node))
    return 0


def run_presets(args):
    from hbuild import master as building                    # the master hip
    root = os.path.abspath(args[0]).replace("\\", "/")
    out = os.path.join(os.path.dirname(HERE), "docs", "topology_qa.json")
    names = []
    i = 1
    while i < len(args):
        if args[i] == "--out":
            out = args[i + 1]
            i += 2
        else:
            names.append(args[i])
            i += 1
    res = {}
    for name in building.names(root):
        if names and name not in names:
            continue
        geo, gen = building.load(root, name)                 # the master hip, this building chosen; never saved
        gen.cook(force=True)
        res[name] = {"date": time.strftime("%Y-%m-%d %H:%M"), "gameready": gen.parm("gameready").eval()}
        for stage, inner in STAGES:
            node = gen.node(inner)
            if node is None:
                continue
            t0 = time.time()
            rep = topoqa.check(node)
            rep["seconds"] = round(time.time() - t0, 1)
            res[name][stage] = rep
            show("%s / %s" % (name, stage), rep)
    old = {}
    if os.path.exists(out):
        try:
            old = json.load(open(out, encoding="utf-8"))
        except ValueError:
            old = {}
    old.update(res)
    with open(out, "w", encoding="utf-8") as fh:
        json.dump(old, fh, indent=1)
    print("written", out, len(old), "presets")
    return 0


def main():
    polite.apply()
    args = sys.argv[1:]
    if not args:
        raise SystemExit(__doc__)
    if args[0] == "--selftest":
        return selftest()
    if args[0] == "--hip":
        return run_sops(args)
    return run_presets(args)


if __name__ == "__main__":
    sys.exit(main())
