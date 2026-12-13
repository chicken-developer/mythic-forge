"""Surgical edit operations on an existing network (`hb.py edit --ops edits/<stamp>_<asset>.json`).

An ops file is a one-shot change log, kept for history and never re-run to build a file:

    {"asset": "townhouse_a", "reason": "roof too low vs concept",
     "new_version": {"type": "bldg::building_generator::1.1", "replace_old": false},   (optional, --hda only)
     "ops": [ {"op": "set_parm", "node": "roof_geo", "parm": "pitch", "value": 44}, ... ]}

Node paths are relative to --node ("." = that node). Every op is checked before any is applied; the
first op that fails aborts the edit and nothing is saved. Each op returns change records
{"target", "old", "new"} that become changelog lines. OPS below is the schema (required, optional).
"""
import json
import os

from . import conventions as cv
from . import netinspect

OPS = {
    # op               required fields                   optional fields
    "set_parm":        (("node", "parm", "value"),       ()),
    "set_expr":        (("node", "parm", "expr"),        ("language",)),
    "set_snippet":     (("node",),                        ("file", "code", "parm")),
    "replace_text":    (("node", "find", "replace"),      ("parm", "count")),
    "replace_block":   (("node", "begin", "end", "text"), ("parm", "begin_regex")),
    "create_node":     (("type", "name"),                 ("parent", "after", "only_to", "inputs", "box", "pos",
                                                           "parms", "exprs", "color", "color_role", "comment",
                                                           "display")),
    "connect":         (("from", "to"),                   ("input", "output")),
    "disconnect":      (("to",),                          ("input",)),
    "rename":          (("node", "name"),                 ()),
    "delete_node":     (("node",),                        ("bridge",)),
    "move_node":       (("node",),                        ("pos", "by")),
    "set_flag":        (("node", "flag", "value"),        ()),
    "set_color":       ((),                               ("node", "box", "sticky", "color", "color_role")),
    "set_comment":     (("text",),                        ("node", "box", "show")),
    "set_sticky_text": (("sticky", "text"),               ("parent", "create", "pos", "size")),
    "create_box":      (("name",),                        ("parent", "comment", "nodes", "family", "color")),
    "add_to_box":      (("nodes", "box"),                 ("parent",)),
    "add_hda_parm":    (("name", "type"),                 ("label", "default", "folder", "lo", "hi", "menu", "help",
                                                           "callback", "menu_script", "after_parm", "node")),
    "set_hda_parm":    (("name",),                        ("label", "default", "lo", "hi", "menu", "help",
                                                           "callback", "node")),
    "set_section":     (("section",),                     ("file", "text")),
    "remove_section":  (("section",),                     ()),
    "change_type":     (("node", "type"),                 ("keep_parms", "keep_contents")),
}
DESTRUCTIVE = {"delete_node", "remove_section"}
PY_SECTIONS = {"PythonModule", "OnCreated", "OnLoaded", "OnUpdated", "OnDeleted", "OnInputChanged",
               "OnNameChanged", "PreFirstCreate", "PostLastDelete", "SyncNodeVersion"}
FLAGS = {"display": "setDisplayFlag", "render": "setRenderFlag", "bypass": "bypass",
         "template": "setTemplateFlag"}


class OpError(Exception):
    pass


def schema_text():
    lines = []
    for name, (req, opt) in OPS.items():
        lines.append("%-16s required: %-28s optional: %s" % (name, ", ".join(req) or "-", ", ".join(opt) or "-"))
    return "\n".join(lines)


def check(ops, allow_delete=False):
    """Validate the whole list before anything is applied. Returns a list of problems."""
    problems = []
    if not isinstance(ops, list) or not ops:
        return ["'ops' must be a non-empty list"]
    for i, op in enumerate(ops):
        tag = "op %d" % i
        if not isinstance(op, dict) or "op" not in op:
            problems.append("%s: not an object with an 'op' field" % tag)
            continue
        kind = op["op"]
        if kind not in OPS:
            problems.append("%s: unknown op '%s' (known: %s)" % (tag, kind, ", ".join(OPS)))
            continue
        req, opt = OPS[kind]
        missing = [k for k in req if k not in op]
        extra = [k for k in op if k not in req and k not in opt and k not in ("op", "why")]
        if missing:
            problems.append("%s %s: missing %s" % (tag, kind, ", ".join(missing)))
        if extra:
            problems.append("%s %s: unknown field(s) %s" % (tag, kind, ", ".join(extra)))
        if kind in DESTRUCTIVE and not allow_delete:
            problems.append("%s %s: refused - deleting needs the user's explicit OK and --allow-delete"
                            % (tag, kind))
        if kind == "set_snippet" and ("file" in op) == ("code" in op):
            problems.append("%s set_snippet: give exactly one of 'file' or 'code'" % tag)
        if kind == "set_section" and ("file" in op) == ("text" in op):
            problems.append("%s set_section: give exactly one of 'file' or 'text'" % tag)
        if kind == "set_color" and sum(k in op for k in ("node", "box", "sticky")) != 1:
            problems.append("%s set_color: give exactly one of node, box, sticky" % tag)
        if kind == "set_comment" and sum(k in op for k in ("node", "box")) != 1:
            problems.append("%s set_comment: give exactly one of node, box" % tag)
        if kind == "move_node" and ("pos" in op) == ("by" in op):
            problems.append("%s move_node: give exactly one of pos, by" % tag)
        if kind == "set_flag" and op.get("flag") not in FLAGS:
            problems.append("%s set_flag: flag must be one of %s" % (tag, ", ".join(FLAGS)))
    return problems


def short(v, n=60):
    if v is None:
        return "-"
    s = v if isinstance(v, str) else json.dumps(v, ensure_ascii=False)
    s = s.replace("\n", "\\n")
    return s if len(s) <= n else s[:n - 3] + "..."


def _code_change(old, new):
    a, b = (old or "").splitlines(), (new or "").splitlines()
    import difflib
    plus = minus = 0
    for ln in difflib.ndiff(a, b):
        if ln.startswith("+ "):
            plus += 1
        elif ln.startswith("- "):
            minus += 1
    return "%d lines" % len(a), "%d lines (+%d -%d)" % (len(b), plus, minus)


class Context:
    """What the ops act on. root = the --node; defn = the HDA definition being edited (or None)."""

    def __init__(self, root, defn=None, base_dirs=(), allow_delete=False, hda_mode=False):
        self.root, self.defn, self.allow_delete, self.hda_mode = root, defn, allow_delete, hda_mode
        self.base_dirs = [d for d in base_dirs if d]
        self.records, self.touched = [], []

    # -- lookup -----------------------------------------------------------------------------
    def node(self, rel, what="node"):
        import hou
        if rel in (None, "", "."):
            n = self.root
        elif rel.startswith("/"):
            n = hou.node(rel)
            if n is not None and not (n.path() + "/").startswith(self.root.path() + "/"):
                raise OpError("%s %s is outside --node %s" % (what, rel, self.root.path()))
        else:
            n = self.root.node(rel)
        if n is None:
            raise OpError("%s '%s' not found under %s" % (what, rel, self.root.path()))
        if not self.hda_mode and n != self.root and _inside_locked(n):
            raise OpError("%s '%s' is inside the locked HDA %s: edit its definition with "
                          "hb.py edit --hda <library>" % (what, rel, _locked_owner(n)))
        return n

    def rel(self, n):
        return "." if n == self.root else n.path()[len(self.root.path()) + 1:]

    def label(self, n):
        """Name used in changelog lines: the root's own name instead of '.'."""
        return n.name() if n == self.root else self.rel(n)

    def read_file(self, p):
        if os.path.isabs(p):
            cands = [p]
        else:
            cands = [os.path.join(d, p) for d in self.base_dirs]
        for c in cands:
            if os.path.exists(c):
                with open(c, "r", encoding="utf-8") as f:
                    return f.read()
        raise OpError("file '%s' not found (looked in %s)" % (p, ", ".join(cands)))

    def record(self, target, old, new, note=""):
        r = {"target": target, "old": old, "new": new}
        if note:
            r["note"] = note
        self.records.append(r)

    def hda_defn(self, what):
        if self.defn is None:
            raise OpError("%s needs an HDA definition: run hb.py edit --hda <library>" % what)
        return self.defn


def _inside_locked(n):
    try:
        return n.isInsideLockedHDA()
    except Exception:
        return False


def _locked_owner(n):
    p = n.parent()
    while p is not None:
        try:
            if p.type().definition() is not None and p.isLockedHDA():
                return "%s (%s)" % (p.path(), p.type().name())
        except Exception:
            pass
        p = p.parent()
    return "?"


def _parm(ctx, node, name):
    p = node.parm(name)
    if p is not None:
        return p, None
    pt = node.parmTuple(name)
    if pt is not None:
        return None, pt
    raise OpError("%s has no parm '%s'" % (ctx.rel(node), name))


def _old_value(p):
    rec = netinspect.parm_record(p)
    return ("=" + rec["expr"]) if "expr" in rec else rec["value"]


def _clear_expr(p):
    try:
        p.expression()
    except Exception:
        return
    p.deleteAllKeyframes()


def _set_scalar(p, v):
    t = netinspect._tname(p.parmTemplate())
    if t == "Menu" and isinstance(v, str):
        items = list(p.parmTemplate().menuItems())
        if v not in items:
            raise OpError("%s: '%s' is not a menu item (%s)" % (p.name(), v, ", ".join(items)))
        p.set(v)
        return
    if t == "Toggle":
        v = int(bool(v))
    p.set(v)


# ---------------------------------------------------------------------------------------- parms
def op_set_parm(ctx, op):
    n = ctx.node(op["node"])
    p, pt = _parm(ctx, n, op["parm"])
    v = op["value"]
    if p is not None:
        if isinstance(v, (list, tuple)):
            raise OpError("%s.%s is a single parm; value must not be a list" % (ctx.rel(n), op["parm"]))
        old = _old_value(p)
        _clear_expr(p)
        _set_scalar(p, v)
        ctx.record("%s.%s" % (ctx.label(n), op["parm"]), old, v)
    else:
        if not isinstance(v, (list, tuple)) or len(v) != len(pt):
            raise OpError("%s.%s has %d components; give a list of %d" % (ctx.rel(n), op["parm"], len(pt), len(pt)))
        old = [_old_value(x) for x in pt]
        for x in pt:
            _clear_expr(x)
        pt.set(tuple(v))
        ctx.record("%s.%s" % (ctx.label(n), op["parm"]), old, list(v))
    ctx.touched.append(n)


def op_set_expr(ctx, op):
    import hou
    n = ctx.node(op["node"])
    p, pt = _parm(ctx, n, op["parm"])
    if p is None:
        raise OpError("set_expr needs a single parm (e.g. 'tx', not 't')")
    lang = (op.get("language") or "hscript").lower()
    if lang not in ("hscript", "python"):
        raise OpError("language must be hscript or python")
    old = _old_value(p)
    p.setExpression(op["expr"], hou.exprLanguage.Python if lang == "python" else hou.exprLanguage.Hscript)
    ctx.record("%s.%s" % (ctx.label(n), op["parm"]), old, "=" + op["expr"], "%s expression" % lang)
    ctx.touched.append(n)


def _code_parm(ctx, n, name):
    if name:
        p = n.parm(name)
        if p is None:
            raise OpError("%s has no parm '%s'" % (ctx.rel(n), name))
        return p
    p = netinspect.default_code_parm(n)
    if p is None:
        raise OpError("%s (%s) has no code parm; name it with 'parm'" % (ctx.rel(n), n.type().name()))
    return p


def _get_code(p):
    try:
        return p.unexpandedString()
    except Exception:
        return p.eval()


def op_set_snippet(ctx, op):
    n = ctx.node(op["node"])
    p = _code_parm(ctx, n, op.get("parm"))
    new = op["code"] if "code" in op else ctx.read_file(op["file"])
    old = _get_code(p)
    p.set(new)
    a, b = _code_change(old, new)
    ctx.record("%s.%s" % (ctx.label(n), p.name()), a, b, "code replaced" + (" from " + op["file"] if "file" in op else ""))
    ctx.touched.append(n)


def op_replace_text(ctx, op):
    n = ctx.node(op["node"])
    p = _code_parm(ctx, n, op.get("parm"))
    old = _get_code(p)
    k = old.count(op["find"])
    want = op.get("count", 1)
    if k == 0:
        raise OpError("%s.%s: text to find does not occur: %s" % (ctx.rel(n), p.name(), short(op["find"])))
    if want and k != want:
        raise OpError("%s.%s: text occurs %d times, expected %d (make 'find' longer or set count)"
                      % (ctx.rel(n), p.name(), k, want))
    new = old.replace(op["find"], op["replace"])
    p.set(new)
    ctx.record("%s.%s" % (ctx.label(n), p.name()), short(op["find"]), short(op["replace"]), "text replaced")
    ctx.touched.append(n)


def replace_block_text(text, begin, end, body, begin_regex=False):
    """Replace from the line starting with `begin` (or matching regex) to the line starting with `end`,
    both included, by `body`. Returns (new_text, found)."""
    import re
    lines = text.splitlines(keepends=True)
    start = stop = None
    for i, ln in enumerate(lines):
        s = ln.strip()
        if start is None and (re.match(begin, s) if begin_regex else s.startswith(begin)):
            start = i
        elif start is not None and s.startswith(end):
            stop = i
            break
    if start is None or stop is None:
        return text, False
    if not body.endswith("\n"):
        body += "\n"
    return "".join(lines[:start]) + body + "".join(lines[stop + 1:]), True


def op_replace_block(ctx, op):
    n = ctx.node(op["node"])
    p = _code_parm(ctx, n, op.get("parm"))
    old = _get_code(p)
    new, found = replace_block_text(old, op["begin"], op["end"], op["text"], op.get("begin_regex", False))
    if not found:
        raise OpError("%s.%s: no block between '%s' and '%s'" % (ctx.rel(n), p.name(), op["begin"], op["end"]))
    if new == old:
        return
    p.set(new)
    a, b = _code_change(old, new)
    ctx.record("%s.%s" % (ctx.label(n), p.name()), a, b, "marked block replaced")
    ctx.touched.append(n)


# ---------------------------------------------------------------------------------------- nodes
def _box_of(n):
    try:
        return n.parentNetworkBox()
    except Exception:
        return None


def _find_box(parent, key):
    for b in parent.networkBoxes():
        if b.name() == key:
            return b
    for b in parent.networkBoxes():
        c = b.comment() or ""
        if c == key or c.split(" ")[0] == key:
            return b
    raise OpError("no network box '%s' in %s (boxes: %s)" % (key, parent.path(),
                  ", ".join("%s (%s)" % (b.name(), b.comment()) for b in parent.networkBoxes())))


def _rect(item):
    import hou
    pos = item.position()
    try:
        size = item.size()
    except Exception:
        size = hou.Vector2(1.0, 0.3)
    return pos[0], pos[1], pos[0] + size[0], pos[1] + size[1]


def grow_box(box, items, margin=0.2):
    """Make the box contain `items` without shrinking it. Uses setBounds: box.setPosition() would move
    every node inside the box (Houdini 22), setBounds only changes the frame."""
    import hou
    x0, y0, x1, y1 = _rect(box)
    nx0, ny0, nx1, ny1 = x0, y0, x1, y1
    for it in items:
        a0, b0, a1, b1 = _rect(it)
        nx0, ny0 = min(nx0, a0 - margin), min(ny0, b0 - margin)
        nx1, ny1 = max(nx1, a1 + margin), max(ny1, b1 + margin)
    if (nx0, ny0, nx1, ny1) != (x0, y0, x1, y1):
        box.setBounds(hou.BoundingRect(nx0, ny0, nx1, ny1))


def _occupied(parent, x, y, skip=None):
    for k in parent.children():
        if k is skip:
            continue
        px, py = k.position()
        if abs(px - x) < cv.GRID_X * 0.45 and abs(py - y) < cv.GRID_Y * 0.45:
            return True
    return False


def free_slot(parent, x, y, skip=None):
    """First free grid cell at (x, y), then to the right in steps of half a column."""
    for i in range(0, 40):
        cx = x + i * cv.GRID_X * 0.5
        if not _occupied(parent, cx, y, skip):
            return cx, y
    return x, y


def op_create_node(ctx, op):
    import hou
    parent = ctx.node(op.get("parent", "."), "parent")
    if parent.node(op["name"]) is not None:
        raise OpError("%s already has a node named '%s'" % (ctx.rel(parent) or ".", op["name"]))
    try:
        n = parent.createNode(op["type"], op["name"])
    except Exception as e:
        raise OpError("cannot create %s '%s' in %s: %s" % (op["type"], op["name"], parent.path(), e))
    if n.name() != op["name"]:
        n.setName(op["name"])
    after = parent.node(op["after"]) if op.get("after") else None
    if op.get("after") and after is None:
        raise OpError("after: no node '%s' in %s" % (op["after"], parent.path()))
    rewired = []
    if after is not None:
        only = parent.node(op["only_to"]) if op.get("only_to") else None
        for c in list(after.outputConnections()):
            dst = c.outputNode()
            if dst == n or dst.parent() != parent or c.outputIndex() != 0:
                continue
            if only is not None and dst != only:
                continue
            dst.setInput(c.inputIndex(), n)
            rewired.append("%s[%d]" % (dst.name(), c.inputIndex()))
        n.setInput(0, after)
    for i, src in enumerate(op.get("inputs") or []):
        if src is None:
            continue
        if after is not None and i == 0:
            raise OpError("create_node: input 0 comes from 'after'; put null first in 'inputs'")
        s = parent.node(src)
        if s is None:
            raise OpError("inputs: no node '%s' in %s" % (src, parent.path()))
        n.setInput(i, s)
    box = _find_box(parent, op["box"]) if op.get("box") else (_box_of(after) if after is not None else None)
    first_in = next((parent.node(s) for s in (op.get("inputs") or []) if s), None)
    if op.get("pos"):
        n.setPosition(hou.Vector2(*op["pos"]))
    elif after is not None or first_in is not None:
        # under the node it reads from; existing nodes are never moved, so step right if taken
        ax, ay = (after or first_in).position()
        n.setPosition(hou.Vector2(*free_slot(parent, ax, ay - cv.GRID_Y, skip=n)))
    elif box is not None and box.nodes():
        low = min(box.nodes(), key=lambda k: k.position()[1])
        n.setPosition(hou.Vector2(*free_slot(parent, low.position()[0], low.position()[1] - cv.GRID_Y, skip=n)))
    else:
        xs = [k.position()[0] for k in parent.children() if k != n] or [0.0]
        n.setPosition(hou.Vector2(*free_slot(parent, max(xs) + cv.GRID_X, 0.0, skip=n)))
    if op.get("color"):
        n.setColor(hou.Color(tuple(op["color"])))
    elif op.get("color_role"):
        n.setColor(hou.Color(cv.ROLE_COLORS[op["color_role"]]))
    if op.get("comment"):
        n.setComment(op["comment"])
        _show_comment(n)
    sub = Context(ctx.root, ctx.defn, ctx.base_dirs, ctx.allow_delete, ctx.hda_mode)
    rel = ctx.rel(n)
    for k, v in (op.get("parms") or {}).items():
        op_set_parm(sub, {"node": rel, "parm": k, "value": v})
    for k, e in (op.get("exprs") or {}).items():
        op_set_expr(sub, {"node": rel, "parm": k, "expr": e})
    if box is not None:
        was_empty = not box.nodes()
        box.addNode(n)
        if was_empty:
            box.fitAroundContents()          # an empty box has no layout to keep
        else:
            grow_box(box, [n])
    if op.get("display"):
        n.setDisplayFlag(True)
        if hasattr(n, "setRenderFlag"):
            n.setRenderFlag(True)
    note = "after %s" % op["after"] if after is not None else ""
    if rewired:
        note += ", feeds " + ", ".join(rewired)
    if box is not None:
        note += ", box %s" % box.name()
    ctx.record(rel, None, "new %s" % op["type"], note.strip(", "))
    ctx.records += sub.records
    ctx.touched.append(n)


def op_connect(ctx, op):
    dst = ctx.node(op["to"])
    src = ctx.node(op["from"])
    i, o = int(op.get("input", 0)), int(op.get("output", 0))
    old = dst.inputs()[i].name() if i < len(dst.inputs()) and dst.inputs()[i] is not None else None
    dst.setInput(i, src, o)
    ctx.record("%s input %d" % (ctx.label(dst), i), old, "%s[%d]" % (src.name(), o))
    ctx.touched.append(dst)


def op_disconnect(ctx, op):
    dst = ctx.node(op["to"])
    i = int(op.get("input", 0))
    ins = dst.inputs()
    old = ins[i].name() if i < len(ins) and ins[i] is not None else None
    if old is None:
        raise OpError("%s input %d is not connected" % (ctx.rel(dst), i))
    dst.setInput(i, None)
    ctx.record("%s input %d" % (ctx.label(dst), i), old, None)
    ctx.touched.append(dst)


def op_rename(ctx, op):
    n = ctx.node(op["node"])
    if n.parent().node(op["name"]) is not None:
        raise OpError("a node named '%s' already exists" % op["name"])
    old = n.name()
    n.setName(op["name"])
    ctx.record(ctx.rel(n), old, op["name"], "renamed")


def op_delete_node(ctx, op):
    if not ctx.allow_delete:
        raise OpError("delete_node refused: needs --allow-delete (and the user's explicit OK)")
    n = ctx.node(op["node"])
    if n == ctx.root:
        raise OpError("cannot delete the --node root itself")
    rel, typ = ctx.rel(n), n.type().name()
    src = n.inputs()[0] if op.get("bridge") and n.inputs() else None
    outs = [(c.outputNode(), c.inputIndex()) for c in n.outputConnections()] if op.get("bridge") else []
    n.destroy()
    for dst, i in outs:
        dst.setInput(i, src)
    ctx.record(rel, typ, None, "deleted" + (" (wires bridged)" if outs else ""))


def op_move_node(ctx, op):
    import hou
    n = ctx.node(op["node"])
    old = [round(x, 3) for x in n.position()]
    pos = op["pos"] if "pos" in op else [old[0] + op["by"][0], old[1] + op["by"][1]]
    n.setPosition(hou.Vector2(*pos))
    box = _box_of(n)
    if box is not None:
        grow_box(box, [n])
    ctx.record("%s pos" % ctx.label(n), old, [round(x, 3) for x in pos])


def op_set_flag(ctx, op):
    n = ctx.node(op["node"])
    fn = getattr(n, FLAGS[op["flag"]], None)
    if fn is None:
        raise OpError("%s has no %s flag" % (ctx.rel(n), op["flag"]))
    fn(bool(op["value"]))
    ctx.record("%s flag %s" % (ctx.label(n), op["flag"]), None, bool(op["value"]))
    ctx.touched.append(n)


def _show_comment(n):
    import hou
    try:
        n.setGenericFlag(hou.nodeFlag.DisplayComment, True)
    except Exception:
        pass


def _sticky(parent, name):
    for s in parent.stickyNotes():
        if s.name() == name:
            return s
    return None


def op_set_color(ctx, op):
    import hou
    if op.get("color"):
        rgb = tuple(op["color"])
    elif op.get("color_role"):
        rgb = cv.ROLE_COLORS.get(op["color_role"]) or cv.BOX_COLORS.get(op["color_role"])
        if rgb is None:
            raise OpError("unknown color_role '%s'" % op["color_role"])
    else:
        raise OpError("set_color needs color or color_role")
    if "node" in op:
        item, label = ctx.node(op["node"]), op["node"]
    elif "box" in op:
        parent, key = _split_item(ctx, op["box"])
        item, label = _find_box(parent, key), op["box"]
    else:
        parent, key = _split_item(ctx, op["sticky"])
        item, label = _sticky(parent, key), op["sticky"]
        if item is None:
            raise OpError("no sticky note '%s'" % op["sticky"])
    old = [round(x, 3) for x in item.color().rgb()]
    item.setColor(hou.Color(rgb))
    ctx.record("%s color" % label, old, list(rgb))


def _split_item(ctx, ref):
    """'subnet/boxname' -> (subnet node, 'boxname'); 'boxname' -> (root, 'boxname')."""
    if "/" in ref:
        p, k = ref.rsplit("/", 1)
        return ctx.node(p, "parent"), k
    return ctx.root, ref


def _check_box_comment(text):
    """Houdini 22 cannot save a network box whose comment holds ';' (updateFromNode / matchCurrentDefinition report
    'Network box save failed' and the box comes back with its name as comment and wrong bounds)."""
    if ";" in (text or ""):
        raise OpError("a network box comment must not contain ';' (Houdini cannot save the box): %r" % text)


def op_set_comment(ctx, op):
    if "node" in op:
        n = ctx.node(op["node"])
        old = n.comment()
        n.setComment(op["text"])
        if op.get("show", True):
            _show_comment(n)
        ctx.record("%s comment" % ctx.label(n), old, op["text"])
    else:
        parent, key = _split_item(ctx, op["box"])
        b = _find_box(parent, key)
        old = b.comment()
        _check_box_comment(op["text"])
        b.setComment(op["text"])
        ctx.record("box %s comment" % b.name(), old, op["text"])


def op_set_sticky_text(ctx, op):
    import hou
    parent = ctx.node(op.get("parent", "."), "parent")
    s = _sticky(parent, op["sticky"])
    old = None
    if s is None:
        if not op.get("create"):
            raise OpError("no sticky note '%s' in %s (set create: true to add one)" % (op["sticky"], parent.path()))
        s = parent.createStickyNote(op["sticky"])
        s.setPosition(hou.Vector2(*(op.get("pos") or (0.0, 3.0))))
        s.setSize(hou.Vector2(*(op.get("size") or (8.0, 2.5))))
    else:
        old = s.text()
    s.setText(op["text"])
    ctx.record("sticky %s" % op["sticky"], short(old) if old is not None else None, short(op["text"]))


def op_create_box(ctx, op):
    import hou
    parent = ctx.node(op.get("parent", "."), "parent")
    if any(b.name() == op["name"] for b in parent.networkBoxes()):
        raise OpError("a network box '%s' already exists" % op["name"])
    b = parent.createNetworkBox(op["name"])
    if op.get("comment"):
        _check_box_comment(op["comment"])
        b.setComment(op["comment"])
    rgb = op.get("color") or cv.BOX_COLORS.get(op.get("family", ""), None)
    if rgb:
        b.setColor(hou.Color(tuple(rgb)))
    nodes = []
    for name in op.get("nodes") or []:
        n = parent.node(name)
        if n is None:
            raise OpError("create_box: no node '%s'" % name)
        nodes.append(n)
        b.addNode(n)
    if nodes:
        b.fitAroundContents()
    ctx.record("box %s" % op["name"], None, op.get("comment", ""), "new box with %d nodes" % len(nodes))


def op_add_to_box(ctx, op):
    parent = ctx.node(op.get("parent", "."), "parent")
    b = _find_box(parent, op["box"])
    was_empty = not b.nodes()
    nodes = []
    for name in op["nodes"]:
        n = parent.node(name)
        if n is None:
            raise OpError("add_to_box: no node '%s'" % name)
        b.addNode(n)
        nodes.append(n)
    if was_empty:
        b.fitAroundContents()
    else:
        grow_box(b, nodes)
    ctx.record("box %s" % b.name(), None, "+ " + " ".join(op["nodes"]))


def op_change_type(ctx, op):
    import hou
    n = ctx.node(op["node"])
    old_type = n.type().name()
    before = set(netinspect.node_parms(n))
    rel = ctx.rel(n)
    nt = hou.nodeType(n.type().category(), op["type"])
    if nt is None:
        raise OpError("no node type %s in category %s (install its library: --otl / otl_paths)"
                      % (op["type"], n.type().category().name()))
    is_hda = nt.definition() is not None
    # an HDA instance must take its contents from the new definition, not keep the old ones unlocked
    keep = op.get("keep_contents", not is_hda)
    try:
        new = n.changeNodeType(op["type"], keep_name=True, keep_parms=op.get("keep_parms", True),
                               keep_network_contents=keep, force_change_on_node_type_match=False)
    except hou.Error as e:
        raise OpError("change_type %s -> %s failed: %s" % (rel, op["type"], e))
    if new is None or new.type().name() != op["type"]:
        raise OpError("change_type %s -> %s did not change the type" % (rel, op["type"]))
    if is_hda and not keep:
        try:
            if not new.isLockedHDA():
                new.matchCurrentDefinition()
        except hou.Error:
            pass
    lost = sorted(p for p in before if new.parm(p) is None and new.parmTuple(p) is None)
    ctx.record("%s type" % rel, old_type, op["type"], ("parms not on the new type: " + ", ".join(lost)) if lost else "")
    ctx.touched.append(new)


# ---------------------------------------------------------------------------------------- HDA
def _parm_owner(ctx, op):
    """(target node, definition or None). In --hda mode the HDA root edits its definition; elsewhere the
    parm becomes a spare parm of the node."""
    n = ctx.node(op.get("node", "."))
    if ctx.defn is not None and n == ctx.root:
        return n, ctx.defn
    if ctx.hda_mode and n == ctx.root:
        return n, ctx.hda_defn("HDA parm")
    return n, None


def _ptg(n, defn):
    return defn.parmTemplateGroup() if defn is not None else n.parmTemplateGroup()


def _set_ptg(n, defn, ptg):
    if defn is not None:
        defn.setParmTemplateGroup(ptg)
    else:
        n.setParmTemplateGroup(ptg)


def op_add_hda_parm(ctx, op):
    import hou
    from .parms import ParmSpec, _template
    n, defn = _parm_owner(ctx, op)
    ptg = _ptg(n, defn)
    if ptg.find(op["name"]) is not None:
        raise OpError("parm '%s' already exists" % op["name"])
    default = op.get("default")
    if default is None:
        default = {"float": 0.0, "int": 0, "toggle": 0, "menu": 0, "string": "", "color": (0.5, 0.5, 0.5)}.get(op["type"])
    spec = ParmSpec(op.get("folder") or "", op["name"], op.get("label") or op["name"].replace("_", " ").title(),
                    op["type"], default, op.get("lo"), op.get("hi"), op.get("menu"), op.get("help", ""),
                    op.get("callback"), op.get("menu_script"))
    try:
        t = _template(hou, spec)
    except ValueError as e:
        raise OpError(str(e))
    if op.get("after_parm"):
        ref = ptg.find(op["after_parm"])
        if ref is None:
            raise OpError("after_parm: no parm '%s'" % op["after_parm"])
        ptg.insertAfter(ref, t)
    elif op.get("folder"):
        folder = ptg.findFolder(op["folder"])
        if folder is None:
            ptg.append(hou.FolderParmTemplate(op["folder"].lower().replace(" ", "_"), op["folder"],
                                              parm_templates=[t], folder_type=hou.folderType.Tabs))
        else:
            ptg.appendToFolder(folder, t)
    else:
        ptg.append(t)
    _set_ptg(n, defn, ptg)
    where = "HDA interface" if defn is not None else "spare parm on %s" % ctx.rel(n)
    ctx.record("parm %s" % op["name"], None, "%s %s default %s" % (op["type"], where, short(default)),
               ("folder " + op["folder"]) if op.get("folder") else "")
    ctx.touched.append(n)


def op_set_hda_parm(ctx, op):
    n, defn = _parm_owner(ctx, op)
    ptg = _ptg(n, defn)
    t = ptg.find(op["name"])
    if t is None:
        raise OpError("no parm '%s' in the interface" % op["name"])
    changes = []
    for key, getter, setter in (("label", "label", "setLabel"), ("help", "help", "setHelp"),
                                ("lo", "minValue", "setMinValue"), ("hi", "maxValue", "setMaxValue"),
                                ("callback", "scriptCallback", "setScriptCallback")):
        if key in op:
            old = getattr(t, getter)()
            getattr(t, setter)(op[key])
            changes.append((key, old, op[key]))
    if "menu" in op:
        old = list(t.menuLabels())
        t.setMenuItems([str(i) for i in range(len(op["menu"]))])
        t.setMenuLabels(list(op["menu"]))
        changes.append(("menu", old, op["menu"]))
    if "default" in op:
        old = t.defaultValue()
        d = op["default"]
        tn = netinspect._tname(t)
        if tn in ("Float", "Int", "String"):
            d = tuple(d) if isinstance(d, (list, tuple)) else (d,)
        t.setDefaultValue(d)
        changes.append(("default", list(old) if isinstance(old, tuple) else old, op["default"]))
    if not changes:
        raise OpError("set_hda_parm %s: nothing to change" % op["name"])
    ptg.replace(op["name"], t)
    _set_ptg(n, defn, ptg)
    for key, old, new in changes:
        ctx.record("parm %s %s" % (op["name"], key), old, new, "HDA interface" if defn is not None else "spare parm")
    ctx.touched.append(n)


def op_set_section(ctx, op):
    defn = ctx.hda_defn("set_section")
    text = op["text"] if "text" in op else ctx.read_file(op["file"])
    old = defn.sections().get(op["section"])
    old_txt = None
    if old is not None:
        old_txt, _ = netinspect.section_text(old)
    defn.addSection(op["section"], text)
    if op["section"] in PY_SECTIONS:
        try:
            defn.setExtraFileOption(op["section"] + "/IsPython", True)
        except Exception:
            pass
    if old is None:
        ctx.record("section %s" % op["section"], None, "%d lines" % len(text.splitlines()), "new section")
    else:
        a, b = _code_change(old_txt or "", text)
        ctx.record("section %s" % op["section"], a, b)


def op_remove_section(ctx, op):
    if not ctx.allow_delete:
        raise OpError("remove_section refused: needs --allow-delete")
    defn = ctx.hda_defn("remove_section")
    sec = defn.sections().get(op["section"])
    if sec is None:
        raise OpError("no section '%s'" % op["section"])
    defn.removeSection(op["section"])
    ctx.record("section %s" % op["section"], "present", None, "removed")


HANDLERS = {name: globals()["op_" + name] for name in OPS}


def apply(ctx, ops):
    """Apply ops in order. Raises OpError("op <i> <kind>: ...") on the first failure."""
    import hou
    for i, op in enumerate(ops):
        first = len(ctx.records)
        try:
            HANDLERS[op["op"]](ctx, op)
        except OpError as e:
            raise OpError("op %d %s: %s" % (i, op["op"], e))
        except hou.Error as e:
            raise OpError("op %d %s: Houdini refused: %s" % (i, op["op"], getattr(e, "instanceMessage", lambda: e)()))
        except Exception as e:
            raise OpError("op %d %s: %s: %s" % (i, op["op"], type(e).__name__, e))
        for r in ctx.records[first:]:
            r["op"] = i
            if op.get("why"):
                r["why"] = op["why"]
    return ctx.records
