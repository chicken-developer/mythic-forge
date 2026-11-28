"""Quick axonometric preview (painter's algorithm, no renderer) of the LOW output of a building (master hip, preset <asset>).
  hython iso.py <Assets root> <out dir> <yaw deg> [asset ...]"""
import glob, math, os, sys
import hou, numpy as np
from PIL import Image, ImageDraw
root, out, yaw = sys.argv[1], sys.argv[2], math.radians(float(sys.argv[3]))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "tools"))
from hbuild import master as MASTER                          # noqa: E402  (hip/building_master.hip)
names = sys.argv[4:] or [n for n in MASTER.names(root) if n.startswith("med_")]
os.makedirs(out, exist_ok=True)
PPM, tilt = 34.0, math.radians(24)
cy, sy, ct, st = math.cos(yaw), math.sin(yaw), math.cos(tilt), math.sin(tilt)
for a in names:
    geo, _gen = MASTER.load(root, a); n = geo.createNode("null", "_iso"); n.setInput(0, geo.node("generator"), 1)
    g = n.geometry()
    P = np.array(g.pointFloatAttribValues("P")).reshape(-1, 3)
    x = P[:, 0] * cy - P[:, 2] * sy; z = P[:, 0] * sy + P[:, 2] * cy       # yaw about Y
    Y = P[:, 1] * ct - z * st; Z = P[:, 1] * st + z * ct                    # tilt towards the viewer
    S = np.stack([x, Y, Z], 1)
    Cd = np.array(g.primFloatAttribValues("Cd")).reshape(-1, 3)
    L = np.array([0.35, 0.8, 0.5]); L /= np.linalg.norm(L)
    polys = []
    for i, pr in enumerate(g.prims()):
        ids = [v.point().number() for v in pr.vertices()]
        if len(ids) < 3: continue
        q = P[ids]; nn = np.zeros(3)
        for k in range(len(ids)):
            p0, p1 = q[k], q[(k + 1) % len(ids)]
            nn += np.array([(p0[1]-p1[1])*(p0[2]+p1[2]), (p0[2]-p1[2])*(p0[0]+p1[0]), (p0[0]-p1[0])*(p0[1]+p1[1])])
        ln = np.linalg.norm(nn)
        if ln < 1e-9: continue
        shade = 0.45 + 0.55 * abs(float(nn @ L) / ln)
        rgb = tuple(int(255 * min(1.0, max(c, 0) ** (1 / 2.2) * shade)) for c in Cd[i])
        polys.append((float(S[ids, 2].mean()), S[ids, :2], rgb))
    polys.sort(key=lambda t: t[0])
    mn, mx = S.min(0), S.max(0)
    W, H = int((mx[0] - mn[0] + 1) * PPM), int((mx[1] - mn[1] + 1) * PPM)
    img = Image.new("RGB", (W, H), (250, 247, 240)); d = ImageDraw.Draw(img)
    for _, q, rgb in polys:
        d.polygon([((px - mn[0] + 0.5) * PPM, (mx[1] + 0.5 - py) * PPM) for px, py in q], fill=rgb, outline=tuple(int(c * 0.7) for c in rgb))
    d.text((6, 4), a, fill=(0, 0, 0))
    img.save(os.path.join(out, a + ".png")); print(a, flush=True)
