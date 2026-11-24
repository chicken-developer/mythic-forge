"""Build the Building Generator HDA.

Network inside the HDA (each line = one network box; read top to bottom, left to right):

  row 0  FOOTPRINT  rect / HDA input 1 -> normalize (prim 0 ground outline, prim 1 jettied upper outline)
         WING_PLAN  OUT_FOOTPRINT -> wing footprints (prims with their own patterns / roof settings)
         LAYOUT     OUT_FOOTPRINT + OUT_WING_PLAN -> one point per facade bay (s@module, i@floor ...)
         MOD_<T>    one bay in module space, copied onto the LAYOUT points whose s@module == T
  row 1  TRIMS CORE ROOF WINGS DORMERS CANOPY BALCONY TOWER TIMBER BUTTRESS   (each -> OUT_<NAME>)
         CORE    closed volumes, or (interior = 1) slabs - stair holes (Boolean) + stair flights
  row 2  OUTPUT     merge(all OUT_*) -> i@piece -> canopy clear (headers a canopy cuts are removed)
                    -> roof clip (wall parts pulled under pitched roofs near the eave/verge)
                    -> ground-storey material -> WELD (gameready: s@solid weld key, fuse per piece, inflate,
                    Boolean union of all parts into closed shells, zero-area polygons out, concave faces split)
                    -> Cd + unreal_material -> UV -> grain UV -> normals = LOW
         ROOF_TILES OUT_OUTPUT -> one point per tile on the roof planes; tile prototype (bevel, UV, normals)
                    -> Copy to Points, packed = instanced tiles (gameready, HIGH only)
         HIGH       gameready 0: OUT_OUTPUT -> bevel of the listed hardsurface parts
                    gameready 1: OUT_BEVEL
                    -> finite fix -> bevel / recess groups -> + tiles -> vertex normals (cusp)
                    -> export switch (preview palette Cd / Unreal vertex-colour masks)
  row 3  BEVEL      (gameready) inflated pieces of OUTPUT -> for each s@solid: Boolean union = one solid per part
                    -> Cd + material -> bevel every hard edge of the solids (width scaled where a part is thin)
                    -> inflate -> Boolean union of all solids -> zero-area polygons out, concave faces split
         PUBLISH    switch(LOW, HIGH by preview_quality) -> outputs 0 selected / 1 LOW / 2 HIGH
         QA         OUT_HIGH -> unpack -> seen from outside? -> counters + groups qa_* -> OUT_QA (read by
                    hbuild/meshqa.py; offences on unseen faces are counted apart as qa_hidden; never
                    feeds OUT)

Every value comes from the HDA interface (spec.PARMS) through ch("../name").
"""
import os
from .spec import TYPE_NAME, LABEL, PARMS, MODULES
from ... import hda as H
from ...net import NetBuilder

VEX_DIR = os.path.join(os.path.dirname(__file__), "vex")


def vex(name, helpers=True):
    with open(os.path.join(VEX_DIR, name), "r", encoding="utf-8") as f:
        body = f.read()
    if not helpers:
        return body
    with open(os.path.join(VEX_DIR, "_helpers.vfl"), "r", encoding="utf-8") as f:
        return f.read() + "\n" + body


def wvex(name):
    """A weld wrangle with the shared weld functions (copy_prim, strip_spikes) in front."""
    return vex("_weld_shared.vfl", False) + vex(name, False)


# weld_inflate.vfl, second weld (bevelled solids): every solid grows by its own distance, see the file header
VARY = ('{ int pps[] = pointprims(0, @ptnum); if (len(pps) > 0) { string so = prim(0, "solid", pps[0]); '
        'd *= fit01(rand(random_shash(so)), 0.6, 1.4); } }')

# weld_inflate.vfl, second try of the per-part union (part_vary): every piece grows by its own extra distance
VARY_PIECE = ('{ int pps[] = pointprims(0, @ptnum); if (len(pps) == 0) return; int pc = prim(0, "piece", pps[0]); '
              'd *= ch("../weld_vary") * rand(pc * 7.13 + 1.7); }')

# high_finite.vfl in the BEVEL module (input 1 = the pieces): distance test, see the file
FAR = 'if (!isbad && xyzdist(1, p) > 4.0 * ch("../bevel_w") + 0.01) isbad = 1;'

STOREY_MARK = '/*storey*/ch("../floor_h")'


def ground_variant(snippet, name):
    """Ground-storey variant of a floor_h module: the marked wall height reads ground_h instead."""
    if snippet.count(STOREY_MARK) != 1:
        raise RuntimeError("%s: expected exactly one %s" % (name, STOREY_MARK))
    return snippet.replace(STOREY_MARK, 'ch("../ground_h")')


README = """BUILDING GENERATOR  (%s)
Modules read only OUT_* nulls and HDA parms (ch("../name")). Data flows top -> bottom.
FOOTPRINT: prim 0 = ground outline, prim 1 = upper outline (jetty). WING_PLAN: one polygon per wing.
LAYOUT: one point per bay (main + wings): s@module W0 W D S WA DA WR, i@floor i@edge i@bay i@nbays i@poly
  f@bay_width, orient, scale. Each MOD_<T> builds ONE bay in module space and is copied onto its points.
Row 2 modules add volumes, roofs, overlays (timber, buttress) and attachments (canopy, balcony, tower).
Output prims: s@mat_id s@part v@Cd s@unreal_material, vertex uv + N. Outputs: 0 selected, 1 LOW, 2 HIGH.
Game-Ready Output on (folder GameReady): all parts are welded into closed shells. HIGH (module BEVEL) welds the
pieces of each part into a solid (s@solid), bevels every hard edge of those solids and welds them into one shell;
it carries instanced roof tiles; OUT_QA holds the mesh QA (red = error faces). BEVEL reads the inflated pieces
from inside OUTPUT (output_weld_inflate): the one wire that does not start at an OUT_ null.
Off: the 1.0 output, HIGH = LOW + PolyBevel on parts listed in "HIGH Bevel Parts".
Source of truth: <project>/tools/hbuild/generators/building (do not hand-edit VEX only here).""" % TYPE_NAME

ROW1 = (  # name, family, vex, note, inputs (OUT names of other modules, wired to wrangle inputs 1..3)
    ("TRIMS", "trim", "trims.vfl", "plinth, bands, cornice, pilasters", ("FOOTPRINT", "LAYOUT")),
    ("CORE", "core", "core.vfl", "closed volumes, or interior shell: slabs, ceiling, stairs", ("FOOTPRINT",)),
    ("ROOF", "roof", "roof.vfl", "flat/gable/hip, verge, ridge, chimneys", ("FOOTPRINT",)),
    ("WINGS", "core", "wings.vfl", "wing volumes + roofs", ("WING_PLAN", "FOOTPRINT")),
    ("DORMERS", "roof", "dormers.vfl", "gabled dormers on the main roof", ("FOOTPRINT",)),
    ("CANOPY", "module", "canopy.vfl", "porch roofs, fabric awnings, pergolas", ("FOOTPRINT",)),
    ("BALCONY", "module", "balcony.vfl", "balcony deck + railing", ("FOOTPRINT",)),
    ("TOWER", "core", "tower.vfl", "towers / turrets / flues with caps", ("FOOTPRINT",)),
    ("TIMBER", "trim", "timber.vfl", "half-timber overlay + gable trusses", ("LAYOUT", "ROOF", "WINGS")),
    ("BUTTRESS", "trim", "buttress.vfl", "stepped buttresses + pinnacles", ("LAYOUT", "FOOTPRINT")),
)


def _set_menu(node, names, label):
    """Set the first existing menu parm in `names` to the item whose label is `label` (case-insensitive)."""
    for nm in names:
        p = node.parm(nm)
        if p is None:
            continue
        if not hasattr(p, "menuLabels"):              # mock hou (tests/dry_run.py)
            p.set(label)
            return
        labels = [x.lower() for x in p.menuLabels()]
        if label.lower() in labels:
            p.set(p.menuItems()[labels.index(label.lower())])
            return
        raise RuntimeError("%s.%s has no menu item %r (%s)" % (node.name(), nm, label, labels))
    raise RuntimeError("%s: none of %s exists" % (node.name(), names))


def _union(m, role, col, row, src):
    bo = m.node("boolean::2.0", role, col, row, inputs=[src], color_role="generate")
    _set_menu(bo, ("booleanop", "operation"), "union")
    return bo


def _weld(m, role, col, row, src, union=None):
    """Boolean union of the (inflated, closed) solids in `src` into one shell (or the given `union` result), cleaned: fuse (qa_eps), membranes
    out, spikes cut, zero-area polygons out (two passes: they come in pairs), concave faces split, zero-area again.
    Nodes <role>_union / _fuse / _membrane / _spike / _inline1..3 / _split / _tiny / _tinyfuse, placed downwards
    from (col, row)."""
    bo = union or _union(m, role + "_union", col, row, src)
    fu = m.node("fuse::2.0", role + "_fuse", col, row + 0.4, inputs=[bo], color_role="filter")
    fu.parm("tol3d").setExpression('ch("../weld_tol")')
    mb = m.wrangle(role + "_membrane", col, row + 0.8, vex("weld_membrane.vfl", False), run_over="primitives",
                   inputs=[fu], color_role="filter")
    sk = m.wrangle(role + "_spike", col, row + 1.2, wvex("weld_spike.vfl"), run_over="primitives", inputs=[mb],
                   color_role="filter")
    i1 = m.wrangle(role + "_inline1", col, row + 1.6, wvex("weld_inline.vfl"), inputs=[sk], color_role="filter")
    i2 = m.wrangle(role + "_inline2", col, row + 2.0, wvex("weld_inline.vfl"), inputs=[i1], color_role="filter")
    sp = m.wrangle(role + "_split", col, row + 2.4, wvex("weld_split.vfl"), run_over="primitives", inputs=[i2],
                   color_role="generate")
    i3 = m.wrangle(role + "_inline3", col, row + 2.8, wvex("weld_inline.vfl"), inputs=[sp], color_role="filter")
    # crumbs below the QA area limit: snap their points together, the collapsed faces go (weld_tiny.vfl)
    ty = m.wrangle(role + "_tiny", col, row + 3.2, vex("weld_tiny.vfl", False), inputs=[i3], color_role="filter")
    tf = m.node("fuse::2.0", role + "_tinyfuse", col, row + 3.6, inputs=[ty], color_role="filter")
    tf.parm("querygroup").set("weld_tiny")
    tf.parm("tol3d").setExpression('ch("../qa_eps") * 5')
    return tf


def _normals(m, role, col, row, src):
    """Normal SOP. Game-ready: vertex normals, cusp angle from the HDA, weighted by face area (authored normals,
    nothing left for Unreal to guess). Otherwise the node's defaults (the 1.0 output)."""
    n = m.node("normal", role, col, row, inputs=[src], color_role="attrib")
    for name, label in (("type", "vert"), ("method", "area")):
        p = n.parm(name)
        if p is None or not hasattr(p, "menuLabels"):             # mock hou (tests/dry_run.py)
            continue
        labels = [x.lower() for x in p.menuLabels()]
        hit = [i for i, x in enumerate(labels) if label in x]
        if not hit:
            raise RuntimeError("normal.%s has no menu item like %r (%s)" % (name, label, labels))
        p.setExpression('if(ch("../gameready"), %d, %d)' % (hit[0], p.evalAsInt()))
    c = n.parm("cuspangle")
    if c is not None and hasattr(c, "eval"):
        try:
            c.setExpression('if(ch("../gameready"), ch("../cusp"), %g)' % c.eval())
        except Exception:
            pass
    return n


def build_network(parent):
    """Populate `parent` (a SOP subnet) with the generator network. Returns the OUT node."""
    b = NetBuilder(parent)
    b.sticky(README, (-2.0, 5.5), (22.0, 4.6))
    hda_in = parent.indirectInputs()[0]
    outs = {}

    # FOOTPRINT ---------------------------------------------------------------
    m = b.module("FOOTPRINT", "input", 0, 0, "rect or input curve -> ground + upper outline")
    rect = m.wrangle("rect", 0, 0, vex("footprint_rect.vfl", False))
    norm = m.wrangle("normalize", 0, 1, vex("footprint_normalize.vfl", False),
                     inputs=[None, rect, hda_in], color_role="filter")
    outs["FOOTPRINT"] = m.finish(norm, col=0, row=2)

    # WING_PLAN ----------------------------------------------------------------
    m = b.module("WING_PLAN", "layout", 2.4, 0, "wing footprints from the wing slots")
    wp = m.wrangle("geo", 0, 0, vex("wing_plan.vfl", False), inputs=[None, outs["FOOTPRINT"]], color_role="filter")
    outs["WING_PLAN"] = m.finish(wp, col=0, row=1)

    # LAYOUT -----------------------------------------------------------------
    m = b.module("LAYOUT", "layout", 4.8, 0, "one point per facade bay (main + wings)")
    lay = m.wrangle("points", 0, 0, vex("layout.vfl", False),
                    inputs=[None, outs["FOOTPRINT"], outs["WING_PLAN"]], color_role="filter")
    outs["LAYOUT"] = m.finish(lay, col=0, row=1)

    # MODULES ----------------------------------------------------------------
    merge_list = []
    for i, md in enumerate(MODULES):
        name = "MOD_" + md.token
        m = b.module(name, "module", 7.2 + i * 2.4, 0, md.label)
        geo = m.wrangle("geo", 0, 0, vex(md.vex))
        fit = md.nominal == "floor_h"              # floor_h modules have a ground-storey variant (below)
        keep = ('// keep only the bays that use module "%s"\nif (s@module != "%s") removepoint(0, @ptnum);\n'
                % (md.token, md.token))
        if fit:
            keep += "// i@gfit bays are built by the ground-storey variant\nif (i@gfit == 1) removepoint(0, @ptnum);\n"
        pts = m.wrangle("pts", 0.5, 1, keep, run_over="points", inputs=[outs["LAYOUT"]], color_role="filter")
        cp = m.node("copytopoints::2.0", "copy", 0, 2, inputs=[geo, pts], color_role="copy")
        if not fit:
            merge_list.append(m.finish(cp, col=0, row=3))
            continue
        # ground-storey variant: wall height = ground_h, same opening, for the bays LAYOUT marks with i@gfit
        # (ground_win_fit). Without the toggle that stream is empty and the module behaves as before.
        geo_g = m.wrangle("geo_ground", 1, 0, ground_variant(vex(md.vex), md.vex))
        keep_g = ('// ground-storey bays of module "%s" that keep the upper-floor opening size\n'
                  'if (s@module != "%s" || i@gfit != 1) removepoint(0, @ptnum);\n' % (md.token, md.token))
        pts_g = m.wrangle("pts_ground", 1.5, 1, keep_g, run_over="points", inputs=[outs["LAYOUT"]],
                          color_role="filter")
        cp_g = m.node("copytopoints::2.0", "copy_ground", 1, 2, inputs=[geo_g, pts_g], color_role="copy")
        mg = m.node("merge", "merge", 0, 3, inputs=[cp, cp_g], color_role="merge")
        merge_list.append(m.finish(mg, col=0, row=4))

    # ROW 1 ------------------------------------------------------------------
    for j, (name, fam, file, note, ins) in enumerate(ROW1):
        m = b.module(name, fam, j * 2.4, 7, note)
        srcs = [outs[k] for k in ins]
        g = m.wrangle("geo", 0, 0, vex(file), inputs=[None] + srcs)
        last, row = g, 1
        if name == "CORE":
            # interior shell: slabs (geo) - stair holes (Boolean), then the stair flights
            cut = m.wrangle("stair_holes", 0.8, 0, vex("core_cut.vfl"), inputs=[None] + srcs)
            bo = m.node("boolean::2.0", "cut_holes", 0, 1, inputs=[g, cut], color_role="generate")
            _set_menu(bo, ("booleanop", "operation"), "subtract")
            st = m.wrangle("stairs", 0.8, 1, vex("core_stairs.vfl"), inputs=[None] + srcs)
            last = m.node("merge", "merge", 0, 2, inputs=[bo, st], color_role="merge")
            row = 3
        outs[name] = m.finish(last, col=0, row=row)
        merge_list.append(outs[name])

    # OUTPUT (LOW) -------------------------------------------------------------
    m = b.module("OUTPUT", "output", 0, 11, "LOW: clip, weld into closed shells, material, UV, normals")
    mg = m.node("merge", "merge", 0, 0, inputs=merge_list, color_role="merge")
    # point i@piece = connected part (one per box / slab): canopy clear works per part
    pc = m.node("connectivity", "pieces", 0, 0.6, inputs=[mg], color_role="attrib")
    pc.parm("attribname").set("piece")
    cp = m.wrangle("canopy_parts", 0.9, 0.6, vex("canopy_parts.vfl", False), run_over="primitives", inputs=[pc],
                   color_role="filter")
    cc = m.wrangle("canopy_clear", 0, 1.2, vex("canopy_clear.vfl", False), inputs=[pc, cp], color_role="filter")
    rf = m.wrangle("roof_faces", 0.9, 1.6, vex("roof_faces.vfl", False), run_over="primitives", inputs=[cc],
                   color_role="filter")
    rc = m.wrangle("roof_clip", 0, 2, vex("roof_clip.vfl", False), run_over="points", inputs=[cc, rf],
                   color_role="filter")
    fm = m.wrangle("floor_mat", 0, 3, vex("floor_mat.vfl", False), run_over="primitives", inputs=[rc],
                   color_role="attrib")
    # the piece id also per face: it survives the weld (points are merged there) -> random per piece in the masks
    pp = m.wrangle("piece_prim", 0, 3.6,
                   '// piece id of the face = piece id of its first point\n'
                   'i@piece = point(0, "piece", primpoint(0, @primnum, 0));\n',
                   run_over="primitives", inputs=[fm], color_role="attrib")
    # WELD: one solid, not stacked boxes. Parts are built to touch exactly (a stair against the wall, a beam on a
    # post) and the Boolean does not join solids that only share a plane: it keeps both contact faces back to back.
    # So every piece is closed (fuse per piece), grows by weld_inflate, and then the union cuts real intersections;
    # the fuse after it (qa_eps > 2 x weld_inflate) closes the steps again. Zero-area polygons the union stitches
    # T-junctions with are removed (weld_inline), concave faces are split.
    wk = m.wrangle("weld_solid", 1, 3.2, vex("weld_solid.vfl", False), inputs=[pp], color_role="attrib")
    wf = m.node("fuse::2.0", "weld_piecefuse", 1, 3.6, inputs=[wk], color_role="filter")
    wf.parm("tol3d").setExpression('ch("../weld_tol") * 0.1')
    wf.parm("usematchattrib").set(1)
    wf.parm("matchattrib").set("piece")
    winf = m.wrangle("weld_inflate", 1, 4.0, vex("weld_inflate.vfl", False), run_over="points", inputs=[wf],
                     color_role="filter")
    ws = _weld(m, "weld", 1, 4.4, winf)
    wsel = m.node("switch", "weld_select", 0, 8.4, inputs=[pp, ws], color_role="merge")
    wsel.parm("input").setExpression('ch("../gameready")')
    look = m.wrangle("look", 0, 9.0, vex("look.vfl", False), run_over="primitives", inputs=[wsel], color_role="attrib")
    uv = m.wrangle("uv", 0, 9.6, vex("uv.vfl", False), run_over="vertices", inputs=[look], color_role="attrib")
    ug = m.wrangle("uv_grain", 0, 10.2,
                   '// grain UVs only in the game-ready output\nif (!chi("../gameready")) return;\n'
                   + vex("uv_grain.vfl", False), run_over="vertices", inputs=[uv], color_role="attrib")
    nrm = _normals(m, "normals", 0, 10.8, ug)
    low = m.finish(nrm, col=0, row=11.4)

    # ROOF_TILES -----------------------------------------------------------------
    m = b.module("ROOF_TILES", "roof", 3.4, 11, "instanced roof tiles (packed) on the roof planes, HIGH only")
    tp = m.wrangle("tile_pts", 0, 0, vex("roof_tiles.vfl", False), run_over="primitives", inputs=[low],
                   color_role="filter")
    # two roof faces that meet (or one face in two polygons) can each put a tile on the same spot: two identical
    # tiles z-fight (med_merchant_house: 51 faces). Points closer than 2 cm become one.
    tdd = m.node("fuse::2.0", "tile_dedupe", 0, 0.5, inputs=[tp], color_role="filter")
    tdd.parm("tol3d").set(0.02)
    tp = tdd
    tpr = m.wrangle("tile_proto", 1, 0, vex("tile_proto.vfl"))
    tbv = m.node("polybevel::3.0", "tile_bevel", 1, 0.6, inputs=[tpr], color_role="generate")
    _set_menu(tbv, ("grouptype",), "edges")
    tbv.parm("offset").setExpression('min(ch("../bevel_w"), ch("../tile_t") * 0.3)')
    tbv.parm("divisions").setExpression('ch("../bevel_div")')
    tlk = m.wrangle("tile_look", 1, 1.2,
                    '// the tile takes the roof material; its colour comes from the tile point (Cd of the packed prim)\n'
                    's@unreal_material = chs("../ue_roof");\n', run_over="primitives", inputs=[tbv], color_role="attrib")
    tuv = m.wrangle("tile_uv", 1, 1.8, vex("uv.vfl", False), run_over="vertices", inputs=[tlk], color_role="attrib")
    tnr = _normals(m, "tile_normals", 1, 2.4, tuv)
    tcp = m.node("copytopoints::2.0", "tile_copy", 0, 3, inputs=[tnr, tp], color_role="copy")
    tcp.parm("pack").set(1)
    # a Copy to Points made from Python has NO "attributes from target" entries (the dialog's defaults are only
    # filled in by its reset button): without them the tile points' Cd / rand never reach the tiles
    rta = tcp.parm("resettargetattribs")
    if rta is not None and hasattr(rta, "pressButton"):
        rta.pressButton()
    # the colour of a tile lives on its point; as a prim attribute it wins over the palette Cd of the merge
    tcd = m.node("attribpromote", "tile_cd", 0, 3.6, inputs=[tcp], color_role="attrib")
    tcd.parm("inname").set("Cd")
    _set_menu(tcd, ("inclass",), "point")
    _set_menu(tcd, ("outclass",), "primitive")
    tiles = m.finish(tcd, col=0, row=4.4)

    # BEVEL (game-ready HIGH shell) ------------------------------------------------
    # Bevel per part, then weld (skill: bevel per module, parts embedded into each other). Bevelling the welded
    # shell instead means bevelling the creases where parts cross, on faces the union cut into thin triangles:
    # PolyBevel then leaves a quarter of the edges hard, with slivers, folds and far-away points.
    m = b.module("BEVEL", "output", 0, 24, "game-ready HIGH shell: weld per part, bevel the solids, weld all")
    pb = m.node("block_begin", "part_begin", 0, 0, inputs=[winf], color_role="filter")
    pu = m.node("boolean::2.0", "part_union", 0, 0.4, inputs=[pb], color_role="generate")
    _set_menu(pu, ("booleanop", "operation"), "union")
    pfu = m.node("fuse::2.0", "part_fuse", 0, 0.8, inputs=[pu], color_role="filter")
    pfu.parm("tol3d").setExpression('ch("../weld_tol")')
    # a part the Boolean could not weld cleanly goes on as its separate pieces: each is bevelled on its own and
    # gets its own weld key (the seams between them are creases of separately bevelled solids)
    pck = m.wrangle("part_check", 0, 1.1, vex("weld_check.vfl", False), run_over="primitives", inputs=[pfu],
                    color_role="attrib")
    pfb = m.wrangle("part_fallback", 0.9, 0.8,
                    '// this part could not be welded: every piece is its own solid\n'
                    's@solid = sprintf("%s_%d", s@solid, i@piece);\n'
                    'setdetailattrib(0, "weld_fallback", 1, "set");\n',
                    run_over="primitives", inputs=[pb], color_role="attrib")
    # ... and so does a part that came back closed but with faces lying on each other (weld_coin.vfl)
    pcn = m.wrangle("part_coin", 0, 1.25, vex("weld_coin.vfl", False), run_over="primitives", inputs=[pck],
                    color_role="attrib")
    # Second try for the parts in weld_vary_parts (the walls) when the union did not close: every piece grows by
    # its own extra distance (0 .. weld_vary x weld_inflate) first. Wall boxes and the blocks above an arch share
    # their faces and overlap with their outer faces in one plane; the Boolean then leaves a joint unstitched
    # here and there (med_craft_guild_hall: 20 open edges, all between two arch blocks). With unequal growth the
    # faces are no longer in one plane and the union closes (0 open edges; med_weapon_guild 8 -> 0). As separate
    # pieces the wall showed hairline seams above every arch. For every part this was far worse (try_piecevary),
    # and on med_weapon_guild the wall welded this way broke the bevel: weld_vary_parts is empty by default.
    pvy = m.wrangle("part_vary", 1.8, 0.4, vex("weld_inflate.vfl", False).replace("/*vary*/", VARY_PIECE),
                    run_over="points", inputs=[pb], color_role="filter")
    pu2 = m.node("boolean::2.0", "part_union2", 1.8, 0.7, inputs=[pvy], color_role="generate")
    _set_menu(pu2, ("booleanop", "operation"), "union")
    pfu2 = m.node("fuse::2.0", "part_fuse2", 1.8, 1.0, inputs=[pu2], color_role="filter")
    pfu2.parm("tol3d").setExpression('ch("../weld_tol")')
    pck2 = m.wrangle("part_check2", 1.8, 1.25,
                     vex("weld_check.vfl", False)
                     + '\nforeach (string pat; split(chs("../weld_vary_parts")))\n'
                       '    if (match(pat, s@solid)) setdetailattrib(0, "weld_vary_ok", 1, "set");\n',
                     run_over="primitives", inputs=[pfu2], color_role="attrib")
    psw = m.node("switch", "part_select", 0, 1.4, inputs=[pcn, pfb, pck2], color_role="merge")
    psw.parm("input").setExpression(
        'if(detail("../{a}", "weld_bad", 0) > 0, '
        'if(detail("../{b}", "weld_vary_ok", 0) > 0 && detail("../{b}", "weld_bad", 0) == 0, 2, 1), '
        'if(detail("../{a}", "weld_coin", 0) > 0, 1, 0))'.format(a=pcn.name(), b=pck2.name()))
    pe = m.node("block_end", "part_end", 0, 1.7, inputs=[psw], color_role="filter")
    pe.parm("itermethod").set(1)                    # by pieces
    pe.parm("method").set(1)                        # merge each iteration
    pe.parm("class").set(0)                         # primitives
    pe.parm("useattrib").set(1)
    pe.parm("attrib").set("solid")
    pe.parm("blockpath").set("../" + pb.name())
    pe.parm("templatepath").set("../" + pb.name())
    pb.parm("method").set(1)                        # extract piece
    pb.parm("blockpath").set("../" + pe.name())
    pm = m.wrangle("part_membrane", 0, 2, vex("weld_membrane.vfl", False), run_over="primitives", inputs=[pe],
                   color_role="filter")
    psk = m.wrangle("part_spike", 0, 2.3, wvex("weld_spike.vfl"), run_over="primitives", inputs=[pm],
                    color_role="filter")
    pi1 = m.wrangle("part_inline1", 0, 2.6, wvex("weld_inline.vfl"), inputs=[psk], color_role="filter")
    pi2 = m.wrangle("part_inline2", 0, 2.9, wvex("weld_inline.vfl"), inputs=[pi1], color_role="filter")
    # Tried 2026-11-23 and dropped: dissolving the coplanar edges the union leaves inside a part (one polygon per
    # flat region) before the bevel. PolyBevel then finishes more corners, but the bridged polygons it creates gave
    # visible open / overlapping faces after the final union (med_tavern: 55 -> 129 visible offences).
    plk = m.wrangle("look", 0, 3.3, vex("look.vfl", False), run_over="primitives", inputs=[pi2], color_role="attrib")
    bi = m.wrangle("init", 0, 3.8, '// bevel width scale per point: 1 = full HIGH Bevel Width (bevel_edges lowers it)\n'
                   'f@bevel_scale = 1;\n', run_over="points", inputs=[plk], color_role="attrib")
    be = m.wrangle("edges", 0, 4.3, vex("bevel_edges.vfl", False), run_over="primitives", inputs=[bi],
                   color_role="attrib")
    # Each solid is bevelled on its own, two ways. A: no "stop loops" - the width is already limited per point
    # (bevel_scale), and with the default a loop that touches itself anywhere stops everywhere and leaves long edges
    # hard (med_tavern: 99 -> 55 visible offences). But on some solids A makes strips that cut each other, and the
    # union of the whole building then fails (med_food_shop: 484 non-manifold edges; med_merchant_house: 48 polygons
    # left of 17791). So A is tested per solid: a Boolean union of the solid with itself must come back closed and
    # complete (weld_check.vfl, polygon count). A solid that fails takes B: PolyBevel's default limit, marked
    # i@bevel_b (its concave polygons are split before the final union: the Boolean's own triangulation of one bad
    # polygon was what lost med_merchant_house).
    sb = m.node("block_begin", "solid_begin", 0, 4.8, inputs=[be], color_role="filter")

    def bevel(tag, limit, x):
        gb = m.node("polybevel::3.0", "bevel_" + tag, x, 5.1, inputs=[sb], color_role="generate")
        gb.parm("group").set("bevel_edges")
        _set_menu(gb, ("grouptype",), "edges")
        gb.parm("offset").setExpression('ch("../bevel_w")')
        gb.parm("divisions").setExpression('ch("../bevel_div")')
        gb.parm("ignoreflatedges").setExpression('ch("../bevel_ignore_flat")')
        _set_menu(gb, ("useoffsetscale",), "Scale By Attribute")
        gb.parm("limit").set(limit)
        gb.parm("pointscaleattr").set("bevel_scale")
        return m.wrangle("fill_" + tag, x, 5.4, wvex("bevel_fill.vfl"), run_over="primitives", inputs=[gb],
                         color_role="attrib")

    fa = bevel("a", "never", 0)
    fb = bevel("b", "individually", 0.9)
    fbm = m.wrangle("mark_b", 0.9, 5.7, '// this solid failed the test of bevel A\ni@bevel_b = 1;\n',
                    run_over="primitives", inputs=[fb], color_role="attrib")
    sua = _union(m, "solid_selfunion", 1.8, 5.4, fa)
    chk = m.wrangle("solid_check", 1.8, 5.7, vex("weld_check.vfl", False), run_over="primitives", inputs=[sua],
                    color_role="attrib")
    ssw = m.node("switch", "solid_select", 0, 6.0, inputs=[fa, fbm], color_role="merge")
    ssw.parm("input").setExpression(
        'if(detail("../%s", "weld_bad", 0) > ch("../weld_bad_max") || nprims("../%s") < 0.5 * nprims("../%s"), 1, 0)'
        % (chk.name(), sua.name(), fa.name()))
    se = m.node("block_end", "solid_end", 0, 6.3, inputs=[ssw], color_role="filter")
    se.parm("itermethod").set(1)                    # by pieces
    se.parm("method").set(1)                        # merge each iteration
    se.parm("class").set(0)                         # primitives
    se.parm("useattrib").set(1)
    se.parm("attrib").set("solid")
    se.parm("blockpath").set("../" + sb.name())
    se.parm("templatepath").set("../" + sb.name())
    sb.parm("method").set(1)                        # extract piece
    sb.parm("blockpath").set("../" + se.name())
    # no point may leave the building before the final union (see high_finite.vfl)
    bfi = m.wrangle("finite", 0, 6.6, vex("high_finite.vfl", False).replace("/*far*/", FAR), run_over="points",
                    inputs=[se, winf], color_role="attrib")
    bnf = m.wrangle("inflate", 0, 6.9, vex("weld_inflate.vfl", False).replace("/*vary*/", VARY), run_over="points",
                    inputs=[bfi], color_role="filter")
    pre = m.wrangle("presplit", 0, 7.2, wvex("weld_split.vfl").replace(
        "int nv = primvertexcount(0, @primnum);", "if (!i@bevel_b) return;         // only the solids of bevel B\nint nv = primvertexcount(0, @primnum);", 1),
        run_over="primitives", inputs=[bnf], color_role="generate")
    bw = _weld(m, "weld", 0, 7.5, pre)
    # The finished shell once more through a union with itself: the Boolean then drops most of the thin membranes
    # and fins that the per-part unions left where two pieces of a part only touched (measured: visible offences
    # med_toolmaker_workshop 181 -> 43, med_normal_house_c 57 -> 53). Guard: if that union loses half the polygons
    # (it has failed that way on other inputs), the shell before it is used.
    ru = _union(m, "reunion", 0.9, 11.2, bw)
    rf = m.node("fuse::2.0", "reunion_fuse", 0.9, 11.5, inputs=[ru], color_role="filter")
    rf.parm("tol3d").setExpression('ch("../weld_tol")')
    rs = m.wrangle("reunion_spike", 0.9, 11.8, wvex("weld_spike.vfl"), run_over="primitives", inputs=[rf],
                   color_role="filter")
    ri = m.wrangle("reunion_inline1", 0.9, 12.1, wvex("weld_inline.vfl"), inputs=[rs], color_role="filter")
    rp = m.wrangle("reunion_split", 0.9, 12.4, wvex("weld_split.vfl"), run_over="primitives", inputs=[ri],
                   color_role="generate")
    r2 = m.wrangle("reunion_inline2", 0.9, 12.7, wvex("weld_inline.vfl"), inputs=[rp], color_role="filter")
    rsel = m.node("switch", "reunion_select", 0, 13.0, inputs=[bw, r2], color_role="merge")
    rsel.parm("input").setExpression('if(nprims("../%s") > 0.5 * nprims("../%s"), 1, 0)' % (r2.name(), bw.name()))
    # Slivers of the finished shell (weld_sliver.vfl): snap their ends; spikes, membranes and polygons on one line
    # go; what became concave is split. The pass is used when it leaves no more open / non-manifold edges than it
    # found, and no more open ones.
    wide = wvex("weld_inline.vfl")
    sm = m.wrangle("sliver", 0, 13.4, vex("weld_sliver.vfl", False), inputs=[rsel], color_role="filter")
    sf = m.node("fuse::2.0", "sliver_fuse", 0, 13.7, inputs=[sm], color_role="filter")
    sf.parm("querygroup").set("weld_sliver")
    sf.parm("tol3d").setExpression('ch("../weld_sliver_w")')
    sk2 = m.wrangle("sliver_spike", 0, 14.0, wvex("weld_spike.vfl"), run_over="primitives", inputs=[sf],
                    color_role="filter")
    sm2 = m.wrangle("sliver_membrane", 0, 14.3, vex("weld_membrane.vfl", False), run_over="primitives", inputs=[sk2],
                    color_role="filter")
    si1 = m.wrangle("sliver_inline1", 0, 14.6, wide, inputs=[sm2], color_role="filter")
    si2 = m.wrangle("sliver_inline2", 0, 14.9, wide, inputs=[si1], color_role="filter")
    ssp = m.wrangle("sliver_split", 0, 15.2, wvex("weld_split.vfl"), run_over="primitives", inputs=[si2],
                    color_role="generate")
    cin = m.wrangle("sliver_check_in", 0.9, 15.5, vex("weld_check.vfl", False), run_over="primitives", inputs=[rsel],
                    color_role="attrib")
    cout = m.wrangle("sliver_check_out", 0, 15.5, vex("weld_check.vfl", False), run_over="primitives", inputs=[ssp],
                     color_role="attrib")
    ssw2 = m.node("switch", "sliver_select", 0, 15.8, inputs=[rsel, cout], color_role="merge")
    ssw2.parm("input").setExpression(
        'if(ch("../weld_sliver_w") > 0 && detail("../%s", "weld_bad", 0) <= detail("../%s", "weld_bad", 0)'
        ' && detail("../%s", "weld_open", 0) <= detail("../%s", "weld_open", 0), 1, 0)'
        % (cout.name(), cin.name(), cout.name(), cin.name()))
    # the n-gons no ear clipping could cut (weld_concave.vfl): Divide triangulates them
    scv = m.wrangle("concave", 0, 16.1, vex("weld_concave.vfl", False), run_over="primitives", inputs=[ssw2],
                    color_role="attrib")
    sdv = m.node("divide", "concave_divide", 0, 16.4, inputs=[scv], color_role="generate")
    sdv.parm("group").set("weld_concave")
    sdv.parm("convex").set(1)
    sdv.parm("usemaxsides").set(1)
    sdv.parm("numsides").set(3)
    si3 = m.wrangle("concave_inline1", 0, 16.7, wvex("weld_inline.vfl"), inputs=[sdv], color_role="filter")
    si4 = m.wrangle("concave_inline2", 0, 17.0, wvex("weld_inline.vfl"), inputs=[si3], color_role="filter")
    shell = m.finish(si4, col=0, row=17.6)

    # HIGH ---------------------------------------------------------------------
    m = b.module("HIGH", "output", 6.8, 11, "bevel, roof tiles, vertex normals, export masks")
    # 1.0 output: bevel only the listed hardsurface parts
    grp = m.wrangle("group", 0, 0, vex("high_group.vfl", False), run_over="primitives", inputs=[low],
                    color_role="attrib")
    bev = m.node("polybevel::3.0", "bevel", 0, 1, inputs=[grp], color_role="generate")
    bev.parm("group").set("hs_bevel")
    bev.parm("offset").setExpression('ch("../bevel_w")')
    bev.parm("divisions").setExpression('ch("../bevel_div")')
    bev.parm("ignoreflatedges").setExpression('ch("../bevel_ignore_flat")')
    # game-ready output: the bevelled, welded shell of the BEVEL module
    bsel = m.node("switch", "bevel_select", 0, 2, inputs=[bev, shell], color_role="merge")
    bsel.parm("input").setExpression('ch("../gameready")')
    fin = m.wrangle("finite", 0, 2.6, vex("high_finite.vfl", False), run_over="points", inputs=[bsel, low],
                    color_role="attrib")
    tag = m.wrangle("bevel_tag", 0, 3.2, vex("bevel_tag.vfl", False), run_over="primitives", inputs=[fin],
                    color_role="attrib")
    # UVs again after the bevel (PolyBevel interpolates them into spikes on the new strips)
    huv = m.wrangle("uv", 0.9, 3.2, 'if (!chi("../gameready")) return;\n' + vex("uv.vfl", False), run_over="vertices",
                    inputs=[tag], color_role="attrib")
    hug = m.wrangle("uv_grain", 0.9, 3.8, 'if (!chi("../gameready")) return;\n' + vex("uv_grain.vfl", False),
                    run_over="vertices", inputs=[huv], color_role="attrib")
    tmg = m.node("merge", "tiles_merge", 0, 4.1, inputs=[hug, tiles], color_role="merge")
    hn = _normals(m, "normals", 0, 4.6, tmg)
    # export: preview keeps the palette (prim Cd); Unreal mode replaces it by per-vertex masks
    mcl = m.node("attribdelete", "mask_clear", 1, 5, inputs=[hn], color_role="attrib")
    mcl.parm("primdel").set("Cd")
    msk = m.wrangle("masks", 1, 5.6, vex("masks.vfl", False), run_over="vertices", inputs=[mcl], color_role="attrib")
    exp = m.node("switch", "export", 0, 6.2, inputs=[hn, msk], color_role="merge")
    exp.parm("input").setExpression('ch("../export_mode")')
    high = m.finish(exp, col=0, row=7)

    # PUBLISH ------------------------------------------------------------------
    m = b.module("PUBLISH", "output", 10.2, 11, "outputs: 0 selected (preview_quality), 1 LOW, 2 HIGH")
    sw = m.node("switch", "select", 0, 0, inputs=[low, high], color_role="merge")
    sw.parm("input").setExpression('ch("../preview_quality")')
    for k, (role, src) in enumerate((("output_selected", sw), ("output_low", low), ("output_high", high))):
        o = m.node("output", role, k, 2, inputs=[src], color_role="out")
        o.parm("outputidx").set(k)
    pub = m.finish(sw, col=0, row=1)

    # QA -------------------------------------------------------------------------
    # a branch from OUT_HIGH that never feeds OUT: measured mesh errors (hbuild/meshqa.py reads OUT_QA)
    m = b.module("QA", "output", 13.6, 11, "mesh QA of HIGH: counters + groups qa_* (red = error, orange = buried)")
    qun = m.node("unpack", "unpack", 0, 0, inputs=[high], color_role="filter")
    qun.parm("transfer_attributes").set("Cd")           # not "*": the packed prim's empty part would replace the tile's
    qin = m.wrangle("init", 0, 0.5, vex("qa_init.vfl", False), inputs=[qun], color_role="attrib")
    # faces far outside the building are counted and removed first: the 2 cm distance field below would
    # allocate without end on one runaway triangle
    qgd = m.wrangle("guard", 0, 0.9, vex("qa_guard.vfl", False), run_over="primitives", inputs=[qin, low],
                    color_role="filter")
    # which faces can be seen from outside: an offence on an unseen face is listed apart (qa_hidden)
    qse = m.wrangle("seen", 0, 1.1, vex("qa_seen.vfl", False), run_over="primitives", inputs=[qgd], color_role="attrib")
    qtp = m.wrangle("topo", 0, 1.4, vex("qa_topo.vfl", False), run_over="primitives", inputs=[qse, winf],
                    color_role="attrib")
    qsd = m.node("vdbfrompolygons", "sdf", 1, 1.3, inputs=[qgd], color_role="generate")
    qsd.parm("voxelsize").setExpression('ch("../qa_voxel")')
    qbu = m.wrangle("buried", 0, 1.8, vex("qa_buried.vfl", False), run_over="primitives", inputs=[qtp, qsd],
                    color_role="attrib")
    quv = m.wrangle("uv", 0, 2.4, vex("qa_uv.vfl", False), run_over="primitives", inputs=[qbu], color_role="attrib")
    qcl = m.wrangle("color", 0, 3, vex("qa_color.vfl", False), run_over="primitives", inputs=[quv], color_role="attrib")
    m.finish(qcl, col=0, row=4)

    out = parent.createNode("null", "OUT")
    ox, oy = pub.position()
    out.setPosition((ox, oy - 2.6))
    out.setInput(0, pub)
    out.setDisplayFlag(True)
    out.setRenderFlag(True)
    return out


def build(hda_path, presets=None, container="/obj/_hbuild_generator"):
    """Create the subnet, populate it, convert to HDA at hda_path. Returns the HDA node."""
    import hou
    obj = hou.node("/obj")
    name = container.rsplit("/", 1)[-1]
    if obj.node(name):
        obj.node(name).destroy()
    geo = obj.createNode("geo", name)
    for c in geo.children():
        c.destroy()
    sub = geo.createNode("subnet", "building_generator")
    build_network(sub)
    help_text = ("= Building Generator =\n\nSee the README sticky note inside, docs/ in the project and the hbuild "
                 "skill docs. Outputs: 0 selected (Output 0 Quality), 1 LOW, 2 HIGH.")
    node = H.make_hda(sub, TYPE_NAME, LABEL, hda_path, PARMS, presets=presets, max_inputs=1, help_text=help_text,
                      max_outputs=3)
    node.setDisplayFlag(True)
    return node
