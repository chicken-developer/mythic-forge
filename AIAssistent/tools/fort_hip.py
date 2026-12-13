"""The fortification hip (2026-11-29): walls, towers, gates, the watchtower and the ring of the Kingdom map, as
plain nodes in ONE Houdini scene of its own (no HDA). The buildings are another hip (master_hip.py).

  <root>/hip/fortification_master.hip
        /obj/fortification/generator       the network (a subnet: dive in, edit, save the hip)
                                           tab "Fortification": choose a piece = a file of
                                           <root>/presets/fortification, reload it, save the values, export
        /obj/fortification_ring            the curves the kind "Ring" follows
        /out/export_fortification_game     FBX ROP ->
                                           <repo>/TDGAssets/SourceAssets/Fortification/<piece>/SM_<piece>.fbx

Nothing builds the hip: it is edited in Houdini. This tool only reads it.

  hython tools/fort_hip.py <root> list                  the pieces
  hython tools/fort_hip.py <root> qa [piece ...]        cook each piece, read the counters of OUT_QA and the cook
                                                        messages, write AIAssistent/docs/fortification_qa.json;
                                                        exit code 1 when a piece has an error
  hython tools/fort_hip.py <root> export [piece ...]    press the ROP for each piece, write game.json next to the FBX
"""
import collections
import hashlib
import json
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import hou                                                   # noqa: E402
from hbuild import polite, paths, fort as F                  # noqa: E402

# counters of OUT_QA that must be 0 (what each one means is in the wrangle qa_counts of the hip)
BLOCKING = ("qa_open", "qa_nonmanifold", "qa_nonfinite", "qa_inverted", "qa_concave", "qa_zero_uv")


def qa_piece(gen, name):
    """Cook one piece; its counters, size and every error / warning of the nodes that cooked."""
    t0 = time.time()
    rep = {"piece": name, "errors": [], "warnings": []}
    try:
        g = hou.node(F.QA).geometry()
        out = hou.node(F.OUT).geometry()
    except hou.OperationFailed as e:
        rep["errors"].append("cook failed: %s" % e)
        g = out = None
    for n in gen.children():                                 # a message is listed where it starts, not downstream
        for msg in n.errors():
            if "Invalid source" not in msg:
                rep["errors"].append("%s: %s" % (n.name(), msg.strip()))
        for msg in n.warnings():
            if "Invalid source" not in msg:
                rep["warnings"].append("%s: %s" % (n.name(), msg.strip()))
    if g is not None and out is not None:
        for a in g.globalAttribs():
            if a.name().startswith("qa_"):
                rep[a.name()] = g.attribValue(a)
        bb = out.boundingBox()
        rep["size_m"] = [round(v, 3) for v in bb.sizevec()]
        rep["min_m"] = [round(v, 3) for v in bb.minvec()]
        rep["prims"], rep["points"] = len(out.prims()), len(out.points())
        per = collections.Counter()
        parts = collections.Counter(out.primStringAttribValues("part")) if out.findPrimAttrib("part") else {}
        if out.findPrimAttrib("mat_id"):
            for p, mid in zip(out.prims(), out.primStringAttribValues("mat_id")):
                per[mid] += max(len(p.vertices()) - 2, 0)
        rep["triangles_per_material"] = dict(per.most_common())
        rep["faces_per_part"] = dict(sorted(parts.items()))
        if not out.prims():
            rep["errors"].append("empty output")
        if "qa_tris" not in rep:                             # a wrangle that does not compile only warns
            rep["errors"].append("OUT_QA has no counters: the network did not cook")
        for k in BLOCKING:
            if rep.get(k):
                rep["errors"].append("%s = %d" % (k, rep[k]))
    elif not rep["errors"]:
        rep["errors"].append("no geometry: the network did not cook")
    rep["seconds"] = round(time.time() - t0, 1)
    rep["ok"] = not rep["errors"]
    return rep


def qa(root, names):
    geo, gen = F.load(root)
    reps = {}
    for name in names or F.names(root):
        F.apply(gen, name)
        rep = reps[name] = qa_piece(gen, name)
        print("%-22s %s tris %-6s size %-24s open %s nonmanifold %s inverted %s concave %s  %ss" % (
            name, "ok  " if rep["ok"] else "FAIL", rep.get("qa_tris"), rep.get("size_m"), rep.get("qa_open"),
            rep.get("qa_nonmanifold"), rep.get("qa_inverted"), rep.get("qa_concave"), rep["seconds"]), flush=True)
        for e in rep["errors"]:
            print("      !! " + e, flush=True)
        for w in sorted(set(rep["warnings"]))[:6]:
            print("      w  " + w, flush=True)
    out = os.path.join(paths.docs_dir(), "fortification_qa.json")
    old = {}
    if names and os.path.exists(out):
        with open(out, encoding="utf-8") as f:
            old = json.load(f).get("pieces", {})
    old.update(reps)
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        json.dump({"hip": F.FILE, "houdini": hou.applicationVersionString(), "blocking": list(BLOCKING),
                   "pieces": old}, f, indent=1)
        f.write("\n")
    return 0 if all(r["ok"] for r in reps.values()) else 1


def export(root, names):
    geo, gen = F.load(root)
    rop = hou.node(F.ROP)
    if rop is None:
        raise SystemExit("no %s in %s" % (F.ROP, F.path(root)))
    bad = 0
    for name in names or F.names(root):
        F.apply(gen, name)
        fbx = os.path.normpath(rop.parm("sopoutput").eval())
        os.makedirs(os.path.dirname(fbx), exist_ok=True)
        rop.render()
        g = hou.node(F.EXPORT_SOP).geometry()
        size = os.path.getsize(fbx) if os.path.exists(fbx) else 0
        nv = [len(p.vertices()) for p in g.prims()]
        if size < 10000 or not nv:
            print("%-22s !! %s is %d bytes: no mesh was written" % (name, fbx, size), flush=True)
            bad += 1
            continue
        per = collections.Counter()
        for n, m in zip(nv, g.primStringAttribValues("mat_id")):
            per[m] += max(n - 2, 0)
        bb = g.boundingBox()
        with open(fbx, "rb") as f:
            sha = hashlib.sha256(f.read()).hexdigest()
        rep = {
            "asset": name, "fbx": fbx.replace("\\", "/"), "sha256": sha, "triangles": sum(max(n - 2, 0) for n in nv),
            "points": len(g.points()), "triangles_per_material": dict(per.most_common()),
            "size_m": [round(v / 100.0, 3) for v in bb.sizevec()], "min_m": [round(v / 100.0, 3) for v in bb.minvec()],
            "uv_tile_m": gen.parm("uv_tile").eval(), "uv_tile_wood_m": gen.parm("uv_tile_wood").eval(),
            "vertex_colour": {"R": "edge (bevel strips)", "G": "recess (slits, passages)", "B": "ground dirt",
                              "A": "random per piece"},
            "colours_linear": {m: [round(c, 4) for c in gen.parmTuple("col_" + m).eval()] for m in sorted(per)
                               if gen.parmTuple("col_" + m)},
            "frame": "Houdini: Y up, front = +Z. Kind Ring: X = east, Z = south, origin = the central fountain",
            "exported_by": "%s of %s (tools/fort_hip.py export)" % (F.ROP, F.FILE),
            "generator": "%s of %s (plain nodes, no HDA)" % (F.GEN, F.FILE),
        }
        with open(os.path.join(os.path.dirname(fbx), "game.json"), "w", encoding="utf-8", newline="\n") as f:
            json.dump(rep, f, indent=1)
        nontri = sum(1 for n in nv if n != 3)
        print("%-22s %d triangles (%d non-triangles), %.2f MB, %s" % (name, rep["triangles"], nontri, size / 1e6,
                                                                      rep["size_m"]), flush=True)
        bad += nontri > 0
    return 1 if bad else 0


def main():
    polite.apply()
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if len(args) < 2:
        raise SystemExit(__doc__)
    root = os.path.abspath(args[0]).replace("\\", "/")
    if args[1] == "list":
        for n in F.names(root):
            print(n)
        return 0
    if args[1] == "qa":
        return qa(root, args[2:])
    if args[1] == "export":
        return export(root, args[2:])
    raise SystemExit(__doc__)


if __name__ == "__main__":
    sys.exit(main())
