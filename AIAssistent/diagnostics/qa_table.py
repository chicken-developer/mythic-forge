"""python qa_table.py: markdown table, previous game-ready QA (temp/hbuild/mesh_qa_prev.json) -> now (docs/mesh_qa.json)."""
import json
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
prev = json.load(open(os.path.join(ROOT, "temp", "hbuild", "mesh_qa_prev.json"), encoding="utf-8"))
now = json.load(open(os.path.join(ROOT, "docs", "mesh_qa.json"), encoding="utf-8"))
cols = (("unbevelled", "qa_unbevelled"), ("zero-area", "qa_zero_area"), ("face-to-face", "qa_backtoback"),
        ("concave", "qa_concave"), ("z-fight", "qa_zfight"), ("open", "qa_open"), ("non-manifold", "qa_nonmanifold"))
print("| preset | errors (all groups) | " + " | ".join(c for c, _ in cols) + " | creases | triangles | size % |")
print("|---|---|" + "---|" * (len(cols) + 3))
tp = tn = 0
for name in sorted(now, key=lambda n: (not n.startswith("med_"), n)):
    a, b = prev.get(name, {}).get("now"), now[name]["now"]
    if not a:
        continue
    if not now[name].get("gameready"):
        continue
    tp += a["error_faces"]
    tn += b["error_faces"]
    print("| %s | %d -> %d | %s | %s | %d -> %d | %+.2f |" % (
        name, a["error_faces"], b["error_faces"],
        " | ".join("%d -> %d" % (a["stats"].get(k, 0), b["stats"].get(k, 0)) for _, k in cols),
        b.get("creases", 0), a["tris"], b["tris"], 100.0 * now[name].get("size_change", 0)))
print("| total | %d -> %d |" % (tp, tn))
