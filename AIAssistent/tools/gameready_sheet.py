"""One preview sheet per asset from the game-ready viewport captures (hython: Pillow only loads there).

  hython tools/gameready_sheet.py <project_root> [asset ...]

Reads renders/<asset>/{high_persp, high_wire, high_close, high_close_wire, uv_checker, uv_checker_close, uv_layout,
qa}.png (tools/hgui/capture.py, capture_gameready) and docs/mesh_qa.json, writes renders/<asset>/gameready_sheet.png:
HIGH shaded | HIGH wire | close-up | close-up wire  /  UV checker | UV checker close | UV layout | QA colours,
with the QA counters of that preset underneath.
"""
import json
import os
import sys

from PIL import Image, ImageDraw, ImageFont

TILES = (("high_persp", "HIGH"), ("high_wire", "HIGH + wireframe"), ("high_close", "close-up"),
         ("high_close_wire", "close-up + wireframe"), ("uv_checker", "UV0 checker"),
         ("uv_checker_close", "UV0 checker, close-up"), ("uv_layout", "UV0 layout (UV viewport)"),
         ("qa", "QA: red = error faces, orange = buried"))
W, H = 800, 600


def font(size):
    try:
        return ImageFont.truetype("arial.ttf", size)
    except Exception:
        return ImageFont.load_default()


def main():
    root = sys.argv[1]
    qa = {}
    qf = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "docs", "mesh_qa.json")   # AIAssistent/docs
    if os.path.exists(qf):
        qa = json.load(open(qf, encoding="utf-8"))
    names = sys.argv[2:] or sorted(d for d in os.listdir(os.path.join(root, "renders"))
                                   if os.path.exists(os.path.join(root, "renders", d, "high_persp.png")))
    for a in names:
        d = os.path.join(root, "renders", a)
        sheet = Image.new("RGB", (W * 4, H * 2 + 96), (245, 243, 238))
        dr = ImageDraw.Draw(sheet)
        for i, (name, label) in enumerate(TILES):
            f = os.path.join(d, name + ".png")
            x, y = (i % 4) * W, (i // 4) * H
            if os.path.exists(f):
                im = Image.open(f).convert("RGB").resize((W, H), Image.LANCZOS)
                sheet.paste(im, (x, y))
            dr.rectangle([x, y, x + W - 1, y + H - 1], outline=(120, 120, 120))
            dr.rectangle([x + 6, y + 6, x + 12 + 9 * len(label), y + 28], fill=(255, 255, 255))
            dr.text((x + 10, y + 8), label, fill=(0, 0, 0), font=font(16))
        q = qa.get(a)
        line1, line2 = a, ""
        if q:
            n, b = q["now"], q["baseline"]
            line1 = "%s   game-ready %s   triangles %s (+ %s instanced tiles)   size change %+.2f %%" % (
                a, "on" if q["gameready"] else "off (1.0 output)", n["tris"], n["instances"], q["size_change"] * 100)
            keys = ("qa_open", "qa_nonmanifold", "qa_zero_area", "qa_concave", "qa_zfight", "qa_backtoback", "qa_unbevelled",
                    "qa_zero_uv", "qa_buried")
            line2 = "QA faces, 1.0 output -> now:  " + "   ".join(
                "%s %d -> %d" % (k[3:], b["stats"][k], n["stats"][k]) for k in keys)
        dr.text((12, H * 2 + 12), line1, fill=(0, 0, 0), font=font(22))
        dr.text((12, H * 2 + 52), line2, fill=(60, 60, 60), font=font(18))
        out = os.path.join(d, "gameready_sheet.png")
        sheet.save(out)
        print(out)


if __name__ == "__main__":
    main()
