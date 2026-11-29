# Building generator — `bldg::building_generator::2.0`

> NETWORK TIDIED on 2026-11-29: the modules, their boxes and the reading order are in the section "Network" below
> (nine rows in two columns, one box per module, no box named `nb_native_*` any more). Node names did not change.

> MASTER HIP since 2026-11-28: the generator is no HDA any more. The network described below (the 2.0 network
> plus the native fixes; switches in the tab "Native") is plain nodes in the subnet `/obj/building/generator` of
> `Assets/Houdini/hip/building_master.hip`; the wall bay and window modules are subnets inside it (three copies
> of each: window bay, ground-floor window bay, door bay). It is edited in Houdini and saved with the hip. A
> building is a file in `presets/`, chosen in the tab "Building" (defaults, then the file); there is no hip per
> building. Read the text below as the description of that network: the `.vfl` names are its wrangles; the
> build / rebuild commands, the `.hda` files, the Presets tab of the HDA and Houdini Engine use no longer exist.
> The gothic presets were dropped by game design on 2026-11-28: what the text says about them is history.

> Layout since 2026-11-26: the Houdini files are in `Assets/Houdini` (hip, hda, presets, renders, temp), which is
> the project root of the tools: `cd Assets/Houdini; hython ../../AIAssistent/tools/hb.py ...`. Sculpts are in
> `Assets/ZBrush`, Substance files in `Assets/SubstanceDesigner`. Where the text below says `cd Assets`,
> `sculpt/` or `substance/`, read these.

> Layout since 2026-11-24: this file is in `AIAssistent/docs`, the tools in `AIAssistent/tools`, the 3D
> workspace (hip, hda, presets, renders, sculpt, substance) in `Assets`, the Unreal review project in
> `TDGAssets`. Commands run from `Assets/` with the tool path spelled out, e.g.
> `hython ../AIAssistent/tools/hb.py ...`; below, `tools/...` means `AIAssistent/tools/...` and a path such
> as `hip/`, `hda/`, `presets/`, `renders/`, `temp/` is relative to `Assets/`.

One generator HDA for the medieval and the gothic buildings; every concept is a preset.

Topology rules for new or changed parts: `AIAssistent/skills/design-hda-building/references/topology-rules.md`
(2026-11-26). Its section 11 lists where this generator does not follow them yet (parts built to touch and
inflated before the union, bevel of every hard edge of Boolean results, modules stretched per bay).

References (`img_refs/`, reorganised 2026-11-08):
- `medievals_refs/` — building concept sheets; each one is a preset (`NormalHouse_03` = `NormalHouse_V1`, same bytes).
- `medievals_moodboard/`, `gothics_moodboard/` — mood/style only. Gothic has no building concept sheets, so the
  three gothic presets (`goth_twin_tower_cathedral`, `goth_academy`, `goth_chapel`) are style studies built from
  moodboard images; their presets carry `"ref_kind": "moodboard"` and their compare sheets say so.
HDA: `hda/bldg_building_generator.hda` (all presets embedded: Presets tab -> Preset + Apply, also in Unreal).
Source of truth: `tools/hbuild/generators/building/` (`spec.py` = interface, `build.py` = network, `vex/*.vfl`).
Never edit the VEX only inside the HDA: port the change back into the `.vfl` and rebuild.

## Outputs
| output | content |
|---|---|
| 0 | selected by `Output 0 Quality` (`preview_quality`): LOW or HIGH |
| 1 | LOW: modular geometry, flat walls and roof planes, Cd + `unreal_material`, metric box UVs, normals, point attribute `i@piece` (one id per box / slab, used to isolate the high->low bake) |
| 2 | HIGH: LOW + PolyBevel (`bevel_w`, `bevel_div`) on the parts listed in `bevel_parts` (frames, timber, trims, posts, buttresses, chimneys ...). Walls, roof planes, glass and fabric are never bevelled — their detail comes from Substance Designer. A part with an edge collapsed to zero length by the roof clip is not bevelled (PolyBevel writes NaN there), and HIGH / `finite` repairs any non-finite position left (average of its neighbours). |

## Network (one network box per module, each ends in `OUT_<MODULE>`)

Layout of 2026-11-29 (picture: `building_generator_network.png`, a screenshot of the network editor). Read rows
1 .. 5 down the left column (the parts), then rows 6 .. 9 down the right column (weld, bevel, deliver); inside a
row left to right, inside a box top to bottom. The sticky note `readme` in the network says the same.

| row | boxes (module = first word of the box title) | result |
|---|---|---|
| 1 PLAN | FOOTPRINT, WING_PLAN, CANOPY_PLAN, LAYOUT | outlines, where canopies hang, one point per bay |
| 2 FACADE BAYS | MOD_W0, MOD_W, MOD_D, MOD_S, MOD_WA, MOD_DA, MOD_WR | `OUT_MOD_*` |
| 3 BODY | CORE, WINGS, ROOF, DORMERS | volumes and roofs |
| 4 ATTACHED PARTS | TRIMS, TIMBER, CANOPY, BALCONY, TOWER, BUTTRESS | what hangs on the body |
| 5 ASSEMBLE | ASSEMBLE (`output_merge`), ROOF_TRIM 1 .. 4 (`rtrim_*`) | `OUT_ASSEMBLE`, `OUT_ROOF_TRIM` |
| 6 LOW | CLIP (pieces, canopy clear, roof clip), SOLIDS (closed, inflated pieces), OUTPUT (weld, look, UV) | `OUT_CLIP`, `OUT_SOLIDS`, `OUT_OUTPUT` = output 1 |
| 7 HIGH SHELL | BEVEL 1 .. 6: weld each part, bevel each solid, weld all, self-union, slivers, concave | `OUT_BEVEL` |
| 8 HIGH FINISH | ROOF_TILES, ROOF_COURSES, HIGH (chooses tiles or courses: `courses_select_tiles`) | `OUT_ROOF_TILES`, `OUT_ROOF_COURSES`, `OUT_HIGH` |
| 9 DELIVER | GAME (`game_*`), PUBLISH (outputs 0 / 1 / 2, `OUT`), QA | `OUT_GAME`, `OUT_QA` |

Rules the layout keeps, checked by `hython tools/hb.py validate --hip hip/building_master.hip --node
/obj/building/generator` (0 errors, no "reads ... from inside module" warning):
- every node is in exactly one box; boxes do not overlap and are not nested; "NAME 1", "NAME 2" are the steps of
  one module;
- a module reads another module only at its `OUT_<MODULE>` null (the nulls `OUT_ASSEMBLE`, `OUT_ROOF_TRIM`,
  `OUT_CLIP`, `OUT_SOLIDS`, `OUT_ROOF_COURSES`, `OUT_GAME`, `OUT_CANOPY_PLAN` were added for this; before, BEVEL
  and QA read `output_weld_inflate` inside OUTPUT, the roof trim sat between two halves of OUTPUT, and so on);
- a switch shows the parameter that drives it (its comment);
- NO SEMICOLON in the comment of a network box. The hip stores a box as `key := value;` lines; with a `;` in the
  comment the box is loaded without comment, position and size (2.5 x 2.5 on the origin) and auto-fit then
  stretches it from the origin to its nodes. This is what laid the boxes `nb_native_game` and
  `nb_native_roof_trim` over the whole network.
Adding a node: put it in the box of its module (drag it in), keep the chain top to bottom; a new module gets its
own box and its own `OUT_` null.

### Canopy on a wing (CANOPY_PLAN, 2026-11-29)
`canopy_plan_geo` decides where each canopy slot hangs and writes one polygon per canopy (`s@slot`, `i@host` 0 =
main body / k + 1 = wing k, `i@edge`, `f@off`, `v@c`, `v@X`, `v@n`, `f@w`, `f@d`, `f@h`, `f@drop`, `i@kind`,
`i@posts`). LAYOUT (input 3) and CANOPY (input 1) read these polygons, not the canopy parameters. Rule
(`canopy_host`, tab Native): a canopy hangs on the wall that stands in front of it. When at least
`canopy_host_part` (0.5) of its width lies in front of a wing of the same side, and that wing is as tall as the
canopy, it hangs on the wing's outer wall: no wider than that wall plus `canopy_host_over` (0.15 m) at each end,
outer edge where `d` from the main wall put it (the depth shrinks by the wing's depth; when that leaves less than
`canopy_host_min` 0.6 m it keeps `d`). Before, the canopy always started at the main wall and `canopy_cut` cut
it around the wing, so it looked as if the awning ran through the wing (med_tavern: awning 5.2 m wide over a
wing 3.8 m wide and 0.8 m deep). `canopy_cut` stays for a canopy that only touches a wing beside it. Only
med_tavern changes: awning 5.2 x 2.4 m on the main wall -> 4.1 x 1.6 m on the wing, 7 stripes, 3 posts.

### Lean-to under the storey above (WING_PLAN `f@top` / `f@eave`, 2026-11-29)
A wing with a shed roof (`wing_<s>_roof` 1) on a body that is taller than the wing. Before, the wing's wall top was
the storey line and the roof rose from it INTO the storey above: on med_tavern (`wing_b`, 2.0 m deep, 7 degrees)
its upper edge met the gable wall at 4.10 m, across the timber plate of the upper storey (3.86 .. 4.18 m) and
0.17 m under the window sills, which then sat on the shingles. Rule `wing_shed_under` (tab Native, on): the
roof's upper edge meets the main wall at the top of the wing's storey (`f@top`, 3.86 m: under the plate) and the
outer wall is lower by the rise, depth x tan(pitch) (`f@eave`, 3.61 m). `wing_plan_geo` writes both heights;
`wings_geo` builds the roof from `f@eave` and ends the wing's ceiling (or core) under it; `canopy_plan_geo` takes
`f@eave` as the height of the wing's outer wall. The facade bays of the wing still reach `f@top` (same module,
same window heights as the main wall beside them); CLIP pulls their tops under the roof, so the side walls follow
the slope. For that, `output_roof_clip` changed: next to a lean-to it used to leave every point at or above the
roof's high edge alone; now only a point within `roof_clip_shared` (0.3 m) of the high edge LINE stays (the wall
the roof leans against and what is on it), a point further out is a wall top of the lean-to itself and goes
under the roof. Limit: the clip moves points up to `roof_clip` (0.6 m) above the roof, so a lean-to that rises
more than that would leave its outer wall through the roof (none exists; med_tavern rises 0.25 m). A wing as tall
as the body keeps the old shed (roof rising from the wall top). Only med_tavern has a shed wing.

Modules in detail (the table is older than the layout above; its `row` column is the row of the 2.0 network):

| row | module | job |
|---|---|---|
| 0 | FOOTPRINT | rectangle or input curve -> prim 0 ground outline, prim 1 upper outline (jetty) |
| 0 | WING_PLAN | wing footprints from wing slots a/b (side, size, storeys, patterns, roof) |
| 0 | LAYOUT | one point per facade bay for main body + wings (`s@module`, `i@floor`, `i@edge`, `i@bay`, `i@nbays`, `i@poly`, `f@bay_width`) |
| 0 | MOD_W0 / W / D / S / WA / DA / WR | one bay each in module space, copied onto its layout points. W0 / W / WA / WR (nominal height `floor_h`) also have a ground-storey variant built at `ground_h` (`geo_ground`, derived by build.py from the same `.vfl`) for the bays LAYOUT marks with `i@gfit` (`ground_win_fit`) |
| 1 | TRIMS, CORE, ROOF | plinth/bands/cornice/pilasters (quoins); closed inset volumes, or with `interior` the interior shell (floor slabs, ceiling, stairs, stair holes by Boolean); gable/hip/flat roof + verge + ridge + chimneys |
| 1 | WINGS | wing volumes (or floor slabs + ceiling with `interior`) + cross gable / shed / parallel gable / flat roofs |
| 1 | DORMERS | gabled dormers on the main roof |
| 1 | CANOPY | 3 slots: porch roof slab, striped fabric awning with scalloped valance, pergola; posts or brackets |
| 1 | BALCONY | deck, railing, balusters, brackets |
| 1 | TOWER | 2 slots: square / polygon towers, turrets on every corner, flues; flat or pyramid/spire caps, corner pinnacles |
| 1 | TIMBER | half-timber overlay from the layout: posts, plates, sill rails, braces (diagonal / cross / chevron), gable trusses; butt joints only (see Timber joints) |
| 1 | BUTTRESS | stepped buttresses + sloped caps + pinnacles on bay boundaries |
| 2 | OUTPUT -> HIGH -> PUBLISH | roof clip (wall-mounted parts pulled under pitched roofs near eave / verge), materials, UV, normals, `i@piece` = LOW; HIGH; switch + `output` SOPs 0/1/2 |

Facade tokens per bay: `W0` wall, `W` window, `D` door, `S` shopfront, `WA` arched window, `DA` arched door/portal,
`WR` rose window. `arch_shape` 0 round / 1 pointed. Patterns repeat to fill the bays, or map 1:1 when the token count
equals the bay count.

## Timber joints, verge boards and openings (2026-11-17)
No timber member runs through another one (`vex/timber.vfl`, checked by `tools/check_timber.py`):
- Plates run the whole edge. Every timbered storey has a top plate; a bottom plate exists only on the first
  timbered upper storey and on jettied storeys, elsewhere the top plate below is the band between storeys.
- Posts stand between the plates. The post at an end of an edge is the corner post: it starts at the wall
  corner (it also fills the pilaster zone on storeys without a pilaster, `pilaster_floors`) and on a convex
  corner the post at the END of an edge is `timber_d` longer, covering the end of the next edge's timber
  (LAYOUT writes `i@cl` / `i@cr`: 1 convex, -1 concave, 2 against another wall, 0 straight).
- Rails sit between the posts, directly under the window sill; no rail when less than 15 cm of wall would be
  left above the plate below. Braces and gable trusses are prisms cut to their panel (`clip_hp`,
  `clip_strip`, `add_prism` in `_helpers.vfl`): cross braces are cut at the first brace, chevrons and the
  verge boards are mitred on the centre line, trusses stay 4 cm under the roof slab. A gable gets a tie beam
  only when the storey below has no top plate; lean-to side triangles get no truss.
- Verge boards hang below the roof surface on both rakes (one of the two used to stand `verge_w` above it).
- A header that comes within `canopy_clear_dist` of a timber plate is removed (the plate is the lintel); a
  shop sign band and a door stop under the top plate of a timbered ground storey; a bay narrower than
  0.6 x `bay_w` (the side of a shallow wing) is a plain wall bay.
`hython tools/check_timber.py <Assets>` lists timber / header / sill / pilaster parts sharing a volume
(`overlap`), timber in front of an opening (`cover`), glass above the visible eave edge (`eave`) and verge
boards above the roof (`verge`).

## Game-ready output (`gameready`, folder GameReady, type 2.0, 2026-11-19)
Layer from the houdini-gameready-building skill; `hda/bldg_building_generator_1.0.hda` is the generator before it.
| stage | what it does |
|---|---|
| OUTPUT / weld_* | `weld_solid.vfl` (`s@solid` = weld key of a piece: the part name of its first face) -> fuse per piece -> `weld_inflate.vfl` (every face moves out by `weld_inflate`, 0.3 mm: parts that only touched now overlap) -> Boolean union of ALL parts (faces keep `mat_id` / `part`) -> fuse (`qa_eps`) -> `weld_membrane.vfl` (identical face pairs) -> `weld_spike.vfl` (polygon boundary running out and straight back) -> `weld_inline.vfl` x2 (zero-area polygons out, their points inserted into the neighbours) -> `weld_split.vfl` (concave faces ear-clipped, fattest ear first, tolerance as a distance) -> `weld_inline.vfl`. `i@piece` is also a prim attribute, so it survives the weld |
| OUTPUT / uv_grain | grain UVs along the piece axis (`v@gx`, `v@gorg` from add_obox / add_slab) for `grain_parts`, random offset per piece |
| ROOF_TILES | one point per tile on the upward faces of `tile_parts` (course grid per roof plane, roof under both sides, nothing standing above), tile prototype with bevel / UV / normals, Copy to Points packed (instances). HIGH only |
| BEVEL (2026-11-22) | the game-ready HIGH shell, bevelled per part and then welded (skill: bevel per module). Input: the inflated pieces from OUTPUT (`output_weld_inflate`). For each `s@solid` a Boolean union = one solid per part (all wall boxes, all frame members ...); a part the Boolean cannot weld cleanly (`weld_check.vfl`: open or non-manifold edges, e.g. the wedge blocks of an arch) goes on as its separate pieces, each with its own weld key (`part_select`, `part_fallback`) -> spikes / zero-area polygons out -> Cd + material -> `bevel_edges.vfl` selects every edge sharper than `bevel_min_angle` (not glass / cloth, not folded or degenerate) and measures the free width of the two faces across each edge: `f@bevel_scale` narrows the bevel to `bevel_fit` of it, below `bevel_min_w` the edge stays hard -> PolyBevel (width by point attribute) -> `bevel_fill.vfl` (corner patches without attributes take a neighbour's) -> `high_finite.vfl` -> inflate -> Boolean union of all solids -> the same cleaning as OUTPUT / weld -> OUT_BEVEL. Before this the welded LOW shell was bevelled: PolyBevel then had to bevel the creases where parts cross, on faces cut into thin triangles, and left a quarter of the edges hard |
| HIGH | gameready: OUT_BEVEL (else the 1.0 bevel of the listed parts) -> `high_finite.vfl` (any point outside the unbevelled bounding box is repaired) -> `bevel_tag.vfl` (groups bevel_faces / recess_faces) -> UVs again -> + tiles -> vertex normals (`cusp`, by face area) -> export switch (`export_mode`: palette Cd, or vertex Cd = R edge, G recess, B ground dirt + Alpha random per piece) |
| QA | OUT_HIGH -> unpack -> `qa_guard.vfl` (runaway faces counted and removed) -> `qa_topo.vfl` (a concave line where two different `s@solid` cross is a crease, counted as `qa_crease` and not as an unbevelled edge: parts are bevelled as solids and embedded into each other; a convex hard edge always counts), `qa_buried.vfl` (VDB, `qa_voxel`), `qa_uv.vfl`, `qa_color.vfl` -> OUT_QA. `hbuild/meshqa.py` turns the counters into errors; `hb.py asset` reports them as `mesh_qa` and sets `ok` false while any is left |

Chimney flue (2026-11-23): `chimney_flue` (width of the opening as a share of `chimney_size`, 0 = solid as before; 0.55 in the 14 medieval presets) and `chimney_flue_d` (depth, 0.5 m). `roof.vfl` builds the stack with `add_tube` (one closed solid with a shaft sunk into its top) and the cap as a ring around it; the shaft faces are part `chimney_flue` (in `recess_parts`, `roof_clip_skip`, `bevel_parts`). A flat-capped tower used as a stack takes `tower_<s>_flue` (share of the tower width, same depth; `add_ring_tube`, cap slab as a ring): med_forgehouse `tower_b_flue` 0.6.

Production round (2026-11-23), BEVEL module, in network order:
| nodes | what they do |
|---|---|
| `part_begin` .. `part_end` | per `s@solid`: Boolean union. For parts in `weld_vary_parts` a union that did not close is tried again with every piece grown by its own extra distance (`part_vary`, 0 .. `weld_vary` x `weld_inflate`; `part_union2`, `part_check2`) before the part is given up. `part_check` (`weld_check.vfl`: open / non-manifold edges) or `part_coin` (`weld_coin.vfl`: faces of the welded part lying on each other; parts in `weld_split_parts` always, parts in `weld_keep_parts` never) send the part on as separate pieces (`part_fallback`: weld key `<part>_<piece>`) |
| `solid_begin` .. `solid_end` | per solid: PolyBevel A (`limit` never: the width is already limited per point) tested by a union of the solid with itself (`solid_selfunion`, `solid_check`); a solid that fails takes PolyBevel B (default limit), marked `i@bevel_b` |
| `finite`, `inflate`, `presplit` | points outside the box or farther than 4 x `bevel_w` + 1 cm from every piece are repaired (`high_finite.vfl`, input 1 = the pieces); each solid grows by its own 0.6 - 1.4 x `weld_inflate` (`build.VARY`); concave polygons of bevel-B solids are split before the union |
| `weld_*` | union of all solids and the cleaning of OUTPUT / weld, plus `weld_tiny.vfl` + Fuse (crumbs below 1 mm2 and 5 mm) |
| `reunion*`, `reunion_select` | the shell once more through a union with itself (drops membranes and fins); used unless it loses half the polygons |
| `sliver*`, `sliver_select` | `weld_sliver.vfl`: faces narrower than `weld_sliver_w` (1.5 mm) get their ends snapped by a Fuse, zero-area crumbs their shortest edge closed; used when it leaves no more open / non-manifold edges than it found |
| `concave`, `concave_divide`, `concave_inline*` | n-gons the ear clipping could not cut (`weld_concave.vfl`) are triangulated by a Divide |

`bevel_tag.vfl` finds the bevel strips by the LENGTH of `v@n0` (PolyBevel blends it on new faces); the direction
test alone missed 5 chamfers of 6 at `bevel_div` 1. Corner posts: in game-ready the members of an edge start at
the back face of the previous edge's corner post instead of overlapping it (`timber.vfl`). Roof tiles: one per
spot (`tile_dedupe`, 2 cm). Headers / sills do not overlap the frame in game-ready (`mod_w/d/wa.vfl`).

Tried and dropped (do not repeat without a new idea): dissolving coplanar edges before the bevel; growing
every piece by its own distance before the per-part union (`AIAssistent/diagnostics/try_piecevary.py`: med_food_shop 0
-> 501 visible offences); `weld_inline` with the sliver width as tolerance (open edges unguarded, new z-fight
guarded); `weld_sliver_w` 2.5 mm; the exact inflate with a 20 x limit.

Mesh QA rules (2026-11-23): errors are counted on faces that can be seen from outside (`qa_seen.vfl`: 4 points
per face, `qa_seen_rays` 32 rays over the hemisphere, `qa_seen_dist` 80 m; `qa_ground` / `qa_ground_y`: what
lies in or under the ground plane is not seen). Offences on unseen faces are `qa_hidden` / `qa_hidden_<class>`.
Listed, not judged: `qa_crease` (concave line between two solids), `qa_thin` (edge of a part too thin for a
bevel of `bevel_min_w`), `qa_coarse` (step between two bevel strips above `qa_hard_angle`). `qa_far` is an
error (vertex away from every piece). `qa_concave` is a dent deeper than 0.1 `qa_eps` (it was a cross product
above `qa_eps`^2: on a 7 m edge that is 0.1 micron). Roof tiles: tile against tile is no z-fight, a tile against
anything is no back-to-back. Lengths `qa_bevel_m` / `qa_unbev_m` / `qa_thin_m` / `qa_coarse_m` and
`bevel_share`. Gate: `tools/qa_gate.json` (visible blocking classes 0, bevel share >= 0.98, size change <=
1.5 %) with `python tools/qa_gate.py . [--md]`.

Per-preset weld tolerances (2026-11-24): what the generator's cleaning leaves on a building are crumbs of the
Boolean where several solids meet within a fraction of a millimetre. They react to `weld_tol`, `weld_inflate`
and `weld_sliver_w` without a pattern, so these are searched per preset: `hython tools/qa_tune.py . <asset>
[--write]` tries one parm at a time around its default on `hip/<asset>.hip` and writes the cleanest variant into
the preset. Set this way: med_artisan_house and med_toolmaker_workshop `weld_tol` 0.0008, med_mixed_shop
`weld_inflate` 0.0002, med_normal_house_c `weld_sliver_w` 0.001 (all four also in `tools/rescale_presets.py`).
These values hold for one generator build: after a generator change run the gate and tune the presets that fail.
`weld_vary_parts` is "wall" on med_craft_guild_hall only (its walls weld into one solid, no seams above the
arches); on med_weapon_guild the same setting broke the bevel, med_mixed_shop's wall does not close either way:
both keep walls welded piece by piece (hairline seams above arches).

New GameReady parms (2026-11-23): `weld_tol` 0.001, `weld_bad_max` 0, `weld_keep_parts` ("wall timber_plate
timber_gable"; med_forgehouse adds `slope`), `weld_split_parts` ("" ; med_normal_house_c `beam`),
`weld_sliver_w` 0.0015, `weld_vary_parts` (""), `weld_vary` 0.5, `qa_seen_rays`, `qa_seen_dist`, `qa_ground`,
`qa_ground_y`.

New GameReady parms (2026-11-22): `bevel_fit` 0.33, `bevel_min_w` 0.004 m, `weld_inflate` 0.0003 m (keep below half of `qa_eps`). BEVEL reads `output_weld_inflate` from inside OUTPUT: the one wire that does not start at an OUT_ null (hbuild validate warns about it).

`python`-side tools: `hython tools/qa_report.py . [preset]` (1.0 output vs game-ready, merged into `docs/mesh_qa.json`),
`tools/hgui/capture.py: capture_gameready` (HIGH, wireframe, close-up, UV checker, UV viewport, QA colours from the
live viewport), `hython tools/gameready_sheet.py .` (one sheet per asset: `renders/<asset>/gameready_sheet.png`),
`AIAssistent/diagnostics/gr_pipeline.sh build|qa|capture|sheets` (all presets, one process each).
Per-piece tools (`check_timber.py`, `check_faces.py`, `bake_asset.py`) switch `gameready` off in memory: they need
the separate pieces. The Unreal bake / import therefore still uses the 1.0 output.
Machine safety: `hbuild/polite.py` (see its header) — every Houdini process gets a hard memory cap; set
`HB_MEM_GB=16 HB_CPU_SHARE=0.7` for batch work.

## Clean joints (`clean_joints`, 2026-11-18)
Review in Unreal showed parts that were cards or ran into each other. With `clean_joints = 1` (all 14 medieval
presets; the gothic presets keep 0 and cook as before):
- arch frames (WA / DA / WR) are mitred rings, one piece per segment (`frame_along`); door leaves fill the whole
  opening behind the frame, panes reach half-way under their frame (no light gap along a frame edge)
- gable walls, arch walls, awning valances, tower windows (pane + frame ring + sill) and dormers (one body +
  thin roof + verge boards + sunk window) are closed solids; tower caps stand on a 14 cm eave slab
- plinth: one band covers a convex corner and the next starts behind it, embedded half the wall, cut at both
  sides of every door (TRIMS reads OUT_LAYOUT), always 3 cm prouder than the pilasters, which stand on it
- sills end 12 mm higher and headers 10 mm lower, inside the frame (their faces lay in the wall's faces)
- LAYOUT: a window a canopy would cut (canopy edge inside the opening, or the canopy meeting the wall inside the
  opening's height) becomes a plain bay; `i@under_canopy` bays get no braces
`hython tools/check_faces.py <Assets>` counts faces of different materials lying in one plane (`zfight`) and
faces that are not part of a closed solid (`sheets`).

## Scale of the medieval presets (2026-11-17)
The plan labels of the concept sheets ("8.8 x 7.6 m") span roof overhangs, awnings, wings and the yard, not the
walls; the height labels span ground to chimney top. The eave a front view shows is the lower edge of the
roof, not the wall top: the wall top is higher by overhang x tan(pitch) + the slab, and `rescale_presets.py`
derives wall top and pitch from eave edge + ridge. The sheets are not consistent between their views, so the
front view at the scale of its own height label is the reference. `tools/scale_audit.py` holds the measured
pixel positions and draws concept vs. model at the same scale; `tools/rescale_presets.py` holds the resulting
targets (wall size, storey heights, ridge, chimney top, timber width, openings) and derives bay width, window
fractions, roof pitch and chimney height from them. Change a target there, run it, rebuild the hips. Storeys
stay >= 2.4 m and doors >= 2.0 m even where a sheet draws them smaller.

## Interior shell (`interior`, folder Interior)
The facade modules already are real walls (`wall_t` thick, openings through). With `interior = 1` the closed core
volumes are replaced by: a floor slab per storey (top face at the storey base, half-way into the walls), a ceiling
under the eave (top face = roof of a flat roof), straight stair flights between the storeys of the main body
(two lanes along the back or front wall, switchback; riser <= `stair_riser`, tread <= `stair_tread`) and the
stair holes cut into the slab above each flight. Wings get floor slabs + ceiling (no stairs). Shell only: no
furniture, exterior doors stay closed. All 17 presets have `interior = 1` (gothic: stone floors).
`renders/<asset>/cutaway.png` shows it (front half clipped away in the capture only).

## Roof clip (folder Roof)
Wall-mounted parts reach the wall top, while a pitched roof slopes down past the wall line, so the outer part of
top plates, posts, gable trusses, cornices, pilasters and shop signs used to stick out of the roof near the eave
and the verge. OUTPUT / `roof_clip` pulls every point that is above the upper face of a roof slab by less than
`roof_clip` (0.6 m) and horizontally within `roof_clip_edge` (1 m) of a low edge of that face to `roof_clip_gap`
(3 cm; 1 cm still z-fought in the viewport) under the roof. Gable triangles, whose rakes lay exactly in the roof
surface, are lowered the same way. Parts in `roof_clip_skip` (the roof, dormers, chimneys, verge, ridge, towers,
pinnacles, canopies) are never moved. A roof face whose high edge touches no other upper roof face wider than
`roof_clip_shared` (0.3 m; the slab's own thickness faces do not count, and are never clip targets) is a lean-to:
the wall, sills and rails above its high edge stay where they are. Check:
`hython tools/check_roof_poke.py <Assets>` lists what still sits 1 mm .. 0.6 m above a roof (all 17: none).

## Bake (LOW / HIGH / normal map)
`hython tools/bake_asset.py <Assets> <asset> --resolution 4096` -> `TDGAssets/SourceAssets/HBuild/<asset>/`:
`SM_<asset>_LOW.fbx`, `SM_<asset>_HIGH.fbx` (cm, triangulated; UV0 = unique packed UVs for the normal map,
UV1 = metric tile UVs for Substance; one material slot per `mat_id` = `M_<mat_id>`), `T_<asset>_N.png` (tangent
normal, DirectX / green down, MikkT, linear, Copernicus `bakegeometrytextures::2.0`, LOW and HIGH translated apart
per `i@piece`), `T_<asset>_hits.png`, `bake.json`. The bake stops before export when a mesh has a non-finite
position; `python tools/check_fbx.py <fbx> ...` checks the written files (NaN / inf positions, normals, UVs, bad
indices, non-triangles; exit code 1 on a defect) — NaN vertices show up in Unreal as long fans through the
building. Unreal (until 2026-11-24, removed with `/Game/HBuild`; the game mesh import is `run_game_batch.py`, see game_pipeline.md): `TDGAssets/Tools/HBuild/import_render.py` (see its header) imports one asset per editor run and
puts it at its own spot from `TDGAssets/Tools/HBuild/layout.json` (metres; 60 x 50 m grid);
`python TDGAssets/Tools/HBuild/run_batch.py <UnrealEditor.exe> <asset> ...` runs it for several assets in turn.
Materials: one instance per slot of `<dest_root>/_Shared/M_HB_Atlas`; base colour = a patch of the Toony Tiny RTS
building atlas repeated over UV1, chosen per material id in `TDGAssets/Tools/HBuild/atlas.json` (cloth keeps the
preset colour); `"textures": false` in the request gives the preset colours. `dest_root` / `map` in
`RenderTests/HBuild/request.json` choose the content folder and the review map (currently `/Game/HBuildToony`,
`L_HBuildToony_Review`; a running editor that has the destination assets loaded keeps their files locked).

## Commands (run with hython from `Assets/`)
```
hython tools/hb.py generator --hda hda/bldg_building_generator.hda --presets-dir presets
hython tools/hb.py asset --hda hda/bldg_building_generator.hda --preset presets/<asset>.json \
       --hip hip/<asset>.hip --renders renders/<asset> --no-render
hython tools/hb.py validate --hip hip/<asset>.hip --node /obj/<asset>/generator
python tools/rescale_presets.py [--check]            # medieval presets from the scale-audit targets
hython tools/scale_audit.py . AIAssistent/diagnostics        # concept front view vs. model elevation, same scale
hython tools/check_timber.py .                        # overlapping timber, covered openings, eave, verge
hython tools/check_faces.py .                         # coplanar faces of different materials, loose cards
hython tools/topo_report.py . [preset]                # topology counters (listed, not gated) -> docs/topology_qa.json
```
Previews are Houdini GUI viewport flipbooks, not renders: `tools/hgui/capture_batch.py` starts one fresh
Houdini GUI per asset (HOUDINI_PATH hook `tools/hgui/houdini_path/scripts/456.py`, packages skipped), flipbooks
persp/front/side (HIGH) and persp_low through the asset cameras, then exits. `tools/compare_sheet.py` puts the
concept next to the screenshots (`renders/<asset>/compare.png`). From a Houdini Python Shell:
`exec(open(r'E:/Repos/mythic-forge/AIAssistent/tools/hgui/hbgui.py').read()); job('08_round')`.

## Parameters

### Presets

| parm | type | default | meaning |
|---|---|---|---|
| `preset` | string |  | Presets embedded in the HDA (section presets.json) |
| `apply_preset` | button | None |  |

### Output

| parm | type | default | meaning |
|---|---|---|---|
| `preview_quality` | menu | 0 (LOW) | what output 0 / the display shows; output 1 is always LOW, output 2 always HIGH |
| `bevel_w` | float | 0.015 | PolyBevel offset on hardsurface parts (group hs_bevel) |
| `bevel_div` | int | 2 |  |
| `bevel_ignore_flat` | toggle | 1 |  |
| `clean_joints` | toggle | 0 | solid parts and joints that do not run into each other (see Clean joints). Off = the first generator version, unchanged |
| `bevel_parts` | string | frame mullion sill header door bulkhead sign plinth band cornice pilaster coping chimney chimney_cap timber_* verge ridge_beam buttress pinnacle tower_band arch_frame rose_frame rose_spoke rose_hub beam post rail baluster bracket balcony_deck stair dormer_frame dormer_sill | s@part patterns that get bevelled; walls, roof planes, glass and fabric stay flat |

### Footprint

| parm | type | default | meaning |
|---|---|---|---|
| `footprint_mode` | menu | 0 (Rectangle) | Input curve: closed/open polyline on input 1 (e.g. a spline from Unreal) |
| `width` | float | 10.0 | rectangle width, metres |
| `depth` | float | 8.0 | rectangle depth, metres |

### Floors

| parm | type | default | meaning |
|---|---|---|---|
| `ground_h` | float | 3.6 |  |
| `floor_n` | int | 2 |  |
| `floor_h` | float | 3.0 |  |
| `wall_t` | float | 0.3 | core is inset by this |
| `jetty` | float | 0.0 | upper storeys step out by this on every edge (medieval overhang); 0 = flush |
| `ground_mat` | menu | 0 (Wall) | Stone: ground-storey walls use the stone material |

### Facade

| parm | type | default | meaning |
|---|---|---|---|
| `bay_w` | float | 2.2 | target width; bays are fitted per facade |
| `front_edge` | int | 0 | footprint edge index of the front |
| `ground_front` | string | S D S | tokens per bay: W0 W D S WA DA WR; repeated to fill; exact if count matches |
| `ground_side` | string | W0 |  |
| `upper_front` | string | W |  |
| `upper_side` | string | W W0 |  |
| `center_door` | toggle | 1 | if the ground pattern has one D and fewer tokens than bays, put D on the centre bay |
| `bay_w_side` | float | 0.0 | target bay width of the non-front facades; 0 = `bay_w`. Modules are scaled to the fitted bay, so use a value far from `bay_w` only on plain-wall (W0) sides |
| `ground_win_fit` | toggle | 0 | ground-storey W0 / W / WA / WR bays are built at `ground_h` with the upper-floor opening size, instead of being stretched by `ground_h / floor_h` |

### Modules

| parm | type | default | meaning |
|---|---|---|---|
| `win_w` | float | 0.55 |  |
| `win_h` | float | 0.55 |  |
| `sill_h` | float | 0.9 |  |
| `frame_w` | float | 0.08 |  |
| `frame_d` | float | 0.06 |  |
| `sill_out` | float | 0.1 |  |
| `win_header` | toggle | 1 |  |
| `sill_t` | float | 0.08 | sill thickness |
| `win_transom` | toggle | 0 | horizontal glazing bar (2x2 panes): W at mid height, WA at the spring line of the arch |
| `door_w` | float | 1.2 |  |
| `door_h` | float | 2.4 | arched door: floor to apex |
| `shop_pier` | float | 0.2 |  |
| `shop_bulkhead` | float | 0.6 |  |
| `shop_sign_h` | float | 0.7 |  |
| `arch_shape` | menu | 0 (Round) |  |
| `arch_seg` | int | 8 |  |
| `rose_r` | float | 1.2 |  |
| `rose_y` | float | 0.55 |  |
| `rose_spokes` | int | 12 |  |

### Trims

| parm | type | default | meaning |
|---|---|---|---|
| `plinth_h` | float | 0.5 | 0 disables |
| `plinth_out` | float | 0.08 |  |
| `plinth_mat` | menu | 0 (Trim) |  |
| `band_h` | float | 0.22 |  |
| `band_out` | float | 0.08 |  |
| `cornice_h` | float | 0.45 |  |
| `cornice_out` | float | 0.3 |  |
| `pilaster_w` | float | 0.45 | 0 disables; bays start after it |
| `pilaster_out` | float | 0.08 |  |
| `pilaster_mat` | menu | 0 (Trim) | Stone = quoins |
| `quoin_h` | float | 0.0 | with `clean_joints`: pilasters are built as quoin blocks of this height, long and short faces alternating; 0 = one plain pilaster |
| `pilaster_floors` | int | 0 | 0 = every storey; n = only the lowest n storeys (above them a timber corner post of the same width takes the corner) |

### Timber

| parm | type | default | meaning |
|---|---|---|---|
| `timber` | toggle | 0 |  |
| `timber_w` | float | 0.18 |  |
| `timber_d` | float | 0.06 |  |
| `timber_from` | int | 0 | 0 = ground storey, 1 = upper storeys only |
| `timber_brace` | menu | 1 (Diagonal) |  |
| `timber_rail` | toggle | 1 |  |
| `timber_gable` | toggle | 1 |  |
| `timber_collar` | float | 0.5 |  |
| `timber_seg` | float | 0.4 | top plates are split into segments of this length so the roof clip follows valleys and eaves |

### Interior

| parm | type | default | meaning |
|---|---|---|---|
| `interior` | toggle | 0 | hollow storeys: floor slabs, ceiling, stairs (replaces the closed core volumes) |
| `floor_t` | float | 0.15 | keep <= the window lintel (0.15 m) so a slab never shows in an opening |
| `ceiling_t` | float | 0.12 |  |
| `interior_floor_mat` | menu | 0 (Timber) |  |
| `stairs` | toggle | 1 |  |
| `stair_side` | menu | 0 (Back wall) | relative to the front edge |
| `stair_w` | float | 0.9 |  |
| `stair_riser` | float | 0.19 |  |
| `stair_tread` | float | 0.28 |  |
| `stair_u` | float | 0.5 |  |
| `stair_landing` | float | 0.9 |  |
| `stair_hole_margin` | float | 0.02 |  |

### Buttress

| parm | type | default | meaning |
|---|---|---|---|
| `buttress` | toggle | 0 |  |
| `buttress_edges` | menu | 0 (Side walls) |  |
| `buttress_wings` | toggle | 0 |  |
| `buttress_w` | float | 0.6 |  |
| `buttress_d` | float | 0.9 |  |
| `buttress_hr` | float | 0.85 |  |
| `buttress_steps` | int | 2 |  |
| `buttress_taper` | float | 0.4 |  |
| `buttress_mat` | menu | 1 (Stone) |  |
| `pinnacle` | toggle | 0 |  |
| `pinnacle_h` | float | 1.5 |  |

### Roof

| parm | type | default | meaning |
|---|---|---|---|
| `roof_type` | menu | 1 (Gable) | gable/hip use the oriented bounding rectangle of the footprint (edge 0) |
| `roof_axis` | menu | 0 (Auto (longer side)) |  |
| `roof_pitch` | float | 38.0 |  |
| `roof_overhang` | float | 0.4 |  |
| `roof_t` | float | 0.0 | 0 = thin double-sided plane |
| `verge_w` | float | 0.0 | timber boards on the gable rakes; 0 = none |
| `verge_t` | float | 0.06 |  |
| `ridge_w` | float | 0.0 | 0 = none |
| `ridge_boss` | float | 0.0 | octagonal block on each end of the ridge (and of a cross-gable wing's ridge), over the joint of the verge boards; 0 = none |
| `eave_beam` | float | 0.0 | beam under each eave outside the wall, ends projecting under the verges with a corbel; needs `roof_overhang` >= size + `timber_d` + 3 cm; 0 = none |
| `roof_clip` | float | 0.6 | points of wall-mounted parts (timber, cornice, pilaster, sign ...) above a pitched roof by less than this, near its eave / verge, are pulled under the roof; 0 = off |
| `roof_clip_gap` | float | 0.03 | keep it a few cm: closer than that the viewport depth buffer shows the part through the roof |
| `roof_clip_edge` | float | 1.0 | only points horizontally this close to an edge of the roof face are clipped |
| `roof_clip_shared` | float | 0.3 | a roof face whose high edge touches another upper roof face reaching further than this is a ridge (clipped near it); otherwise it is a lean-to and the wall above its high edge stays |
| `roof_clip_skip` | string | slope hip soffit verge ridge_beam chimney chimney_cap dormer_* tower_* pinnacle* canopy awning* core_top parapet coping | parts that belong to the roof or stand on it on purpose |
| `parapet_h` | float | 0.8 |  |
| `chimney` | toggle | 1 |  |
| `chimney_n` | int | 1 | 2 = second one mirrored along the ridge |
| `chimney_u` | float | 0.75 |  |
| `chimney_v` | float | 0.18 |  |
| `chimney_size` | float | 0.8 |  |
| `chimney_h` | float | 0.8 |  |
| `chimney_mat` | menu | 0 (Trim) |  |
| `chimney_cap` | toggle | 0 |  |
| `chimney_cap_h` | float | 0.15 |  |

### Dormers

| parm | type | default | meaning |
|---|---|---|---|
| `dormer_n` | int | 0 |  |
| `dormer_side` | menu | 0 (Front) |  |
| `dormer_w` | float | 1.4 |  |
| `dormer_h` | float | 1.2 |  |
| `dormer_pitch` | float | 45.0 |  |
| `dormer_pos` | float | 0.6 | fraction of the half span, ridge (0) -> eave line (1) |
| `dormer_off` | float | 0.0 |  |
| `dormer_ov` | float | 0.15 |  |

### Wings

| parm | type | default | meaning |
|---|---|---|---|
| `wing_a` | toggle | 0 |  |
| `wing_a_side` | menu | 0 (Front) | main-body edge it stands against (relative to the front edge) |
| `wing_a_w` | float | 4.0 | along that wall |
| `wing_a_d` | float | 3.0 | out of that wall |
| `wing_a_off` | float | 0.0 | shift of the wing centre along the wall |
| `wing_a_floors` | int | 1 | incl. the ground storey |
| `wing_a_ground` | string | W D W | outer face, ground storey; side faces use Ground/Upper Side Pattern |
| `wing_a_upper` | string | W |  |
| `wing_a_roof` | menu | 0 (Cross gable) |  |
| `wing_a_pitch` | float | 40.0 |  |
| `wing_a_back` | float | 1.5 | cross gable: how far the wing roof runs into the main roof |
| `wing_b` | toggle | 0 |  |
| `wing_b_side` | menu | 0 (Front) | main-body edge it stands against (relative to the front edge) |
| `wing_b_w` | float | 4.0 | along that wall |
| `wing_b_d` | float | 3.0 | out of that wall |
| `wing_b_off` | float | 0.0 | shift of the wing centre along the wall |
| `wing_b_floors` | int | 1 | incl. the ground storey |
| `wing_b_ground` | string | W D W | outer face, ground storey; side faces use Ground/Upper Side Pattern |
| `wing_b_upper` | string | W |  |
| `wing_b_roof` | menu | 0 (Cross gable) |  |
| `wing_b_pitch` | float | 40.0 |  |
| `wing_b_back` | float | 1.5 | cross gable: how far the wing roof runs into the main roof |
| `wing_clear` | float | 0.12 | a main-body window/door closer than this to a wing (or behind it) becomes a plain wall bay |

### Canopies

| parm | type | default | meaning |
|---|---|---|---|
| `canopy_t` | float | 0.08 |  |
| `stripe_w` | float | 0.5 | a stripe wider than the awning = plain fabric |
| `valance_h` | float | 0.25 |  |
| `post_w` | float | 0.18 |  |
| `post_gap` | float | 2.5 |  |
| `canopy_clear_parts` | string | header | facade parts (s@part patterns) a canopy cuts through are removed; empty = keep all |
| `canopy_clear_dist` | float | 0.1 |  |
| `canopy_a` | toggle | 0 |  |
| `canopy_a_side` | menu | 0 (Front) |  |
| `canopy_a_kind` | menu | 0 (Roof slab) |  |
| `canopy_a_w` | float | 3.0 |  |
| `canopy_a_off` | float | 0.0 |  |
| `canopy_a_d` | float | 1.5 |  |
| `canopy_a_h` | float | 3.0 |  |
| `canopy_a_drop` | float | 0.6 |  |
| `canopy_a_posts` | toggle | 0 |  |
| `canopy_b` | toggle | 0 |  |
| `canopy_b_side` | menu | 0 (Front) |  |
| `canopy_b_kind` | menu | 0 (Roof slab) |  |
| `canopy_b_w` | float | 3.0 |  |
| `canopy_b_off` | float | 0.0 |  |
| `canopy_b_d` | float | 1.5 |  |
| `canopy_b_h` | float | 3.0 |  |
| `canopy_b_drop` | float | 0.6 |  |
| `canopy_b_posts` | toggle | 0 |  |
| `canopy_c` | toggle | 0 |  |
| `canopy_c_side` | menu | 0 (Front) |  |
| `canopy_c_kind` | menu | 0 (Roof slab) |  |
| `canopy_c_w` | float | 3.0 |  |
| `canopy_c_off` | float | 0.0 |  |
| `canopy_c_d` | float | 1.5 |  |
| `canopy_c_h` | float | 3.0 |  |
| `canopy_c_drop` | float | 0.6 |  |
| `canopy_c_posts` | toggle | 0 |  |

### Balcony

| parm | type | default | meaning |
|---|---|---|---|
| `balcony` | toggle | 0 |  |
| `balcony_side` | menu | 0 (Front) |  |
| `balcony_floor` | int | 1 |  |
| `balcony_w` | float | 3.0 |  |
| `balcony_off` | float | 0.0 |  |
| `balcony_d` | float | 0.9 |  |
| `balcony_t` | float | 0.15 |  |
| `balcony_rail_h` | float | 1.0 |  |
| `balcony_rail_w` | float | 0.08 |  |
| `balcony_gap` | float | 0.18 |  |

### Towers

| parm | type | default | meaning |
|---|---|---|---|
| `tower_a` | toggle | 0 |  |
| `tower_a_mode` | menu | 0 (Single (u, v)) |  |
| `tower_a_u` | float | 0.0 | along the front edge, fraction of its length from the middle |
| `tower_a_v` | float | 0.0 | metres out of the front wall (corner mode: out along the corner diagonal) |
| `tower_a_shape` | menu | 0 (Square) |  |
| `tower_a_sides` | int | 8 |  |
| `tower_a_w` | float | 3.0 |  |
| `tower_a_h` | float | 12.0 |  |
| `tower_a_levels` | int | 3 |  |
| `tower_a_win_w` | float | 0.3 | of the face |
| `tower_a_win_h` | float | 0.5 | of a level |
| `tower_a_cap` | menu | 1 (Pyramid / spire) |  |
| `tower_a_cap_h` | float | 4.0 |  |
| `tower_a_cap_over` | float | 0.3 |  |
| `tower_a_pinnacles` | toggle | 0 |  |
| `tower_a_mat` | menu | 1 (Stone) |  |
| `tower_b` | toggle | 0 |  |
| `tower_b_mode` | menu | 0 (Single (u, v)) |  |
| `tower_b_u` | float | 0.0 | along the front edge, fraction of its length from the middle |
| `tower_b_v` | float | 0.0 | metres out of the front wall (corner mode: out along the corner diagonal) |
| `tower_b_shape` | menu | 0 (Square) |  |
| `tower_b_sides` | int | 8 |  |
| `tower_b_w` | float | 3.0 |  |
| `tower_b_h` | float | 12.0 |  |
| `tower_b_levels` | int | 3 |  |
| `tower_b_win_w` | float | 0.3 | of the face |
| `tower_b_win_h` | float | 0.5 | of a level |
| `tower_b_cap` | menu | 1 (Pyramid / spire) |  |
| `tower_b_cap_h` | float | 4.0 |  |
| `tower_b_cap_over` | float | 0.3 |  |
| `tower_b_pinnacles` | toggle | 0 |  |
| `tower_b_mat` | menu | 1 (Stone) |  |

### Look

| parm | type | default | meaning |
|---|---|---|---|
| `col_wall` | color | (0.78, 0.68, 0.55) |  |
| `col_trim` | color | (0.88, 0.85, 0.78) |  |
| `col_frame` | color | (0.3, 0.22, 0.16) |  |
| `col_glass` | color | (0.35, 0.5, 0.6) |  |
| `col_door` | color | (0.45, 0.18, 0.12) |  |
| `col_roof` | color | (0.45, 0.2, 0.16) |  |
| `col_stone` | color | (0.55, 0.52, 0.47) |  |
| `col_timber` | color | (0.25, 0.15, 0.08) |  |
| `col_fabric` | color | (0.75, 0.25, 0.18) |  |
| `col_fabric2` | color | (0.85, 0.8, 0.68) |  |
| `col_metal` | color | (0.2, 0.2, 0.22) |  |
| `uv_tile` | float | 2.0 | world-space box UVs: metres per 0-1 UV |
| `uv_mode` | menu | 0 (World box) | Surface: U along the face (horizontal), V up the face, measured on the face; on timber / frames U follows the member. Needed for directional textures (roof tiles, wood grain) |

### Unreal

| parm | type | default | meaning |
|---|---|---|---|
| `ue_wall` | string | /Game/Env/Materials/MI_Wall.MI_Wall | written to prim attribute unreal_material |
| `ue_trim` | string | /Game/Env/Materials/MI_Trim.MI_Trim | written to prim attribute unreal_material |
| `ue_frame` | string | /Game/Env/Materials/MI_Frame.MI_Frame | written to prim attribute unreal_material |
| `ue_glass` | string | /Game/Env/Materials/MI_Glass.MI_Glass | written to prim attribute unreal_material |
| `ue_door` | string | /Game/Env/Materials/MI_Door.MI_Door | written to prim attribute unreal_material |
| `ue_roof` | string | /Game/Env/Materials/MI_Roof.MI_Roof | written to prim attribute unreal_material |
| `ue_stone` | string | /Game/Env/Materials/MI_Stone.MI_Stone | written to prim attribute unreal_material |
| `ue_timber` | string | /Game/Env/Materials/MI_Timber.MI_Timber | written to prim attribute unreal_material |
| `ue_fabric` | string | /Game/Env/Materials/MI_Fabric.MI_Fabric | written to prim attribute unreal_material |
| `ue_fabric2` | string | /Game/Env/Materials/MI_Fabric2.MI_Fabric2 | written to prim attribute unreal_material |
| `ue_metal` | string | /Game/Env/Materials/MI_Metal.MI_Metal | written to prim attribute unreal_material |
