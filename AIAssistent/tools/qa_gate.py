"""Production gate over AIAssistent/docs/mesh_qa.json (plain Python).

  python tools/qa_gate.py <project_root> [--md]

Reads tools/qa_gate.json (limits) and ../docs/mesh_qa.json next to this folder (written by tools/qa_report.py;
<project_root> = Assets is kept as an argument for the other tools' sake). For every game-ready
preset: PASS / FAIL, the classes over their limit, the bevel share. `--md` prints a markdown table.
Exit code 1 when a preset fails. The gate judges visible faces only; hidden offences, creases and thin edges are
printed next to it so nothing disappears from view.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))


def main():
    root = os.path.abspath(sys.argv[1])
    md = "--md" in sys.argv
    gate = json.load(open(os.path.join(HERE, "qa_gate.json"), encoding="utf-8"))
    data = json.load(open(os.path.join(os.path.dirname(HERE), "docs", "mesh_qa.json"), encoding="utf-8"))
    limits = {k: v for k, v in gate["blocking"].items() if not k.startswith("_")}
    rows, fails = [], 0
    for name in sorted(data, key=lambda n: (not n.startswith("med_"), n)):
        d = data[name]
        if not d.get("gameready"):
            continue
        now = d["now"]
        st = now["stats"]
        over = {k[3:]: st.get(k, 0) for k, lim in limits.items() if st.get(k, 0) > lim}
        share = now.get("bevel_share")
        if share is not None and share < gate["bevel_share_min"]:
            over["bevel_share"] = share
        if abs(d.get("size_change", 0)) > gate["size_change_max"]:
            over["size_change"] = round(d["size_change"], 4)
        ok = not over
        fails += not ok
        rows.append((name, ok, over, st.get("qa_unbevelled", 0), now.get("unbev_m"), now.get("bevel_m"), share,
                     now.get("hidden", 0), now.get("thin", 0), now.get("creases", 0), now.get("tris")))
    if md:
        print("| preset | gate | over the limit | visible unbevelled | hard / bevelled m | bevel share | hidden | thin | creases | triangles |")
        print("|---|---|---|---|---|---|---|---|---|---|")
        for n, ok, over, ub, um, bm, sh, hid, thin, cr, tris in rows:
            print("| %s | %s | %s | %d | %s / %s | %s | %d | %d | %d | %s |" % (
                n, "pass" if ok else "FAIL", ", ".join("%s %s" % kv for kv in over.items()) or "-", ub,
                um, bm, ("%.1f %%" % (100 * sh)) if sh is not None else "-", hid, thin, cr, tris))
    else:
        for n, ok, over, ub, um, bm, sh, hid, thin, cr, tris in rows:
            print("%-26s %s  unbev %4d (%6s m of %7s m, share %s)  hidden %4d  thin %4d  %s" % (
                n, "PASS" if ok else "FAIL", ub, um, bm, ("%.3f" % sh) if sh is not None else "-", hid, thin,
                over or ""))
    print("%d of %d game-ready presets pass (limits: tools/qa_gate.json)" % (len(rows) - fails, len(rows)))
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
