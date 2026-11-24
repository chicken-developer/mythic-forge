# hou API notes — Houdini 22.0.368 (this machine)

Checked on 2026-11-07 with `hython tools/hb.py apicheck --out docs/_apicheck.json` (raw results in that file) and `hb.py selftest --no-render`.
Each line: `H22.0.368: <call> — <result>`. The 21-era assumptions from the skill all held; nothing in `tools/hbuild` had to change for the API.

## Assumptions from the skill (references/hou_api_notes.md)

- H22.0.368: attribwrangle parms class (0 detail,1 prims,2 points,3 vertices) + snippet — confirmed OK (class items=['detail', 'primitive', 'point', 'vertex', 'number'])
- H22.0.368: ParmTemplate kwargs: Menu(menu_labels, default_value), String(item_generator_script*, menu_type), Float(look=ColorSquare, naming_scheme=RGBA), Button(script_callback*) — confirmed OK (confirmed)
- H22.0.368: subnet.indirectInputs()[0] wireable with setInput — confirmed OK (indirect inputs=4)
- H22.0.368: subnet.createDigitalAsset(name, hda_file_name, description, min_num_inputs, max_num_inputs) + definition().setParmTemplateGroup/addSection/setExtraFileOption/save + matchCurrentDefinition — confirmed OK (type=hb::apicheck::1.0 file=C:/Users/quynh/AppData/Local/Temp/hb_apicheck.hda)
- H22.0.368: cam parms resx resy projection('ortho') orthowidth; Euler XYZ, looks down -Z — confirmed OK (projection items=['perspective', 'ortho', 'sphere', 'cylinder', 'lens'] rOrd=xyz)
- H22.0.368: /out opengl ROP type + parms camera, picture (existence only; no render per user rule) — confirmed OK ({'camera': True, 'picture': True})
- H22.0.368: VEX: setpointattrib vector4 creates orient; copytopoints uses orient + vector scale — confirmed OK (copied bbox size=[0.0, 3.0, 2.0])
- H22.0.368: VEX: user functions in wrangle + dynamic chv('../col_' + s@mat_id) — confirmed OK (Cd=(0.10000000149011612, 0.20000000298023224, 0.30000001192092896))
- H22.0.368: polybevel SOP parms for HIGH branch (group, offset/distance, divisions, limit) — confirmed OK (type=polybevel::3.0 parms=['group', 'grouptype', 'ignoregroup', 'ignoreflatedges', 'ignoreflatpoints', 'flatangle', 'offsettingsection', 'offset', 'useoffsetscale', 'collisionsandlimits', 'limit', 'pinchangle', 'filletsection', 'filletshape', 'divisions', 'profilesampling', 'profilesource', 'profile)
- H22.0.368: SOP types used by LOW/HIGH (normal, clean, fuse, groupcreate/groupexpression, measure) — confirmed OK ({'normal': True, 'clean': True, 'fuse::2.0': True, 'fuse': True, 'groupexpression': True, 'groupcreate': True, 'measure': True, 'uvlayout': True, 'boolean::2.0': True, 'polyextrude::2.0': True, 'copytopoints::2.0': True, 'attribwrangle': True, 'switch': True, 'output': True, 'polyreduce::2.0': True})
- H22.0.368: hou.hda.installFile / reloadFile / uninstallFile exist — confirmed OK (confirmed)

## Environment findings

- H22.0.368: `hython tools/hb.py env` reports `22.0.368`, Python 3.13.10.
- H22.0.368: `hb.py selftest --project . --no-render` builds `hda/bldg_building_generator.hda` and `hip/_selftest.hip`; cook OK, 0 errors/warnings, bbox 10.8 × 13.5 × 8.8 m.
- H22.0.368: Houdini's bundled `python313/python.exe` cannot import matplotlib (PIL `_imaging` DLL fails to load). `houdini_env.json` therefore has `python: ""`; contact sheets and network diagrams are made outside Houdini's Python.
- H22.0.368: OpenGL ROP exists but is NOT used in this project (user rule: previews are GUI viewport captures, no ROP/Karma/Mantra).
- H22.0.368: `polybevel::3.0` is the default PolyBevel; parms used for HIGH: `group`, `grouptype`, `ignoreflatedges`, `offset`, `divisions`, `limit` (see `_apicheck.json`).
- H22.0.368: loading the two original hips prints COP handle-binding warnings (`sidefx_transform2d/3d`, `sidefx_hud_*`) from stock COP HDAs; harmless for SOP work.
- git: the repo is owned by another Windows SID, so git refuses it ("dubious ownership"). Jobs call `git -c safe.directory=E:/Repos/mythic-forge ...` per command instead of changing the global config.
- Houdini GUI shows a startup dialog "SHFS not properly setup" (third-party package); dismiss it before typing into the Python Shell.

## Findings 2026-11-08 (roof clip, interior shell, bake)

- H22.0.368: VEX `intersect_all(geo, "", orig, dir, pos[], prim[], uvw[], tol, ttol)` drops hits whose t lies within
  `ttol` of an earlier hit, and t is relative to the ray length: with a 200 m ray and ttol 1e-4 two faces 2 cm apart
  collapse into one hit, so a wall top coplanar with the roof face hid the roof. Fix: short rays (~2 m), ttol 1e-5,
  and trace against a roof-only geometry (OUTPUT / `roof_faces`).
- H22.0.368: VEX `point(1, "P", pt).y` is an ambiguous call (point() is overloaded on the return type); assign to a
  typed local first (`vector p = point(...); p.y`).
- H22.0.368: `boolean::2.0` subtract: operation parm `booleanop`, menu label "Subtract" (set via menuItems/menuLabels
  in build.py `_set_menu`); an empty B input passes A through.
- H22.0.368: `connectivity` default (point connectivity) writes a POINT attribute (one id per closed box); PolyBevel
  (polybevel::3.0) interpolates it onto the new bevel points, so `i@piece` matches between LOW and HIGH.
- H22.0.368: Copernicus `bakegeometrytextures::2.0` + `rop_image` (parms as in tools/bake_asset.py) bakes a 4096
  normal map of med_tavern in ~15 s; `filmboxfbx` export ROP writes the FBX (geometry export, not a render).
- H22.0.368: `clip` SOP (capture cutaway only): parms `origin`, `dir`, `clipop` (menu label containing "above").
- H22.0.368: VEX function parameters are passed by reference; assigning to one (`n = max(1, n);`) fails with
  "Read-only expression given for read/write parameter" when the caller passes an expression. Use a local copy.
- H22.0.368: `append(arr, point(0, "piece", q))` fails ("ambiguous call") because point() has no return type
  there; assign to a typed local first (`int pc = point(...); append(arr, pc);`), same for find().
- H22.0.368: `polybevel::3.0` writes NaN positions (and normals) where a polygon has an edge of zero length
  (two points pulled onto each other); the FBX exporter writes them as `-nan(ind)` and Unreal draws long fans.
  HIGH skips such parts (high_group.vfl) and repairs leftovers (high_finite.vfl).

## Game-ready layer (2026-11-19, Houdini 22.0.368)
- H22.0.368: boolean::2.0 `booleanop` "union" with only input A - confirmed OK: unions the closed pieces of A
  (`resolvea` is on by default; `detriangulate` "all" gives the fewest faces, but concave n-gons).
- H22.0.368: boolean::2.0 - loose polygons / open sheets in A give "Crossed boundary (unshared) edges" and a
  non-manifold result: fuse first and build towers / pyramids as closed solids.
- H22.0.368: divide (`convex`, `usemaxsides`, `numsides`, `noslivers`, `avoidsmallangles`) - confirmed, but it turns
  faces with inline points into zero-area slivers; replaced by ear clipping in VEX (`weld_split.vfl`).
- H22.0.368: fuse::2.0 `tol3d`, clean `deldegengeo`, unpack `transfer_attributes`, vdbfrompolygons `voxelsize`
  (distance grid name `surface`), normal `type` / `cuspangle` / `method`, attribpromote `inname` / `inclass` /
  `outclass`, copytopoints::2.0 `pack` - confirmed OK.
- H22.0.368: copytopoints::2.0 created from Python has `targetattribs` = 0: no target attributes are copied until
  `resettargetattribs` is pressed (`pressButton()`).
- H22.0.368: unpack with `transfer_attributes` "*" overwrites the unpacked prims' own `part` / `mat_id` with the
  packed prim's (empty) values: transfer only what is needed ("Cd").
- H22.0.368: polybevel::3.0 has no "output group of the new faces" for edge bevels that fits here; strip faces
  are found by comparing each face's normal with the normal stored before the bevel (`bevel_tag.vfl`).
  `grouptype` must be set to edges for an edge group. A round bevel with 2 divisions has 54.7 deg edges at its
  corner patches. PolyBevel interpolates vertex UVs into spikes: recompute UVs after it.
- H22.0.368: polybevel::3.0 on a welded shell can return non-finite positions and points hundreds of kilometres
  away (med_toolmaker_workshop: 307 non-finite points, |P| up to 6.7e5); always clamp against the bounding box of
  the unbevelled mesh before anything volumetric reads the result.
- H22.0.368: VEX `setedgegroup`, `hedge_isprimary / equivcount / nextequiv / prim / srcpoint / dstpoint`,
  `primhedge`, `intersect_all`, `maketransform(zaxis, yaxis)`, `getbbox_min/max`, `minpos`, `hasprimattrib` -
  confirmed OK. `append(vector[], point(...))`, `dot(point(...), v)`, `distance(point(...), point(...))` are
  ambiguous: assign the point() result to a typed variable first. Functions must be declared at the top of a
  wrangle snippet.
- H22.0.368: `hou.hipFile.clear()` drops session-installed HDAs: `hou.hda.installFile` again after it.
- H22.0.368: `hou.setMaxThreads(n)` / `HOUDINI_MAXTHREADS` - confirmed OK (see hbuild/polite.py).
- H22.0.368: polybevel::3.0 `useoffsetscale` = "byattrib" + `pointscaleattr` (point float, scales `offset` per
  point) - confirmed OK. `limit`, `detectcollisions`, `stopatcollisions`, `stopatpinches`, `stopatslideend`,
  `sliding`, `restrictslides`, `ignorebridgededges`: tried all on a welded shell, none makes PolyBevel finish the
  edges it leaves hard (2026-11-22). Where a bevel loop ends at a zero-area polygon or a 180 degree fold it throws
  points metres away. Corner patches can come without primitive attributes (`mat_id` ""): `bevel_fill.vfl`.
- H22.0.368: boolean::2.0 union does not join solids that only share a plane (touching face to face): both
  contact faces stay, back to back, joined by a fold. Inflate the pieces first (`weld_inflate.vfl`). It stitches
  T-junctions with zero-area polygons (all points on one line) and leaves spikes (a, b, a) in polygon boundaries.
- H22.0.368: fuse::2.0 `usematchattrib` + `matchattrib` (fuse only points with the same attribute value) -
  confirmed OK. block_begin `method` 1 (extract piece) + `blockpath`; block_end `itermethod` 1 (by pieces),
  `method` 1 (merge each iteration), `class` 0 (primitives), `useattrib`, `attrib`, `blockpath`, `templatepath` -
  confirmed OK (BEVEL / part_begin, part_end).
- H22.0.368: VEX `intersect(geo, group, orig, dir, pos, uvw)` with an ad-hoc group ("@solid=wall"),
  `primattribtype`, `primattribsize`, `detailintrinsic(0, "primitiveattributes")`, `argsort`, `removeindex`,
  `setpointattrib(..., "min")` on an existing attribute - confirmed OK. `foreach (float t; array(0.15, 0.5))` is
  ambiguous (len()): put the values in a typed array variable first. 32-bit floats: an "is the point on this
  edge" test on a 3 m edge needs a distance tolerance, not 1e-9 on the cross product.
- H22.0.368: polybevel::3.0 gives a new strip face a BLEND of the primitive attributes of the faces it lies
  between: a vector attribute holding the old unit normal comes out shorter than 1, and with `divisions` 1 it
  points exactly along the chamfer. Test its length (< 0.999), not its direction, to find the strip faces.
- H22.0.368: polybevel::3.0 `limit` "never" vs "individually" ("stop loops"): with the default a loop that
  touches itself anywhere stops everywhere; "never" finishes more edges but can make strips that cut each
  other. Per solid: bevel with "never", Boolean union of the result with itself, compare open / non-manifold
  edges and polygon count, else use the default.
- H22.0.368: boolean::2.0 union of ONE geometry with itself (no second input) removes most membranes and fins
  left by earlier unions; it can also lose most of the polygons: guard it by polygon count.
- H22.0.368: boolean::2.0 union returns a part closed and manifold while leaving faces that lie on each other
  (doubled coplanar faces, a membrane between two crossing boxes): only a coincidence test finds them.
- H22.0.368: `fuse::2.0` with `querygroup` (point group) and `tol3d` only snaps the points of the group; faces
  that collapse are removed. `divide` with `group`, `convex` 1, `usemaxsides` 1, `numsides` 3 triangulates only
  the group - confirmed OK. hou.Parm.setExpression on a switch `input` with `detail("../node", "attr", 0)` and
  `nprims("../node")` - confirmed OK.
- H22.0.368: VEX `xyzdist(1, pos)` against a second input, `random_shash`, `match(pattern, string)`,
  `setpointgroup` / `setprimgroup` with value 0 to create an empty group - confirmed OK.
- H22.0.368: boolean::2.0 union of boxes that overlap by 0.6 mm with their outer faces in ONE plane (wall boxes,
  the blocks above an arch) leaves some joints unstitched (open edges along the joint). Growing every box by
  its own distance closes that union, but the 0.1 mm steps it leaves can break a later bevel: measure per asset.
  One concave prism instead of the blocks did not help. The leftovers of a union react to tolerances of 0.1 mm
  without a pattern (tools/qa_tune.py searches them per preset).
