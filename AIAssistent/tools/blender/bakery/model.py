"""Food Shop / Bakery, concept sheet "04 Market & Commercial Street".

Axes: X along the ridge, front (striped awning) = -Y, entrance gable = -X, Z up, metres.
Groups: 'building' (one 4K set), 'props' (one 2K set), 'preview' (ground pad, not exported).

Scale reference is the sheet's front view at its own height label: eave edge 2.85 m,
ridge 5.4 m, chimney top 6.4 m, roof 6.6 m long.
"""
import math
import random

from mathutils import Matrix, Vector

from blib.meshkit import TAU, Assembly, Part, frame, trs

I4 = Matrix.Identity(4)
HX, HY = 2.9, 2.4
PL_H = 0.55
Z_SILL = (0.55, 0.73)
Z_MID = (2.30, 2.46)
Z_PLATE = (2.80, 3.00)
WALL_TOP = 3.00
CP = 0.34                                  # corner post
A1, A2 = math.radians(45.0), math.radians(24.0)
T1, T2 = math.tan(A1), math.tan(A2)
SK, SE = 2.15, 2.85                        # kick line and eave edge, horizontal distance from the ridge
ZK = WALL_TOP + (HY - SK) * T2
ZR = ZK + SK * T1
DECK = 0.07
RX = HX + 0.42
AWN = dict(x0=-2.76, x1=2.865, ya=-HY - 0.09, za=2.74, yb=-HY - 1.45, zb=2.06, posts=(-2.63, 2.74))

WALLS = {
    "F": (frame((-HX, -HY, 0), (1, 0, 0), (0, -1, 0)), 2 * HX),
    "L": (frame((-HX, HY, 0), (0, -1, 0), (-1, 0, 0)), 2 * HY),
    "B": (frame((HX, HY, 0), (-1, 0, 0), (0, 1, 0)), 2 * HX),
    "R": (frame((HX, -HY, 0), (0, 1, 0), (1, 0, 0)), 2 * HY),
}


def zu(s):
    """Underside of the roof deck at horizontal distance s from the ridge."""
    return ZR - s * T1 if s <= SK else ZK - (s - SK) * T2


def V(*a):
    return Vector(a)


def nrm(M):
    return M.to_3x3() @ Vector((0, 0, 1))


# ------------------------------------------------------------------ wall helpers
def wb(P, M, a0, h0, a1, h1, w, d, mat="timber", ends=True, d0=-0.02, only=None, ext=0.0):
    """Timber on a wall. ext lengthens both ends so a brace runs in under the deeper rails / posts."""
    skip = ("-z",) if ends else ("-z", "-x", "+x")
    P.beam(M @ V(a0, h0, 0), M @ V(a1, h1, 0), w, d0, d, nrm(M), mat, skip=skip, only=only, ext0=ext, ext1=ext)


def rail(P, M, a0, a1, band, d=0.065, **kw):
    h = (band[0] + band[1]) / 2
    wb(P, M, a0, h, a1, h, band[1] - band[0], d, **kw)


def stud(P, M, a, h0, h1, w=0.20, d=0.075, **kw):
    wb(P, M, a, h0, a, h1, w, d, **kw)


def window(P, M, a0, a1, h0, h1, nv=1, nh=1, glass="glow", base=0.0, fw=0.075, fd=0.09, sill=True, mw=0.04):
    P.box(M, (a0, h0, base), (a1, h1, base + 0.012), glass, only=("+z",))
    for h in (h0 + fw / 2, h1 - fw / 2):
        wb(P, M, a0, h, a1, h, fw, base + fd, d0=base)
    for a in (a0 + fw / 2, a1 - fw / 2):
        wb(P, M, a, h0 + fw, a, h1 - fw, fw, base + fd, ends=False, d0=base)
    for k in range(nv):
        a = a0 + (a1 - a0) * (k + 1) / (nv + 1)
        wb(P, M, a, h0 + fw, a, h1 - fw, mw, base + 0.055, ends=False, d0=base)
    for k in range(nh):
        h = h0 + (h1 - h0) * (k + 1) / (nh + 1)
        wb(P, M, a0 + fw, h, a1 - fw, h, mw, base + 0.05, ends=False, d0=base)
    if sill:
        P.box(M, (a0 - 0.09, h0 - 0.07, base), (a1 + 0.09, h0, base + 0.16), "timber", skip=("-z",))


def door(P, M, a0, a1, h0, h1):
    c = (a0 + a1) / 2
    wb(P, M, c, h0, c, h1, a1 - a0, 0.045, mat="timber_planks", ends=False)
    for hh in (h0 + 0.30, h1 - 0.62):
        P.box(M, (a0 + 0.02, hh - 0.04, 0.04), (a1 - 0.14, hh + 0.04, 0.062), "iron", skip=("-z",))
    P.box(M, (a1 - 0.17, h0 + 0.80, 0.04), (a1 - 0.11, h0 + 0.98, 0.09), "iron", skip=("-z",))
    window(P, M, c - 0.16, c + 0.16, h1 - 0.52, h1 - 0.14, nv=1, nh=0, base=0.045, fw=0.04, fd=0.03, sill=False,
           mw=0.025)


def frame_wall(P, key, studs, doors=(), windows=(), braces=()):
    M, W = WALLS[key]
    e = CP - 0.08
    for a in studs:
        stud(P, M, a, Z_SILL[0], Z_PLATE[0], ends=False)
    posts = [(e / 2, e)] + [(a, 0.20) for a in sorted(studs)] + [(W - e / 2, e)]
    rail(P, M, e, W - e, Z_PLATE, d=0.085, ends=False)
    for band, gaps in ((Z_SILL, doors), (Z_MID, ())):
        for (c0, w0), (c1, w1) in zip(posts[:-1], posts[1:]):
            s0, s1 = c0 + w0 / 2, c1 - w1 / 2
            mid = (s0 + s1) / 2
            if s1 - s0 < 0.03 or any(g[0] < mid < g[1] for g in gaps):
                continue
            rail(P, M, s0, s1, band, ends=False)
    for a0, a1, h0, h1 in doors:
        door(P, M, a0, a1, h0, h1)
    for w in windows:
        a0, a1, h0, h1 = w[:4]
        kw = w[4] if len(w) > 4 else {}
        window(P, M, a0, a1, h0, h1, **kw)
        rail(P, M, a0, a1, (h0 - 0.20, h0 - 0.07), ends=False)
        rail(P, M, a0, a1, (h1, h1 + 0.13), ends=False)
    for a0, h0, a1, h1 in braces:
        wb(P, M, a0, h0, a1, h1, 0.15, 0.05, ends=False, ext=0.14)


def gable(P, key, attic=False):
    M, W = WALLS[key]
    c, g, H = W / 2, 0.05, ZR - WALL_TOP
    isl, rnd, lpo, n = P.island(), P.rnd(), P.lpo(), nrm(M)
    left = [(0.0, WALL_TOP), (c, WALL_TOP), (c, ZR), (HY - SK, ZK)]
    right = [(c, WALL_TOP), (W, WALL_TOP), (W - (HY - SK), ZK), (c, ZR)]
    for pts, uvf in ((left, lambda a, h: (a, h - WALL_TOP)), (right, lambda a, h: (a - c - g, H - (h - WALL_TOP) + g))):
        P.face([M @ V(a, h, 0) for a, h in pts], [uvf(a, h) for a, h in pts], "plaster", isl,
               lp=[V(a, h, 0) + lpo for a, h in pts], pc=[(a, h, rnd) for a, h in pts], nhint=n)
    zr = lambda s: ZR - s * T1
    for sgn, dep in ((-1, 0.060), (1, 0.066)):
        a0, a1 = c + sgn * SK, c
        d = Vector((a1 - a0, ZR - ZK)).normalized()
        o = Vector((-d.y, d.x))
        if o.y > 0:
            o = -o
        o *= 0.11
        wb(P, M, a0 + o.x, ZK + o.y, a1 + o.x, ZR + o.y, 0.20, dep, ends=False)
    if not attic:
        stud(P, M, c, WALL_TOP, ZR - 0.30, w=0.22, ends=False)
        for sgn in (-1, 1):
            wb(P, M, c + sgn * 0.11, WALL_TOP + 0.06, c + sgn * 1.30, zr(1.30) - 0.26, 0.15, 0.05, ends=False, ext=0.10)
            rail(P, M, *sorted((c + sgn * 0.11, c + sgn * 0.74)), (ZR - 1.26, ZR - 1.12), ends=False)
            stud(P, M, c + sgn * 1.62, WALL_TOP, zr(1.62) - 0.28, w=0.15, d=0.065, ends=False)
    else:
        h0, h1 = WALL_TOP + 0.40, WALL_TOP + 1.04
        for sgn in (-1, 1):
            stud(P, M, c + sgn * 0.44, WALL_TOP, zr(0.44) - 0.28, w=0.17, ends=False)
            wb(P, M, c + sgn * 0.53, WALL_TOP + 0.06, c + sgn * 1.45, zr(1.45) - 0.26, 0.15, 0.05, ends=False, ext=0.10)
        window(P, M, c - 0.355, c + 0.355, h0, h1, nv=1, nh=1)
        rail(P, M, c - 0.355, c + 0.355, (h1, h1 + 0.14), ends=False)
        rail(P, M, c - 0.355, c + 0.355, (h0 - 0.21, h0 - 0.07), ends=False)
        stud(P, M, c, h1 + 0.14, ZR - 0.30, w=0.17, ends=False)


def build_structure():
    P = Part("structure")
    o = 0.07
    P.box(I4, (-HX - o, -HY - o, 0), (HX + o, -HY + 0.1, PL_H), "stone", only=("-y", "+z", "-x", "+x"))
    P.box(I4, (-HX - o, HY - 0.1, 0), (HX + o, HY + o, PL_H), "stone", only=("+y", "+z", "-x", "+x"))
    P.box(I4, (-HX - o, -HY + 0.1, 0), (-HX + 0.1, HY - 0.1, PL_H), "stone", only=("-x", "+z"))
    P.box(I4, (HX - 0.1, -HY + 0.1, 0), (HX + o, HY - 0.1, PL_H), "stone", only=("+x", "+z"))
    for key, (M, W) in WALLS.items():
        P.box(M, (0, PL_H - 0.02, -0.2), (W, WALL_TOP, 0), "plaster", only=("+z",))
    for sx in (-1, 1):
        for sy in (-1, 1):
            x, y = sx * (HX + 0.08 - CP / 2), sy * (HY + 0.08 - CP / 2)
            P.beam((x, y, PL_H - 0.03), (x, y, WALL_TOP), CP, -CP / 2, CP / 2, (1, 0, 0), "timber", skip=("-x", "+x"))
    b0, b1 = Z_SILL[1] + 0.03, Z_MID[0] - 0.03
    frame_wall(P, "F", [0.71, 1.95, 2.41, 3.51, 3.86, 4.76],
               doors=[(2.50, 3.42, PL_H, Z_MID[0])],
               windows=[(0.81, 1.85, 1.10, 1.98, dict(nv=2, nh=1)), (3.96, 4.66, 1.20, 1.98)],
               braces=[(4.94, b0, 5.46, b1)])
    frame_wall(P, "L", [0.69, 1.61, 1.96, 3.06, 3.95],
               doors=[(2.05, 2.97, PL_H, Z_MID[0])],
               windows=[(0.79, 1.51, 1.15, 1.95)],
               braces=[(3.20, b0, 3.81, b1), (4.09, b1, 4.48, b0)])
    frame_wall(P, "R", [0.95, 1.91, 2.89, 3.85],
               windows=[(2.01, 2.79, 1.15, 1.95)],
               braces=[(0.34, b0, 0.80, b1), (4.46, b0, 4.00, b1)])
    frame_wall(P, "B", [0.95, 1.71, 2.69, 3.40, 3.91, 4.69],
               windows=[(1.81, 2.59, 1.20, 1.95), (4.01, 4.59, 1.25, 1.90, dict(glass="pane"))],
               braces=[(0.34, b0, 0.80, b1), (2.82, b0, 3.27, b1), (5.46, b0, 4.84, b1)])
    gable(P, "L")
    gable(P, "R", attic=True)
    return P


# ------------------------------------------------------------------ roof
def tile_rows(P, O, U, Dn, N, rows, expo, span, mat, isl, v0, band, tw=0.42, thick=0.06, seed=0, wood=False,
              over=0.0, jit=1.0):
    rng = random.Random(seed)
    O, U, Dn, N = Vector(O), Vector(U), Vector(Dn), Vector(N)
    for j in range(rows):
        u0, u1 = span(j)
        if u1 - u0 < 0.05:
            continue
        n = max(1, round((u1 - u0) / tw))
        w = (u1 - u0) / n
        cuts = [u0] + [u0 + (k + 0.5) * w for k in range(n)] + [u1] if j % 2 else [u0 + k * w for k in range(n + 1)]
        cuts = [c + (rng.uniform(-0.1, 0.1) * w * jit if 0 < i < len(cuts) - 1 else 0.0) for i, c in enumerate(cuts)]
        d_up = j * expo - (0.035 if j else 0.0)
        d_lo = (j + 1) * expo + (over if j == rows - 1 else 0.0)
        vt = v0 + j * band
        for a, b in zip(cuts[:-1], cuts[1:]):
            rnd = rng.random()
            t = thick * rng.uniform(0.85, 1.3)
            dl = rng.uniform(-0.012, 0.022) * jit
            tl, tr = t + rng.uniform(-0.006, 0.006) * jit, t + rng.uniform(-0.006, 0.006) * jit
            A, B = O + U * a + Dn * d_up + N * 0.012, O + U * b + Dn * d_up + N * 0.012
            C, D = O + U * b + Dn * (d_lo + dl) + N * tr, O + U * a + Dn * (d_lo + dl) + N * tl
            C0, D0 = O + U * b + Dn * (d_lo + dl) - N * 0.005, O + U * a + Dn * (d_lo + dl) - N * 0.005
            uvt = [(a, vt), (b, vt), (b, vt + expo), (a, vt + expo)]
            uvr = [(a, vt + expo), (b, vt + expo), (b, vt + expo + 0.07), (a, vt + expo + 0.07)]
            if wood:
                pct = [(0, a, rnd), (0, b, rnd), (expo, b, rnd), (expo, a, rnd)]
                pcr = [(expo, a, rnd), (expo, b, rnd), (expo + 0.07, b, rnd), (expo + 0.07, a, rnd)]
            else:
                pct = [(0, 0, rnd), (1, 0, rnd), (1, 1, rnd), (0, 1, rnd)]
                pcr = [(0, 1, rnd), (1, 1, rnd), (1, 1.2, rnd), (0, 1.2, rnd)]
            P.face([A, B, C, D], uvt, mat, isl, pc=pct, nhint=N)
            P.face([D, C, C0, D0], uvr, mat, isl, pc=pcr, nhint=Dn)


def ridge_caps(P, M, length, n, mat="tile", scale=1.0, seed=3):
    """Half-round caps along local X of M (local Z up)."""
    rng = random.Random(seed)
    segs = 6
    ang = [math.radians(-22 + 224 * i / segs) for i in range(segs + 1)]
    prof = [(0.185 * math.cos(a) * scale, (-0.105 + 0.185 * math.sin(a)) * scale) for a in ang]
    cum = [0.0]
    for i in range(segs):
        cum.append(cum[-1] + math.dist(prof[i], prof[i + 1]))
    isl_t, isl_e = P.island(), P.island()
    L = length / n
    ax = M.to_3x3() @ Vector((1, 0, 0))
    for k in range(n):
        xa, xb = k * L - 0.03, (k + 1) * L
        sa, sb = rng.uniform(0.98, 1.08), 0.84
        rnd = rng.random()
        for i in range(segs):
            pts = [(xa, prof[i][0] * sa, prof[i][1] * sa), (xb, prof[i][0] * sb, prof[i][1] * sb),
                   (xb, prof[i + 1][0] * sb, prof[i + 1][1] * sb), (xa, prof[i + 1][0] * sa, prof[i + 1][1] * sa)]
            uv = [(k * L, cum[i]), ((k + 1) * L, cum[i]), ((k + 1) * L, cum[i + 1]), (k * L, cum[i + 1])]
            u0, u1 = i / segs, (i + 1) / segs
            mid = Vector((0, (prof[i][0] + prof[i + 1][0]) / 2, (prof[i][1] + prof[i + 1][1]) / 2 + 0.105 * scale))
            P.face([M @ Vector(p) for p in pts], uv, mat, isl_t,
                   pc=[(u0, 1, rnd), (u0, 0.1, rnd), (u1, 0.1, rnd), (u1, 1, rnd)], nhint=M.to_3x3() @ mid)
        pts = [(xa, p[0] * sa, p[1] * sa) for p in prof]
        uv = [(k * 0.46 * scale + p[0] * sa, p[1] * sa) for p in prof]
        P.face([M @ Vector(p) for p in pts], uv, mat, isl_e, pc=[(0.5, 1.15, rnd)] * len(pts), nhint=-ax)


def seg_board(P, pts_yz, x, sx, thick, mat="timber"):
    """Flat board in a plane x = const: quad given in (y, z), extruded outwards (sign sx)."""
    p = [Vector((x, y, z)) for y, z in pts_yz]
    M = frame(p[0], p[1] - p[0], (sx, 0, 0))
    inv = M.inverted()
    poly = [(q.x, q.y) for q in (inv @ v for v in p)]
    area = sum(poly[i][0] * poly[(i + 1) % 4][1] - poly[(i + 1) % 4][0] * poly[i][1] for i in range(4))
    if area < 0:
        poly.reverse()
    P.prism(M, poly, 0.0, thick, mat)


def chimney(P, cx, cy, z0, z1, h=0.36):
    P.box(I4, (cx - h, cy - h, z0), (cx + h, cy + h, z1), "chimney", skip=("-z", "+z"))
    P.box(I4, (cx - h - 0.08, cy - h - 0.08, z1), (cx + h + 0.08, cy + h + 0.08, z1 + 0.18), "brick")
    for dx in (-0.17, 0.17):
        P.box(I4, (cx + dx - 0.125, cy - 0.16, z1 + 0.18), (cx + dx + 0.125, cy + 0.16, z1 + 0.44), "brick",
              skip=("-z",), mats={"+z": "soot"})


def build_roof():
    P = Part("roof")
    c1, s1, c2, s2 = math.cos(A1), math.sin(A1), math.cos(A2), math.sin(A2)
    rows1, rows2 = 7, 2
    e1, e2 = SK / c1 / rows1, (SE - SK) / c2 / rows2
    band = max(e1, e2) + 0.08
    for sy in (-1, 1):
        U = Vector((1, 0, 0))
        D1, N1 = Vector((0, sy * c1, -s1)), Vector((0, sy * s1, c1))
        D2, N2 = Vector((0, sy * c2, -s2)), Vector((0, sy * s2, c2))
        isl = P.island()
        full = lambda j: (0.0, 2 * RX)
        tile_rows(P, (-RX, 0, ZR + DECK), U, D1, N1, rows1, e1, full, "tile", isl, 0.0, band, seed=11 + sy)
        tile_rows(P, (-RX, sy * SK, ZK + DECK), U, D2, N2, rows2, e2, full, "tile", isl, rows1 * band, band,
                  seed=17 + sy, over=0.05)
        # deck: dark top under the tiles, soffits where the roof overhangs
        for (sa, sb) in ((0.0, SK), (SK, SE)):
            top = [(-RX, sy * sa, zu(sa) + DECK), (RX, sy * sa, zu(sa) + DECK), (RX, sy * sb, zu(sb) + DECK),
                   (-RX, sy * sb, zu(sb) + DECK)]
            P.planar(top, "soot", nhint=(0, sy * 0.5, 1), uaxis=(1, 0, 0), td=0.12)
        sof = [(-RX, sy * SK, ZK), (RX, sy * SK, ZK), (RX, sy * SE, zu(SE)), (-RX, sy * SE, zu(SE))]
        P.planar(sof, "timber_planks", nhint=(0, 0, -1), uaxis=(1, 0, 0), td=0.6)
        for sx in (-1, 1):
            xa, xb = sx * (HX - 0.02), sx * RX
            v = [(xa, 0, ZR), (xb, 0, ZR), (xb, sy * SK, ZK), (xa, sy * SK, ZK)]
            P.planar(v, "timber_planks", nhint=(0, -sy * 0.7, -1), uaxis=(0, sy, -T1), td=0.6)
        P.beam((-RX, sy * SE, zu(SE) + 0.01), (RX, sy * SE, zu(SE) + 0.01), 0.21, 0.0, 0.07, (0, sy, 0), "timber",
               skip=("-z",))
    # barge boards
    zt = lambda s: zu(s) + 0.20
    zb = lambda s: zu(s) - 0.20
    for sx in (-1, 1):
        x = sx * RX
        for sy in (-1, 1):
            seg_board(P, [(0, zb(0)), (sy * SK, zb(SK)), (sy * SK, zt(SK)), (0, zt(0))], x, sx, 0.11)
            seg_board(P, [(sy * SK, zb(SK)), (sy * (SE + 0.08), zb(SE + 0.08)), (sy * (SE + 0.08), zt(SE + 0.08)),
                          (sy * SK, zt(SK))], x, sx, 0.11)
        xo = (x + sx * 0.11, x + sx * 0.19)
        P.box(I4, (min(xo), -0.10, ZR - 0.50), (max(xo), 0.10, ZR + 0.34), "timber", skip=("-x",) if sx > 0 else ("+x",))
    Mr = frame((-RX - 0.08, 0, ZR + DECK + 0.08), (1, 0, 0), (0, 0, 1))
    ridge_caps(P, Mr, 2 * RX + 0.16, 14)
    chimney(P, -HX + 0.52, 0.02, ZR - 0.55, 5.96)
    chimney(P, HX - 0.86, 0.46, ZR - 1.05, 5.86)
    return P


def build_dormer(xd=0.30):
    P = Part("dormer")
    wd, yf = 0.56, -1.74
    ZT = ZR + DECK + 0.04
    ztop = lambda y: ZT - abs(y) * T1
    zb, ze = ztop(yf) - 0.12, ztop(yf) + 0.72
    zr = ze + wd
    pts = [(xd - wd, zb), (xd + wd, zb), (xd + wd, ze), (xd, zr), (xd - wd, ze)]
    P.planar([(x, yf, z) for x, z in pts], "timber_planks", nhint=(0, -1, 0), uaxis=(0, 0, 1))
    yb = -(ZT - ze) / T1
    for sx in (-1, 1):
        x = xd + sx * wd
        P.planar([(x, yf, ztop(yf) - 0.12), (x, yf, ze), (x, yb, ze)], "plaster", nhint=(sx, 0, 0), uaxis=(0, 1, 0))
    yF = yf - 0.22
    zrt = zr + 0.06
    ov = 0.17
    c45 = math.sqrt(0.5)
    e = (wd + ov) / c45 / 3
    for sx in (-1, 1):
        Dn, N = Vector((sx * c45, 0, -c45)), Vector((sx * c45, 0, c45))
        xe, zee = xd + sx * (wd + ov), zrt - (wd + ov)
        y_r, y_e = -(ZT - zrt) / T1, -(ZT - zee) / T1
        deck = [(xd, yF, zrt), (xd, y_r, zrt), (xe, y_e, zee), (xe, yF, zee)]
        P.planar(deck, "soot", nhint=N, uaxis=(0, 1, 0), td=0.15)
        P.planar([Vector(p) - N * 0.05 for p in deck], "timber_planks", nhint=-N, uaxis=(0, 1, 0), td=0.6)
        span = lambda j: (0.0, -(ZT - (zrt - j * e * c45)) / T1 - yF + 0.04)
        tile_rows(P, (xd, yF, zrt), (0, 1, 0), Dn, N, 3, e, span, "tile", P.island(), 0.0, e + 0.08, tw=0.32,
                  seed=31 + sx, over=0.03, thick=0.05)
        p0, p1 = Vector((xe + sx * 0.03, yF, zee - 0.07)), Vector((xd, yF, zrt - 0.04))
        P.beam(p0, p1, 0.17, 0.0, 0.06 + 0.006 * (sx > 0), (0, -1, 0), "timber", skip=("-z",))
    Md = frame((xd, yF - 0.05, zrt + 0.06), (0, 1, 0), (0, 0, 1))
    ridge_caps(P, Md, -(ZT - zrt) / T1 - yF + 0.12, 3, scale=0.78, seed=5)
    Mw = frame((xd - wd, yf, 0), (1, 0, 0), (0, -1, 0))
    window(P, Mw, wd - 0.29, wd + 0.29, zb + 0.34, ze + 0.16, nv=1, nh=1)
    for a in (0.08, 2 * wd - 0.08):
        stud(P, Mw, a, zb, ze, w=0.16, d=0.055, ends=False)
    return P, (xd, yf, zb + 0.28)


# ------------------------------------------------------------------ awnings, sign, lantern
def build_awning():
    P = Part("awning")
    x0, x1, ya, za, yb, zb = (AWN[k] for k in ("x0", "x1", "ya", "za", "yb", "zb"))
    nseg, W = 4, x1 - x0
    rnd, isl = P.rnd(), P.island()

    def pt(x, t):
        return Vector((x, ya + (yb - ya) * t, za + (zb - za) * t - 0.05 * math.sin(math.pi * t)))

    v = 0.0
    for k in range(nseg):
        t0, t1 = k / nseg, (k + 1) / nseg
        co = [pt(x0, t0), pt(x1, t0), pt(x1, t1), pt(x0, t1)]
        dv = (co[3] - co[0]).length
        uv = [(0, v), (W, v), (W, v + dv), (0, v + dv)]
        pc = [(a, b, rnd) for a, b in uv]
        P.face(co, uv, "cloth", isl, pc=pc, nhint=(0, -0.3, 1))
        P.face([c - Vector((0, 0, 0.006)) for c in co], uv, "cloth", isl, pc=pc, nhint=(0, 0.3, -1), inst=True)
        v += dv
    sw = 0.375
    ze = pt(x0, 1.0).z
    for k in range(int(round(W / sw))):
        xs = x0 + k * sw
        top = [(xs, ze), (xs + sw, ze)]
        arc = [(xs + sw * (1 - i / 4), ze - 0.15 - 0.10 * math.sin(math.pi * i / 4)) for i in range(5)]
        pts = top + arc
        co = [Vector((x, yb, z)) for x, z in pts]
        uv = [(x - x0, v + (ze - z)) for x, z in pts]
        pc = [(a, b, rnd) for a, b in uv]
        P.face(co, uv, "cloth", isl, pc=pc, nhint=(0, -1, 0))
        P.face([c + Vector((0, 0.006, 0)) for c in co], uv, "cloth", isl, pc=pc, nhint=(0, 1, 0), inst=True)
    yp = yb + 0.09
    for xp in AWN["posts"]:
        P.beam((xp, yp, 0.0), (xp, yp, zb - 0.02), 0.16, -0.08, 0.08, (0, -1, 0), "timber", skip=("-x", "+x"))
        P.beam((xp, ya + 0.02, za - 0.14), (xp, yp, zb - 0.10), 0.10, -0.045, 0.045, (1, 0, 0), "timber", skip=())
        sgn = 1 if xp < 0 else -1
        P.beam((xp, yp, 1.52), (xp + sgn * 0.48, yp, zb - 0.10), 0.09, -0.04, 0.04, (0, -1, 0), "timber", skip=())
        P.beam((xp, yp, 1.52), (xp, yp + 0.50, zb + 0.06), 0.09, -0.04, 0.04, (1, 0, 0), "timber", skip=())
    P.beam((x0 + 0.03, yp, zb - 0.09), (x1 - 0.03, yp, zb - 0.09), 0.13, -0.05, 0.05, (0, -1, 0), "timber", skip=())
    P.beam((0.05, ya + 0.02, za - 0.14), (0.05, yp, zb - 0.10), 0.09, -0.04, 0.04, (1, 0, 0), "timber", skip=())
    return P


def build_canopy():
    """Small wooden canopy over the gable door, with a loaf emblem."""
    P = Part("canopy")
    M, W = WALLS["L"]
    a0, a1 = 0.72, 3.30
    h0, d0, h1, d1 = 2.64, 0.06, 2.18, 1.08
    U = M.to_3x3() @ Vector((1, 0, 0))
    Dn = (M.to_3x3() @ Vector((0, h1 - h0, d1 - d0))).normalized()
    N = U.cross(Dn)
    if N.z < 0:
        N = -N
    L = math.hypot(h1 - h0, d1 - d0)
    O = M @ Vector((a0, h0 + 0.05, d0))
    e = L / 3
    tile_rows(P, O, U, Dn, N, 3, e, lambda j: (0.0, a1 - a0), "shingle", P.island(), 0.0, e + 0.08, tw=0.30,
              seed=41, wood=True, over=0.04, thick=0.04)
    F = frame(O, U, N)
    P.box(F, (0, -L, -0.05), (a1 - a0, 0, 0), "timber_planks", skip=("+y",), mats={"+z": "soot"})
    Me = F @ trs(((a1 - a0) / 2, -L * 0.52, 0.045)) @ Matrix.Diagonal((1, 1, 0.42, 1)) @ Matrix.Rotation(
        math.radians(90), 4, "Y")
    P.lathe(Me, [(0.0, -0.40), (0.14, -0.33), (0.21, -0.12), (0.21, 0.12), (0.14, 0.33), (0.0, 0.40)], 8, "bread")
    for a in (a0 + 0.10, a1 - 0.10):
        P.beam(M @ Vector((a, 1.88, 0.06)), M @ Vector((a, h1 - 0.02, d1 - 0.10)), 0.10, -0.045, 0.045, U, "timber",
               skip=())
        P.beam(M @ Vector((a, h0 - 0.06, 0.06)), M @ Vector((a, h1 - 0.05, d1 - 0.04)), 0.09, -0.04, 0.04, U,
               "timber", skip=())
    P.beam(M @ Vector((a0 - 0.04, h1 - 0.06, d1 - 0.06)), M @ Vector((a1 + 0.04, h1 - 0.06, d1 - 0.06)), 0.10, -0.045,
           0.045, N, "timber", skip=())
    return P


def loaf_profile(r, h, n=3):
    pts = [(r * 0.86, 0.0), (r, h * 0.25)]
    for i in range(1, n + 1):
        a = (math.pi / 2) * i / n
        pts.append((r * math.cos(a) if i < n else 0.0, h * (0.25 + 0.75 * math.sin(a))))
    return pts


def build_sign():
    P = Part("sign")
    M, W = WALLS["L"]
    R = M.to_3x3()
    out, up, along = R @ Vector((0, 0, 1)), Vector((0, 0, 1)), R @ Vector((1, 0, 0))
    a, hb, k = 0.07, 2.96, 1.15
    P.beam(M @ V(a, hb, 0.07), M @ V(a, hb, 1.88), 0.06, -0.03, 0.03, up, "iron", skip=())
    P.beam(M @ V(a, hb - 0.58, 0.07), M @ V(a, hb - 0.03, 0.82), 0.045, -0.022, 0.022, along, "iron", skip=())
    P.box(frame(M @ V(a, hb, 1.88), out, up), (0, -0.06, -0.08), (0.06, 0.06, 0.08), "iron")
    cx = 1.32
    for d in (cx - 0.30, cx + 0.30):
        P.beam(M @ V(a, hb - 0.02, d), M @ V(a, hb - 0.24, d), 0.035, -0.014, 0.014, along, "iron", skip=())
    Ms = frame(M @ V(a, hb - 0.24 - 0.42 * k, cx), out, -along)
    line = [(-0.40, 0.36), (-0.40, -0.06)]
    line += [(0.40 * math.cos(t), -0.06 + 0.40 * math.sin(t)) for t in (math.pi + math.pi * i / 8 for i in range(1, 8))]
    line += [(0.40, -0.06), (0.40, 0.36), (0.20, 0.42), (0.0, 0.37), (-0.20, 0.42)]
    line = [(x * k, y * k) for x, y in line]
    P.prism(Ms, line, -0.03, 0.03, "iron", td=1.3, break_angle=50)
    inner = [(x * 0.87, (y + 0.02) * 0.87 - 0.02) for x, y in line]
    P.prism(Ms, inner, -0.048, 0.048, "crate", td=1.3, break_angle=50)
    Mb = Ms @ trs((0.0, -0.05 * k, 0.0)) @ Matrix.Diagonal((1, 1, 0.5, 1)) @ Matrix.Rotation(math.radians(90), 4, "Y")
    prof = [(0.0, -0.27), (0.10, -0.22), (0.15, -0.08), (0.15, 0.08), (0.10, 0.22), (0.0, 0.27)]
    P.lathe(Mb, [(r * k, z * k) for r, z in prof], 8, "bread", td=1.3)
    return P


def build_lantern():
    """Origin at the wall mount, +X outwards, Z up."""
    P = Part("lantern")
    up = (0, 0, 1)
    P.beam((0, 0, 0.36), (0.36, 0, 0.36), 0.035, -0.0175, 0.0175, up, "iron", skip=("-x",))
    P.beam((0.0, 0, 0.10), (0.26, 0, 0.34), 0.03, -0.012, 0.012, (0, 1, 0), "iron", skip=("-x",))
    P.beam((0.30, 0, 0.36), (0.30, 0, 0.24), 0.024, -0.012, 0.012, (1, 0, 0), "iron", skip=("-x", "+x"))
    Mc = trs((0.30, 0, 0.0))
    ph = math.radians(45)
    P.lathe(Mc, [(0.150, 0.17), (0.060, 0.245), (0.0, 0.25)], 4, "iron", cap0="iron", phase=ph)
    P.lathe(Mc, [(0.085, -0.10), (0.125, 0.17)], 4, "glow", phase=ph)
    P.lathe(Mc, [(0.0, -0.155), (0.095, -0.135), (0.095, -0.10)], 4, "iron", cap1="iron", phase=ph)
    for i in range(4):
        a = ph + TAU * i / 4
        p0 = Vector((0.30 + 0.085 * math.cos(a), 0.085 * math.sin(a), -0.10))
        p1 = Vector((0.30 + 0.125 * math.cos(a), 0.125 * math.sin(a), 0.17))
        P.beam(p0, p1, 0.022, -0.011, 0.011, (math.cos(a), math.sin(a), 0), "iron", skip=("-x", "+x"))
    return P


def build_steps():
    P = Part("steps")
    for k in range(3):
        z = PL_H - k * 0.183
        xa = -HX - 0.07 - 0.45 - k * 0.36
        P.box(I4, (xa, -0.88 - 0.06 * k, 0), (xa + (0.45 if k == 0 else 0.36), 0.66 + 0.06 * k, z), "stone_step",
              skip=("-z", "+x"))
        ya = -HY - 0.07 - 0.42 - k * 0.34
        P.box(I4, (-0.66 - 0.06 * k, ya, 0), (0.78 + 0.06 * k, ya + (0.42 if k == 0 else 0.34), z), "stone_step",
              skip=("-z", "+y"))
    return P


# ------------------------------------------------------------------ props
def crate(P, sx, sy, sz, lid="crate", brace=True, fw=0.06):
    hx, hy, e = sx / 2, sy / 2, 0.015
    P.box(I4, (-hx, -hy, 0), (hx, hy, sz), "crate", skip=("-z",), mats={"+z": lid})
    for cx in (-1, 1):
        for cy in (-1, 1):
            x, y = cx * (hx - fw / 2 + e), cy * (hy - fw / 2 + e)
            P.beam((x, y, 0), (x, y, sz + e), fw, -fw / 2, fw / 2, (1, 0, 0), "crate_frame", skip=("-x",))
    sides = (((-hx, -hy), (hx, -hy), (0, -1, 0)), ((hx, -hy), (hx, hy), (1, 0, 0)),
             ((hx, hy), (-hx, hy), (0, 1, 0)), ((-hx, hy), (-hx, -hy), (-1, 0, 0)))
    for (ax, ay), (bx, by), n in sides:
        d = Vector((bx - ax, by - ay, 0)).normalized() * (fw - e)
        for z in (fw / 2, sz - fw / 2):
            P.beam((ax + d.x, ay + d.y, z), (bx - d.x, by - d.y, z), fw, -0.01, e, n, "crate_frame", only=("+z",))
        if brace and abs(n[1]) > 0.5:
            P.beam((ax + d.x, ay + d.y, fw), (bx - d.x, by - d.y, sz - fw), fw * 0.9, -0.01, e * 0.7, n,
                   "crate_frame", only=("+z",))


def leaf_shell(P, r, n, seed):
    """Loose low-poly leaves around a foliage volume. Four leaf variants share their texels."""
    rng = random.Random(seed)
    L0, W0 = 0.20, 0.15
    isl = [P.island(1.5) for _ in range(4)]
    used = set()
    for _ in range(n):
        az, el = rng.uniform(0, TAU), math.asin(rng.uniform(-0.45, 1.0))
        d = Vector((math.cos(az) * math.cos(el), math.sin(az) * math.cos(el), math.sin(el)))
        nr = (d + Vector((rng.uniform(-0.45, 0.45), rng.uniform(-0.45, 0.45), rng.uniform(-0.2, 0.5)))).normalized()
        t = Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-1.6, 0.2)))
        t = t - nr * t.dot(nr)
        if t.length < 1e-3:
            continue
        t.normalize()
        s = nr.cross(t)
        L = rng.uniform(0.19, 0.27)
        w = L * rng.uniform(0.62, 0.80)
        base = d * r * rng.uniform(0.95, 1.10) - t * L * 0.35
        pts = [base, base + t * L * 0.42 + s * w / 2 + nr * 0.015, base + t * L + nr * 0.035,
               base + t * L * 0.42 - s * w / 2 + nr * 0.015]
        k = rng.randrange(4)
        uv = [(0.0, 0.0), (0.42 * L0, W0 / 2), (L0, 0.0), (0.42 * L0, -W0 / 2)]
        var = (k + 0.5) / 4
        P.face(pts, uv, "ivy", isl[k], lp=[Vector((u + k * 3.1, v, 0)) for u, v in uv],
               pc=[(0.0, 0.0, var), (0.42, 1.0, var), (1.0, 0.0, var), (0.42, -1.0, var)], nhint=nr, inst=k in used)
        used.add(k)


def build_props():
    parts = {}

    P = parts["crate"] = Part("crate")
    crate(P, 0.62, 0.62, 0.52)

    P = parts["planter"] = Part("planter")
    crate(P, 0.80, 0.50, 0.42, lid="soil", brace=False)

    P = parts["barrel"] = Part("barrel")
    prof = [(0.235, 0.0), (0.295, 0.20), (0.315, 0.45), (0.295, 0.70), (0.235, 0.90)]
    P.lathe(I4, prof, 10, "barrel")
    P.lathe(I4, [(0.0, 0.86), (0.225, 0.86), (0.235, 0.90)], 10, "barrel")
    for z0, z1 in ((0.13, 0.21), (0.69, 0.77)):
        r = lambda z: 0.235 + (0.315 - 0.235) * math.sin(math.pi * z / 0.9) ** 0.8
        P.lathe(I4, [(r(z0) + 0.004, z0), (r(z0) + 0.012, z0), (r(z1) + 0.012, z1), (r(z1) + 0.004, z1)], 10, "iron")

    P = parts["loaf"] = Part("loaf")
    P.lathe(I4, loaf_profile(0.17, 0.135), 7, "bread", squash=(1.0, 0.88))

    P = parts["baguette"] = Part("baguette")
    P.lathe(I4, [(0.0, -0.31), (0.040, -0.25), (0.050, 0.0), (0.040, 0.25), (0.0, 0.31)], 6, "bread")

    P = parts["basket"] = Part("basket")
    P.lathe(I4, [(0.20, 0.0), (0.27, 0.30), (0.285, 0.33), (0.25, 0.33), (0.20, 0.08), (0.0, 0.08)], 10, "wicker")

    P = parts["sheaf"] = Part("sheaf")
    P.lathe(I4, [(0.060, 0.0), (0.040, 0.28), (0.046, 0.36)], 7, "straw", cap0="straw", jitter=0.06)
    P.lathe(I4, [(0.046, 0.25), (0.054, 0.26), (0.054, 0.31), (0.046, 0.32)], 7, "crate_frame")
    rng = random.Random(9)
    for k in range(8):
        az = k * TAU / 7 + rng.uniform(-0.2, 0.2)
        tilt = 0.0 if k == 7 else math.radians(rng.uniform(14, 34))
        d = Vector((math.sin(tilt) * math.cos(az), math.sin(tilt) * math.sin(az), math.cos(tilt)))
        o = Vector((0.022 * math.cos(az), 0.022 * math.sin(az), 0.33)) if k < 7 else Vector((0, 0, 0.34))
        P.lathe(frame(o, d.orthogonal(), d), [(0.012, 0.0), (0.036, 0.12), (0.0, rng.uniform(0.30, 0.38))], 3, "straw")

    for name, r, seg, n, seed in (("bush", 0.5, 9, 64, 3), ("bush_b", 0.5, 8, 52, 4)):
        P = parts[name] = Part(name)
        P.soft = True
        angs = [-90, -55, -20, 15, 50, 90]
        prof = [(0.0 if abs(a) == 90 else r * 0.93 * math.cos(math.radians(a)), r * 0.93 * math.sin(math.radians(a)))
                for a in angs]
        P.lathe(I4, prof, seg, "leaf", jitter=0.14, td=0.6)
        leaf_shell(P, r, n, seed)

    P = parts["flowers"] = Part("flowers")
    rng = random.Random(7)
    for k in range(7):
        az, el = rng.uniform(0, TAU), math.radians(rng.uniform(20, 85))
        d = Vector((math.cos(az) * math.cos(el), math.sin(az) * math.cos(el), math.sin(el)))
        P.disc(frame(d * 0.27, d.orthogonal(), d), rng.uniform(0.05, 0.07), 5, "flower", td=1.5, cup=0.012)

    P = parts["stall"] = Part("stall")
    crate(P, 1.60, 0.80, 0.84, brace=True)
    Mt = trs((0, -0.08, 0.86), rx=math.radians(16))
    P.box(Mt, (-0.76, -0.34, 0.0), (0.76, 0.30, 0.04), "crate", skip=())
    P.box(Mt, (-0.76, -0.36, 0.0), (0.76, -0.32, 0.10), "crate_frame", skip=("-z",))
    for sx in (-1, 1):
        P.box(I4, (sx * 0.76 - 0.03, 0.10, 0.84), (sx * 0.76 + 0.03, 0.40, 1.42), "crate_frame", skip=("-z",))
    P.box(I4, (-0.80, 0.08, 1.40), (0.80, 0.42, 1.44), "crate", skip=())
    P.box(I4, (-0.80, 0.06, 1.40), (0.80, 0.09, 1.50), "crate_frame", skip=("-z",))

    P = parts["board"] = Part("board")
    for s in (-1, 1):
        Mb = trs((0, s * 0.17, 0.0), rx=math.radians(-s * 13))
        P.box(Mb, (-0.27, -0.02, 0.0), (0.27, 0.02, 0.86), "crate_frame", skip=("-z",))
        if s < 0:
            P.box(Mb, (-0.22, -0.026, 0.16), (0.22, -0.02, 0.80), "slate", only=("-y",))
    P.box(I4, (-0.02, -0.16, 0.42), (0.02, 0.16, 0.45), "crate_frame", skip=("-y", "+y"))

    P = parts["tray"] = Part("tray")
    P.box(I4, (-0.36, -0.24, 0.0), (0.36, 0.24, 0.035), "crate", skip=("-z",))
    for y in (-0.24, 0.215):
        P.box(I4, (-0.36, y, 0.035), (0.36, y + 0.025, 0.09), "crate_frame", skip=("-z",))
    return parts


def build_ground():
    P = Part("ground")
    pts = [(-5.0, -4.0), (-4.3, -5.0), (-1.5, -5.3), (2.0, -5.2), (3.7, -4.8), (4.3, -3.4), (4.4, 1.2), (3.9, 3.0),
           (1.8, 3.5), (-2.2, 3.4), (-4.3, 3.1), (-4.9, 1.0), (-5.2, -1.5)]
    P.prism(I4, pts, -0.10, 0.0, "paving", back=False)
    return P


def assemble():
    A = Assembly()
    A.add(build_structure())
    A.add(build_roof())
    dormer, (dx, dy, dz) = build_dormer()
    A.add(dormer)
    A.add(build_awning())
    A.add(build_canopy())
    A.add(build_sign())
    A.add(build_steps())
    lan = build_lantern()
    A.add(lan, trs((-HX - 0.08, -1.97, 1.92), rz=math.pi))
    A.add(lan, trs((AWN["posts"][1], AWN["yb"] + 0.005, AWN["zb"] - 0.42), rz=math.radians(-90)))

    pr = build_props()
    G = "props"
    rng = random.Random(21)

    def put(name, loc, rz=0.0, scale=1.0, rx=0.0, ry=0.0):
        A.add(pr[name], trs(loc, rz=rz, scale=scale, rx=rx, ry=ry), G)

    def planter(loc, rz=0.0, scale=1.0, flowers=3):
        sc = scale if not isinstance(scale, (int, float)) else (scale, scale, scale)
        M = trs(loc, rz=rz, scale=sc)
        A.add(pr["planter"], M, G)
        A.add(pr["bush_b"], M @ trs((0.02, 0.0, 0.42), rz=rng.uniform(0, 6), scale=(0.70, 0.46, 0.36)), G)
        for k in range(flowers):
            x = (k - (flowers - 1) / 2) * 0.27
            A.add(pr["flowers"], M @ trs((x, rng.uniform(-0.06, 0.06), 0.38), rz=rng.uniform(0, 6),
                                         scale=rng.uniform(0.85, 1.1)), G)

    # stall under the striped awning
    sm = trs((1.82, -HY - 0.86, 0.0))
    A.add(pr["stall"], sm, G)
    for k in range(5):
        A.add(pr["loaf"], sm @ trs((0, -0.08, 0.90), rx=math.radians(16)) @ trs(
            (-0.60 + k * 0.30, -0.04, 0.0), rz=rng.uniform(0, 3), scale=rng.uniform(0.86, 1.0)), G)
    for k in range(4):
        A.add(pr["loaf"], sm @ trs((-0.54 + k * 0.36, 0.25, 1.44), rz=rng.uniform(0, 3), scale=(1.2, 0.8, 0.95)), G)
    put("crate", (-1.50, -HY - 0.85, 0.0), rz=0.12, scale=(1.3, 1.0, 1.0))
    put("tray", (-1.50, -HY - 0.85, 0.535), rz=0.12)
    for k in range(6):
        put("loaf", (-1.73 + (k % 3) * 0.23, -HY - 0.95 + (k // 3) * 0.22, 0.57), rz=rng.uniform(0, 3), scale=0.62)
    put("basket", (-2.18, -HY - 1.20, 0.0), rz=0.4, scale=1.15)
    for k in range(6):
        a = k * 1.05
        put("baguette", (-2.18 + 0.09 * math.cos(a), -HY - 1.20 + 0.09 * math.sin(a), 0.42), rz=a,
            ry=math.radians(90 - 16 - 6 * (k % 2)), scale=1.1)
    put("crate", (-1.02, -HY - 0.50, 0.0), rz=-0.2, scale=0.8)
    put("basket", (-1.02, -HY - 0.50, 0.42), rz=1.0, scale=0.8)
    for k in range(4):
        put("loaf", (-1.02 + 0.11 * math.cos(k * 1.6), -HY - 0.50 + 0.11 * math.sin(k * 1.6), 0.63), rz=k, scale=0.6)
    put("barrel", (-HX - 0.42, -HY - 0.52, 0.0), rz=0.3)
    put("sheaf", (-HX - 0.42, -HY - 0.52, 0.66), rz=0.5, scale=1.25)
    put("sheaf", (-HX - 0.35, -HY - 0.45, 0.64), rz=2.5, scale=1.1, rx=0.14)
    put("board", (2.55, -HY - 2.15, 0.0), rz=math.radians(-18))
    put("crate", (HX + 0.50, -HY + 0.05, 0.0), rz=0.35)
    put("crate", (HX + 0.48, -HY + 0.02, 0.535), rz=-0.2, scale=0.78)
    put("barrel", (HX + 0.52, -HY + 0.95, 0.0), rz=1.2, scale=0.9)
    # gable (entrance) side
    planter((-HX - 0.60, 1.28, 0.0), rz=math.radians(92))
    planter((-HX - 0.72, 2.18, 0.0), rz=math.radians(84), scale=1.1)
    planter((-HX - 0.52, -1.52, 0.0), rz=math.radians(95), scale=0.95)
    planter((-HX - 0.24, 1.25, 0.86), rz=math.radians(90), scale=(1.0, 0.55, 0.5))
    planter((dx, dy - 0.16, dz - 0.29), scale=(0.78, 0.42, 0.42))
    for k, y in enumerate((1.50, 0.92, -0.76)):
        put("sheaf", (-HX - 0.98, y, 2.04), rx=math.pi, rz=k * 1.3, scale=0.9)
    # greenery
    for name, loc, sc in (
            ("bush", (-HX - 0.50, HY + 0.52, 0.55), (1.4, 1.25, 1.2)),
            ("bush_b", (-HX - 0.12, HY + 0.30, 1.45), (1.0, 0.75, 1.15)),
            ("bush", (-HX + 0.45, HY + 0.24, 2.25), (1.1, 0.6, 1.0)),
            ("bush_b", (-HX - 1.25, HY + 0.10, 0.35), 0.95),
            ("bush_b", (-HX - 1.00, HY + 0.78, 1.22), 0.85),
            ("bush_b", (-1.4, HY + 0.45, 0.45), (1.45, 0.95, 1.0)),
            ("bush", (0.6, HY + 0.40, 0.40), (1.2, 0.85, 0.9)),
            ("bush", (2.3, HY + 0.45, 0.38), (1.05, 0.85, 0.85)),
            ("bush", (HX + 0.45, HY - 0.15, 0.60), (1.15, 1.35, 1.25)),
            ("bush_b", (HX + 0.20, HY - 0.30, 1.60), (0.65, 1.0, 1.15)),
            ("bush", (HX + 0.14, HY - 0.75, 2.40), (0.55, 0.9, 0.95)),
            ("bush_b", (HX + 0.60, 0.30, 0.40), (1.0, 1.25, 0.9)),
            ("bush", (HX + 0.80, -HY - 1.20, 0.35), 0.9),
            ("bush_b", (-HX - 1.30, -HY - 0.10, 0.30), 0.8),
            ("bush_b", (-HX - 0.10, -1.05, 2.52), (0.42, 0.55, 0.5))):
        A.add(pr[name], trs(loc, rz=rng.uniform(0, 6), scale=sc), G)
    for loc in ((-HX - 0.62, HY + 0.50, 1.12), (-HX - 1.28, HY + 0.05, 0.72), (HX + 0.62, HY - 0.10, 1.22),
                (HX + 0.70, 0.30, 0.74), (-1.4, HY + 0.60, 0.90), (HX + 0.85, -HY - 1.15, 0.68)):
        A.add(pr["flowers"], trs(loc, rz=rng.uniform(0, 6), scale=1.4), G)
    A.add(build_ground(), None, "preview")
    return A
