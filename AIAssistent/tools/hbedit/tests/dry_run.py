"""Dry-run hbuild against tests/mock_hou.py (no Houdini needed): structure of the bootstrap generator and
the logic of the 0.2 tooling - inspect, snapshot, every edit op, rollback, refusals, backups, changelog,
expanded libraries, version copies, asset on an existing hip, vex-sync planning.

  python scripts/tests/dry_run.py [out_dir]

Prints one JSON summary; exit code 1 if any check failed. Nothing cooks: wrangle code and geometry are
not checked here (that needs hython: hb.py selftest).
"""
import hashlib
import json
import os
import shutil
import sys
import traceback

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.dirname(HERE))
os.environ["HB_NO_GUI_CHECK"] = "1"
import mock_hou                                   # noqa: E402
sys.modules["hou"] = mock_hou

import hb                                         # noqa: E402
from hbuild.generators import building           # noqa: E402
from hbuild import netdump, validate, presets as PR, scene, netinspect, snapshot, session, ops as O  # noqa: E402
from hbuild import config as C, vexsync, library as L   # noqa: E402

out_dir = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "_dry_run"))
shutil.rmtree(out_dir, ignore_errors=True)
os.makedirs(out_dir)
RESULTS = {}


def check(name):
    def deco(fn):
        try:
            r = fn()
            RESULTS[name] = {"ok": True, **(r or {})}
        except Exception as e:
            RESULTS[name] = {"ok": False, "error": "%s: %s" % (type(e).__name__, e),
                             "trace": traceback.format_exc().splitlines()[-4:]}
        return fn
    return deco


def md5(path):
    h = hashlib.md5()
    if os.path.isdir(path):
        for r, _d, fs in sorted(os.walk(path)):
            for f in sorted(fs):
                h.update(open(os.path.join(r, f), "rb").read())
    else:
        h.update(open(path, "rb").read())
    return h.hexdigest()


def cfg_for(tag):
    root = os.path.join(out_dir, tag)
    os.makedirs(root, exist_ok=True)
    return C.load(root, overrides={"backup_dir": "bk/hda", "hip_backup_dir": "bk/hip", "snapshots_dir": "notes/snap",
                                   "changelog_dir": "notes/changelog", "edits_dir": "edits"})


example = os.path.join(HERE, "..", "..", "assets", "presets", "example_townhouse.json")
preset = PR.load_file(example)
LIB = os.path.join(out_dir, "hda", "gen.hda")
STATE = {}


@check("bootstrap_generator")
def _():
    assert not PR.validate(preset, building.PARMS), PR.validate(preset, building.PARMS)
    node = building.build(LIB, presets={"example": preset})
    net = netdump.dump(node)
    json.dump(net, open(os.path.join(out_dir, "network.json"), "w"), indent=1)
    rep = validate.check(node)
    assert not rep["errors"], rep["errors"][:5]
    assert os.path.exists(LIB)
    STATE["gen"] = node
    codes = [n for n in node.children() if n.parm("snippet") is not None and "hbuild helpers v" in str(n.parm("snippet").eval())]
    assert codes, "no wrangle carries the helpers markers"
    return {"nodes": len(net["nodes"]), "boxes": len(net["boxes"]), "warnings": len(rep["warnings"]),
            "wrangles_with_helper_markers": len(codes)}


@check("inspect")
def _():
    data = netinspect.inspect(STATE["gen"])
    roof = next(n for n in data["nodes"] if n["path"] == "roof_geo")
    assert "snippet" in roof["code"] and "roof_pitch" in roof["code"]["snippet"]
    assert data["hda"]["type"] == building.TYPE_NAME
    names = [t["name"] for t in data["hda"]["interface"]]
    assert "roof_pitch" in names and "PythonModule" in data["hda"]["sections"]
    assert "Contents.gz" not in data["hda"]["sections"]
    assert [n["path"] for n in data["nodes"]][0] == "."
    assert all(b["comment"] for b in data["boxes"]) and data["stickies"]
    return {"nodes": len(data["nodes"]), "interface": len(names), "sections": sorted(data["hda"]["sections"])}


@check("snapshot_stable_sorted")
def _():
    a, b = snapshot.take(STATE["gen"]), snapshot.take(STATE["gen"])
    assert a == b
    heads = [ln[3:] for ln in a.splitlines() if ln.startswith("== node ")]
    assert heads[0] == "node ." and heads[1:] == sorted(heads[1:]), heads[:5]
    assert "-- section PythonModule" in a and "code snippet:" in a
    return {"lines": a.count("\n")}


# --- each op on the HDA (one edit per op, so every op is checked on its own)
EACH = [
    ("set_parm", {"op": "set_parm", "node": "roof_geo", "parm": "class", "value": 1}, "node roof_geo"),
    ("set_expr", {"op": "set_expr", "node": "roof_geo", "parm": "class", "expr": "ch(\"../roof_type\")"}, "node roof_geo"),
    ("set_snippet", {"op": "set_snippet", "node": "OUT_ROOF", "parm": "snippet", "code": "// x\n"}, "node OUT_ROOF"),
    ("replace_text", {"op": "replace_text", "node": "roof_geo", "find": "float ov    = ch(\"../roof_overhang\");",
                      "replace": "float ov    = ch(\"../roof_overhang\");   // edited"}, "node roof_geo"),
    ("replace_block", {"op": "replace_block", "node": "trims_geo", "begin": vexsync.BEGIN_RX, "begin_regex": True,
                       "end": vexsync.END, "text": vexsync.wrap("// new helpers\n", "test")}, "node trims_geo"),
    ("create_node", {"op": "create_node", "type": "polybevel::3.0", "name": "roof_bevel", "after": "roof_geo",
                     "box": "ROOF", "exprs": {"offset": "ch(\"../roof_overhang\")"}}, "node roof_bevel"),
    ("connect", {"op": "connect", "from": "OUT_CORE", "to": "OUT_ROOF", "input": 0}, "node OUT_ROOF"),
    ("disconnect", {"op": "disconnect", "to": "OUT_ROOF", "input": 0}, "node OUT_ROOF"),
    ("rename", {"op": "rename", "node": "OUT_ROOF", "name": "OUT_ROOF2"}, "node OUT_ROOF2"),
    ("move_node", {"op": "move_node", "node": "core_geo", "by": [1.0, 0.0]}, "node core_geo"),
    ("set_flag", {"op": "set_flag", "node": "core_geo", "flag": "bypass", "value": True}, "node core_geo"),
    ("set_color", {"op": "set_color", "node": "core_geo", "color": [1, 0, 0]}, "node core_geo"),
    ("set_comment", {"op": "set_comment", "box": "ROOF", "text": "ROOF - edited"}, "box ./nb_roof"),
    ("set_sticky_text", {"op": "set_sticky_text", "sticky": "readme", "text": "new readme"}, "sticky ./readme"),
    ("create_box", {"op": "create_box", "name": "nb_extra", "comment": "EXTRA - test", "nodes": ["core_geo"]},
     "box ./nb_extra"),
    ("add_to_box", {"op": "add_to_box", "box": "EXTRA", "nodes": ["OUT_CORE"]}, "box ./nb_extra"),
    ("add_hda_parm", {"op": "add_hda_parm", "name": "bevel_w", "type": "float", "default": 0.025,
                      "folder": "GameReady"}, "hda " + building.TYPE_NAME),
    ("set_hda_parm", {"op": "set_hda_parm", "name": "roof_pitch", "default": 44}, "hda " + building.TYPE_NAME),
    ("set_section", {"op": "set_section", "section": "Help", "text": "new help\n"}, "hda " + building.TYPE_NAME),
    ("change_type", {"op": "change_type", "node": "core_geo", "type": "attribwrangle::2.0"}, "node core_geo"),
]


def run_hda(cfg, ops_list, **kw):
    return session.run_edit(cfg, {"asset": "gen", "reason": "dry run", "ops": ops_list}, hda=LIB, **kw)


for name, op, block in EACH:
    @check("op_" + name)
    def _(op=op, block=block, name=name):
        cfg = cfg_for("ops")
        before = md5(LIB)
        r = run_hda(cfg, [op])
        assert r["ok"] and r["saved"], r.get("error") or r.get("problems")
        assert block in r["changed_blocks"], (block, r["changed_blocks"])
        assert md5(LIB) != before, "library not rewritten"
        assert r["backup"] and os.path.exists(r["backup"]), "no backup"
        assert r.get("changelog_lines"), "no changelog line"
        return {"changed_blocks": r["changed_blocks"], "changelog": r["changelog_lines"][0][19:120]}


@check("remove_section_and_delete_need_allow_delete")
def _():
    cfg = cfg_for("del")
    before = md5(LIB)
    for op in ({"op": "delete_node", "node": "roof_bevel"}, {"op": "remove_section", "section": "Help"}):
        r = run_hda(cfg, [op])
        assert not r["ok"] and not r["saved"] and r.get("problems"), r
        assert md5(LIB) == before
    r = run_hda(cfg, [{"op": "delete_node", "node": "roof_bevel", "bridge": True}], allow_delete=True)
    assert r["ok"] and "node roof_bevel" in r["changed_blocks"], r
    return {"refused_then_allowed": True}


@check("rollback_on_failing_op")
def _():
    cfg = cfg_for("rollback")
    before = md5(LIB)
    bk_dir = cfg.path("backup_dir")
    nbk = len(os.listdir(bk_dir)) if os.path.isdir(bk_dir) else 0
    r = run_hda(cfg, [{"op": "set_hda_parm", "name": "roof_pitch", "default": 60},
                      {"op": "add_hda_parm", "name": "probe", "type": "float"},
                      {"op": "set_parm", "node": "no_such_node", "parm": "x", "value": 1}])
    assert not r["ok"] and r.get("rolled_back") and not r["saved"], r
    assert md5(LIB) == before, "library changed although an op failed"
    assert (len(os.listdir(bk_dir)) if os.path.isdir(bk_dir) else 0) == nbk, "a backup was written"
    assert not os.path.exists(cfg.path("changelog_dir", "gen.md")), "changelog written"
    return {"error": r["error"], "applied_before_failure": len(r["applied"])}


@check("cook_error_gate")
def _():
    cfg = cfg_for("cookgate")
    before = md5(LIB)
    r = run_hda(cfg, [{"op": "replace_text", "node": "roof_geo", "find": "float ov    =",
                       "replace": "float ov    = this_is_not_vex +"}])
    assert not r["ok"] and not r["saved"] and r["new_errors"], r
    assert md5(LIB) == before
    return {"new_errors": len(r["new_errors"])}


@check("unknown_op_and_fields_refused")
def _():
    p = O.check([{"op": "explode"}, {"op": "set_parm", "node": "x"}, {"op": "set_parm", "node": "a", "parm": "b",
                                                                       "value": 1, "colour": 2}])
    assert len(p) == 3, p
    return {"problems": p}


@check("dry_run_flag_saves_nothing")
def _():
    cfg = cfg_for("dry")
    before = md5(LIB)
    r = run_hda(cfg, [{"op": "set_hda_parm", "name": "roof_pitch", "default": 50}], dry_run=True)
    assert r["ok"] and not r["saved"] and r["diff"] and md5(LIB) == before, r
    return {"diff_lines": r["diff_lines"]}


@check("expanded_library_stays_a_folder")
def _():
    cfg = cfg_for("expanded")
    lib = os.path.join(out_dir, "otls", "gen.hda")
    os.makedirs(lib)
    for t, d in mock_hou._read_lib(mock_hou._norm(LIB)).items():   # same definitions, written as a folder
        d._lib = mock_hou._norm(lib)
        mock_hou._LIBS.setdefault(d._lib, {})[t] = d
    mock_hou._write_lib(mock_hou._norm(lib))
    before = md5(lib)
    r = session.run_edit(cfg, {"asset": "gen", "ops": [{"op": "set_hda_parm", "name": "roof_pitch", "help": "x"}]},
                         hda=lib)
    assert r["ok"] and r["expanded"] and os.path.isdir(lib) and md5(lib) != before, r
    assert os.path.isdir(r["backup"]), "backup of a folder library must be a folder"
    return {"backup": os.path.basename(r["backup"])}


@check("new_version_keep_and_replace")
def _():
    cfg = cfg_for("version")
    lib = os.path.join(out_dir, "hda", "ver.hda")
    shutil.copy2(LIB, lib)
    mock_hou._LIBS.pop(mock_hou._norm(lib), None)
    new = building.TYPE_NAME.replace("::1.0", "::1.1")
    r = session.run_edit(cfg, {"asset": "gen", "new_version": {"type": new},
                               "ops": [{"op": "set_hda_parm", "name": "roof_pitch", "default": 45}]}, hda=lib)
    assert r["ok"], r
    types_now = sorted(json.load(open(lib)))
    assert types_now == [building.TYPE_NAME, new], types_now
    r2 = session.run_edit(cfg, {"asset": "gen", "ops": [{"op": "set_hda_parm", "name": "roof_pitch", "default": 46}]},
                          hda=lib, type_name=new, new_version=building.TYPE_NAME.replace("::1.0", "::2.0"),
                          replace_old=True)
    assert r2["ok"], r2
    types_now = sorted(json.load(open(lib)))
    assert types_now == [building.TYPE_NAME, building.TYPE_NAME.replace("::1.0", "::2.0")], types_now
    return {"types": types_now}


@check("hip_edit_backup_snapshot_changelog")
def _():
    cfg = cfg_for("hip")
    mock_hou.hipFile.clear()
    mock_hou.hda.installFile(LIB)
    geo, inst, out = scene.instance(building.TYPE_NAME, "house")
    hip = os.path.join(cfg.root, "hip", "house.hip")
    mock_hou.hipFile.save(file_name=hip)
    r = session.run_edit(cfg, {"asset": "house", "reason": "roof too low",
                               "ops": [{"op": "set_parm", "node": ".", "parm": "roof_pitch", "value": 47.5}]},
                         hip=hip, node="/obj/house/generator", ignore_gui=True)
    assert r["ok"] and r["changed_blocks"] == ["node ."], r.get("error") or r.get("changed_blocks")
    assert os.path.exists(os.path.join(cfg.path("hip_backup_dir"), "house_v001.hip"))
    assert len(r["changelog_lines"]) == 1 and "generator.roof_pitch" in r["changelog_lines"][0]
    r = session.run_edit(cfg, {"ops": [{"op": "set_parm", "node": "roof_geo", "parm": "class", "value": 0}]},
                         hip=hip, node="/obj/house/generator", ignore_gui=True)
    assert not r["ok"] and "locked HDA" in r["error"], r
    return {"diff": r.get("diff")}


@check("hip_open_in_gui_is_refused")
def _():
    cfg = cfg_for("hip")
    hip = os.path.join(cfg.root, "hip", "house.hip")
    before = md5(hip)
    real = session.hip_open_in_gui
    session.hip_open_in_gui = lambda p: [{"pid": "1", "exe": "houdinifx.exe", "title": "house.hip - Houdini FX"}]
    try:
        r = session.run_edit(cfg, {"ops": [{"op": "set_parm", "node": ".", "parm": "roof_pitch", "value": 30}]},
                             hip=hip, node="/obj/house/generator")
    finally:
        session.hip_open_in_gui = real
    assert not r["ok"] and r.get("gui") and md5(hip) == before, r
    return {"error": r["error"][:60]}


@check("asset_on_existing_hip_keeps_user_nodes")
def _():
    cfg = cfg_for("hip")
    hip = os.path.join(cfg.root, "hip", "house.hip")
    mock_hou.node("/obj").createNode("cam", "user_cam")
    mock_hou.node("/obj/house").createNode("null", "user_marker")
    mock_hou.hipFile.save(file_name=hip)
    r = hb.run_asset(LIB, example, hip, os.path.join(cfg.root, "renders"), render=False, asset="house", cfg=cfg,
                     ignore_gui=True, apply_preset=True)
    assert r["ok"] and not r["created_instance"] and not r["lost_nodes"], r
    assert mock_hou.node("/obj/user_cam") and mock_hou.node("/obj/house/user_marker")
    assert r["backup"] and r["preset_applied"]
    return {"added": r["added_nodes"], "changelog_lines": len(r.get("changelog_lines") or [])}


@check("generator_refuses_existing_hda")
def _():
    before = md5(LIB)
    code = hb.main(["generator", "--hda", LIB])
    assert code == 2 and md5(LIB) == before
    return {"exit_code": code}


@check("vex_sync_plan")
def _():
    gen = STATE["gen"]
    body = "// helper v2\nfloat hb_twice(float x) { return 2.0 * x; }\n"
    ops_list = vexsync.plan_ops(gen, body, "2")
    assert ops_list and all(o["op"] == "replace_block" for o in ops_list)
    txt = gen.node("roof_geo").parm("snippet").eval()
    new, found = O.replace_block_text(txt, vexsync.BEGIN_RX, vexsync.END, vexsync.wrap(body, "2"), True)
    assert found and "hb_twice" in new and new.split(vexsync.END)[-1] == txt.split(vexsync.END)[-1]
    return {"wrangles": len(ops_list)}


@check("config_file_and_flags")
def _():
    root = os.path.join(out_dir, "cfgproj")
    os.makedirs(os.path.join(root, "hda"))
    json.dump({"snapshots_dir": "../notes/snap", "changelog_dir": "../notes/log"}, open(os.path.join(root, "hbuild.json"), "w"))
    c = C.load(None, os.path.join(root, "hda", "x.hda"))
    assert c.root == C.norm(root) and c.path("snapshots_dir").endswith("/notes/snap")
    absbk = os.path.join(out_dir, "elsewhere", "bk")
    c2 = C.load(root, overrides={"backup_dir": absbk})
    assert c2.path("backup_dir") == C.norm(absbk) and c2.path("edits_dir").endswith("/cfgproj/edits")
    return {"root": c.root}


ok = all(r["ok"] for r in RESULTS.values())
print(json.dumps({"ok": ok, "passed": sum(r["ok"] for r in RESULTS.values()), "total": len(RESULTS),
                  "failed": {k: v for k, v in RESULTS.items() if not v["ok"]},
                  "results": {k: {kk: vv for kk, vv in v.items() if kk != "ok"} for k, v in RESULTS.items()
                              if v["ok"]}}, indent=1, default=str))
sys.exit(0 if ok else 1)
