"""Procedural source materials. They exist to be baked: every material ends in
named reroutes (OUT_color, OUT_rm, OUT_emit) plus a BSDF whose normal carries
the bevel shader and the bump of the procedural height."""
import bpy

from .nodekit import NK, hexc, scale_c, srgb


def _finish(nk, color, height=None, rough=0.8, metal=0.0, emit=None, emit_strength=0.0, bevel=0.01,
            bump=0.005, wear=0.35, cavity=0.5, wear_col=None):
    N = nk.geo("Normal")
    col = color if isinstance(color, bpy.types.NodeSocket) else nk.rgb(color)
    bev = nk.new("ShaderNodeBevel", samples=4)
    nk.set(bev.inputs["Radius"], bevel)
    if wear > 0 or cavity > 0:
        bev2 = nk.new("ShaderNodeBevel", samples=4)
        nk.set(bev2.inputs["Radius"], bevel * 2.5)
        edge = nk.mapr(nk.vm("DOT_PRODUCT", bev2.outputs[0], N), 0.995, 0.80, 0.0, 1.0)
        ao = nk.new("ShaderNodeAmbientOcclusion", samples=4, only_local=True, inside=False)
        nk.set(ao.inputs["Distance"], max(bevel * 9.0, 0.05))
        aov = ao.outputs["AO"]
        if wear > 0:
            convex = nk.mul(edge, nk.mapr(aov, 0.62, 0.92, 0.0, 1.0, smooth=True))
            col = nk.mix(nk.mul(convex, wear), col, wear_col or srgb(0.95, 0.85, 0.70), "SCREEN")
        if cavity > 0:
            cav = nk.mapr(aov, 0.25, 0.95, 1.0, 0.0, smooth=True)
            col = nk.mix(nk.mul(cav, cavity), col, srgb(0.42, 0.33, 0.30), "MULTIPLY")
    normal = bev.outputs[0]
    if height is not None:
        b = nk.new("ShaderNodeBump")
        nk.set(b.inputs["Height"], height)
        nk.set(b.inputs["Distance"], bump)
        nk.set(b.inputs["Strength"], 1.0)
        nk.set(b.inputs["Normal"], normal)
        normal = b.outputs[0]

    def reroute(name, v):
        r = nk.new("NodeReroute")
        r.name = name
        nk.set(r.inputs[0], v)
        return r.outputs[0]

    rs = rough if isinstance(rough, bpy.types.NodeSocket) else nk.value(rough)
    ms = metal if isinstance(metal, bpy.types.NodeSocket) else nk.value(metal)
    o_col = reroute("OUT_color", col)
    o_rm = reroute("OUT_rm", nk.comb(rs, ms, 1.0))
    o_emit = reroute("OUT_emit", emit if emit is not None else nk.rgb((0, 0, 0, 1)))
    bsdf = nk.new("ShaderNodeBsdfPrincipled")
    bsdf.name = "BSDF"
    nk.set(bsdf.inputs["Base Color"], o_col)
    nk.set(bsdf.inputs["Roughness"], rs)
    nk.set(bsdf.inputs["Metallic"], ms)
    nk.set(bsdf.inputs["Normal"], normal)
    nk.set(bsdf.inputs["Emission Color"], o_emit)
    nk.set(bsdf.inputs["Emission Strength"], emit_strength)
    out = nk.new("ShaderNodeOutputMaterial")
    out.name = "MAT_OUT"
    nk.set(out.inputs["Surface"], bsdf.outputs[0])
    em = nk.new("ShaderNodeEmission")
    em.name = "BAKE_EMIT"
    img = nk.new("ShaderNodeTexImage")
    img.name = "BAKE_IMG"
    return nk.mat


def wood(mat, dark, mid, light, plank=0.0, bevel=0.012, rough=0.8, wear=0.4, bump=0.004, tint=0.35, streak=20.0):
    nk = NK(mat)
    lp = nk.attr("lp")
    u, v, rnd = nk.sep(nk.attr("pc"))
    g1 = nk.noise(nk.vm("MULTIPLY", lp, (1.5, streak, streak)), 1.0, detail=3.0, rough=0.6, dist=0.6)
    g2 = nk.noise(nk.vm("MULTIPLY", lp, (6.0, streak * 4.5, streak * 4.5)), 1.0, detail=1.0)
    big = nk.noise(lp, 1.3, detail=1.0)
    t = nk.add(nk.add(nk.mul(g1, 0.55), nk.mul(big, 0.45)), nk.mul(nk.sub(rnd, 0.5), tint))
    height = nk.add(nk.mul(g1, 0.6), nk.mul(g2, 0.4))
    gap = None
    if plank:
        pv = nk.m("DIVIDE", v, plank)
        e = nk.m("ABSOLUTE", nk.sub(nk.m("FRACT", pv), 0.5))
        gap = nk.mapr(e, 0.5 - 0.016 / plank, 0.5 - 0.004 / plank, 0.0, 1.0, smooth=True)
        prnd = nk.white(nk.add(nk.m("FLOOR", pv), nk.mul(rnd, 37.0)))
        t = nk.add(t, nk.mul(nk.sub(prnd, 0.5), 0.32))
        height = nk.mixf(gap, nk.madd(height, 0.35, 0.65), 0.0)
    col = nk.ramp(t, [(0.30, dark), (0.50, mid), (0.72, light)])
    if gap is not None:
        col = nk.mix(nk.mul(gap, 0.85), col, scale_c(dark, 0.3))
    return _finish(nk, col, height, rough=rough, bevel=bevel, bump=bump, wear=wear, cavity=0.55)


def plaster(mat, base, shadow, light, dirt):
    nk = NK(mat)
    lp = nk.attr("lp")
    z = nk.sep(nk.geo("Position"))[2]
    m = nk.noise(lp, 0.8, detail=3.0, rough=0.55)
    f = nk.noise(lp, 16.0, detail=2.0)
    col = nk.ramp(m, [(0.30, shadow), (0.52, base), (0.75, light)])
    d = nk.mul(nk.mapr(z, 1.5, 0.55, 0.0, 1.0, smooth=True), nk.mapr(nk.noise(lp, 3.0, detail=2.0), 0.3, 0.7))
    col = nk.mix(nk.mul(d, 0.5), col, dirt)
    height = nk.add(nk.mul(f, 0.5), nk.mul(m, 0.5))
    return _finish(nk, col, height, rough=0.9, bevel=0.01, bump=0.003, wear=0.12, cavity=0.6)


def stone(mat, c1, c2, mortar, bw, rh, bevel=0.02, bump=0.012, msize=0.014, moss=0.0, warp=0.05):
    nk = NK(mat)
    lp = nk.attr("lp")
    u, v, rnd = nk.sep(nk.attr("pc"))
    w1 = nk.noise(lp, 2.2, detail=1.0)
    w2 = nk.noise(nk.vm("ADD", lp, (7.3, 1.1, 4.2)), 2.2, detail=1.0)
    vec = nk.comb(nk.add(nk.madd(nk.sub(w1, 0.5), warp, u), nk.mul(rnd, 3.1)), nk.madd(nk.sub(w2, 0.5), warp, v), 0.0)
    br = nk.brick(vec, c1, c2, mortar, bw, rh, msize=msize, msmooth=0.25)
    fac = br.outputs["Factor"]
    mott = nk.noise(lp, 7.0, detail=3.0)
    col = nk.mix(nk.mul(nk.mapr(mott, 0.3, 0.7), 0.4), br.outputs["Color"], srgb(0.62, 0.60, 0.58), "MULTIPLY")
    if moss:
        z = nk.sep(nk.geo("Position"))[2]
        g = nk.mul(nk.mapr(z, 0.45, 0.0, 0.0, 1.0), nk.mapr(nk.noise(lp, 4.0, detail=2.0), 0.4, 0.7))
        col = nk.mix(nk.mul(g, moss), col, srgb(0.36, 0.42, 0.22))
    height = nk.mul(nk.sub(1.0, fac), nk.madd(nk.noise(lp, 10.0, detail=2.0), 0.3, 0.7))
    return _finish(nk, col, height, rough=0.88, bevel=bevel, bump=bump, wear=0.3, cavity=0.6)


def tile(mat, cols, dirt):
    nk = NK(mat)
    lp = nk.attr("lp")
    u, v, rnd = nk.sep(nk.attr("pc"))
    n = len(cols)
    base = nk.ramp(rnd, [(i / (n - 1), c) for i, c in enumerate(cols)], interp="CONSTANT")
    weather = nk.noise(lp, 3.5, detail=3.0)
    fine = nk.noise(lp, 28.0, detail=2.0)
    shade = nk.mapr(v, 0.0, 0.40, 0.50, 1.0, smooth=True)
    side = nk.mapr(nk.m("MINIMUM", u, nk.sub(1.0, u)), 0.0, 0.07, 0.62, 1.0, smooth=True)
    col = nk.mix(1.0, base, nk.mul(shade, side), "MULTIPLY")
    col = nk.mix(nk.mul(nk.mapr(v, 0.80, 1.0, 0.0, 1.0), 0.16), col, srgb(1.0, 0.80, 0.6), "SCREEN")
    col = nk.mix(nk.mul(nk.mapr(weather, 0.52, 0.78), 0.38), col, dirt)
    uu = nk.sub(nk.mul(u, 2.0), 1.0)
    height = nk.add(nk.add(nk.mul(fine, 0.4), nk.mul(weather, 0.3)), nk.mul(nk.sub(1.0, nk.mul(uu, uu)), 0.3))
    return _finish(nk, col, height, rough=0.78, bevel=0.014, bump=0.006, wear=0.45, cavity=0.55)


def cloth(mat, ca, cb, stripe):
    nk = NK(mat)
    lp = nk.attr("lp")
    u, v, rnd = nk.sep(nk.attr("pc"))
    t = nk.m("ABSOLUTE", nk.sub(nk.m("FRACT", nk.m("DIVIDE", u, 2.0 * stripe)), 0.5))
    col = nk.mix(nk.mapr(t, 0.243, 0.257, 0.0, 1.0), ca, cb)
    wr = nk.noise(lp, 1.6, detail=2.0, dist=1.2)
    weave = nk.noise(nk.vm("MULTIPLY", lp, (160.0, 160.0, 160.0)), 1.0, detail=0.0)
    col = nk.mix(1.0, col, nk.mapr(wr, 0.25, 0.75, 0.80, 1.06), "MULTIPLY")
    height = nk.add(nk.mul(wr, 0.85), nk.mul(weave, 0.15))
    return _finish(nk, col, height, rough=0.92, bevel=0.004, bump=0.02, wear=0.0, cavity=0.35)


def iron(mat, base):
    nk = NK(mat)
    lp = nk.attr("lp")
    n = nk.noise(lp, 9.0, detail=3.0)
    col = nk.mix(nk.mapr(n, 0.3, 0.7), scale_c(base, 0.7), scale_c(base, 1.35))
    return _finish(nk, col, n, rough=nk.mapr(n, 0.3, 0.7, 0.42, 0.62), metal=0.85, bevel=0.005, bump=0.002,
                   wear=0.6, cavity=0.4, wear_col=srgb(0.75, 0.78, 0.85))


def glow(mat, hot, warm, strength=6.0):
    nk = NK(mat)
    lp = nk.attr("lp")
    u, v, rnd = nk.sep(nk.attr("pc"))
    n = nk.noise(lp, 2.5, detail=1.0)
    em = nk.mix(nk.mapr(n, 0.3, 0.75), warm, hot)
    return _finish(nk, srgb(1.0, 0.86, 0.50), None, rough=0.35, emit=em, emit_strength=strength, bevel=0.003,
                   wear=0.0, cavity=0.0)


def bread(mat, pale, gold, brown, flour):
    nk = NK(mat)
    lp = nk.attr("lp")
    u, v, rnd = nk.sep(nk.attr("pc"))
    nz = nk.sep(nk.geo("Normal"))[2]
    mott = nk.noise(lp, 9.0, detail=3.0)
    t = nk.add(nk.madd(nz, 0.5, 0.5), nk.mul(nk.sub(mott, 0.5), 0.35))
    col = nk.ramp(t, [(0.30, pale), (0.60, gold), (0.92, brown)])
    cut = nk.mul(nk.mapr(nk.m("ABSOLUTE", nk.sub(nk.m("FRACT", nk.m("DIVIDE", u, 0.13)), 0.5)), 0.36, 0.46, 0.0, 1.0,
                         smooth=True), nk.mapr(nz, 0.45, 0.8))
    col = nk.mix(nk.mul(cut, 0.85), col, flour)
    height = nk.sub(nk.mul(mott, 0.5), nk.mul(cut, 0.6))
    return _finish(nk, col, height, rough=0.72, bevel=0.006, bump=0.006, wear=0.0, cavity=0.5)


def wicker(mat, c1, c2, gapc):
    nk = NK(mat)
    lp = nk.attr("lp")
    u, v, rnd = nk.sep(nk.attr("pc"))
    br = nk.brick(nk.comb(v, u, 0.0), c1, c2, gapc, 0.07, 0.024, msize=0.004, msmooth=0.4)
    height = nk.sub(1.0, br.outputs["Factor"])
    return _finish(nk, br.outputs["Color"], height, rough=0.8, bevel=0.006, bump=0.006, wear=0.25, cavity=0.5)


def leaf(mat, dark, mid, light, deep):
    nk = NK(mat)
    lp = nk.attr("lp")
    vor = nk.voronoi(lp, 13.0, "F1")
    d = vor.outputs["Distance"]
    cell = nk.sep(vor.outputs["Color"])[0]
    tone = nk.noise(lp, 2.2, detail=2.0)
    nz = nk.sep(nk.geo("Normal"))[2]
    t = nk.add(nk.add(nk.mul(tone, 0.45), nk.mul(cell, 0.35)), nk.mul(nk.madd(nz, 0.5, 0.5), 0.25))
    col = nk.ramp(t, [(0.30, dark), (0.52, mid), (0.78, light)])
    col = nk.mix(nk.mul(nk.mapr(d, 0.22, 0.50, 0.0, 1.0, smooth=True), 0.75), col, deep)
    height = nk.sub(1.0, nk.mapr(d, 0.0, 0.5))
    return _finish(nk, col, height, rough=0.7, bevel=0.002, bump=0.03, wear=0.0, cavity=0.3)


def ivy(mat, cols, vein):
    """Single leaves: pc.x runs base -> tip (0..1), pc.y across (-1..1), pc.z picks the variant."""
    nk = NK(mat)
    lp = nk.attr("lp")
    u, v, rnd = nk.sep(nk.attr("pc"))
    n = len(cols)
    base = nk.ramp(rnd, [(i / (n - 1), c) for i, c in enumerate(cols)], interp="CONSTANT")
    av = nk.m("ABSOLUTE", v)
    mid = nk.mapr(av, 0.03, 0.16, 1.0, 0.0, smooth=True)
    side = nk.mul(nk.mapr(nk.m("ABSOLUTE", nk.sub(nk.m("FRACT", nk.madd(u, 4.0, nk.mul(av, 1.3))), 0.5)), 0.38, 0.5,
                          0.0, 1.0), nk.mapr(av, 0.1, 0.3))
    mott = nk.noise(lp, 22.0, detail=2.0)
    col = nk.mix(1.0, base, nk.mul(nk.mapr(u, 0.0, 0.6, 0.60, 1.0), nk.mapr(mott, 0.3, 0.7, 0.88, 1.08)), "MULTIPLY")
    col = nk.mix(nk.m("MAXIMUM", nk.mul(mid, 0.55), nk.mul(side, 0.22)), col, vein)
    height = nk.sub(nk.mul(mott, 0.3), nk.mul(mid, 0.7))
    return _finish(nk, col, height, rough=0.6, bevel=0.002, bump=0.004, wear=0.0, cavity=0.25)


def flower(mat, petal, centre):
    nk = NK(mat)
    u, v, rnd = nk.sep(nk.attr("pc"))
    col = nk.mix(nk.mapr(u, 0.22, 0.42, 0.0, 1.0), centre, petal)
    return _finish(nk, col, None, rough=0.65, bevel=0.001, wear=0.0, cavity=0.0)


def slate(mat, base, chalk):
    nk = NK(mat)
    lp = nk.attr("lp")
    u, v, rnd = nk.sep(nk.attr("pc"))
    row = nk.m("DIVIDE", v, 0.10)
    line = nk.mapr(nk.m("ABSOLUTE", nk.sub(nk.m("FRACT", row), 0.5)), 0.05, 0.14, 1.0, 0.0)
    scr = nk.noise(nk.comb(nk.mul(u, 55.0), nk.mul(nk.m("FLOOR", row), 7.31), 0.0), 1.0, detail=2.0)
    words = nk.mapr(nk.noise(nk.comb(nk.mul(u, 9.0), nk.mul(nk.m("FLOOR", row), 3.7), 2.0), 1.0, detail=0.0), 0.42, 0.5)
    c = nk.mul(nk.mul(line, nk.mapr(scr, 0.42, 0.58)), words)
    dust = nk.noise(lp, 6.0, detail=3.0)
    col = nk.mix(nk.mul(nk.mapr(dust, 0.4, 0.8), 0.18), base, chalk)
    col = nk.mix(nk.mul(c, 0.9), col, chalk)
    return _finish(nk, col, dust, rough=0.85, bevel=0.004, bump=0.001, wear=0.1, cavity=0.3)


def straw(mat, dark, mid, light):
    nk = NK(mat)
    lp = nk.attr("lp")
    g = nk.noise(nk.vm("MULTIPLY", lp, (2.0, 45.0, 45.0)), 1.0, detail=2.0)
    col = nk.ramp(g, [(0.3, dark), (0.5, mid), (0.7, light)])
    return _finish(nk, col, g, rough=0.8, bevel=0.004, bump=0.006, wear=0.15, cavity=0.5)


def flat(mat, color, rough=0.9):
    nk = NK(mat)
    return _finish(nk, color, None, rough=rough, bevel=0.004, wear=0.0, cavity=0.3)


def build_all():
    """name -> material; names are the keys used by the model code."""
    M = {}

    def new(name):
        m = bpy.data.materials.new("SRC_" + name)
        M[name] = m
        return m

    wood(new("timber"), hexc("3f2414"), hexc("6b4022"), hexc("93602f"), bevel=0.016, wear=0.5)
    wood(new("timber_planks"), hexc("3a2213"), hexc("633b20"), hexc("8a5a2d"), plank=0.16, bevel=0.012)
    wood(new("crate"), hexc("6e4521"), hexc("a06a32"), hexc("c68d49"), plank=0.13, bevel=0.01, wear=0.45)
    wood(new("crate_frame"), hexc("5d3819"), hexc("8a5828"), hexc("b17b3d"), bevel=0.012, wear=0.5)
    wood(new("shingle"), hexc("8a5220"), hexc("c07b2e"), hexc("e0a04a"), plank=0.14, bevel=0.01, wear=0.4)
    wood(new("barrel"), hexc("5a3518"), hexc("8c5a2a"), hexc("b07a3c"), plank=0.105, bevel=0.008, wear=0.35)
    plaster(new("plaster"), hexc("ecdcb9"), hexc("d4bd96"), hexc("f7ecd2"), hexc("96805c"))
    stone(new("stone"), hexc("9a968c"), hexc("c2bcae"), hexc("5f5a52"), 0.46, 0.275, moss=0.5)
    stone(new("stone_step"), hexc("a9a498"), hexc("cbc6b8"), hexc("6a655c"), 0.78, 0.40, moss=0.35, bevel=0.025)
    stone(new("chimney"), hexc("cfc8b8"), hexc("ece6d6"), hexc("8d8676"), 0.36, 0.24, bevel=0.018)
    stone(new("brick"), hexc("7a4526"), hexc("a8643a"), hexc("3d2a1c"), 0.26, 0.085, bevel=0.012, bump=0.008,
          msize=0.009, warp=0.01)
    tile(new("tile"), [hexc("a94a27"), hexc("b9532b"), hexc("c75f33"), hexc("b24d28"), hexc("d16d3d"), hexc("bd5730")],
         srgb(0.36, 0.22, 0.17))
    cloth(new("cloth"), hexc("f6e6c4"), hexc("e0664a"), 0.375)
    iron(new("iron"), hexc("2c323c"))
    glow(new("glow"), srgb(1.0, 0.94, 0.60), srgb(1.0, 0.74, 0.26), strength=8.0)
    bread(new("bread"), hexc("e9c98a"), hexc("d79a45"), hexc("9a5a22"), hexc("f3e2bd"))
    wicker(new("wicker"), hexc("b98a4a"), hexc("d8ab66"), hexc("5a3a1a"))
    leaf(new("leaf"), hexc("264d19"), hexc("3a6e22"), hexc("5a9230"), hexc("17330f"))
    ivy(new("ivy"), [hexc("4f8a2a"), hexc("6aa634"), hexc("86bd42"), hexc("5b9a30")], hexc("b9d977"))
    flower(new("flower"), hexc("fffaf0"), hexc("f2b632"))
    slate(new("slate"), hexc("23282a"), hexc("e8e6dc"))
    straw(new("straw"), hexc("a8782a"), hexc("d9aa4a"), hexc("f0cf78"))
    flat(new("soot"), srgb(0.05, 0.045, 0.04))
    flat(new("soil"), hexc("3a2a1c"))
    flat(new("pane"), hexc("2a3440"), rough=0.25)
    stone(new("paving"), hexc("b9b2a2"), hexc("d6d0c0"), hexc("8a8473"), 0.62, 0.44, bevel=0.02, moss=0.0, warp=0.09)
    return M
