"""Coplanar-overlap (z-fight) finder / resolver for the building export.

Two faces of different parts that lie in the same plane, face the same way and overlap flicker in Unreal
(z-fighting): a valance on a beam, a trim on a wall, a stone plinth face on a wall face. `resolve` moves the
face of the smaller part 4 mm along its normal, a few passes for stacks of layers. Works on plain numpy arrays
(testable without Houdini); `apply_to_houdini` is the wrapper used by export_hip_buildings.py in a Python SOP.
"""
import numpy as np

LAST = None                                         # stats of the last apply_to_houdini call

def tri_overlap_area(A, B):
    """Area of intersection of two 2D triangles (Sutherland-Hodgman clip of A by B)."""
    def area(P):
        x, y = P[:, 0], P[:, 1]
        return 0.5 * (np.dot(x, np.roll(y, -1)) - np.dot(y, np.roll(x, -1)))
    if area(B) < 0:
        B = B[::-1]
    if area(A) < 0:
        A = A[::-1]
    poly = [tuple(p) for p in A]
    for i in range(3):
        a, b = B[i], B[(i + 1) % 3]
        ex, ey = b[0] - a[0], b[1] - a[1]
        out = []
        n = len(poly)
        if n == 0:
            return 0.0
        for k in range(n):
            p, q = poly[k], poly[(k + 1) % n]
            dp = ex * (p[1] - a[1]) - ey * (p[0] - a[0])
            dq = ex * (q[1] - a[1]) - ey * (q[0] - a[0])
            if dp >= 0:
                out.append(p)
            if (dp >= 0) != (dq >= 0):
                t = dp / (dp - dq)
                out.append((p[0] + t * (q[0] - p[0]), p[1] + t * (q[1] - p[1])))
        poly = out
    if len(poly) < 3:
        return 0.0
    P = np.array(poly)
    return abs(area(P))


def pieces_of(nv, T):
    par = np.arange(nv)
    def find(x):
        while par[x] != x:
            par[x] = par[par[x]]
            x = par[x]
        return x
    for t in T:
        r = find(t[0])
        for v in t[1:]:
            par[find(v)] = r
    return np.array([find(t[0]) for t in T])


def find_overlaps(V, T, mat, min_area=2e-4, tol=0.002):
    """Pairs of triangles from different pieces and different materials that lie in the same plane, face the
    same way and overlap. Returns (pairs [(i, j, area)], piece_of_triangle, unit normals)."""
    a, b, c = V[T[:, 0]], V[T[:, 1]], V[T[:, 2]]
    n = np.cross(b - a, c - a)
    ar = np.linalg.norm(n, axis=1)
    ok = ar > 1e-9
    n[ok] /= ar[ok][:, None]
    d = (n * a).sum(1)
    piece = pieces_of(len(V), T)
    groups = {}
    for i in np.nonzero(ok)[0]:
        groups.setdefault((tuple(np.round(n[i] * 100).astype(int)), int(np.floor(d[i] / tol + 0.5))), []).append(i)
    pairs = []
    for ids in groups.values():
        if len(ids) < 2:
            continue
        ids = np.array(ids)
        if len(set(mat[ids])) < 2:
            continue
        nn = n[ids[0]]
        u = np.cross(nn, [0.0, 1.0, 0.0] if abs(nn[1]) < 0.9 else [1.0, 0.0, 0.0])
        u /= np.linalg.norm(u)
        w = np.cross(nn, u)
        P2 = np.stack([V[T[ids]] @ u, V[T[ids]] @ w], -1)            # (k, 3, 2)
        lo, hi = P2.min(1), P2.max(1)
        for x in range(len(ids)):
            cand = np.nonzero((mat[ids] != mat[ids[x]]) & (piece[ids] != piece[ids[x]]) & (np.arange(len(ids)) > x) &
                              (lo[:, 0] < hi[x, 0] - 1e-4) & (hi[:, 0] > lo[x, 0] + 1e-4) &
                              (lo[:, 1] < hi[x, 1] - 1e-4) & (hi[:, 1] > lo[x, 1] + 1e-4))[0]
            for y in cand:
                A = tri_overlap_area(P2[x], P2[y])
                if A > min_area:
                    pairs.append((int(ids[x]), int(ids[y]), A))
    return pairs, piece, n


def resolve(V, T, mat, eps=0.004, max_levels=4):
    """Returns (new V, stats). In every overlap the smaller piece is the overlay: all its faces in that plane
    move eps (x level) along the normal. A few passes handle stacks of three or more layers."""
    V = V.copy()
    stats = {"passes": 0, "pairs_first": 0, "area_first_m2": 0.0, "moved_faces": 0}
    for it in range(max_levels):
        pairs, piece, n = find_overlaps(V, T, mat)
        if it == 0:
            stats["pairs_first"] = len(pairs)
            stats["area_first_m2"] = round(float(sum(p[2] for p in pairs)), 3)
        if not pairs:
            break
        stats["passes"] = it + 1
        size = {}
        for p in set(piece):
            vv = V[np.unique(T[piece == p])]
            size[p] = float(np.linalg.norm(vv.max(0) - vv.min(0)))
        move = np.zeros(len(T), bool)
        for i, j, A in pairs:
            k = i if size[piece[i]] <= size[piece[j]] else j
            move[k] = True
        # the whole coplanar face of that piece moves, not only the triangles that overlap
        a = V[T[:, 0]]
        d = (n * a).sum(1)
        done = set()
        for k in np.nonzero(move)[0]:
            key = (piece[k], tuple(np.round(n[k] * 100).astype(int)), int(np.floor(d[k] / 0.002 + 0.5)))
            if key in done:
                continue
            done.add(key)
            same = (piece == piece[k]) & (np.abs((n * n[k]).sum(1) - 1) < 1e-3) & (np.abs(d - d[k]) < 0.002)
            pts = np.unique(T[same])
            V[pts] += n[k] * eps
            stats["moved_faces"] += 1
    pairs, _, _ = find_overlaps(V, T, mat)
    stats["pairs_left"] = len(pairs)
    stats["area_left_m2"] = round(float(sum(p[2] for p in pairs)), 3)
    return V, stats


def apply_to_houdini(geo, eps=0.004, max_tris=400000):
    """geo: writable hou.Geometry of triangles with prim s@mat_id. Returns the stats dict of `resolve`."""
    prims = geo.prims()
    if len(prims) > max_tris:
        return {"skipped": "more than %d triangles" % max_tris}
    V = np.array(geo.pointFloatAttribValues("P"), dtype=np.float64).reshape(-1, 3)
    T = np.array([[v.point().number() for v in p.vertices()] for p in prims], dtype=np.int64)
    if T.ndim != 2 or T.shape[1] != 3:
        return {"skipped": "geometry is not triangulated"}
    names = geo.primStringAttribValues("mat_id")
    ids = {}
    mat = np.array([ids.setdefault(n, len(ids)) for n in names])
    V2, stats = resolve(V, T, mat, eps=eps)
    geo.setPointFloatAttribValues("P", V2.reshape(-1).tolist())
    return stats
