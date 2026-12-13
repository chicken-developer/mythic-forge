"""Stable text form of a network (`hb.py snapshot`), so that `git diff` / `diff()` can review a change.

hip and hda files are binary (or noisy), so this text is the review copy of every change:
one block per node sorted by path, one line per fact, parms sorted by name, code verbatim
(each line prefixed with "| "), HDA interface and text sections (PythonModule, Help ...) included.
Cook errors / warnings are left out on purpose: they depend on what was cooked, not on the file.
"""
import difflib
import json

from . import netinspect


def _fmt(v):
    if isinstance(v, float):
        return repr(round(v, 6))
    if isinstance(v, str):
        return json.dumps(v, ensure_ascii=False)
    return json.dumps(v, ensure_ascii=False, sort_keys=True)


def _xy(v):
    return " ".join("%.2f" % x for x in v)


def _rgb(v):
    return " ".join("%.3f" % x for x in v)


def _block(lines, text):
    for ln in (text or "").splitlines() or [""]:
        lines.append("| " + ln)


def to_text(data):
    L = ["# hbuild snapshot (hbuild %s)" % data.get("hbuild", "?"),
         "# root: %s   type: %s" % (data["root"], data["type"]), ""]
    h = data.get("hda")
    if h:
        L.append("== hda %s" % h["type"])
        for k in ("label", "version", "min_inputs", "max_inputs"):
            if k in h:
                L.append("%s: %s" % (k, h[k]))
        if "library" in h:
            L.append("library: %s" % h["library"].rsplit("/", 1)[-1])
        iface = h.get("interface")
        if isinstance(iface, list):
            L.append("-- interface")
            for t in iface:
                head = "%s%s  %s" % ((t["folder"] + "/") if t["folder"] else "", t["name"], t["type"])
                rest = ["%s=%s" % (k, _fmt(t[k])) for k in sorted(t) if k not in ("folder", "name", "type")]
                L.append("  ".join([head] + rest))
        for name, txt in sorted(h.get("sections", {}).items()):
            L.append("-- section %s" % name)
            if isinstance(txt, dict):
                L.append("binary: %s" % txt.get("binary"))
            else:
                _block(L, txt)
        L.append("")
    for n in data["nodes"]:
        L.append("== node %s" % n["path"])
        L.append("type: %s" % n["type"])
        L.append("pos: %s" % _xy(n["pos"]))
        L.append("color: %s" % _rgb(n["color"]))
        if n.get("box"):
            L.append("box: %s" % n["box"])
        if n.get("comment"):
            L.append("comment: %s" % _fmt(n["comment"]))
        if n.get("flags"):
            L.append("flags: %s" % " ".join(sorted(n["flags"])))
        if n.get("locked_hda"):
            L.append("locked_hda: %s" % n.get("library", "?"))
        for i in n.get("inputs", []):
            L.append("input %d <- %s[%d]" % (i["input"], i["from"], i["output"]))
        for name, rec in n.get("parms", {}).items():
            if "expr" in rec:
                L.append("parm %s = %s   (%s expr; value %s)" % (name, _fmt(rec["expr"]), rec["lang"],
                                                                 _fmt(rec["value"])))
            else:
                L.append("parm %s = %s" % (name, _fmt(rec["value"])))
            if rec.get("keys"):
                L.append("parm %s keyframes: %d" % (name, rec["keys"]))
        if n.get("spare"):
            L.append("spare: %s" % " ".join(n["spare"]))
        for name, txt in sorted(n.get("code", {}).items()):
            L.append("code %s:" % name)
            _block(L, txt)
        L.append("")
    for b in data["boxes"]:
        L.append("== box %s/%s" % (b["parent"], b["name"]))
        L.append("comment: %s" % _fmt(b["comment"]))
        L.append("color: %s" % _rgb(b["color"]))
        if "pos" in b:
            L.append("pos: %s  size: %s" % (_xy(b["pos"]), _xy(b["size"])))
        if b.get("minimized"):
            L.append("minimized")
        L.append("nodes: %s" % " ".join(b["nodes"]))
        L.append("")
    for s in data["stickies"]:
        L.append("== sticky %s/%s" % (s["parent"], s["name"]))
        if "pos" in s:
            L.append("pos: %s  size: %s" % (_xy(s["pos"]), _xy(s["size"])))
        if "color" in s:
            L.append("color: %s" % _rgb(s["color"]))
        _block(L, s["text"])
        L.append("")
    return "\n".join(L).rstrip("\n") + "\n"


def take(root, depth=-1, all_sections=False):
    return to_text(netinspect.inspect(root, depth, all_sections))


def write(path, text):
    import os
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


def diff(before, after, name_a="before", name_b="after", context=1):
    """Unified diff of two snapshot texts (list of lines, no trailing newlines)."""
    return [ln.rstrip("\n") for ln in difflib.unified_diff(before.splitlines(), after.splitlines(),
                                                             name_a, name_b, n=context, lineterm="")]


def _headers(lines):
    out, cur = [], None
    for ln in lines:
        if ln.startswith("== "):
            cur = ln[3:]
        out.append(cur)
    return out


def changed_blocks(before, after):
    """Names of the '== ...' blocks (node / box / sticky / hda) whose lines differ."""
    a, b = before.splitlines(), after.splitlines()
    ha, hb = _headers(a), _headers(b)
    blocks = set()
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal":
            continue
        # blank separator lines are ignored: an inserted block often shifts one onto its neighbour
        blocks.update(h for h, ln in zip(ha[i1:i2], a[i1:i2]) if h and ln.strip())
        blocks.update(h for h, ln in zip(hb[j1:j2], b[j1:j2]) if h and ln.strip())
    return sorted(blocks)
