"""QA gate of the Houdini side (standard, 10.1), run with hython:

    hython tools/houdini/qa_presets.py [building_id ...]

Installs the expanded HDAs of houdini/otls, cooks every preset of data/presets through its archetype in both export
modes and writes houdini/tests/qa_<building_id>.json. Fails (exit 1) when
  - a node reports an error or a warning,
  - the body has an open or a non-manifold edge, a face without area, without material or without UV area, or a solid
    whose faces look inwards (Unreal does not draw those; Houdini's viewport does),
  - a bay of the plan got no pocket, a socket no kit, a kit does not fit, an eid is used twice,
  - a kit mesh that is placed has no entry in kit/export/kit_validate.json,
  - per mat_id the metres per UV unit at the 95th percentile are more than standards.qa.texel_density_p5_p95_ratio_max
    times those at the 5th,
  - another seed moves a piece,
  - the bounding box moved more than standards.qa.regress_bbox_change_max against houdini/tests/baseline.json (written
    on the first run; delete an entry to accept a new shape).
Listed, not judged: the size of the body against the master hip's game mesh of the same building
(<repo>/TDGAssets/SourceAssets/HBuildGame/<building_id>/game.json), what the plan left out (notes), and what the
archetype does not build of the old building (the preset's source.not_migrated).
Also saves the working scene houdini/hip/med_house_samples.hip: one archetype node per preset (not a source).
"""
import json
import math
import os
import sys

import hou

sys.path.insert(0, os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")))
import ktpaths  # noqa: E402
ROOT, REPO = ktpaths.ASSETS, ktpaths.REPO
OTLS, DATA, TESTS = ktpaths.OTLS, ktpaths.DATA, ktpaths.TESTS
KIT_ZERO = ("qa_no_kit", "qa_misfit", "qa_duplicate_eid", "qa_suppress_unmatched")


def qa_of(node):
    g = node.node("OUT_QA").geometry()
    return {a.name(): (list(g.attribValue(a)) if isinstance(g.attribValue(a), tuple) else g.attribValue(a))
            for a in g.globalAttribs() if a.name().startswith("qa_")}


def messages(node):
    out = []
    for n in [node] + list(node.allSubChildren()):
        if n.parent().type().name() == "attribdelete":      # the inside of an Attribute Delete says "no match" for every name that is not there
            continue
        try:
            texts = list(n.errors()) + list(n.warnings())
        except hou.Error:
            continue
        out += ["%s: %s" % (n.path(), t.strip()[:300]) for t in texts if not t.startswith("Invalid source")]
    return out


def mesh_numbers(body):
    """Edges, areas, materials and UVs of the body. Every solid of the body is closed on its own: an edge has two faces."""
    edges, zero_area, no_mat, per, volume = {}, 0, 0, {}, {}
    for prim in body.prims():
        vs = prim.vertices()
        pts = [v.point().number() for v in vs]
        for i in range(len(pts)):
            key = (pts[i], pts[(i + 1) % len(pts)]) if pts[i] < pts[(i + 1) % len(pts)] else (pts[(i + 1) % len(pts)], pts[i])
            edges[key] = edges.get(key, 0) + 1
        P = [hou.Vector3(v.point().position()) for v in vs]
        UV = [v.attribValue("uv") for v in vs]
        a3 = a2 = 0.0
        eid = prim.attribValue("eid")                          # one solid per eid; a roof volume is the first part of its faces' eids
        solid = "roof:" + eid.split("/")[0] if prim.attribValue("part") in ("slope", "soffit", "roof_edge") else eid
        for i in range(1, len(vs) - 1):
            volume[solid] = volume.get(solid, 0.0) + P[0].dot(P[i].cross(P[i + 1])) / 6.0
            a3 += 0.5 * (P[i] - P[0]).cross(P[i + 1] - P[0]).length()
            a2 += 0.5 * abs((UV[i][0] - UV[0][0]) * (UV[i + 1][1] - UV[0][1]) - (UV[i + 1][0] - UV[0][0]) * (UV[i][1] - UV[0][1]))
        if a3 <= 1e-9:
            zero_area += 1
            continue
        mat_id = prim.attribValue("mat_id")
        if not mat_id or not prim.attribValue("unreal_material"):
            no_mat += 1
        entry = per.setdefault(mat_id, {"faces": [], "zero_uv": 0, "area": 0.0})
        entry["area"] += a3
        if a3 > 1e-6 and a2 <= 1e-12:
            entry["zero_uv"] += 1
        elif a3 > 1e-6:
            entry["faces"].append((math.sqrt(a3 / a2), a3))
    density = {}
    for mat_id, entry in per.items():
        faces = sorted(entry["faces"])
        total, run, p5, p95 = sum(a for _s, a in faces), 0.0, None, None
        for scale, area in faces:
            run += area
            if p5 is None and run >= 0.05 * total:
                p5 = scale
            if p95 is None and run >= 0.95 * total:
                p95 = scale
        density[mat_id] = {"area_m2": round(entry["area"], 2), "m_per_uv_p5": round(p5 or 0, 3), "m_per_uv_p95": round(p95 or 0, 3),
                           "ratio": round((p95 or 0) / p5, 3) if p5 else None, "zero_uv": entry["zero_uv"]}
    # Houdini's faces are wound clockwise seen from outside: a closed solid that looks outwards has a NEGATIVE volume in this sum
    return {"open_edges": sum(1 for c in edges.values() if c == 1), "nonmanifold_edges": sum(1 for c in edges.values() if c > 2), "zero_area": zero_area,
            "no_material": no_mat, "inside_out_solids": sum(1 for v in volume.values() if v > 1e-7)}, density


def state(geometry):
    return {p.attribValue("eid"): (p.attribValue("kit_id"), p.attribValue("variant"), tuple(round(v, 4) for v in p.position()))
            for p in geometry.points()}


def main():
    hou.hipFile.clear(suppress_save_prompt=True)        # first: clearing the scene also forgets installed libraries
    for library in sorted(os.listdir(OTLS)):
        if library.endswith(".hda"):
            hou.hda.installFile(OTLS + "/" + library)
    with open(DATA + "/standards/standards.json", encoding="utf-8") as f:
        qa_limits = json.load(f)["qa"]
    limit, ratio_limit = float(qa_limits["regress_bbox_change_max"]), float(qa_limits["texel_density_p5_p95_ratio_max"])
    kit_tris = {}
    validate = ROOT + "/kit/export/kit_validate.json"
    if os.path.exists(validate):
        for key, rep in json.load(open(validate, encoding="utf-8")).items():
            kit_tris[key] = rep.get("faces", {}).get("triangles", 0)
    baseline_file = TESTS + "/baseline.json"
    baseline = json.load(open(baseline_file, encoding="utf-8")) if os.path.exists(baseline_file) else {}
    wanted = sys.argv[1:]
    geo = hou.node("/obj").createNode("geo", "samples")
    failed = False
    for index, name in enumerate(sorted(os.listdir(DATA + "/presets"))):
        with open(DATA + "/presets/" + name, encoding="utf-8") as f:
            preset = json.load(f)
        bid = preset["building_id"]
        if wanted and bid not in wanted:
            continue
        node = geo.createNode(preset["archetype"], bid)
        node.setPosition(hou.Vector2(index * 4.0, 0))
        node.setParms({"preset_file": name, "allow_unapproved": 1, "export_mode": 1})
        report = {"building_id": bid, "archetype": preset["archetype"], "failures": [], "not_migrated": preset.get("source", {}).get("not_migrated", [])}
        try:
            body, inst = node.geometry(0), node.geometry(1)
            box = body.boundingBox()
            report["bbox_min"] = [round(v, 3) for v in box.minvec()]
            report["bbox_max"] = [round(v, 3) for v in box.maxvec()]
            report["size_m"] = [round(v, 3) for v in box.sizevec()]
            numbers, density = mesh_numbers(body)
            parts = {}
            for part in body.primStringAttribValues("part"):
                parts[part] = parts.get(part, 0) + 1
            report["body"] = {"primitives": len(body.prims()), "triangles": sum(len(p.vertices()) - 2 for p in body.prims()), "parts": parts,
                              "prim_attribs": sorted(a.name() for a in body.primAttribs()), "vertex_attribs": sorted(a.name() for a in body.vertexAttribs()),
                              "point_attribs": sorted(a.name() for a in body.pointAttribs()),
                              "detail": {a.name(): body.attribValue(a) for a in body.globalAttribs()},
                              "materials": sorted(set(body.primStringAttribValues("unreal_material")))}
            report["body"].update(numbers)
            report["failures"] += ["body %s = %d" % (k, v) for k, v in numbers.items() if v]
            report["texel_density"] = density
            for mat_id, d in density.items():
                if (d["ratio"] or 0) > ratio_limit or d["zero_uv"]:
                    report["failures"].append("UV of %s: p95 / p5 = %s (limit %.2f), %d faces without UV area" % (mat_id, d["ratio"], ratio_limit, d["zero_uv"]))
            per_kit, tris, unchecked = {}, 0, set()
            for p in inst.points():
                key = "%s/%02d" % (p.attribValue("kit_id"), p.attribValue("variant"))
                per_kit[p.attribValue("kit_id")] = per_kit.get(p.attribValue("kit_id"), 0) + 1
                tris += kit_tris.get(key, 0)
                if not kit_tris.get(key):
                    unchecked.add(key)
            if unchecked:                                      # a kit mesh nobody validated: its triangles are not in the count
                report["failures"].append("no entry in kit/export/kit_validate.json for %s (run tools/maya/validate_kit.py)" % ", ".join(sorted(unchecked)))
            report["instances"] = {"points": len(inst.points()), "per_kit": per_kit, "triangles": tris, "point_attribs": sorted(a.name() for a in inst.pointAttribs()),
                                   "meshes": len(set(inst.pointStringAttribValues("unreal_instance"))),
                                   "detail": {a.name(): inst.attribValue(a) for a in inst.globalAttribs()}}
            report["walls"] = qa_of(node.node("walls"))
            report["kits"] = qa_of(node.node("kits"))
            if report["walls"].get("qa_no_pocket"):
                report["failures"].append("walls qa_no_pocket = %s" % report["walls"]["qa_no_pocket"])
            report["failures"] += ["kits %s = %s" % (n, report["kits"][n]) for n in KIT_ZERO if report["kits"].get(n)]
            eids = list(inst.pointStringAttribValues("eid"))
            if len(eids) != len(set(eids)):
                report["failures"].append("%d instance eids are used twice" % (len(eids) - len(set(eids))))
            if set(eids) & set(body.primStringAttribValues("eid")):
                report["failures"].append("an eid is used by a body face and a kit instance")
            # the plan: what it chose and what it left out
            bays = node.node("OUT_PLAN_BAYS").geometry()
            placed = {p.attribValue("eid"): p.attribValue("kit_id") for p in node.node("OUT_KIT_PLACE").geometry().points()}
            other_kit = [p.attribValue("eid") for p in bays.points() if placed.get(p.attribValue("eid")) != p.attribValue("plan_kit_id")]
            report["plan"] = {"bays_with_opening": len(bays.points()), "notes": [n for n in node.node("OUT_PLAN_STOREYS").geometry().attribValue("plan_notes").split(" | ") if n],
                              "kit_differs_from_pocket": other_kit}
            if other_kit:
                report["failures"].append("%d bays carry another kit than their pocket was made for" % len(other_kit))
            # the same sockets with another seed: positions never move, variants may
            before = {e: v for e, v in state(node.node("OUT_KIT_PLACE").geometry()).items()}
            fetch = geo.createNode("object_merge", "seed_test_sockets")      # the nodes inside the archetype are locked
            fetch.parm("objpath1").set(node.node("socket_attribs_only").path())
            fetch.parm("xformtype").set(0)
            again = geo.createNode(node.node("kits").type().name(), "seed_test")
            again.setInput(0, fetch)
            again.setParms({"allow_unapproved": 1, "building_id": bid, "seed": int(preset.get("seed", 0)) + 1, "export_mode": 1,
                            "kit_overrides": node.hm().kit_overrides(node), "suppress": node.hm().suppress(node)})
            other = state(again.geometry())
            again.destroy()
            fetch.destroy()
            report["other_seed"] = {"same_sockets": sorted(other) == sorted(before),
                                    "moved": sum(1 for e in before if e in other and other[e][2] != before[e][2]),
                                    "variant_changed": sum(1 for e in before if e in other and other[e][1] != before[e][1])}
            if not report["other_seed"]["same_sockets"] or report["other_seed"]["moved"]:
                report["failures"].append("another seed moved pieces")
            # against the master hip's game mesh (listed)
            game = "%s/TDGAssets/SourceAssets/HBuildGame/%s/game.json" % (REPO, bid)
            if os.path.exists(game):
                g = json.load(open(game, encoding="utf-8"))
                report["master_hip"] = {"size_m": g.get("size_m"), "triangles": g.get("triangles"),
                                        "size_difference_m": [round(a - b, 2) for a, b in zip(report["size_m"], g.get("size_m", report["size_m"]))]}
            # preview mode cooks too
            node.parm("export_mode").set(0)
            report["preview"] = {"body_has_Cd": node.geometry(0).findPrimAttrib("Cd") is not None, "kit_primitives": len(node.geometry(1).prims())}
            node.parm("kits").set(0)
            report["kits_bypassed"] = {"instances": len(node.geometry(1).points()), "body_primitives": len(node.geometry(0).prims())}
            node.parm("kits").set(1)
            report["messages_preview"] = [m for m in messages(node) if "all_instances" not in m]
            node.parm("export_mode").set(1)
            node.geometry(0)
        except hou.Error as error:
            report["failures"].append("cook failed: %s" % str(error)[:300])
        report["messages"] = messages(node)
        report["failures"] += ["message: " + m for m in report["messages"] + report.get("messages_preview", [])]
        if "bbox_min" in report:
            now = report["bbox_min"] + report["bbox_max"]
            if bid in baseline:
                size = max(report["bbox_max"][i] - report["bbox_min"][i] for i in range(3))
                change = max(abs(a - b) for a, b in zip(now, baseline[bid])) / max(size, 1e-6)
                report["regress_bbox_change"] = round(change, 5)
                if change > limit:
                    report["failures"].append("bounding box moved by %.2f %% of the building (limit %.2f %%)" % (change * 100, limit * 100))
            else:
                baseline[bid] = now
                report["regress_bbox_change"] = "baseline written"
        report["status"] = "fail" if report["failures"] else "pass"
        failed = failed or bool(report["failures"])
        with open("%s/qa_%s.json" % (TESTS, bid), "w", encoding="utf-8", newline="\n") as f:
            json.dump(report, f, indent=1)
        print("%-24s %s  body %s tris, %s instances (%s tris) of %s meshes, size %s, master %s%s" % (
            bid, report["status"].upper(), report.get("body", {}).get("triangles"), report.get("instances", {}).get("points"),
            report.get("instances", {}).get("triangles"), report.get("instances", {}).get("meshes"), report.get("size_m"),
            report.get("master_hip", {}).get("size_m"), "".join("\n    FAIL " + x for x in report["failures"][:8])), flush=True)
    with open(baseline_file, "w", encoding="utf-8", newline="\n") as f:
        json.dump(baseline, f, indent=1)
    if not wanted:
        os.makedirs(ktpaths.HIP, exist_ok=True)
        hou.hipFile.save(ktpaths.HIP + "/med_house_samples.hip")
    return 1 if failed else 0


sys.exit(main())
