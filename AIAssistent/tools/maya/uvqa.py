"""UV checks of a triangle mesh, as numbers (numpy only: runs in mayapy, hython or plain Python).

A game mesh of the buildings carries METRIC TILING UVs: one UV unit is `uv_m` metres of surface (2 m, wood 1 m,
`TDGAssets/Tools/HBuild/game_materials.json`), so a tiling texture has the same size everywhere. What can be
wrong with such UVs, and what `measure()` counts per material (shares are of surface area, lengths in metres):

  zero_uv        triangles with surface but no UV area (the texture is one smeared texel row)
  scale_off      metres per UV unit differs from uv_m by more than SCALE_TOL (texture too big / too small)
  stretched      the texture is longer in one direction than in the other by more than STRETCH_TOL
  tilted         on a wall the texture's V axis is not vertical, on a pitched roof not along the slope, by more
                 than TILT_TOL degrees (courses of stone / rows of shingles run askew). Not counted on grain
                 materials (wood runs along the member) and on flat tops
  upside_down    V axis points down a wall / down a roof slope
  mirrored       the texture is seen from behind (lettering would read backwards)
  flat_seam_m    edges between two triangles in one plane and one material whose UVs do not meet, even after
                 shifting by whole tiles: a visible jump of the texture in the middle of a flat surface
  corner_seam_m  the same for edges where the surface bends (the texture does not wrap round the corner);
                 expected with box mapping, listed for information

For a UNIQUE (atlas) UV set, `measure_atlas()` counts what matters there instead: UVs outside 0-1, overlapping
area, texel density spread, shells and how much of the square is used.
"""
import numpy as np

SCALE_TOL = 0.05
STRETCH_TOL = 0.05
TILT_TOL = 3.0
COPLANAR_DEG = 2.0
UV_EPS = 2e-3            # in UV units: 4 mm at 2 m per tile
MIN_AREA = 1e-8          # m2: smaller triangles are slivers, not surface
UP = np.array([0.0, 1.0, 0.0])


def _frames(P, UV):
    """Per triangle: surface area, normal, signed UV area, dP/du, dP/dv (metres per UV unit)."""
    e1, e2 = P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]
    n = np.cross(e1, e2)
    area = 0.5 * np.linalg.norm(n, axis=1)
    normal = n / np.maximum(np.linalg.norm(n, axis=1), 1e-30)[:, None]
    d1, d2 = UV[:, 1] - UV[:, 0], UV[:, 2] - UV[:, 0]
    det = d1[:, 0] * d2[:, 1] - d1[:, 1] * d2[:, 0]
    safe = np.where(np.abs(det) < 1e-18, 1.0, det)
    dpdu = (e1 * d2[:, 1, None] - e2 * d1[:, 1, None]) / safe[:, None]
    dpdv = (e2 * d1[:, 0, None] - e1 * d2[:, 0, None]) / safe[:, None]
    return area, normal, 0.5 * det, dpdu, dpdv


def _share(mask, area):
    total = float(area.sum())
    return round(float(area[mask].sum()) / total, 4) if total > 0 else 0.0


def measure(P, UV, tri_vertex, material, expected_uv_m=None, grain=()):
    """P (T,3,3) metres, UV (T,3,2), tri_vertex (T,3) vertex ids, material (T,) names.

    expected_uv_m: {material: metres per UV unit}; grain: materials whose texture follows the piece, not gravity.
    Returns {"all": {...}, "materials": {name: {...}}}.
    """
    expected_uv_m = expected_uv_m or {}
    area, normal, uv_area, dpdu, dpdv = _frames(P, UV)
    real = area > MIN_AREA
    zero = real & (np.abs(uv_area) < 1e-10)
    ok = real & ~zero
    # singular values of the 3x2 map UV -> surface: metres per UV unit along the two principal directions
    a = np.einsum("ij,ij->i", dpdu, dpdu)
    b = np.einsum("ij,ij->i", dpdu, dpdv)
    c = np.einsum("ij,ij->i", dpdv, dpdv)
    mean, diff = 0.5 * (a + c), np.sqrt(np.maximum(0.25 * (a - c) ** 2 + b * b, 0.0))
    s1, s2 = np.sqrt(np.maximum(mean + diff, 0.0)), np.sqrt(np.maximum(mean - diff, 1e-30))
    scale = np.sqrt(s1 * s2)                                   # metres per UV unit (area-true)
    stretch = s1 / s2

    up_dot = normal @ UP
    wall = np.abs(up_dot) < 0.3
    roof = (np.abs(up_dot) >= 0.3) & (np.abs(up_dot) < 0.985)
    uphill = UP[None, :] - up_dot[:, None] * normal            # steepest ascent in the plane of the face
    uphill /= np.maximum(np.linalg.norm(uphill, axis=1), 1e-30)[:, None]
    vdir = dpdv / np.maximum(np.linalg.norm(dpdv, axis=1), 1e-30)[:, None]
    cosv = np.clip(np.einsum("ij,ij->i", vdir, uphill), -1.0, 1.0)
    tilt = np.degrees(np.arccos(np.abs(cosv)))
    # seen from outside, u x v must point along the normal; otherwise the texture is mirrored
    mirrored = np.einsum("ij,ij->i", np.cross(dpdu, dpdv), normal) < 0

    on_grain = np.isin(material, list(grain))
    flat_len, corner_len, flat_mat, corner_mat = _seams(P, UV, tri_vertex, material, normal, real)

    def block(sel, name=None):
        ar = area
        m = sel & ok
        surface = float(ar[sel & real].sum())
        out = {"triangles": int(sel.sum()), "area_m2": round(surface, 2), "zero_uv": int((sel & zero).sum()),
               "zero_uv_share": round(float(ar[sel & zero].sum()) / surface, 4) if surface > 0 else 0.0}
        if not m.any():
            return out
        w = ar[m]
        order = np.argsort(scale[m])
        cum = np.cumsum(w[order])
        med = float(scale[m][order][np.searchsorted(cum, 0.5 * cum[-1])])
        out["uv_m_median"] = round(med, 4)
        exp = expected_uv_m.get(name) if name else None
        if exp:
            out["uv_m_expected"] = exp
            out["scale_off"] = _share(np.abs(scale[m] / exp - 1.0) > SCALE_TOL, w)
        out["stretched"] = _share(stretch[m] > 1.0 + STRETCH_TOL, w)
        out["stretch_p95"] = round(float(np.percentile(stretch[m], 95)), 3)
        out["mirrored"] = _share(mirrored[m], w)
        if name is None or name not in grain:
            g = m & (wall | roof) & ~on_grain
            if g.any():
                out["tilted"] = _share(tilt[g] > TILT_TOL, ar[g])
                out["upside_down"] = _share((cosv[g] < 0) & (tilt[g] <= 45.0), ar[g])
        return out

    everything = np.ones(len(area), dtype=bool)
    result = {"all": block(everything), "materials": {}}
    result["all"]["flat_seam_m"] = round(float(flat_len), 2)
    result["all"]["corner_seam_m"] = round(float(corner_len), 2)
    for name in sorted(set(material.tolist())):
        blk = block(material == name, name)
        blk["flat_seam_m"] = round(float(flat_mat.get(name, 0.0)), 2)
        blk["corner_seam_m"] = round(float(corner_mat.get(name, 0.0)), 2)
        result["materials"][name] = blk
    return result


def _seams(P, UV, tri_vertex, material, normal, real):
    """Edges shared by two triangles of one material whose UVs do not meet (modulo whole tiles)."""
    T = len(tri_vertex)
    corners = np.array([[0, 1], [1, 2], [2, 0]])
    a = tri_vertex[:, corners[:, 0]].reshape(-1)
    b = tri_vertex[:, corners[:, 1]].reshape(-1)
    tri = np.repeat(np.arange(T), 3)
    slot = np.tile(np.arange(3), T)
    lo, hi = np.minimum(a, b), np.maximum(a, b)
    key = lo.astype(np.int64) * (int(tri_vertex.max()) + 1) + hi
    order = np.argsort(key, kind="stable")
    key, tri, slot, a = key[order], tri[order], slot[order], a[order]
    same = key[1:] == key[:-1]
    # manifold pairs only: an edge key that occurs exactly twice
    first = np.concatenate(([True], ~same))
    run_id = np.cumsum(first) - 1
    counts = np.bincount(run_id)
    pair_start = np.flatnonzero(first & (counts[run_id] == 2))
    i, j = pair_start, pair_start + 1
    t1, t2, s1, s2 = tri[i], tri[j], slot[i], slot[j]
    keep = (material[t1] == material[t2]) & real[t1] & real[t2]
    t1, t2, s1, s2, a1, a2 = t1[keep], t2[keep], s1[keep], s2[keep], a[i][keep], a[j][keep]
    c = corners
    # UV at the two ends of the edge, in each triangle, matched by vertex id
    u1a, u1b = UV[t1, c[s1, 0]], UV[t1, c[s1, 1]]
    u2a, u2b = UV[t2, c[s2, 0]], UV[t2, c[s2, 1]]
    swap = a1 != a2                                            # the neighbour walks the edge the other way
    u2a2 = np.where(swap[:, None], u2b, u2a)
    u2b2 = np.where(swap[:, None], u2a, u2b)
    da, db = u1a - u2a2, u1b - u2b2
    # a shift by whole tiles is invisible when it is the same at both ends
    shift = np.round(da)
    gap = np.maximum(np.abs(da - shift).max(axis=1), np.abs(db - shift).max(axis=1))
    broken = gap > UV_EPS
    length = np.linalg.norm(P[t1, c[s1, 0]] - P[t1, c[s1, 1]], axis=1)
    cosn = np.clip(np.einsum("ij,ij->i", normal[t1], normal[t2]), -1.0, 1.0)
    flat = cosn > np.cos(np.radians(COPLANAR_DEG))
    flat_mat, corner_mat = {}, {}
    names = material[t1]
    for name in set(names.tolist()):
        sel = names == name
        flat_mat[name] = float(length[sel & broken & flat].sum())
        corner_mat[name] = float(length[sel & broken & ~flat].sum())
    return float(length[broken & flat].sum()), float(length[broken & ~flat].sum()), flat_mat, corner_mat


def measure_atlas(P, UV, resolution=1024, target=None):
    """A unique UV set: bounds, overlap (rasterised at `resolution`), texel density spread, coverage."""
    area, _n, uv_area, _du, _dv = _frames(P, UV)
    real = area > MIN_AREA
    out = {"triangles": int(len(area)),
           "outside_0_1": int(((UV < -1e-6) | (UV > 1 + 1e-6)).any(axis=(1, 2)).sum()),
           "zero_uv": int((real & (np.abs(uv_area) < 1e-12)).sum()),
           "mirrored_share": _share(uv_area[real] < 0, area[real])}
    ok = real & (np.abs(uv_area) >= 1e-12)
    density = np.sqrt(np.abs(uv_area[ok]) / area[ok])         # UV units per metre
    out["uv_per_m_median"] = round(float(np.median(density)), 5)
    out["density_p5_p95"] = [round(float(np.percentile(density, 5)), 5), round(float(np.percentile(density, 95)), 5)]
    out["texels_per_m_at_%d" % (target or resolution)] = round(float(np.median(density)) * (target or resolution), 1)
    # coverage and overlap: count how many triangles cover each texel centre
    grid = np.zeros((resolution, resolution), dtype=np.uint16)
    uv = np.clip(UV, 0.0, 1.0) * resolution
    for t in np.flatnonzero(ok):
        (x0, y0), (x1, y1), (x2, y2) = uv[t]
        xa, xb = int(np.floor(min(x0, x1, x2))), int(np.ceil(max(x0, x1, x2)))
        ya, yb = int(np.floor(min(y0, y1, y2))), int(np.ceil(max(y0, y1, y2)))
        xa, ya, xb, yb = max(xa, 0), max(ya, 0), min(xb, resolution), min(yb, resolution)
        if xa >= xb or ya >= yb:
            continue
        xs = np.arange(xa, xb) + 0.5
        ys = np.arange(ya, yb) + 0.5
        X, Y = np.meshgrid(xs, ys)
        d = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2)
        if abs(d) < 1e-12:
            continue
        w0 = ((y1 - y2) * (X - x2) + (x2 - x1) * (Y - y2)) / d
        w1 = ((y2 - y0) * (X - x2) + (x0 - x2) * (Y - y2)) / d
        inside = (w0 >= 0) & (w1 >= 0) & (w0 + w1 <= 1)
        grid[ya:yb, xa:xb] += inside.astype(np.uint16)
    covered = grid > 0
    out["coverage"] = round(float(covered.mean()), 4)
    out["overlap_share_of_covered"] = round(float((grid > 1).sum()) / max(int(covered.sum()), 1), 4)
    return out
