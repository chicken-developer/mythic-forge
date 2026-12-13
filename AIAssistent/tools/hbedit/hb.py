#!/usr/bin/env hython
"""hb.py - command line for the hbuild toolkit (hbuild 0.2). Run with Houdini's hython.

The HDA and hip files are the source of truth: read them, change them in place, never regenerate them.

Read (never write the file):
  hython hb.py env
  hython hb.py inspect  --hip hip/a.hip --node /obj/a/generator [--depth N] [--format json|text] [--out x.json]
  hython hb.py inspect  --hda hda/lib.hda [--type T] [--node sub/path] ...
  hython hb.py snapshot --hip hip/a.hip --node /obj/a/generator [--out snapshots/a/<stamp>.txt]
  hython hb.py validate --hip hip/a.hip --node /obj/a/generator
  hython hb.py netdump  --hip hip/a.hip --node /obj/a/generator --out renders/a/network.json
  hython hb.py docs                                   # parameter table of the bootstrap generator
  python hb.py diff snapshots/a/x_before.txt snapshots/a/x_after.txt
  python hb.py ops-schema                             # op names and fields of edit files

Change in place (backup, snapshot before / after, one changelog line per change):
  hython hb.py edit --hip hip/a.hip --node /obj/a/generator --ops edits/<stamp>_a.json [--dry-run]
  hython hb.py edit --hda hda/lib.hda [--type T] [--node sub] --ops edits/x.json [--allow-delete]
                    [--new-version ns::name::1.1 [--replace-old]]
  hython hb.py asset --hda hda/lib.hda --hip hip/a.hip --renders renders/a [--preset presets/a.json
                     [--apply-preset]]          # opens an existing hip, adds only what is missing
  hython hb.py render --hip hip/a.hip --node /obj/a --renders renders/a [--save]
  hython hb.py preset-pull --hip hip/a.hip --node /obj/a/generator --name a [--out presets/a.json]
  hython hb.py embed-presets --hda hda/lib.hda --presets-dir presets
  hython hb.py vex-sync --hda hda/lib.hda [--helpers file.vfl] [--dry-run]
  hython hb.py regress --hda hda/lib.hda --presets-dir presets   # on copies in renders/_regress/<stamp>/

Bootstrap only:
  hython hb.py generator --hda hda/bldg_building_generator.hda --presets-dir presets   # refuses an existing .hda
  hython hb.py selftest --project .                   # first run on a new machine (+ edit pipeline check)

Folders for backups / snapshots / ops / changelogs: <project>/hbuild.json or --backup-dir --hip-backup-dir
--snapshots-dir --edits-dir --changelog-dir --presets-dir (see hbuild/config.py).
Every command prints a JSON summary on the last line (easy for Claude to parse); exit code 1 = not ok,
2 = refused.
"""
import argparse
import glob
import json
import os
import shutil
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

from hbuild import VERSION                                          # noqa: E402
from hbuild import config as C                                      # noqa: E402
from hbuild import presets as PR, netdump, validate, snapshot      # noqa: E402

_abs = C.norm


def _summary(d, code=None):
    print(json.dumps(d, default=str))
    if code is None:
        code = 0 if d.get("ok") else (2 if d.get("refused") else 1)
    return code


def _generators():
    from hbuild.generators import building
    return {building.TYPE_NAME: building}


def _load_presets_dir(d):
    out = {}
    for f in sorted(glob.glob(os.path.join(d, "*.json"))):
        p = PR.load_file(f)
        out[p.get("name") or os.path.splitext(os.path.basename(f))[0]] = p
    return out


def _load_hip(path):
    import hou
    hou.hipFile.load(_abs(path), suppress_save_prompt=True, ignore_load_warnings=True)


# ------------------------------------------------------------------------------------------ read
def cmd_env(a):
    import hou
    return _summary({"ok": True, "hbuild": VERSION, "houdini": hou.applicationVersionString(),
                     "python": sys.version.split()[0], "hip": hou.hipFile.path(), "generators": list(_generators())})


def cmd_docs(a):
    from hbuild.parms import docs_markdown
    from hbuild.generators import building
    print(docs_markdown(building.PARMS))
    return 0


def _target(a):
    """(root node, label) for --hip/--node or --hda[/--type/--node]; read-only."""
    import hou
    from hbuild import session
    if getattr(a, "hda", None):
        lib = _abs(a.hda)
        hou.hda.installFile(lib, change_oplibraries_file=False, force_use_assets=True)
        defn = session.pick_definition(lib, getattr(a, "type", None))
        inst, _holder = session.make_instance(defn)
        root = inst if a.node in (None, "", ".") else inst.node(a.node)
        if root is None:
            raise SystemExit("no node %s inside %s" % (a.node, defn.nodeTypeName()))
        return root, defn.nodeTypeName()
    if not a.hip or not a.node:
        raise SystemExit("give --hip and --node, or --hda")
    _load_hip(a.hip)
    root = hou.node(a.node)
    if root is None:
        raise SystemExit("no node %s in %s" % (a.node, a.hip))
    return root, os.path.splitext(os.path.basename(a.hip))[0]


def cmd_inspect(a):
    from hbuild import netinspect
    root, label = _target(a)
    data = netinspect.inspect(root, a.depth, a.all_sections)
    text = snapshot.to_text(data) if a.format == "text" else json.dumps(data, indent=1, default=str)
    if a.out:
        os.makedirs(os.path.dirname(_abs(a.out)), exist_ok=True)
        with open(_abs(a.out), "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        errs, warns = netinspect.messages(data)
        return _summary({"ok": True, "out": _abs(a.out), "root": data["root"], "nodes": len(data["nodes"]),
                         "boxes": len(data["boxes"]), "stickies": len(data["stickies"]),
                         "errors": sorted(errs)[:20], "warnings": sorted(warns)[:20]})
    print(text)
    return 0


def cmd_snapshot(a):
    root, label = _target(a)
    cfg = C.from_args(a, a.hip or a.hda)
    text = snapshot.take(root, a.depth, a.all_sections)
    asset = a.asset or (label.split("::")[1] if "::" in label else label)
    out = _abs(a.out) if a.out else cfg.path("snapshots_dir", asset, time.strftime("%Y%m%d_%H%M%S") + ".txt")
    snapshot.write(out, text)
    return _summary({"ok": True, "out": out, "root": root.path(), "lines": text.count("\n")})


def cmd_validate(a):
    import hou
    _load_hip(a.hip)
    rep = validate.check(hou.node(a.node))
    return _summary({"ok": not rep["errors"], **rep})


def cmd_netdump(a):
    import hou
    _load_hip(a.hip)
    netdump.write(hou.node(a.node), _abs(a.out))
    return _summary({"ok": True, "out": _abs(a.out)})


def cmd_diff(a):
    with open(a.before, encoding="utf-8") as f:
        before = f.read()
    with open(a.after, encoding="utf-8") as f:
        after = f.read()
    d = snapshot.diff(before, after, a.before, a.after)
    print("\n".join(d))
    return _summary({"ok": True, "diff_lines": len(d), "changed_blocks": snapshot.changed_blocks(before, after)})


def cmd_ops_schema(a):
    from hbuild import ops
    print(ops.schema_text())
    return 0


# ------------------------------------------------------------------------------------------ edit
def cmd_edit(a):
    from hbuild import session
    cfg = C.from_args(a, a.hip or a.hda)
    doc = session.load_ops(a.ops)
    r = session.run_edit(cfg, doc, hip=a.hip, hda=a.hda, node=a.node, allow_delete=a.allow_delete,
                         dry_run=a.dry_run, type_name=a.type, new_version=a.new_version,
                         replace_old=True if a.replace_old else None, ignore_gui=a.ignore_gui,
                         allow_errors=a.allow_errors, ops_path=_abs(a.ops), asset=a.asset,
                         keep_temp=a.keep_temp, otls=[_abs(p) for p in a.otl or []])
    if r.get("problems") and any("refused" in p for p in r["problems"]):
        r["refused"] = True
    return _summary(r)


def _ops_from(a, ops_list, reason, asset):
    """Write a generated ops list into edits/ (it is part of the history) and return its path."""
    cfg = C.from_args(a, getattr(a, "hda", None) or getattr(a, "hip", None))
    folder = cfg.path("edits_dir")
    os.makedirs(folder, exist_ok=True)
    p = os.path.join(folder, "%s_%s.json" % (time.strftime("%Y%m%d_%H%M%S"), asset))
    with open(p, "w", encoding="utf-8", newline="\n") as f:
        json.dump({"asset": asset, "reason": reason, "ops": ops_list}, f, indent=1)
    return cfg, _abs(p)


def cmd_embed_presets(a):
    from hbuild import session
    pdir = C.from_args(a, a.hda).path("presets_dir")
    presets = _load_presets_dir(pdir)
    asset = a.asset or "presets"
    ops_list = [{"op": "set_section", "section": PR.SECTION, "text": json.dumps(presets, indent=2)}]
    cfg, p = _ops_from(a, ops_list, "embed presets from %s" % pdir, asset)
    r = session.run_edit(cfg, session.load_ops(p), hda=a.hda, type_name=a.type, ops_path=p,
                         asset=a.asset, dry_run=a.dry_run)
    r["presets"] = sorted(presets)
    return _summary(r)


def cmd_vex_sync(a):
    import hou
    from hbuild import session, vexsync
    cfg = C.from_args(a, a.hda)
    helpers = _abs(a.helpers) if a.helpers else vexsync.default_helpers(cfg)
    body = vexsync.helper_body(helpers)
    # plan on a read-only instance, then run the edit pipeline on a temp copy
    hou.hda.installFile(_abs(a.hda), change_oplibraries_file=False, force_use_assets=True)
    defn = session.pick_definition(_abs(a.hda), a.type)
    inst, holder = session.make_instance(defn)
    ops_list = vexsync.plan_ops(inst, body, a.version)
    (holder or inst).destroy()
    if not ops_list:
        return _summary({"ok": True, "note": "every helpers block is current", "helpers": helpers})
    asset = a.asset or session.asset_name(None, None, defn.nodeTypeName())
    cfg, p = _ops_from(a, ops_list, "vex-sync helpers from %s" % os.path.basename(helpers), asset)
    r = session.run_edit(cfg, session.load_ops(p), hda=a.hda, type_name=a.type, ops_path=p, asset=a.asset,
                         dry_run=a.dry_run)
    r["wrangles"] = [o["node"] for o in ops_list]
    return _summary(r)


def cmd_preset_pull(a):
    import hou
    from hbuild import netinspect
    cfg = C.from_args(a, a.hip)
    _load_hip(a.hip)
    node = hou.node(a.node)
    if node is None:
        return _summary({"ok": False, "error": "no node %s" % a.node})
    keys = PR.pull_keys(node)
    if a.non_default:
        nd = netinspect.node_parms(node)
        keys = [k for k in keys if k in nd or any(n.startswith(k) for n in nd)]
    values = PR.read_values(node, keys)
    out = _abs(a.out) if a.out else cfg.path("presets_dir", a.name + ".json")
    old = PR.load_file(out) if os.path.exists(out) else {}
    preset = {"name": a.name, "generator": node.type().name()}
    for k in ("concept", "notes"):
        if k in old:
            preset[k] = old[k]
    preset["parms"] = values
    changed = ({k: [old.get("parms", {}).get(k), v] for k, v in values.items() if old.get("parms", {}).get(k) != v}
               if old else "new file")
    dropped = sorted(set(old.get("parms", {})) - set(values))
    os.makedirs(os.path.dirname(out), exist_ok=True)
    PR.save_file(out, preset)
    return _summary({"ok": True, "out": out, "parms": len(values), "changed": changed, "dropped": dropped,
                     "note": "values read from %s; the file is the record of the hand-tuned node" % a.node})


# ------------------------------------------------------------------------------------------ asset / render
def _obj_out_nodes():
    import hou
    names = set()
    for root in ("/obj", "/out"):
        r = hou.node(root)
        if r is not None:
            names.update(n.path() for n in r.children())
    return names


def _framing_node(node):
    """Node whose geometry frames the cameras: the SOP itself, or the display node of an object."""
    try:
        if node.type().category().name() == "Sop":
            return node
    except Exception:
        pass
    try:
        d = node.displayNode()
        if d is not None:
            return d
    except Exception:
        pass
    return node


def run_asset(hda, preset_path, hip, renders, render=True, res=(1280, 960), node_path=None,
              apply_preset=False, cfg=None, scratch=False, asset=None, reframe=False, ignore_gui=False):
    """Open the hip if it exists (else create it), make sure the instance, cameras and views ROP exist,
    optionally apply the preset, save (with backup), validate, render once. Never deletes nodes."""
    import hou
    from hbuild import scene, session, netinspect, library as L
    from hbuild.guard import hip_open_in_gui
    cfg = cfg or C.load(None, hip)
    hip, renders = _abs(hip), _abs(renders)
    exists = os.path.exists(hip)
    preset = PR.load_file(preset_path) if preset_path else None
    name = asset or (preset.get("name") if preset else None) or os.path.splitext(os.path.basename(preset_path or hip))[0]
    res_sum = {"ok": False, "asset": name, "hip": hip, "existing_hip": exists}
    if not exists and preset is None:
        res_sum["error"] = "no hip at %s: give --preset to create it" % hip
        return res_sum
    if exists:
        if not ignore_gui and not scratch:
            hits = hip_open_in_gui(hip)
            if hits:
                res_sum.update(error="the hip looks open in a Houdini GUI: ask the user to save and close it",
                               gui=hits, refused=True)
                return res_sum
        _load_hip(hip)
    else:
        hou.hipFile.clear(suppress_save_prompt=True)
    hou.hda.installFile(_abs(hda), change_oplibraries_file=False, force_use_assets=True)
    gen_type = (preset or {}).get("generator") or session.pick_definition(_abs(hda)).nodeTypeName()
    nodes_before = _obj_out_nodes()
    node = hou.node(node_path or "/obj/%s/generator" % name)
    if node is None and node_path:
        res_sum["error"] = "no node %s in %s" % (node_path, hip)
        return res_sum
    created = node is None
    before_text = snapshot.take(node) if not created else ""
    before_parms = netinspect.node_parms(node) if not created else {}
    if created:
        geo, node, out = scene.instance(gen_type, name)
    out = _framing_node(node.parent()) if not created else out
    issues, missing, drift = [], [], {}
    gens = _generators()
    if preset:
        issues = PR.validate(preset, PR.specs_from_node(node))
        if gen_type in gens:
            drift = PR.interface_drift(gens[gen_type].PARMS, node)
    applied = bool(preset) and (created or apply_preset)
    if applied:
        missing = PR.apply_values(node, preset.get("parms", {}))
    out.cook(force=True)
    os.makedirs(renders, exist_ok=True)
    cams = scene.cameras(out, name, res=res, reframe=reframe)
    rop = scene.views_rop(name, cams, renders)
    added = sorted(_obj_out_nodes() - nodes_before)
    backup = None
    if exists and not scratch:
        backup = session.save_hip(hip, cfg)
    else:
        os.makedirs(os.path.dirname(hip), exist_ok=True)
        hou.hipFile.save(file_name=hip, save_to_recent_files=False)
    rec = {}
    if exists and not scratch:
        after_parms = netinspect.node_parms(node)
        now = PR.read_values(node, sorted(set(before_parms) | set(after_parms)))
        records = [{"target": "%s.%s" % (node.name(), k),
                    "old": (before_parms.get(k) or {}).get("value", "default"),
                    "new": (after_parms.get(k) or {}).get("value", "%s (default)" % now.get(k)),
                    "note": "preset %s applied" % name}
                   for k in sorted(set(before_parms) | set(after_parms)) if before_parms.get(k) != after_parms.get(k)]
        records += [{"target": p, "old": None, "new": "added", "note": "verification camera / ROP"} for p in added]
        rec = session.record(cfg, name, before_text, snapshot.take(node), records,
                             "hb.py asset" + (" --apply-preset" if applied else ""), None)
    rep = validate.check(node)
    netdump.write(node, os.path.join(renders, "network.json"))
    with open(os.path.join(renders, "validate.json"), "w") as f:
        json.dump(rep, f, indent=1)
    rendered = []
    if render and not rep["errors"]:
        t0 = time.time()
        scene.render(rop)
        rendered = scene.rendered_files(renders)
        rep["info"]["render_seconds"] = round(time.time() - t0, 1)
    preserved = sorted(nodes_before & _obj_out_nodes())
    res_sum.update({"ok": not rep["errors"], "renders": rendered, "created_instance": created,
                    "preset_applied": applied, "backup": backup, "added_nodes": added,
                    "preserved_nodes": len(preserved), "lost_nodes": sorted(nodes_before - _obj_out_nodes()),
                    "network_json": _abs(os.path.join(renders, "network.json")),
                    "preset_issues": issues, "missing_parms": missing, "interface_drift": drift,
                    "errors": rep["errors"][:20], "warnings": rep["warnings"][:20], "info": rep["info"]})
    res_sum.update(rec)
    return res_sum


def cmd_asset(a):
    cfg = C.from_args(a, a.hip)
    return _summary(run_asset(a.hda, a.preset, a.hip, a.renders, render=not a.no_render, node_path=a.node,
                              apply_preset=a.apply_preset, cfg=cfg, scratch=a.scratch, asset=a.asset,
                              reframe=a.reframe, ignore_gui=a.ignore_gui))


def cmd_render(a):
    import hou
    from hbuild import scene, session
    cfg = C.from_args(a, a.hip)
    _load_hip(a.hip)
    node = hou.node(a.node)
    if node is None:
        return _summary({"ok": False, "error": "no node %s" % a.node})
    top = node
    while top.parent() is not None and top.parent().path() not in ("/obj", "/"):
        top = top.parent()
    prefix = a.prefix or top.name()
    before = _obj_out_nodes()
    out = _framing_node(node)
    out.cook(force=True)
    renders = _abs(a.renders)
    os.makedirs(renders, exist_ok=True)
    cams = scene.cameras(out, prefix, reframe=a.reframe)
    rop = scene.views_rop(prefix, cams, renders)
    added = sorted(_obj_out_nodes() - before)
    backup = None
    if a.save:
        backup = session.save_hip(_abs(a.hip), cfg)
    t0 = time.time()
    scene.render(rop)
    return _summary({"ok": True, "renders": scene.rendered_files(renders), "added_nodes": added,
                     "saved": bool(a.save), "backup": backup, "seconds": round(time.time() - t0, 1),
                     "note": "" if a.save or not added else "cameras / ROP added in memory only (use --save to keep)"})


def cmd_regress(a):
    """Each preset in its own hython process, on a COPY of its hip (or a new hip) under the regress folder."""
    cfg = C.from_args(a, a.hda)
    stamp = time.strftime("%Y%m%d_%H%M%S")
    root = os.path.join(_abs(a.renders) if a.renders else cfg.path("regress_dir"), stamp)
    os.makedirs(root, exist_ok=True)
    hip_dir = _abs(a.hip_dir) if a.hip_dir else cfg.resolve((cfg.get("hip_dirs") or ["hip"])[0])
    results = []
    for f in sorted(glob.glob(os.path.join(cfg.path("presets_dir"), "*.json"))):
        n = os.path.splitext(os.path.basename(f))[0]
        src = os.path.join(hip_dir, n + ".hip")
        dst = os.path.join(root, n + ".hip")
        if os.path.exists(src):
            shutil.copy2(src, dst)
        cmd = [sys.executable, os.path.abspath(__file__), "asset", "--hda", _abs(a.hda), "--preset", _abs(f),
               "--hip", dst, "--renders", os.path.join(root, n), "--scratch", "--project", cfg.root]
        p = subprocess.run(cmd, capture_output=True, text=True, errors="replace")
        last = (p.stdout.strip().splitlines() or ["{}"])[-1]
        try:
            r = json.loads(last)
        except ValueError:
            r = {"ok": False, "errors": ["no JSON summary (exit %s): %s" % (p.returncode, p.stderr[-400:])]}
        results.append({"asset": n, "ok": r.get("ok"), "from_hip": os.path.exists(src),
                        "size": (r.get("info") or {}).get("size"), "errors": (r.get("errors") or [])[:3]})
    return _summary({"ok": all(r["ok"] for r in results), "root": _abs(root), "results": results,
                     "note": "copies only; the project's hips were not touched"})


# ------------------------------------------------------------------------------------------ bootstrap
def _generator_refusal(hda):
    return {"ok": False, "refused": True, "hda": _abs(hda),
            "error": "%s already exists. The HDA is the source of truth: change it in place with "
                     "'hb.py edit --hda %s --ops edits/<stamp>_<asset>.json'. Rebuilding from Python would "
                     "drop every hand edit; use --force-rebuild only when the user explicitly asks for it "
                     "(the old file is backed up first)." % (_abs(hda), a_rel(hda))}


def a_rel(p):
    try:
        return os.path.relpath(_abs(p)).replace("\\", "/")
    except ValueError:
        return _abs(p)


def cmd_generator(a):
    import hou
    from hbuild import library as L
    gens = _generators()
    if a.generator and a.generator not in gens:
        return _summary({"ok": False, "error": "unknown generator %s (known: %s)" % (a.generator, ", ".join(gens))})
    building = gens[a.generator] if a.generator else list(gens.values())[0]
    hda = _abs(a.hda)
    backup = None
    if os.path.exists(hda):
        if not a.force_rebuild:
            return _summary(_generator_refusal(hda))
        cfg = C.from_args(a, hda)
        backup = L.backup(hda, cfg.path("backup_dir"))
        L.remove(hda)
    hou.hipFile.clear(suppress_save_prompt=True)
    os.makedirs(os.path.dirname(hda), exist_ok=True)
    presets = _load_presets_dir(a.presets_dir) if a.presets_dir else {}
    for name, p in presets.items():
        issues = PR.validate(p, building.PARMS)
        if issues:
            print("[preset %s] %s" % (name, "; ".join(issues)))
    node = building.build(hda, presets=presets)
    node.cook(force=True)
    hip = a.hip or os.path.join(os.path.dirname(hda), "_generator_dev.hip")
    hou.hipFile.save(_abs(hip))
    rep = validate.check(node)
    return _summary({"ok": not rep["errors"], "hda": hda, "type": building.TYPE_NAME, "bootstrap": True,
                     "backup": backup, "presets": list(presets), "errors": rep["errors"][:20],
                     "warnings": rep["warnings"][:20], "dev_hip": _abs(hip)})


def _edit_check(proj, hda, hip):
    """Selftest part 2: inspect / snapshot / edit on scratch copies (renders/_selftest/edit_check)."""
    import hou
    from hbuild import session, netinspect
    work = os.path.join(proj, "renders", "_selftest", "edit_check")
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    cfg = C.load(work)
    for k in ("backup_dir", "snapshots_dir", "changelog_dir", "edits_dir"):
        cfg[k] = k.split("_")[0]
    out = {}
    hip_copy = os.path.join(work, "check.hip")
    shutil.copy2(hip, hip_copy)
    _load_hip(hip_copy)
    node = "/obj/example_townhouse/generator"
    data = netinspect.inspect(hou.node(node))
    out["inspect_nodes"] = len(data["nodes"])
    out["inspect_wrangles_with_code"] = sum(1 for n in data["nodes"] if n.get("code"))
    pitch = hou.node(node).evalParm("roof_pitch")
    r = session.run_edit(cfg, {"asset": "check", "reason": "selftest",
                               "ops": [{"op": "set_parm", "node": ".", "parm": "roof_pitch", "value": pitch + 2}]},
                         hip=hip_copy, node=node, ignore_gui=True)
    out["hip_edit"] = {"ok": r["ok"], "changed_blocks": r.get("changed_blocks"), "backup": bool(r.get("backup")),
                       "changelog_lines": len(r.get("changelog_lines", [])), "error": r.get("error")}
    lib_copy = os.path.join(work, os.path.basename(hda))
    shutil.copy2(hda, lib_copy)
    r = session.run_edit(cfg, {"asset": "check", "reason": "selftest",
                               "ops": [{"op": "set_comment", "node": "roof_geo", "text": "selftest edit"},
                                       {"op": "set_hda_parm", "name": "roof_pitch", "help": "selftest"}]},
                         hda=lib_copy)
    out["hda_edit"] = {"ok": r["ok"], "changed_blocks": r.get("changed_blocks"), "backup": bool(r.get("backup")),
                       "error": r.get("error"), "warnings": r.get("warnings")}
    r = session.run_edit(cfg, {"ops": [{"op": "delete_node", "node": "roof_geo"}]}, hda=lib_copy)
    out["delete_refused"] = (not r["ok"]) and not r["saved"]
    out["generator_refused"] = _generator_refusal(hda)["refused"] and os.path.exists(hda)
    out["ok"] = (out["hip_edit"]["ok"] and out["hip_edit"]["changed_blocks"] == ["node ."] and out["hda_edit"]["ok"]
                 and out["delete_refused"])
    return out


def cmd_selftest(a):
    import hou
    from hbuild.generators import building
    proj = _abs(a.project)
    hda = os.path.join(proj, "hda", "bldg_building_generator.hda")
    example = os.path.join(HERE, "..", "assets", "presets", "example_townhouse.json")
    if not os.path.exists(example):
        example = os.path.join(proj, "presets", "example_townhouse.json")
    bootstrapped = False
    if not os.path.exists(hda):
        hou.hipFile.clear(suppress_save_prompt=True)
        os.makedirs(os.path.dirname(hda), exist_ok=True)
        building.build(hda, presets={"example_townhouse": PR.load_file(example)})
        bootstrapped = True
    hip = os.path.join(proj, "hip", "_selftest.hip")
    r = run_asset(hda, example, hip, os.path.join(proj, "renders", "_selftest"), render=not a.no_render,
                  cfg=C.load(proj), scratch=True)
    r["bootstrapped_hda"] = bootstrapped
    r["edit_check"] = _edit_check(proj, hda, hip)
    r["ok"] = r["ok"] and r["edit_check"]["ok"]
    return _summary(r)


# ------------------------------------------------------------------------------------------ CLI
def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest="cmd", required=True)
    sp.add_parser("env").set_defaults(fn=cmd_env)
    sp.add_parser("docs").set_defaults(fn=cmd_docs)
    sp.add_parser("ops-schema").set_defaults(fn=cmd_ops_schema)

    def target(p, need_node=False):
        p.add_argument("--hip")
        p.add_argument("--hda")
        p.add_argument("--type", help="HDA type when the library holds several")
        p.add_argument("--node", required=need_node)

    for name, fn in (("inspect", cmd_inspect), ("snapshot", cmd_snapshot)):
        p = sp.add_parser(name)
        p.set_defaults(fn=fn)
        target(p)
        p.add_argument("--depth", type=int, default=-1)
        p.add_argument("--out")
        p.add_argument("--all-sections", action="store_true", help="also Houdini-managed HDA sections")
        if name == "inspect":
            p.add_argument("--format", choices=("json", "text"), default="json")
        else:
            p.add_argument("--asset")
            C.add_flags(p)

    p = sp.add_parser("edit")
    p.set_defaults(fn=cmd_edit)
    target(p)
    p.add_argument("--ops", required=True)
    p.add_argument("--allow-delete", action="store_true")
    p.add_argument("--dry-run", action="store_true", help="apply in memory, print the diff, save nothing")
    p.add_argument("--new-version", help="copy the definition to this type name, apply the ops to the copy")
    p.add_argument("--replace-old", action="store_true", help="with --new-version: remove the old type from the library")
    p.add_argument("--ignore-gui", action="store_true")
    p.add_argument("--allow-errors", action="store_true")
    p.add_argument("--asset")
    p.add_argument("--keep-temp", action="store_true")
    p.add_argument("--otl", action="append", help="extra library needed to cook (repeatable)")
    C.add_flags(p)

    p = sp.add_parser("validate")
    p.set_defaults(fn=cmd_validate)
    p.add_argument("--hip", required=True)
    p.add_argument("--node", required=True)
    p = sp.add_parser("netdump")
    p.set_defaults(fn=cmd_netdump)
    p.add_argument("--hip", required=True)
    p.add_argument("--node", required=True)
    p.add_argument("--out", required=True)
    p = sp.add_parser("diff")
    p.set_defaults(fn=cmd_diff)
    p.add_argument("before")
    p.add_argument("after")

    p = sp.add_parser("generator")
    p.set_defaults(fn=cmd_generator)
    p.add_argument("--hda", required=True)
    p.add_argument("--hip")
    p.add_argument("--force-rebuild", action="store_true", help="only on the user's explicit request; backs up first")
    p.add_argument("--generator", help="generator type name (default: the building generator)")
    C.add_flags(p)

    p = sp.add_parser("asset")
    p.set_defaults(fn=cmd_asset)
    p.add_argument("--hda", required=True)
    p.add_argument("--preset")
    p.add_argument("--apply-preset", action="store_true", help="apply the preset to an existing instance")
    p.add_argument("--hip", required=True)
    p.add_argument("--renders", required=True)
    p.add_argument("--node")
    p.add_argument("--asset")
    p.add_argument("--no-render", action="store_true")
    p.add_argument("--reframe", action="store_true", help="re-aim existing hbuild cameras")
    p.add_argument("--scratch", action="store_true", help="no backup / snapshot / changelog (copies, selftest)")
    p.add_argument("--ignore-gui", action="store_true")
    C.add_flags(p)

    p = sp.add_parser("render")
    p.set_defaults(fn=cmd_render)
    p.add_argument("--hip", required=True)
    p.add_argument("--node", required=True)
    p.add_argument("--renders", required=True)
    p.add_argument("--prefix")
    p.add_argument("--reframe", action="store_true")
    p.add_argument("--save", action="store_true", help="keep added cameras / ROP (hip backed up first)")
    C.add_flags(p)

    p = sp.add_parser("preset-pull")
    p.set_defaults(fn=cmd_preset_pull)
    p.add_argument("--hip", required=True)
    p.add_argument("--node", required=True)
    p.add_argument("--name", required=True)
    p.add_argument("--out")
    p.add_argument("--non-default", action="store_true", help="only parms that differ from the HDA defaults")
    C.add_flags(p)

    p = sp.add_parser("embed-presets")
    p.set_defaults(fn=cmd_embed_presets)
    p.add_argument("--hda", required=True)
    p.add_argument("--type")
    p.add_argument("--asset")
    p.add_argument("--dry-run", action="store_true")
    C.add_flags(p)

    p = sp.add_parser("vex-sync")
    p.set_defaults(fn=cmd_vex_sync)
    p.add_argument("--hda", required=True)
    p.add_argument("--type")
    p.add_argument("--helpers")
    p.add_argument("--version", help="marker version (default: hash of the helpers)")
    p.add_argument("--asset")
    p.add_argument("--dry-run", action="store_true")
    C.add_flags(p)

    p = sp.add_parser("regress")
    p.set_defaults(fn=cmd_regress)
    p.add_argument("--hda", required=True)
    p.add_argument("--renders", help="default: regress_dir of the config (renders/_regress)")
    p.add_argument("--hip-dir", help="where the project's hips are (default: first of hip_dirs)")
    C.add_flags(p)

    p = sp.add_parser("selftest")
    p.set_defaults(fn=cmd_selftest)
    p.add_argument("--project", default=".")
    p.add_argument("--no-render", action="store_true")
    a = ap.parse_args(argv)
    return a.fn(a)


if __name__ == "__main__":
    sys.exit(main())
