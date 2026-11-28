#!/usr/bin/env hython
"""hb.py - read-only checks of the hbuild toolkit. Run with Houdini's hython.

  hython hb.py env
  hython hb.py validate --hip hip/building_master.hip --node /obj/building/generator
  hython hb.py netdump --hip hip/building_master.hip --node /obj/building/generator --out network.json
  hython hb.py apicheck --out docs/_apicheck.json      # check hou API assumptions on this Houdini
  hython hb.py inspect --hip X.hip --out X_dump.json   # read-only deep dump of an existing hip

The commands that built the 2.0 generator and wrote hips from it (generator, asset, regress, selftest, docs) were
removed on 2026-11-26 with that source: the buildings are the master hip now (hbuild/master.py), see master_hip.py.
Every command prints a JSON summary on the last line (easy for Claude to parse).
"""
import argparse
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

from hbuild import VERSION                                  # noqa: E402
from hbuild import netdump, validate, polite, master       # noqa: E402

polite.apply()                                 # HB_CPU_SHARE=0.7 -> below-normal priority, 70 % of the threads


def _abs(p):
    return os.path.abspath(p).replace("\\", "/")


def _summary(d):
    print(json.dumps(d))


def cmd_env(a):
    import hou
    _summary({"hbuild": VERSION, "houdini": hou.applicationVersionString(), "python": sys.version.split()[0],
              "hip": hou.hipFile.path(), "master": master.FILE, "generator": master.GEN})


def cmd_validate(a):
    import hou
    hou.hipFile.load(_abs(a.hip), suppress_save_prompt=True, ignore_load_warnings=True)
    rep = validate.check(hou.node(a.node))
    _summary({"ok": not rep["errors"], **rep})


def cmd_netdump(a):
    import hou
    hou.hipFile.load(_abs(a.hip), suppress_save_prompt=True, ignore_load_warnings=True)
    netdump.write(hou.node(a.node), _abs(a.out))
    _summary({"ok": True, "out": _abs(a.out)})


def cmd_apicheck(a):
    from hbuild import apicheck
    import hou
    hou.hipFile.clear(suppress_save_prompt=True)
    res = apicheck.run_all()
    os.makedirs(os.path.dirname(_abs(a.out)), exist_ok=True)
    with open(_abs(a.out), "w", encoding="utf-8") as f:
        json.dump(res, f, indent=1)
    _summary({"ok": res["ok"], "out": _abs(a.out), "houdini": res["houdini"],
              "failed": [r["call"] for r in res["results"] if not r["ok"]]})


def cmd_inspect(a):
    """Read-only: loads the hip, dumps it, never saves (hipFile.clear at the end)."""
    import hou
    from hbuild import inspect_hip
    hou.hipFile.load(_abs(a.hip), suppress_save_prompt=True, ignore_load_warnings=True)
    os.makedirs(os.path.dirname(_abs(a.out)), exist_ok=True)
    r = inspect_hip.write(_abs(a.out), roots=tuple(a.roots), cook=not a.no_cook)
    hou.hipFile.clear(suppress_save_prompt=True)
    _summary({"ok": True, "out": _abs(a.out), **r})


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest="cmd", required=True)
    sp.add_parser("env").set_defaults(fn=cmd_env)
    p = sp.add_parser("validate"); p.set_defaults(fn=cmd_validate)
    p.add_argument("--hip", required=True); p.add_argument("--node", required=True)
    p = sp.add_parser("netdump"); p.set_defaults(fn=cmd_netdump)
    p.add_argument("--hip", required=True); p.add_argument("--node", required=True); p.add_argument("--out", required=True)
    p = sp.add_parser("apicheck"); p.set_defaults(fn=cmd_apicheck)
    p.add_argument("--out", required=True)
    p = sp.add_parser("inspect"); p.set_defaults(fn=cmd_inspect)
    p.add_argument("--hip", required=True); p.add_argument("--out", required=True)
    p.add_argument("--roots", nargs="+", default=["/obj"]); p.add_argument("--no-cook", action="store_true")
    a = ap.parse_args(argv)
    a.fn(a)


if __name__ == "__main__":
    main()
