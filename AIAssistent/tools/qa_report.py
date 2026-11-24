"""Mesh QA table for every preset: the 1.0 output (Game-Ready Output off) against the game-ready output (hython).

  hython tools/qa_report.py <project_root> [--out docs/mesh_qa.json] [preset ...]

For each presets/<name>.json a generator node is created in an empty scene (nothing is saved), the preset is
applied, and hbuild/meshqa.py reads OUT_QA twice: with gameready = 0 (baseline: what the generator made before
the game-ready layer) and with the preset's own value. Also compares the bounding boxes (the game-ready layer may
change surface quality only: the size must stay within 1 %).
Prints one line per preset and merges the results into the JSON (run it for one preset per process on a machine
that should not be loaded fully; HB_CPU_SHARE=0.7 caps the threads, see hbuild/polite.py).
"""
import glob
import json
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import hou                                                   # noqa: E402
from hbuild import presets as PR, meshqa, polite             # noqa: E402
from hbuild.generators import building                       # noqa: E402

KEYS = ("qa_runaway", "qa_open", "qa_nonmanifold", "qa_zero_area", "qa_concave", "qa_zfight", "qa_backtoback", "qa_unbevelled",
        "qa_no_material", "qa_zero_uv", "qa_far", "qa_buried", "qa_ngon")
N_ERR = 11                                                   # the first N_ERR keys are error classes


def measure(node):
    t0 = time.time()
    rep = meshqa.check(node)
    g = node.geometry(2)                                     # HIGH
    bb = g.boundingBox()
    st = rep["stats"]
    return {"stats": {k: st.get(k, 0) for k in KEYS}, "errors": len(rep["errors"]),
            "error_faces": sum(st.get(k, 0) for k in KEYS[:N_ERR]), "faces": st.get("faces_unpacked"),
            "tris": st.get("tris_unpacked"), "instances": st.get("packed_instances"),
            "creases": st.get("qa_crease", 0),               # counted, not an error (see meshqa.INFO)
            "hidden": st.get("qa_hidden", 0), "thin": st.get("qa_thin", 0),
            "bevel_m": st.get("qa_bevel_m"), "unbev_m": st.get("qa_unbev_m"), "thin_m": st.get("qa_thin_m"),
            "bevel_share": st.get("bevel_share"), "coarse": st.get("qa_coarse", 0), "coarse_m": st.get("qa_coarse_m"),
            "hidden_by_class": {k[10:]: v for k, v in st.items() if k.startswith("qa_hidden_") and v},
            "size": [round(v, 3) for v in bb.sizevec()], "texel": {k[6:]: v for k, v in st.items() if k.startswith("texel_")},
            "node_errors": list(node.errors())[:2], "seconds": round(time.time() - t0, 1)}


def main():
    polite.apply()                                           # HB_CPU_SHARE=0.7 -> 70 % of the threads, low priority
    args = sys.argv[1:]
    root = args[0]
    out = os.path.join(os.path.dirname(HERE), "docs", "mesh_qa.json")      # AIAssistent/docs
    names = []
    i = 1
    while i < len(args):
        if args[i] == "--out":
            out = args[i + 1]
            i += 2
        else:
            names.append(args[i])
            i += 1
    hda = os.path.join(root, "hda", "bldg_building_generator.hda").replace("\\", "/")
    res = {}
    for f in sorted(glob.glob(os.path.join(root, "presets", "*.json"))):
        name = os.path.splitext(os.path.basename(f))[0]
        if names and name not in names:
            continue
        hou.hipFile.clear(suppress_save_prompt=True)
        hou.hda.installFile(hda)                             # clearing the scene drops session-installed assets
        geo = hou.node("/obj").createNode("geo", name)
        node = geo.createNode(building.TYPE_NAME, "generator")
        preset = PR.load_file(f)
        PR.apply_values(node, preset.get("parms", {}))
        want = node.parm("gameready").eval()
        node.parm("gameready").set(0)
        base = measure(node)
        node.parm("gameready").set(want)
        now = measure(node) if want else base
        dsize = max(abs(a - b) / max(b, 1e-6) for a, b in zip(now["size"], base["size"]))
        res[name] = {"gameready": want, "baseline": base, "now": now, "size_change": round(dsize, 4)}
        print("%-26s gr=%d  error faces %6d -> %6d   runaway %d->%d  open %d->%d  nonman %d->%d  zero %d->%d  concave %d->%d  "
              "zfight %d->%d  back %d->%d  unbev %d->%d | buried %d->%d  tris %s->%s  tiles %s  size %+.2f%%  %ss" % (
                  name, want, base["error_faces"], now["error_faces"],
                  *[v for k in KEYS[:8] for v in (base["stats"][k], now["stats"][k])],
                  base["stats"]["qa_buried"], now["stats"]["qa_buried"], base["tris"], now["tris"], now["instances"],
                  dsize * 100, now["seconds"]), flush=True)
        if now["node_errors"]:
            print("   node errors:", now["node_errors"])
    # merge into the JSON, so the presets can be measured one process at a time (memory is freed in between)
    old = {}
    if os.path.exists(out):
        try:
            old = json.load(open(out, encoding="utf-8"))
        except ValueError:
            old = {}
    old.update(res)
    with open(out, "w", encoding="utf-8") as fh:
        json.dump(old, fh, indent=1)
    print("written", out, len(old), "presets")


if __name__ == "__main__":
    main()
