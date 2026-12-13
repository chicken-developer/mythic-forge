"""Read the current state of a network: what Claude looks at before every edit (`hb.py inspect`).

inspect(root) returns a JSON-safe dict:
    root, type, hbuild           where it was read from
    hda                          if root is an HDA instance: type, label, version, inputs, library,
                                 parm interface (folder path, type, default, range, menu, help, callback),
                                 sections (text of PythonModule, Help, presets.json ...; binary ones as md5)
    nodes  [ ... ]               root first ("."), then every node by path relative to root:
                                 type, pos, color, comment, flags, inputs (with output index), box,
                                 parms that differ from their default (value, expression + language,
                                 key count), code of every code parm (wrangle snippet, Python SOP ...),
                                 spare parm names, errors / warnings, locked sub-HDA (not descended)
    boxes, stickies              network boxes (comment, colour, nodes, pos, size) and sticky notes

Locked HDA instances below the root are not descended into: their contents belong to their own
definition (inspect that library with --hda). The root itself is always descended into.
"""
import hashlib

from . import VERSION

# HDA sections Houdini writes itself: shown only with all_sections=True (they churn and duplicate the
# interface list). Everything else (PythonModule, OnCreated, Help, presets.json, helpers ...) is shown.
INTERNAL_SECTIONS = {"Contents", "Contents.gz", "Contents.mime", "Contents.dir", "DialogScript", "CreateScript",
                     "TypePropertiesOptions", "ExtraFileOptions", "InternalFileOptions", "Tools.shelf",
                     "Sections.list", "IconImage", "IconSVG", "PreviewImage", "EditableNodes", "MessageNodes",
                     "DiveTarget", "OutputsNode"}
SKIP_TEMPLATE_TYPES = {"Folder", "FolderSet", "Button", "Label", "Separator"}
CODE_NAMES = ("snippet", "python", "code", "vexsnippet", "script")


def _r(v):
    if isinstance(v, float):
        return round(v, 6)
    if isinstance(v, (list, tuple)):
        return [_r(x) for x in v]
    return v


def _tname(t):
    try:
        return t.type().name()
    except Exception:
        return str(getattr(t, "type", lambda: "?")())


def is_code_parm(p):
    try:
        tags = p.parmTemplate().tags()
    except Exception:
        tags = {}
    if tags.get("editor") == "1" and tags.get("editorlang", "").lower() in ("vex", "python", "opencl", "hscript", ""):
        return True
    return p.name() in CODE_NAMES and _tname(p.parmTemplate()) == "String"


def code_parms(node):
    return [p for p in node.parms() if is_code_parm(p)]


def default_code_parm(node):
    ps = code_parms(node)
    for name in CODE_NAMES:
        for p in ps:
            if p.name() == name:
                return p
    return ps[0] if ps else None


def _value(p):
    t = _tname(p.parmTemplate())
    try:
        if t == "String":
            return p.unexpandedString()
    except Exception:
        pass
    try:
        v = p.eval()
    except Exception as e:
        return "<eval failed: %s>" % e
    if hasattr(v, "keys") and hasattr(v, "values") and hasattr(v, "basis"):        # hou.Ramp
        try:
            return {"ramp_basis": [str(b) for b in v.basis()], "keys": _r(list(v.keys())),
                    "values": _r([list(x) if isinstance(x, tuple) else x for x in v.values()])}
        except Exception:
            return "<ramp>"
    if isinstance(v, (int, float, str, bool)) or v is None:
        return _r(v)
    if isinstance(v, (list, tuple)):
        return _r(list(v))
    return "<%s>" % type(v).__name__


def _expr(p):
    try:
        e = p.expression()
    except Exception:
        return None, None
    try:
        lang = str(p.expressionLanguage()).split(".")[-1].lower()
    except Exception:
        lang = "hscript"
    return e, lang


def _at_default(p):
    try:
        return p.isAtDefault(compare_temporary_defaults=True, compare_expressions=True)
    except TypeError:
        return p.isAtDefault()


def parm_record(p):
    rec = {"value": _value(p)}
    e, lang = _expr(p)
    if e is not None:
        rec["expr"], rec["lang"] = e, lang
    try:
        k = len(p.keyframes())
        if k > 1:
            rec["keys"] = k
    except Exception:
        pass
    return rec


def node_parms(node):
    """{name: record} of parms that differ from their default, code parms excluded."""
    out = {}
    for p in node.parms():
        try:
            if _tname(p.parmTemplate()) in SKIP_TEMPLATE_TYPES or is_code_parm(p):
                continue
            if _at_default(p):
                continue
        except Exception:
            continue
        out[p.name()] = parm_record(p)
    return dict(sorted(out.items()))


def _flag(n, fn):
    f = getattr(n, fn, None)
    try:
        return bool(f()) if f else False
    except Exception:
        return False


def _inputs(n):
    out = []
    try:
        conns = n.inputConnections()
    except Exception:
        conns = []
    import hou
    indirect = getattr(hou, "SubnetIndirectInput", ())
    for c in conns:
        item = c.inputItem() if hasattr(c, "inputItem") else c.inputNode()
        if indirect and isinstance(item, indirect):
            src = "<subnet input %d>" % item.number()
        elif item is None:
            continue
        else:
            src = item.name() if item.parent() == n.parent() else item.path()
        out.append({"input": c.inputIndex(), "from": src, "output": c.outputIndex()})
    return sorted(out, key=lambda d: d["input"])


def is_builtin(defn):
    """True for SideFX's own HDAs (attribwrangle ...): their library is not part of the project."""
    import os
    try:
        lib = defn.libraryFilePath().replace("\\", "/").lower()
    except Exception:
        return False
    hfs = (os.environ.get("HFS") or "").replace("\\", "/").lower()
    return bool(hfs) and lib.startswith(hfs) or "/houdini/otls/oplib" in lib


def is_locked_hda(n):
    try:
        return bool(n.type().definition()) and n.isLockedHDA()
    except Exception:
        return False


def node_record(n, root, with_messages=True):
    rel = "." if n == root else n.path()[len(root.path()) + 1:]
    rec = {"path": rel, "name": n.name(), "type": n.type().name(),
           "pos": _r(list(n.position())), "color": _r(list(n.color().rgb()))}
    try:
        c = n.comment()
        if c:
            rec["comment"] = c
    except Exception:
        pass
    flags = {k: True for k, fn in (("display", "isDisplayFlagSet"), ("render", "isRenderFlagSet"),
                                   ("bypass", "isBypassed"), ("template", "isTemplateFlagSet"),
                                   ("hardlocked", "isHardLocked")) if _flag(n, fn)}
    if flags:
        rec["flags"] = flags
    ins = _inputs(n)
    if ins:
        rec["inputs"] = ins
    try:
        box = n.parentNetworkBox()
        if box is not None:
            rec["box"] = box.name()
    except Exception:
        pass
    parms = node_parms(n)
    if parms:
        rec["parms"] = parms
    code = {}
    for p in code_parms(n):
        try:
            txt = p.unexpandedString()
        except Exception:
            txt = str(p.eval())
        if txt:
            code[p.name()] = txt
    if code:
        rec["code"] = code
    try:
        spare = sorted(p.name() for p in n.spareParms())
        if spare:
            rec["spare"] = spare
    except Exception:
        pass
    defn = n.type().definition() if hasattr(n.type(), "definition") else None
    if defn is not None and n != root and not is_builtin(defn):
        try:
            rec["library"] = defn.libraryFilePath().replace("\\", "/").rsplit("/", 1)[-1]
        except Exception:
            pass
        if is_locked_hda(n):
            rec["locked_hda"] = True
    if with_messages:
        try:
            if n.errors():
                rec["errors"] = list(n.errors())
            if n.warnings():
                rec["warnings"] = list(n.warnings())
        except Exception:
            pass
    return rec


def _walk(n, root, depth, nodes, boxes, stickies, level=0):
    if n != root and is_locked_hda(n):
        return
    if depth >= 0 and level >= depth:
        return
    try:
        if not n.isNetwork():
            return
    except Exception:
        pass
    rel = "." if n == root else n.path()[len(root.path()) + 1:]
    try:
        kids = n.children()
    except Exception:
        kids = []
    for k in kids:
        nodes.append(node_record(k, root))
    for b in (n.networkBoxes() if hasattr(n, "networkBoxes") else []):
        rec = {"parent": rel, "name": b.name(), "comment": b.comment(), "color": _r(list(b.color().rgb())),
               "nodes": sorted(x.name() for x in b.nodes())}
        try:
            rec["pos"], rec["size"] = _r(list(b.position())), _r(list(b.size()))
            if b.isMinimized():
                rec["minimized"] = True
        except Exception:
            pass
        boxes.append(rec)
    for s in (n.stickyNotes() if hasattr(n, "stickyNotes") else []):
        rec = {"parent": rel, "name": s.name(), "text": s.text()}
        try:
            rec["pos"], rec["size"] = _r(list(s.position())), _r(list(s.size()))
            rec["color"] = _r(list(s.color().rgb()))
        except Exception:
            pass
        stickies.append(rec)
    for k in kids:
        _walk(k, root, depth, nodes, boxes, stickies, level + 1)


def _templates(group_or_folder, folder=""):
    out = []
    entries = group_or_folder.entries() if hasattr(group_or_folder, "entries") else group_or_folder.parmTemplates()
    for t in entries:
        tn = _tname(t)
        if tn == "Folder":
            sub = (folder + "/" if folder else "") + t.label()
            out.append({"folder": folder, "name": t.name(), "type": "Folder", "label": t.label()})
            out += _templates(t, sub)
            continue
        rec = {"folder": folder, "name": t.name(), "type": tn, "label": t.label()}
        for key, fn in (("default", "defaultValue"), ("min", "minValue"), ("max", "maxValue"),
                        ("menu", "menuItems"), ("menu_labels", "menuLabels"), ("help", "help"),
                        ("callback", "scriptCallback"), ("menu_script", "itemGeneratorScript")):
            f = getattr(t, fn, None)
            if f is None:
                continue
            try:
                v = f()
            except Exception:
                continue
            if v in ("", (), [], None):
                continue
            rec[key] = _r(list(v) if isinstance(v, tuple) else v)
        try:
            n = t.numComponents()
            if n > 1:
                rec["size"] = n
        except Exception:
            pass
        try:
            if t.isHidden():
                rec["hidden"] = True
            conds = t.conditionals()
            if conds:
                rec["conditions"] = {str(k).split(".")[-1]: v for k, v in conds.items()}
        except Exception:
            pass
        out.append(rec)
    return out


def section_text(sec):
    """(text, None) for text sections, (None, 'md5:..., N bytes') for binary ones."""
    try:
        txt = sec.contents()
        if isinstance(txt, bytes):
            raise UnicodeDecodeError("bytes", b"", 0, 1, "binary")
        if "\x00" not in txt:
            return txt, None
        data = txt.encode("utf-8", "surrogateescape")
    except Exception:
        try:
            data = sec.binaryContents()
        except Exception:
            return None, "unreadable"
    return None, "md5:%s, %d bytes" % (hashlib.md5(data).hexdigest(), len(data))


def hda_record(defn, all_sections=False):
    rec = {"type": defn.nodeTypeName()}
    for key, fn in (("label", "description"), ("version", "version"), ("min_inputs", "minNumInputs"),
                    ("max_inputs", "maxNumInputs")):
        try:
            rec[key] = getattr(defn, fn)()
        except Exception:
            pass
    try:
        rec["library"] = defn.libraryFilePath().replace("\\", "/")
    except Exception:
        pass
    try:
        rec["interface"] = _templates(defn.parmTemplateGroup())
    except Exception as e:
        rec["interface"] = "<failed: %s>" % e
    secs = {}
    for name, sec in sorted(defn.sections().items()):
        if not all_sections and name in INTERNAL_SECTIONS:
            continue
        txt, info = section_text(sec)
        secs[name] = txt if txt is not None else {"binary": info}
    rec["sections"] = secs
    return rec


def inspect(root, depth=-1, all_sections=False):
    try:
        root.syncDelayedDefinition()        # a locked HDA instance has no children until synced or cooked
    except Exception:
        pass
    nodes, boxes, stickies = [node_record(root, root)], [], []
    _walk(root, root, depth, nodes, boxes, stickies)
    nodes[1:] = sorted(nodes[1:], key=lambda r: r["path"])
    defn = root.type().definition() if hasattr(root.type(), "definition") else None
    return {"hbuild": VERSION, "root": root.path(), "type": root.type().name(),
            "hda": hda_record(defn, all_sections) if defn is not None else None,
            "nodes": nodes,
            "boxes": sorted(boxes, key=lambda b: (b["parent"], b["name"])),
            "stickies": sorted(stickies, key=lambda s: (s["parent"], s["name"]))}


def messages(data):
    """{"node: message"} of every error, and of every warning, in an inspect dict."""
    errs, warns = set(), set()
    for n in data["nodes"]:
        for m in n.get("errors", []):
            errs.add("%s: %s" % (n["path"], m))
        for m in n.get("warnings", []):
            warns.add("%s: %s" % (n["path"], m))
    return errs, warns
