"""Topology check for any SOP geometry: the rules of skills/design-hda-building/references/topology-rules.md that
the generator's mesh QA (meshqa.py) does not count.

    rep = topoqa.check(sop_node)            # hou.SopNode; its output 0 is read, nothing in its network changes

A temporary network /obj/_topoqa (Object Merge -> Unpack -> wrangles of vex_topo/*.vfl, and a Divide branch for
the triangle tests) is built, cooked and removed again. Thresholds: tools/topo_qa.json. If the mesh has the
generator's attributes they are used: i@seen (offences on unseen faces are counted apart as <name>_hidden),
group bevel_faces, s@part (per-part listing). Without them every face counts as seen and bevel strips are found
by their width.

Counters (faces unless noted; all listed, none judged by a gate yet):
  rule 1.1  topo_curved_ngon, topo_curved_tri      n-gon / triangle on a curved surface
  rule 1.2  topo_sliver, topo_long_tri, topo_tri_zero   after triangulation
  rule 2.1  topo_density, topo_stretch             uneven / stretched faces on a curved surface
  rule 3    topo_pole_curved, topo_pole6           points with 6+ edges (on a curved surface / anywhere)
  rule 4.2  topo_bevel_taper                       bevel strip with ends of different width
  rule 4.5  topo_bevel_pinch                       the same, strongly, on a concave corner (proxy)
  rule 5.6  topo_inline, topo_redundant            points in the middle of a straight hard edge
"""
import collections
import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))
VEX_DIR = os.path.join(HERE, "vex_topo")
LIMITS_FILE = os.path.join(os.path.dirname(HERE), "topo_qa.json")

FACE_COUNTERS = ("topo_curved_ngon", "topo_curved_tri", "topo_density", "topo_stretch", "topo_bevel_taper",
                 "topo_bevel_pinch")
POINT_COUNTERS = ("topo_pole_curved", "topo_pole6", "topo_inline", "topo_redundant")
TRI_COUNTERS = ("topo_sliver", "topo_long_tri", "topo_tri_zero")
TOTALS = ("topo_faces", "topo_curved_faces", "topo_bevel_faces")
RULE = {"topo_curved_ngon": "1.1", "topo_curved_tri": "1.1", "topo_sliver": "1.2", "topo_long_tri": "1.2",
        "topo_tri_zero": "1.2", "topo_density": "2.1", "topo_stretch": "2.1", "topo_pole_curved": "3",
        "topo_pole6": "3", "topo_bevel_taper": "4.2", "topo_bevel_pinch": "4.5", "topo_inline": "5.6",
        "topo_redundant": "5.6"}


def limits():
    with open(LIMITS_FILE, "r", encoding="utf-8") as f:
        return {k: v for k, v in json.load(f).items() if not k.startswith("_")}


def _vex(name):
    with open(os.path.join(VEX_DIR, name), "r", encoding="utf-8") as f:
        return f.read()


def _wrangle(geo, name, snippet, run_over, src):
    n = geo.createNode("attribwrangle", name)
    n.parm("class").set({"detail": 0, "primitives": 1, "points": 2}[run_over])
    n.parm("snippet").set(snippet)
    n.setInput(0, src)
    return n


def build(sop_node, lim=None, name="_topoqa"):
    """Build the check network for `sop_node`. Returns (geo, faces_out, tris_out)."""
    import hou
    lim = dict(limits(), **(lim or {}))
    obj = hou.node("/obj")
    old = obj.node(name)
    if old:
        old.destroy()
    geo = obj.createNode("geo", name)
    geo.setDisplayFlag(False)
    ctrl = geo.createNode("null", "CTRL")
    ptg = ctrl.parmTemplateGroup()
    for k, v in lim.items():
        if isinstance(v, str):
            ptg.append(hou.StringParmTemplate(k, k, 1, default_value=(v,)))
        elif isinstance(v, int) and not isinstance(v, bool):
            ptg.append(hou.IntParmTemplate(k, k, 1, default_value=(v,)))
        else:
            ptg.append(hou.FloatParmTemplate(k, k, 1, default_value=(float(v),)))
    ctrl.setParmTemplateGroup(ptg)
    src = geo.createNode("object_merge", "IN")
    src.parm("objpath1").set(sop_node.path())
    src.parm("xformtype").set(0)                          # geometry as it is, no object transform
    up = geo.createNode("unpack", "unpack")               # instanced tiles become faces; plain meshes pass
    up.setInput(0, src)
    names = FACE_COUNTERS + POINT_COUNTERS + TRI_COUNTERS + TOTALS + ("topo_tris",)
    init = _wrangle(geo, "init", "// every counter exists, also when nothing is found\n" + "".join(
        'setdetailattrib(0, "%s", 0, "set");\nsetdetailattrib(0, "%s_hidden", 0, "set");\n' % (n, n) for n in names),
        "detail", up)
    face = _wrangle(geo, "face", _vex("face.vfl"), "primitives", init)
    curved = _wrangle(geo, "curved", _vex("curved.vfl"), "primitives", face)
    curved = _wrangle(geo, "curved_grow", _vex("curved_grow.vfl"), "primitives", curved)
    rules = _wrangle(geo, "rules", _vex("rules.vfl"), "primitives", curved)
    points = _wrangle(geo, "points", _vex("points.vfl"), "points", rules)
    out_f = geo.createNode("null", "OUT_FACES")
    out_f.setInput(0, points)
    div = geo.createNode("divide", "triangulate")         # Divide defaults, as the exporters before the master did
    div.parm("convex").set(1)
    div.parm("numsides").set(3)
    div.parm("avoidsmallangles").set(1 if lim.get("avoid_small_angles", 1) else 0)
    div.setInput(0, curved)
    tris = _wrangle(geo, "tris", _vex("tris.vfl"), "primitives", div)
    out_t = geo.createNode("null", "OUT_TRIS")
    out_t.setInput(0, tris)
    geo.layoutChildren()
    return geo, out_f, out_t, lim


def _by_part(g, group, top=8):
    grp = g.findPrimGroup(group)
    if grp is None or g.findPrimAttrib("part") is None:
        return {}
    c = collections.Counter(p.attribValue("part") or "(none)" for p in grp.prims())
    return dict(c.most_common(top))


def check(sop_node, lim=None, keep=False):
    """Returns {"stats": {counter: n, counter_hidden: n, totals}, "by_part": {counter: {part: n}}, "limits",
    "errors": [node errors]}. keep=True leaves /obj/_topoqa in the scene (display OUT_FACES / OUT_TRIS and
    look at the groups)."""
    geo, out_f, out_t, lim = build(sop_node, lim)
    rep = {"stats": {}, "by_part": {}, "limits": lim, "errors": [], "node": sop_node.path()}
    try:
        gf, gt = out_f.geometry(), out_t.geometry()
        for n in geo.children():
            if n.errors():
                rep["errors"].append("%s: %s" % (n.name(), " | ".join(n.errors())[:300]))
        if gf is None or gt is None:
            return rep

        def count(g, name):
            return int(g.attribValue(name)) if g.findGlobalAttrib(name) else 0

        for names, g in ((FACE_COUNTERS + POINT_COUNTERS + TOTALS, gf), (TRI_COUNTERS + ("topo_tris",), gt)):
            for name in names:
                rep["stats"][name] = count(g, name)
                hid = count(g, name + "_hidden")
                if hid:
                    rep["stats"][name + "_hidden"] = hid
        for name in FACE_COUNTERS:
            rep["by_part"][name] = _by_part(gf, name)
        for name in POINT_COUNTERS:
            rep["by_part"][name] = _by_part(gf, name + "_at")
        for name in TRI_COUNTERS:
            rep["by_part"][name] = _by_part(gt, name)
        rep["by_part"] = {k: v for k, v in rep["by_part"].items() if v}
        rep["stats"]["points"] = len(gf.points())
        rep["has_seen"] = gf.findPrimAttrib("seen") is not None
        rep["has_bevel_group"] = gf.findPrimGroup(lim["bevel_group"]) is not None
    finally:
        if not keep:
            geo.destroy()
    return rep


def line(label, rep):
    """One table row for the console."""
    s = rep["stats"]
    return ("%-22s faces %6d (curved %5d, bevel %6d)  tris %6d | curved n-gon %4d tri %4d | sliver %4d long %5d "
            "zero %4d | density %4d stretch %4d | pole curved %3d any %4d | bevel taper %4d pinch %3d | "
            "inline %4d redundant %3d" % (
                label, s.get("topo_faces", 0), s.get("topo_curved_faces", 0), s.get("topo_bevel_faces", 0),
                s.get("topo_tris", 0), s.get("topo_curved_ngon", 0), s.get("topo_curved_tri", 0),
                s.get("topo_sliver", 0), s.get("topo_long_tri", 0), s.get("topo_tri_zero", 0),
                s.get("topo_density", 0), s.get("topo_stretch", 0), s.get("topo_pole_curved", 0),
                s.get("topo_pole6", 0), s.get("topo_bevel_taper", 0), s.get("topo_bevel_pinch", 0),
                s.get("topo_inline", 0), s.get("topo_redundant", 0)))
