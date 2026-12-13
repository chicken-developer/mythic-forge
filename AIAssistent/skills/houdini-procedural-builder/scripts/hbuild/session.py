"""The edit pipeline behind `hb.py edit` (and embed-presets, vex-sync): read, change in place, save safely.

    open      --hip: load the hip (refused if a Houdini GUI shows it open, unless --ignore-gui)
              --hda: copy the library (file or expanded folder) to a hidden sibling, install the copy,
                     make an instance, allowEditingOfContents()
    before    snapshot text of the network + its cook errors
    apply     ops.apply() - the first failing op aborts: nothing is saved (rollback = no save; with --hda
              the temp copy is thrown away, because HDADefinition calls write to their library at once)
    check     cook; new cook errors (not present before) abort the save unless --allow-errors
    save      --hip: back up <name>_v###.hip, then hou.hipFile.save
              --hda: definition.updateFromNode(instance), matchCurrentDefinition(), back up the library
                     (backup_dir), then put the edited copy in place, keeping file or folder form
    record    snapshots/<asset>/<stamp>_before.txt, _after.txt, .diff and one changelog line per change
"""
import json
import os
import shutil

from . import config as C
from . import library as L
from . import netinspect, snapshot
from . import ops as O
from .guard import hip_open_in_gui, sessions


def _hou():
    import hou
    return hou


def _is_sop(n):
    try:
        return n.type().category().name() == "Sop"
    except Exception:
        return False


def cook(root, extra=()):
    """Cook the root (or its display / OUT node) and the nodes an edit touched. Returns failures."""
    hou = _hou()
    fails = []
    targets = []
    if _is_sop(root):
        targets.append(root)
    else:
        t = root.node("OUT") if hasattr(root, "node") else None
        if t is None:
            try:
                t = root.displayNode()
            except Exception:
                t = None
        if t is not None:
            targets.append(t)
    for n in list(extra):
        try:
            if n is not None and n.path() and n not in targets:
                targets.append(n)
        except Exception:
            pass
    for t in targets:
        try:
            t.cook(force=True)
        except hou.Error as e:
            fails.append("%s: cook failed: %s" % (t.path(), getattr(e, "instanceMessage", lambda: e)()))
        except Exception as e:
            fails.append("%s: cook failed: %s" % (t.path(), e))
    return fails


def asset_name(ops_doc, hip=None, type_name=None, explicit=None):
    if explicit:
        return explicit
    if ops_doc and ops_doc.get("asset"):
        return ops_doc["asset"]
    if hip:
        return os.path.splitext(os.path.basename(hip))[0]
    if type_name:
        parts = type_name.split("::")
        return parts[1] if len(parts) >= 2 else parts[0]
    return "asset"


def _unique_stamp(folder):
    st = L.stamp()
    s, i = st, 2
    while os.path.exists(os.path.join(folder, s + "_before.txt")):
        s = "%s_%d" % (st, i)
        i += 1
    return s


def changelog_lines(records, asset, reason, ops_path, cfg):
    import time
    when = time.strftime("%Y-%m-%d %H:%M")
    rel_ops = ""
    if ops_path:
        try:
            rel_ops = os.path.relpath(ops_path, cfg.root).replace("\\", "/")
        except ValueError:
            rel_ops = ops_path
    out = []
    for r in records:
        why = r.get("why") or reason or ""
        note = (" (%s)" % r["note"]) if r.get("note") else ""
        out.append("- %s | %s | %s: %s -> %s%s | %s | %s" % (
            when, asset, r["target"], O.short(r["old"]), O.short(r["new"]), note, why, rel_ops or "-"))
    return out


def save_hip(hip, cfg, backup=True):
    """Back up the existing hip as <name>_v###.hip (hip_backup_dir or next to it), then save."""
    hou = _hou()
    bk = None
    if backup and os.path.exists(hip):
        folder = cfg.path("hip_backup_dir") if cfg.get("hip_backup_dir") else os.path.dirname(hip)
        bk = L.backup(hip, folder)
    os.makedirs(os.path.dirname(hip), exist_ok=True)
    hou.hipFile.save(file_name=hip, save_to_recent_files=False)
    return bk


def record(cfg, asset, before, after, records, reason, ops_path, write_changelog=True):
    """Write snapshots + diff and append the changelog. Returns paths and the diff lines."""
    folder = cfg.path("snapshots_dir", asset)
    os.makedirs(folder, exist_ok=True)
    st = _unique_stamp(folder)
    pb, pa, pd = (os.path.join(folder, st + s) for s in ("_before.txt", "_after.txt", ".diff"))
    snapshot.write(pb, before)
    snapshot.write(pa, after)
    d = snapshot.diff(before, after, os.path.basename(pb), os.path.basename(pa))
    snapshot.write(pd, "\n".join(d) + "\n" if d else "")
    out = {"snapshot_before": C.norm(pb), "snapshot_after": C.norm(pa), "snapshot_diff": C.norm(pd)}
    if write_changelog and records:
        cl = cfg.path("changelog_dir", asset + ".md")
        lines = changelog_lines(records, asset, reason, ops_path, cfg)
        L.append_changelog(cl, asset, lines)
        out["changelog"] = C.norm(cl)
        out["changelog_lines"] = lines
    return out


# ------------------------------------------------------------------------------------------ HDA side
CONTAINERS = {"Sop": ("/obj", "geo"), "Object": ("/obj", None), "Driver": ("/out", None),
              "Lop": ("/stage", None), "Top": ("/obj", "topnet"), "Cop2": ("/img", "img"),
              "Cop": ("/obj", "copnet"), "Vop": ("/mat", None), "Chop": ("/ch", "ch")}


def make_instance(defn, name="hda"):
    hou = _hou()
    cat = defn.nodeTypeCategory().name()
    if cat not in CONTAINERS:
        raise O.OpError("HDA category %s is not supported by hb.py edit" % cat)
    parent_path, container = CONTAINERS[cat]
    parent = hou.node(parent_path)
    holder = None
    if container:
        holder = parent.createNode(container, "_hb_edit")
        for c in holder.children():
            c.destroy()
        parent = holder
    inst = parent.createNode(defn.nodeTypeName(), name)
    return inst, holder


def install_extra(paths, skip=()):
    """Install read-only libraries needed to cook (sub-HDAs). Folders: every *.hda / *.otl inside."""
    hou = _hou()
    done = []
    skip = {C.norm(s).lower() for s in skip}
    for p in paths or []:
        if not p or not os.path.exists(p):
            continue
        cands = [p]
        if os.path.isdir(p) and not os.path.exists(os.path.join(p, "houdini.hdalibrary")):
            cands = [os.path.join(p, f) for f in sorted(os.listdir(p)) if f.lower().endswith((".hda", ".otl"))]
        for c in cands:
            if C.norm(c).lower() in skip:
                continue
            try:
                hou.hda.installFile(C.norm(c), change_oplibraries_file=False)
                done.append(C.norm(c))
            except Exception:
                pass
    return done


def _loaded(path):
    hou = _hou()
    want = C.norm(path).lower()
    try:
        return [f for f in hou.hda.loadedFiles() if C.norm(f).lower() == want]
    except Exception:
        return []


def pick_definition(lib, type_name=None):
    hou = _hou()
    defs = list(hou.hda.definitionsInFile(lib))
    if not defs:
        raise O.OpError("no HDA definitions in %s" % lib)
    if type_name:
        m = [d for d in defs if d.nodeTypeName() == type_name] or \
            [d for d in defs if d.nodeTypeName().startswith(type_name)]
        if len(m) != 1:
            raise O.OpError("--type %s matches %d of: %s" % (type_name, len(m), ", ".join(d.nodeTypeName() for d in defs)))
        return m[0]
    if len(defs) > 1:
        raise O.OpError("%s holds %d types, choose one with --type: %s"
                        % (lib, len(defs), ", ".join(d.nodeTypeName() for d in defs)))
    return defs[0]


def _version_of(type_name):
    parts = type_name.split("::")
    return parts[-1] if len(parts) >= 3 else None


# ------------------------------------------------------------------------------------------ edit
def run_edit(cfg, ops_doc, hip=None, hda=None, node=None, allow_delete=False, dry_run=False, type_name=None,
             new_version=None, replace_old=None, ignore_gui=False, allow_errors=False, ops_path=None,
             asset=None, keep_temp=False, otls=(), record_files=True):
    hou = _hou()
    ops_list = ops_doc.get("ops")
    reason = ops_doc.get("reason", "")
    nv = ops_doc.get("new_version") or {}
    new_version = new_version or nv.get("type")
    if replace_old is None:
        replace_old = bool(nv.get("replace_old", False))
    summary = {"ok": False, "mode": "hda" if hda else "hip", "saved": False, "dry_run": dry_run,
               "allow_delete": allow_delete, "warnings": []}
    problems = O.check(ops_list, allow_delete)
    if problems:
        summary.update(error="ops refused before anything was loaded", problems=problems)
        return summary
    if not hip and not hda:
        summary["error"] = "give --hip or --hda"
        return summary
    if new_version and not hda:
        summary["error"] = "a new version needs --hda"
        return summary
    base_dirs = [cfg.root, cfg.path("edits_dir")]
    if ops_path:
        base_dirs.insert(0, os.path.dirname(C.norm(ops_path)))
    tmp_dir = holder = None
    try:
        if hda:
            lib = C.norm(hda)
            if not os.path.exists(lib):
                summary["error"] = "no HDA library at %s" % lib
                return summary
            if sessions():
                summary["warnings"].append("a Houdini GUI is running: if it has %s installed, reload the "
                                           "library there before editing it, and never 'Save Node Type' "
                                           "from an older copy" % os.path.basename(lib))
            install_extra(list(otls) + [cfg.resolve(p) for p in cfg.get("otl_paths") or []], skip=[lib])
            for f in _loaded(lib):
                hou.hda.uninstallFile(f)
            tmp_lib = L.temp_copy(lib)
            tmp_dir = tmp_lib
            hou.hda.installFile(tmp_lib, change_oplibraries_file=False, force_use_assets=True)
            defn = pick_definition(tmp_lib, type_name)
            old_defn = None
            summary.update(library=lib, expanded=L.is_expanded(lib), type=defn.nodeTypeName())
            if new_version:
                if any(d.nodeTypeName() == new_version for d in hou.hda.definitionsInFile(tmp_lib)):
                    summary["error"] = "%s already exists in %s" % (new_version, lib)
                    return summary
                old_defn = defn
                defn.copyToHDAFile(tmp_lib, new_name=new_version)
                defn = pick_definition(tmp_lib, new_version)
                v = _version_of(new_version)
                if v:
                    try:
                        defn.setVersion(v)
                    except Exception:
                        pass
                summary.update(new_version=new_version, replace_old=replace_old)
            inst, holder = make_instance(defn)
            inst.allowEditingOfContents()
            root = inst if node in (None, "", ".") else inst.node(node)
            if root is None:
                summary["error"] = "no node %s inside %s" % (node, defn.nodeTypeName())
                return summary
            snap_root = inst
            asset = asset_name(ops_doc, None, (old_defn or defn).nodeTypeName(), asset)
        else:
            hip = C.norm(hip)
            if not os.path.exists(hip):
                summary["error"] = "no hip at %s" % hip
                return summary
            if not ignore_gui:
                hits = hip_open_in_gui(hip)
                if hits:
                    summary.update(error="the hip looks open in a Houdini GUI session: edit it there (Houdini MCP) "
                                         "or ask the user to save and close it, then rerun (or --ignore-gui if "
                                         "that window shows another file)", gui=hits)
                    return summary
            hou.hipFile.load(hip, suppress_save_prompt=True, ignore_load_warnings=True)
            install_extra(list(otls) + [cfg.resolve(p) for p in cfg.get("otl_paths") or []])
            root = hou.node(node or "/obj")
            if root is None:
                summary["error"] = "no node %s in %s" % (node, hip)
                return summary
            # in a hip, HDA parms become spare parms and nodes inside a locked HDA are refused (use --hda)
            defn, snap_root = None, root
            summary.update(hip=hip, node=root.path())
            asset = asset_name(ops_doc, hip, None, asset)
        summary["asset"] = asset

        cook(root)
        before_data = netinspect.inspect(snap_root)
        before = snapshot.to_text(before_data)
        errs_before, _ = netinspect.messages(before_data)

        ctx = O.Context(root, defn, base_dirs, allow_delete, hda_mode=bool(hda))
        try:
            O.apply(ctx, ops_list)
        except O.OpError as e:
            summary.update(error=str(e), rolled_back=True, applied=ctx.records)
            return summary
        if new_version:
            ctx.records.insert(0, {"target": "type", "old": old_defn.nodeTypeName(), "new": new_version,
                                   "note": "new version, old %s" % ("replaced" if replace_old else "kept"),
                                   "op": -1})
        fails = cook(root, ctx.touched)
        mid = netinspect.inspect(snap_root)
        errs_after, _ = netinspect.messages(mid)
        new_errs = sorted((errs_after - errs_before) | set(fails))
        summary["new_errors"] = new_errs[:30]
        if new_errs and not allow_errors:
            summary.update(error="the edit makes new cook errors; nothing saved (fix the ops, or --allow-errors)",
                           rolled_back=True, applied=ctx.records)
            return summary

        if hda:
            defn.updateFromNode(inst)
            try:
                inst.matchCurrentDefinition()
            except hou.Error as e:
                summary["warnings"].append("matchCurrentDefinition: %s (definition was saved; the temporary "
                                           "instance stays unlocked)" % getattr(e, "instanceMessage", lambda: e)())
            if new_version and replace_old:
                old_defn.destroy()
        after = snapshot.take(snap_root)
        d = snapshot.diff(before, after)
        summary.update(changes=ctx.records, diff=d[:120], diff_lines=len(d),
                       changed_blocks=snapshot.changed_blocks(before, after))
        if dry_run:
            summary.update(ok=True, note="dry run: nothing saved")
            return summary
        if not d and not ctx.records:
            summary.update(ok=True, note="no change")
            return summary

        if hda:
            bk = L.backup(lib, cfg.path("backup_dir"))
            L.replace(tmp_lib, lib)
            pruned = L.prune_expanded(lib)
            if pruned:
                summary["pruned"] = pruned
            summary.update(saved=True, backup=bk)
            used, unknown = L.hips_using((old_defn or defn).nodeTypeName(),
                                         [cfg.resolve(h) for h in cfg.get("hip_dirs") or []])
            summary["used_in_hips"] = used
            if unknown:
                summary["hips_not_scanned"] = unknown
            if used:
                summary["warnings"].append("%d hip(s) use %s: reopen / recook them and check them (%s)"
                                           % (len(used), (old_defn or defn).nodeTypeName(),
                                              ", ".join(os.path.basename(u) for u in used[:8])))
            if new_version and replace_old and used:
                summary["warnings"].append("the old type was removed from the library: these hips need "
                                           "change_type to %s" % new_version)
        else:
            bk = save_hip(hip, cfg)
            summary.update(saved=True, backup=bk)
        if record_files:
            summary.update(record(cfg, asset, before, after, ctx.records, reason, ops_path))
        summary["ok"] = True
        return summary
    finally:
        try:
            if holder is not None:
                holder.destroy()
            elif hda and "inst" in locals() and inst is not None:
                inst.destroy()
        except Exception:
            pass
        if tmp_dir:
            try:
                for f in _loaded(tmp_lib):
                    hou.hda.uninstallFile(f)
                if summary.get("saved"):
                    hou.hda.installFile(C.norm(hda), change_oplibraries_file=False)
            except Exception:
                pass
            if keep_temp:
                summary["temp_dir"] = C.norm(tmp_dir)
            else:
                L.remove_temp(tmp_lib)


def load_ops(path):
    with open(path, "r", encoding="utf-8") as f:
        doc = json.load(f)
    if isinstance(doc, list):
        doc = {"ops": doc}
    return doc
