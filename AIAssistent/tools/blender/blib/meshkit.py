"""meshkit: low-poly parts with explicit UV islands, built for baking.

A Part collects faces in its own local frame. Every face belongs to an island
whose UVs are given in metres, so the packer keeps one texel density for the
whole texture set. Two extra corner attributes travel with the mesh:

    lp  local 3D position (grain direction = x), input of the 3D procedural textures
    pc  pattern coordinate (u, v, rnd): face-local 2D metres + one random per piece

Placing the same Part twice makes the second copy an instance: it shares the
UVs of the first one (flag ``inst`` on its faces, skipped when baking).
"""
import math
import random
import zlib

import bmesh
import bpy
from mathutils import Matrix, Vector

TAU = math.tau


def seed_of(name):
    return zlib.crc32(name.encode("utf-8"))


def frame(origin, xdir, zhint):
    """4x4 with local X along xdir, local Z as close to zhint as possible."""
    x = Vector(xdir).normalized()
    z = Vector(zhint)
    z = z - x * z.dot(x)
    if z.length < 1e-6:
        z = x.orthogonal()
    z.normalize()
    y = z.cross(x)
    o = Vector(origin)
    return Matrix(((x.x, y.x, z.x, o.x), (x.y, y.y, z.y, o.y), (x.z, y.z, z.z, o.z), (0, 0, 0, 1)))


def trs(loc=(0, 0, 0), rz=0.0, scale=1.0, rx=0.0, ry=0.0):
    if isinstance(scale, (int, float)):
        scale = (scale, scale, scale)
    m = Matrix.Translation(Vector(loc))
    m = m @ Matrix.Rotation(rz, 4, "Z") @ Matrix.Rotation(ry, 4, "Y") @ Matrix.Rotation(rx, 4, "X")
    return m @ Matrix.Diagonal((scale[0], scale[1], scale[2], 1.0))


class Face:
    __slots__ = ("co", "uv", "lp", "pc", "mat", "isl", "inst")

    def __init__(self, co, uv, lp, pc, mat, isl, inst):
        self.co, self.uv, self.lp, self.pc, self.mat, self.isl, self.inst = co, uv, lp, pc, mat, isl, inst


class Part:
    def __init__(self, name):
        self.name = name
        self.faces = []
        self.isl_td = []
        self.soft = False          # True: no hard edges inside this part (foliage, cloth)
        self.rng = random.Random(seed_of(name))

    # ------------------------------------------------------------ basics
    def island(self, td=1.0):
        self.isl_td.append(td)
        return len(self.isl_td) - 1

    def rnd(self):
        return self.rng.random()

    def lpo(self):
        r = self.rng
        return Vector((r.uniform(0, 40), r.uniform(0, 40), r.uniform(0, 40)))

    def face(self, co, uv, mat, isl, lp=None, pc=None, rnd=0.0, nhint=None, inst=False):
        co = [Vector(c) for c in co]
        uv = [(float(u), float(v)) for u, v in uv]
        lp = [Vector(c) for c in (lp if lp is not None else co)]
        pc = [tuple(p) for p in pc] if pc is not None else [(u, v, rnd) for u, v in uv]
        if nhint is not None:
            n = Vector((0, 0, 0))
            for i in range(len(co)):
                a, b = co[i], co[(i + 1) % len(co)]
                n += Vector(((a.y - b.y) * (a.z + b.z), (a.z - b.z) * (a.x + b.x), (a.x - b.x) * (a.y + b.y)))
            if n.dot(Vector(nhint)) < 0:
                co.reverse(), uv.reverse(), lp.reverse(), pc.reverse()
        self.faces.append(Face(co, uv, lp, pc, mat, isl, inst))

    def planar(self, co, mat, nhint=None, uaxis=None, td=1.0, rnd=None, isl=None, uvo=None, uv0=(0.0, 0.0),
               lpo=None, inst=False):
        """Flat polygon, UV = projection on its own plane (metres)."""
        co = [Vector(c) for c in co]
        n = Vector((0, 0, 0))
        for i in range(len(co)):
            a, b = co[i], co[(i + 1) % len(co)]
            n += Vector(((a.y - b.y) * (a.z + b.z), (a.z - b.z) * (a.x + b.x), (a.x - b.x) * (a.y + b.y)))
        n.normalize()
        if nhint is not None and n.dot(Vector(nhint)) < 0:
            co.reverse()
            n = -n
        u = Vector(uaxis) if uaxis is not None else (co[1] - co[0])
        u = (u - n * u.dot(n)).normalized()
        v = n.cross(u)
        o = Vector(uvo) if uvo is not None else co[0]
        uv = [((c - o).dot(u) + uv0[0], (c - o).dot(v) + uv0[1]) for c in co]
        rnd = self.rnd() if rnd is None else rnd
        lpo = Vector((0, 0, 0)) if lpo is None else lpo
        if isl is None:
            isl = self.island(td)
        self.faces.append(Face(co, uv, [c + lpo for c in co], [(a, b, rnd) for a, b in uv], mat, isl, inst))
        return isl

    # ------------------------------------------------------------ primitives
    def box(self, M, lo, hi, mat, skip=(), only=None, td=1.0, rnd=None, lpo=None, mats=None, inst_faces=()):
        """Box lo..hi in the frame M; local X is the grain / length direction."""
        x0, y0, z0 = lo
        x1, y1, z1 = hi
        rnd = self.rnd() if rnd is None else rnd
        lpo = self.lpo() if lpo is None else lpo
        fx = lambda p: (p[1], p[2])
        fy = lambda p: (p[0], p[2])
        fz = lambda p: (p[0], p[1])
        faces = {
            "+z": ([(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)], fz),
            "-z": ([(x0, y0, z0), (x0, y1, z0), (x1, y1, z0), (x1, y0, z0)], fz),
            "+y": ([(x1, y1, z0), (x0, y1, z0), (x0, y1, z1), (x1, y1, z1)], fy),
            "-y": ([(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)], fy),
            "+x": ([(x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (x1, y0, z1)], fx),
            "-x": ([(x0, y1, z0), (x0, y0, z0), (x0, y0, z1), (x0, y1, z1)], fx),
        }
        for k, (pts, uvf) in faces.items():
            if k in skip or (only is not None and k not in only):
                continue
            uv = [uvf(p) for p in pts]
            m = mats.get(k, mat) if mats else mat
            self.faces.append(Face([M @ Vector(p) for p in pts], uv, [Vector(p) + lpo for p in pts],
                                   [(a, b, rnd) for a, b in uv], m, self.island(td), k in inst_faces))

    def beam(self, p0, p1, w, d0, d1, normal, mat, skip=("-z",), only=None, td=1.0, ext0=0.0, ext1=0.0, rnd=None):
        """Box along p0->p1, width w across, from d0 to d1 along normal."""
        p0, p1 = Vector(p0), Vector(p1)
        M = frame(p0, p1 - p0, normal)
        L = (p1 - p0).length
        self.box(M, (-ext0, -w / 2, d0), (L + ext1, w / 2, d1), mat, skip=skip, only=only, td=td, rnd=rnd)

    def prism(self, M, poly, z0, z1, mat, front=True, back=True, sides=True, skip_sides=(), td=1.0, rnd=None,
              side_mat=None, break_angle=40.0, lpo=None, side_td=None):
        """Extrude a CCW 2D polygon (local XY) from z0 to z1."""
        n = len(poly)
        rnd = self.rnd() if rnd is None else rnd
        lpo = self.lpo() if lpo is None else lpo
        side_mat = side_mat or mat
        side_td = td if side_td is None else side_td

        def add(pts, uv, m, isl):
            self.faces.append(Face([M @ Vector(p) for p in pts], uv, [Vector(p) + lpo for p in pts],
                                   [(a, b, rnd) for a, b in uv], m, isl, False))

        if front:
            add([(x, y, z1) for x, y in poly], [(x, y) for x, y in poly], mat, self.island(td))
        if back:
            rp = list(reversed(poly))
            add([(x, y, z0) for x, y in rp], [(x, y) for x, y in rp], mat, self.island(td))
        if sides:
            isl, ucur, prev = None, 0.0, None
            for i in range(n):
                a, b = poly[i], poly[(i + 1) % n]
                d = Vector((b[0] - a[0], b[1] - a[1]))
                L = d.length
                if L < 1e-7:
                    continue
                if i in skip_sides:
                    isl, prev = None, None
                    continue
                d /= L
                if isl is None or prev is None or math.degrees(math.acos(max(-1, min(1, prev.dot(d))))) > break_angle:
                    isl, ucur = self.island(side_td), 0.0
                pts = [(a[0], a[1], z0), (b[0], b[1], z0), (b[0], b[1], z1), (a[0], a[1], z1)]
                uv = [(ucur, 0.0), (ucur + L, 0.0), (ucur + L, z1 - z0), (ucur, z1 - z0)]
                add(pts, uv, side_mat, isl)
                ucur += L
                prev = d

    def lathe(self, M, prof, n, mat, cap0=None, cap1=None, td=1.0, rnd=None, phase=0.0, jitter=0.0, lpo=None,
              squash=(1.0, 1.0)):
        """Revolve profile [(r, z), ...] (bottom to top) around local Z. cap0/cap1 = material or None."""
        rnd = self.rnd() if rnd is None else rnd
        lpo = self.lpo() if lpo is None else lpo
        rref = max(r for r, _ in prof)
        cum = [0.0]
        for j in range(len(prof) - 1):
            cum.append(cum[-1] + math.hypot(prof[j + 1][0] - prof[j][0], prof[j + 1][1] - prof[j][1]))
        jr = random.Random(int(rnd * 1e6))
        jit = [[1.0 + (jr.uniform(-jitter, jitter) if jitter else 0.0) for _ in range(n)] for _ in prof]

        def P(j, i):
            r, z = prof[j]
            r *= jit[j][i % n]
            a = phase + TAU * (i % n) / n
            return (r * math.cos(a) * squash[0], r * math.sin(a) * squash[1], z)

        isl = self.island(td)
        for j in range(len(prof) - 1):
            for i in range(n):
                u0, u1 = i / n * TAU * rref, (i + 1) / n * TAU * rref
                pts = [P(j, i), P(j, i + 1), P(j + 1, i + 1), P(j + 1, i)]
                uv = [(u0, cum[j]), (u1, cum[j]), (u1, cum[j + 1]), (u0, cum[j + 1])]
                if prof[j][0] < 1e-6:
                    pts, uv = [pts[0], pts[2], pts[3]], [((u0 + u1) / 2, cum[j]), uv[2], uv[3]]
                elif prof[j + 1][0] < 1e-6:
                    pts, uv = [pts[0], pts[1], pts[2]], [uv[0], uv[1], ((u0 + u1) / 2, cum[j + 1])]
                self.faces.append(Face([M @ Vector(p) for p in pts], uv,
                                       [Vector((p[2], p[0], p[1])) + lpo for p in pts],
                                       [(b, a, rnd) for a, b in uv], mat, isl, False))
        for cap, j, flip in ((cap0, 0, True), (cap1, len(prof) - 1, False)):
            if cap is None or prof[j][0] < 1e-6:
                continue
            pts = [P(j, i) for i in range(n)]
            if flip:
                pts.reverse()
            uv = [(p[0], p[1]) for p in pts]
            self.faces.append(Face([M @ Vector(p) for p in pts], uv, [Vector(p) + lpo for p in pts],
                                   [(a, b, rnd) for a, b in uv], cap, self.island(td), False))

    def disc(self, M, r, n, mat, td=1.0, rnd=None, cup=0.0, phase=0.0):
        """Small fan (flowers): pc.u = 0 at the centre, 1 at the rim."""
        rnd = self.rnd() if rnd is None else rnd
        isl = self.island(td)
        c = (0.0, 0.0, 0.0)
        for i in range(n):
            a0, a1 = phase + TAU * i / n, phase + TAU * (i + 1) / n
            p0 = (r * math.cos(a0), r * math.sin(a0), cup)
            p1 = (r * math.cos(a1), r * math.sin(a1), cup)
            pts = [c, p0, p1]
            self.faces.append(Face([M @ Vector(p) for p in pts], [(p[0] + r, p[1] + r) for p in pts],
                                   [Vector(p) for p in pts], [(0, 0, rnd), (1, 0, rnd), (1, 0, rnd)], mat, isl, False))


# ---------------------------------------------------------------- packing
def _skyline(rects, W, H):
    order = sorted(range(len(rects)), key=lambda i: (-max(rects[i]), -min(rects[i])))
    sky = [[0, 0, W]]
    out = [None] * len(rects)
    for i in order:
        best = None
        for rot in (0, 1):
            w, h = rects[i] if not rot else (rects[i][1], rects[i][0])
            if w > W or h > H:
                continue
            for k in range(len(sky)):
                x = sky[k][0]
                if x + w > W:
                    break
                y, left, j = 0, w, k
                while left > 0:
                    y = max(y, sky[j][1])
                    left -= sky[j][2]
                    j += 1
                if y + h > H:
                    continue
                score = (y + h, y, x)
                if best is None or score < best[0]:
                    best = (score, x, y, w, h, rot)
            if rects[i][0] == rects[i][1]:
                break
        if best is None:
            return None
        _, x, y, w, h, rot = best
        out[i] = (x, y, rot)
        new, x1 = [], x + w
        placed = False
        for sx, sy, sw in sky:
            sx1 = sx + sw
            if sx1 <= x or sx >= x1:
                new.append([sx, sy, sw])
                continue
            if sx < x:
                new.append([sx, sy, x - sx])
            if not placed:
                new.append([x, y + h, w])
                placed = True
            if sx1 > x1:
                new.append([x1, sy, sx1 - x1])
        merged = []
        for s in sorted(new):
            if merged and merged[-1][1] == s[1] and merged[-1][0] + merged[-1][2] == s[0]:
                merged[-1][2] += s[2]
            else:
                merged.append(s)
        sky = merged
    return out


def pack_islands(sizes, tex, pad):
    """sizes in metres -> (px per metre, [(x, y, rot)] in pixels)."""
    area = sum(w * h for w, h in sizes)
    hi = math.sqrt(tex * tex / area)
    lo = hi * 0.35
    best = None
    for _ in range(9):
        mid = (lo + hi) / 2
        rects = [(max(1, math.ceil(w * mid)) + pad, max(1, math.ceil(h * mid)) + pad) for w, h in sizes]
        res = _skyline(rects, tex, tex)
        if res is None:
            hi = mid
        else:
            best, lo = (mid, res), mid
    if best is None:
        raise RuntimeError("islands do not fit")
    return best


# ---------------------------------------------------------------- assembly
class Assembly:
    def __init__(self):
        self.items = {}

    def add(self, part, M=None, group="building"):
        self.items.setdefault(group, []).append((part, M if M is not None else Matrix.Identity(4)))

    def build(self, group, name, materials, tex, pad, collection, sharp_deg=50.0):
        items = self.items[group]
        parts, index = [], {}
        for part, _ in items:
            if id(part) not in index:
                index[id(part)] = len(parts)
                parts.append(part)
        box = {}
        for pi, part in enumerate(parts):
            for f in part.faces:
                r = box.setdefault((pi, f.isl), [1e9, 1e9, -1e9, -1e9])
                for u, v in f.uv:
                    r[0], r[1], r[2], r[3] = min(r[0], u), min(r[1], v), max(r[2], u), max(r[3], v)
        keys = list(box)
        tds = [parts[pi].isl_td[isl] for pi, isl in keys]
        sizes = [((box[k][2] - box[k][0]) * td, (box[k][3] - box[k][1]) * td) for k, td in zip(keys, tds)]
        S, places = pack_islands(sizes, tex, pad)
        xf = {}
        for k, td, (w, h), (x, y, rot) in zip(keys, tds, sizes, places):
            xf[k] = (box[k][0], box[k][1], td * S, x + pad / 2, y + pad / 2, rot, h * S)

        used = []
        for part in parts:
            for f in part.faces:
                if f.mat not in used:
                    used.append(f.mat)
        slot = {m: i for i, m in enumerate(used)}

        bm = bmesh.new()
        uvl = bm.loops.layers.uv.new("UVMap")
        lpl = bm.loops.layers.float_vector.new("lp")
        pcl = bm.loops.layers.float_vector.new("pc")
        instl = bm.faces.layers.int.new("inst")
        softl = bm.faces.layers.int.new("soft")
        placed, skipped, skipped_in = set(), 0, {}
        for part, M in items:
            pi = index[id(part)]
            is_inst = id(part) in placed
            placed.add(id(part))
            vmap = {}
            for f in part.faces:
                vs = []
                for c in f.co:
                    key = (round(c.x, 5), round(c.y, 5), round(c.z, 5))
                    v = vmap.get(key)
                    if v is None:
                        v = vmap[key] = bm.verts.new(M @ c)
                    vs.append(v)
                if len(set(vs)) < len(vs) or len(vs) < 3:
                    skipped += 1
                    skipped_in[part.name] = skipped_in.get(part.name, 0) + 1
                    continue
                try:
                    bf = bm.faces.new(vs)
                except ValueError:
                    skipped += 1
                    skipped_in[part.name + ":dup"] = skipped_in.get(part.name + ":dup", 0) + 1
                    continue
                bf.material_index = slot[f.mat]
                bf.smooth = True
                bf[instl] = 1 if (is_inst or f.inst) else 0
                bf[softl] = 1 if part.soft else 0
                mu, mv, s, ox, oy, rot, hpx = xf[(pi, f.isl)]
                for loop, (u, v), lp, pc in zip(bf.loops, f.uv, f.lp, f.pc):
                    lu, lv = (u - mu) * s, (v - mv) * s
                    if rot:
                        lu, lv = hpx - lv, lu
                    loop[uvl].uv = ((ox + lu) / tex, (oy + lv) / tex)
                    loop[lpl] = lp
                    loop[pcl] = pc
        thr = math.radians(sharp_deg)
        bm.normal_update()                     # new faces have no normal yet; the angle test needs them
        n_sharp = 0
        for e in bm.edges:
            fs = e.link_faces
            if len(fs) != 2 or (fs[0][softl] and fs[1][softl]):
                e.smooth = True
            else:
                e.smooth = e.calc_face_angle(0.0) <= thr
                n_sharp += not e.smooth
        bm.faces.layers.int.remove(softl)
        me = bpy.data.meshes.new(name)
        bm.to_mesh(me)
        bm.free()
        for m in used:
            me.materials.append(materials[m])
        ob = bpy.data.objects.new(name, me)
        collection.objects.link(ob)
        info = dict(px_per_m=S, islands=len(keys), faces=len(me.polygons), skipped=skipped, skipped_in=skipped_in, sharp_edges=n_sharp,
                    area_m2=sum(w * h for w, h in sizes), materials=used)
        return ob, info
