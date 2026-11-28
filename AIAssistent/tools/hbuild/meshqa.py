"""Mesh QA: turn the counters on OUT_QA (QA module of the generator) into errors / warnings for the summary JSON.

Errors are counted on faces that can be seen from outside; the same offences on unseen faces are in
qa_hidden / qa_hidden_<class> (stats only). The counters are numbers of FACES in the group of the same name on OUT_QA (display that node: offenders are red,
buried faces orange). The QA nodes are inside /obj/building/generator of the master hip (QA module).
"""

ERRORS = {
    "qa_runaway": "faces with a vertex far outside the building (a bevel blew up); removed before the other checks",
    "qa_far": "faces with a vertex farther from every piece than a bevel can move it (PolyBevel threw a point out: a needle)",
    "qa_open": "open edges on parts that must be closed (often T-junctions or missing caps)",
    "qa_nonmanifold": "edges shared by more than two faces",
    "qa_zero_area": "zero-area faces",
    "qa_concave": "concave n-gons (Divide: convex polygons)",
    "qa_zfight": "coplanar overlapping faces facing the same way (z-fighting)",
    "qa_backtoback": "shells touching face to face (internal faces: union or cut, do not stack)",
    "qa_unbevelled": "hard edges without a bevel",
    "qa_no_material": "faces without unreal_material",
    "qa_zero_uv": "faces with zero UV area",
}
# counted, neither error nor warning
INFO = {
    "qa_hidden": "offences (any class) on faces that cannot be seen from outside: rooms, the attic, the roof deck "
                 "under the tiles (i@seen = 0, vex/qa_seen.vfl). Listed per class as qa_hidden_<class>",
    "qa_thin": "visible hard edges of faces narrower than bevel_min_w / bevel_fit: too thin for a bevel of "
               "bevel_min_w, left hard on purpose",
    "qa_crease": "concave creases where two different solids (s@solid) cross: parts are bevelled as solids and "
                 "then embedded into each other, no bevel is asked for on the line where they meet",
}
WARNINGS = {
    "qa_coarse": "visible edges INSIDE a bevel (both faces are bevel strips) whose step is above qa_hard_angle: the edge "
                 "is bevelled, but too coarsely for its angle (sharp corbel / verge ends, corner patches)",
    "qa_buried": "faces hidden inside another solid (wasted triangles)",
    "qa_ngon": "n-gons (allowed if convex and planar)",
}


def check(hda_node):
    import hou
    rep = {"errors": [], "warnings": [], "stats": {}}
    qa = hda_node.node("OUT_QA")
    if qa is None:
        rep["errors"].append("no OUT_QA node: QA module missing")
        return rep
    try:
        qa.cook(force=True)
    except Exception:
        pass
    geo = qa.geometry()
    if geo is None:                              # the QA branch itself failed to cook: say where
        bad = [(n.name(), " | ".join(n.errors())[:300]) for n in hda_node.children() if n.errors()]
        rep["errors"].append("OUT_QA did not cook: %s" % bad[:4])
        return rep

    def count(name):
        return int(geo.attribValue(name)) if geo.findGlobalAttrib(name) else 0

    for table, bucket in ((ERRORS, rep["errors"]), (WARNINGS, rep["warnings"])):
        for key, msg in table.items():
            c = count(key)
            rep["stats"][key] = c
            if c:
                bucket.append("%s: %d - %s (group %s on OUT_QA)" % (key, c, msg, key))

    for key in INFO:
        rep["stats"][key] = count(key)
    for key in list(ERRORS):
        rep["stats"]["qa_hidden_" + key[3:]] = count("qa_hidden_" + key[3:])
    # metres of visible edge: bevelled / left hard / too thin to bevel; share of the bevelled length
    for key in ("qa_bevel_m", "qa_unbev_m", "qa_thin_m", "qa_coarse_m"):
        rep["stats"][key] = round(float(geo.attribValue(key)), 2) if geo.findGlobalAttrib(key) else 0.0
    tot = rep["stats"]["qa_bevel_m"] + rep["stats"]["qa_unbev_m"]
    rep["stats"]["bevel_share"] = round(rep["stats"]["qa_bevel_m"] / tot, 4) if tot > 0 else None

    for name in ("N", "uv"):
        if geo.findVertexAttrib(name) is None and geo.findPointAttrib(name) is None:
            rep["errors"].append("missing attribute %s" % name)

    spread = hda_node.parm("qa_texel_spread").eval() if hda_node.parm("qa_texel_spread") else 2.0
    if geo.findPrimAttrib("qa_texel") and geo.findPrimAttrib("mat_id"):
        by_mat = {}
        for t, m in zip(geo.primFloatAttribValues("qa_texel"), geo.primStringAttribValues("mat_id")):
            if t > 0:
                by_mat.setdefault(m, []).append(t)
        for m, v in by_mat.items():
            v.sort()
            lo, hi = v[len(v) // 20], v[-1 - len(v) // 20]          # 5th / 95th percentile
            rep["stats"]["texel_" + m] = [round(lo, 4), round(hi, 4)]
            if lo > 0 and hi / lo > spread:
                rep["warnings"].append("texel density spread %.1fx in mat_id %s" % (hi / lo, m))

    rep["stats"]["faces_unpacked"] = len(geo.prims())
    if geo.findPrimAttrib("qa_nv"):
        rep["stats"]["tris_unpacked"] = int(sum(n - 2 for n in geo.primIntAttribValues("qa_nv")))
    out = hda_node.node("OUT")
    if out is not None:
        rep["stats"]["packed_instances"] = sum(1 for p in out.geometry().prims()
                                               if isinstance(p, hou.PackedPrim))
    return rep
