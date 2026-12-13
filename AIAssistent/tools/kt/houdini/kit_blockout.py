"""Blockouts of the kit modules for Maya (run with hython):

    hython tools/houdini/kit_blockout.py [kit_id ...]

Opens kit/source/med_town/med_town_blockout.hip (nothing is saved) and presses the ROPs of every kit (or the
named ones): 'blockout' (every solid as its own mesh, named <level>__<mat_id>__<part>, in cm) and 'proxy' (the
bounding box), at the paths of the manifest. Then: mayapy tools/maya/kit_cleanup.py.
"""
import os
import sys

import hou

sys.path.insert(0, os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")))
import ktpaths  # noqa: E402
ROOT = ktpaths.ASSETS
wanted = [a for a in sys.argv[1:] if not a.startswith("-")]
hou.hipFile.load(ROOT + "/kit/source/med_town/med_town_blockout.hip", suppress_save_prompt=True, ignore_load_warnings=True)
count = 0
for obj in hou.node("/obj").children():
    if wanted and obj.name() not in wanted:
        continue
    for node in obj.children():
        if node.type().name() in ("rop_fbx", "rop_geometry") and node.name().startswith("export_"):
            os.makedirs(os.path.dirname(node.evalParm("sopoutput")), exist_ok=True)
            node.parm("execute").pressButton()
            ok = os.path.exists(node.evalParm("sopoutput"))
            count += 1 if ok else 0
            if not ok or node.errors():
                print("FAILED", node.path(), node.errors())
                sys.exit(1)
print("written: %d files" % count)
