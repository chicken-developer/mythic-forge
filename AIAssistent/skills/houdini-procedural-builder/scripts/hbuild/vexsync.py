"""Shared VEX helpers, option B of the skill (`hb.py vex-sync`).

Houdini 22.0.368 cannot `#include` from an HDA section (`opdef:..?helpers.vfl` fails to compile in a
wrangle); an include from a folder on HOUDINI_VEX_PATH works, but then every Houdini that cooks the HDA
(GUI, hython, Houdini Engine in Unreal) needs that environment. So each wrangle keeps its own copy of the
helpers between two marker lines, and vex-sync rewrites only that block in every wrangle of an HDA:

    // --- hbuild helpers v<version> ---
    ...helpers...
    // --- end helpers ---

Everything outside the markers stays as it is. Blocks written by hbuild 0.1
(`// ===== hbuild shared helpers ...` / `// ===== end helpers =====`) are recognised and converted.
"""
import hashlib
import os
import re

BEGIN = "// --- hbuild helpers v%s ---"
END = "// --- end helpers ---"
BEGIN_RX = r"^// (--- hbuild helpers v\S* ---|===== hbuild shared helpers.*)$"
OLD_END = "// ===== end helpers"
_STRIP = re.compile(r"^// (--- hbuild helpers v\S* ---|--- end helpers ---|===== hbuild shared helpers.*|===== end helpers.*)$")


def helper_body(path):
    with open(path, "r", encoding="utf-8") as f:
        lines = f.read().splitlines()
    return "\n".join(ln for ln in lines if not _STRIP.match(ln.strip())).strip("\n") + "\n"


def version_of(body):
    return hashlib.md5(body.encode("utf-8")).hexdigest()[:8]


def wrap(body, version=None):
    return "%s\n%s%s\n" % (BEGIN % (version or version_of(body)), body, END)


def plan_ops(root, body, version=None):
    """replace_block ops for every code parm under root that holds a helpers block."""
    from . import netinspect
    block = wrap(body, version)
    data = netinspect.inspect(root)
    ops = []
    for n in data["nodes"]:
        for parm, txt in (n.get("code") or {}).items():
            lines = [ln.strip() for ln in txt.splitlines()]
            if not any(re.match(BEGIN_RX, ln) for ln in lines):
                continue
            end = END if END in lines else OLD_END
            if txt.find(block.strip("\n")) >= 0:
                continue                                  # already current
            ops.append({"op": "replace_block", "node": n["path"], "parm": parm, "begin": BEGIN_RX,
                        "begin_regex": True, "end": end, "text": block})
    return ops


def default_helpers(cfg):
    p = cfg.resolve(cfg["vex_helpers"]) if cfg.get("vex_helpers") else None
    if p and os.path.exists(p):
        return p
    return os.path.join(os.path.dirname(__file__), "generators", "building", "vex", "_helpers.vfl")
