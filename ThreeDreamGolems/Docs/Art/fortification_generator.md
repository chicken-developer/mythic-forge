# Fortification generator (walls, towers, gates, watchtower)

Made on 2026-11-29 / 30 from two concept sheets of the owner (`TDGAssets/Refs/fortification_refs/`:
`ConceptArt_01_MainGate_OuterWall.webp` = sheet 01 "Main Gate & Outer Wall, modular asset list",
`ConceptArt_11_Watchtower.webp` = sheet 11) and the numbered city map. It is the wall round the city of the
Kingdom map. It follows the pattern of the building master hip: ONE Houdini scene, a piece = a preset file chosen
in a tab of the generator. Since 2026-12-15 the generator is the HDA `kt::fort_piece::1.0` (archetype L2 of the
standard, `TDGAssets/Houdini/fortification/otls/kt_fort_piece.hda/`, step 2 of `todo.md`), its network unchanged.

## Decisions of the owner (Q&A, 2026-11-29)

| Question | Answer |
|---|---|
| Where | a hip of its own, `fortification_master.hip` (the buildings are in `TDGAssets/Houdini/medieval_building/`, not touched) |
| What it makes | modules that export one by one AND a mode that lays them along a curve (the ring of the map) |
| Scope | wall modules (5), tower modules (3), gate modules (2), watchtower (sheet 11) |
| Stones | flat walls + tiling texture, like the buildings: geometry is the silhouette only |
| Scale of the presets | the Kingdom blockout (wall 9 m high and 4 m thick, round towers 16 m, gate passage 10 m) |
| Wall walk | walkable: inner rail, sloped connector, a corridor through a tower where a wall meets it |
| Extras | portcullis and timber posts of the gate, door of the watchtower. NOT built: banners, flag, bell, braziers, plants, rocks |

## Files

| What | Where |
|---|---|
| the hip | `TDGAssets/Houdini/fortification/fortification_master.hip` |
| the HDA | `TDGAssets/Houdini/fortification/otls/kt_fort_piece.hda/` (expanded, `hotl -t`: the source; change it in Houdini, Type Properties, Save Node Type), changelog `changelog/kt_fort_piece.md` |
| the pieces (12 presets) | `TDGAssets/Houdini/fortification/data/presets/<piece>.json`, the standard's preset (3.5): `piece_id`, `archetype` (`kt::fort_piece::1.0`, the HDA of step 2 of `todo.md`), `seed`, `label`, `concept`, `ref_kind`, `notes`, `params` (only the values that differ from the defaults) |
| shared numbers | `TDGAssets/Houdini/_shared/standards/standards.json` (section `fortification`: bevel, dirt height, Unreal paths) and `palettes.json` (palette `fortification`), shared with the buildings. The hip does not read them yet: its tab Look still holds the same values (step 2 of `todo.md`) |
| viewport captures | the captures of 2026-11-30 (`Assets/Houdini/renders/fortification/<piece>/`) are in git history only (removed with the move into `TDGAssets`) |
| game FBX (git-ignored, regenerated) | `TDGAssets/UnrealEngine_Render/SourceAssets/Fortification/<piece>/SM_<piece>.fbx` + `game.json` |
| tools | none for Houdini since 2026-12-14: the hip is edited, checked (`OUT_QA`) and exported in the Houdini GUI; the Python tools of 2026-11-29 / 30 (`fort_hip.py`, `hbuild/fort.py`, captures) are in git history |
| materials (Substance Designer) | `TDGAssets/SubstanceDesigner/castle_{stone,paving,trim}.sbs` / `.sbsar` -> textures `TDGAssets/UnrealEngine_Render/SourceAssets/Fortification/Materials/castle_*/` |
| Unreal review | imported by hand since 2026-12-14 (the import tool `run_fort_batch.py` / `import_game.py` and its `fort_layout.json`, `fort_materials.json` are in git history) -> `/Game/Fortification`, map `/Game/Fortification/Maps/L_Fortification_Review`, captures `TDGAssets/UnrealEngine_Render/RenderTests/Fortification/<piece>/` |
| QA numbers | the node `OUT_QA` in the hip (the report file of 2026-11-30 is in git history) |
| picture of the network | `fortification_generator_network.png` next to this file (screenshot of the real network editor) |

Inside the hip:

| Node | What |
|---|---|
| `/obj/fortification/generator` | a `kt::fort_piece::1.0` node (the HDA, found in `$HIP/otls`); its parameters are the interface (9 tabs, 122 parameters: those of the old subnet and Data Root). The tab Look's defaults are expressions on `_shared/standards` (`uv`, `kit.soft_angle_deg`, `fortification`, the palette `fortification`) |
| `/obj/fortification/OUT`, `game_*`, `OUT_GAME_FBX` | display; the export chain (triangles, masks, material slots) |
| (`/obj/fortification_ring`) | the curves the ring layout was taken from on 2026-12-15; deleted on 2026-12-16 at the owner's word (git history keeps the hip) |
| `/obj/fortification_game_fbx`, `/out/export_fortification_game` | what the FBX ROP reads (cm) and the ROP |
| `/mat/M_<mat_id>` | one flat material per material id: stone, trim, paving, timber, metal, roof, door, dark |
| the HDA's PythonModule | the Python behind the tab (Type Properties > Scripts): `fort_names(node)`, `fort_menu(node)`, `fort_apply(node, name)`, `fort_save(node)`, `fort_export(node, names)`, `fort_export_all(node)`, `data_root`, `std`, `look`. The hip's session module only points there |

No script builds the hip. It was created once through HOM (a scratch script, not kept); from now on the network
is edited in Houdini, or through HOM on the nodes and then saved. The tools never save it.

## Using it in Houdini

Open the hip, select `/obj/fortification/generator`. Tab **Fortification**: `Piece` lists the preset files;
choosing one sets every parameter to its default and then to the values of the file. `Reload From Preset File`,
`Save Values To Preset File` (keeps label, concept, ref_kind and notes, writes Seed and the values that differ from
the defaults), `Export Game FBX (this piece / all pieces)`. A value typed on the node and not saved to the file is lost at
the next choice, as on the buildings. A new piece = a new JSON file with `{"piece_id": ..., "archetype": "kt::fort_piece::1.0", "seed": 0, "label": ...,
"params": {"kind": ...}}`; a file of the older form (`parms`) is still read.

## The pieces

Sizes and triangles of the build of 2026-11-30 (bevel on, as exported):

| Preset | Sheet | Kind | Size m (x, y, z) | Triangles |
|---|---|---|---|---|
| `fort_wall_straight` | Tường thẳng | Wall | 24.0 x 10.9 x 4.55 | 796 |
| `fort_wall_corner` | Tường góc | Wall, corner 90 | 16.3 x 10.9 x 16.3 | 1116 |
| `fort_wall_crenel` | Tường răng cưa | Wall, 12 m, large merlons | 12.0 x 11.2 x 4.55 | 412 |
| `fort_wall_ramp` | Tường dốc / kết nối | Wall, walk drops 4.5 m over 20 m | 20.0 x 10.9 x 4.55 | 732 |
| `fort_wall_tower_high` | Tháp tường cao | Tower 7.5 m, platform 19 m | 8.5 x 20.9 x 8.5 | 1840 |
| `fort_tower_high` | Tháp cao | Tower 7 m, platform 17 m | 8.0 x 18.9 x 8.0 | 1616 |
| `fort_tower_low` | Tháp thấp | Tower 7 m, platform 11.5 m | 8.0 x 13.4 x 8.0 | 1344 |
| `fort_tower_round` | Tháp tròn | Tower round 16 m, 24 sides | 17.0 x 16.9 x 17.0 | 3420 |
| `fort_gate_main` | Cổng chính | Gate: gatehouse, 2 flank towers, portcullis, posts | 27.2 x 17.0 x 8.6 | 6506 |
| `fort_gate_side` | Cổng phụ | Gate without towers and portcullis | 11.6 x 13.5 x 6.8 | 2526 |
| `fort_watchtower` | sheet 11 | Watchtower | 8.8 x 18.1 x 8.8 | 4176 |
| `fort_ring_kingdom` | the map | Ring: 12 round towers, 3 main gates, 1 side gate, 21 wall vertices | 491 x 25.5 x 433.5 | 94588 |

## Conventions

- Metres, Y up. A single piece stands on the origin; its front (the outside of the fortification) is +Z.
- A **path** (centre line of a wall, edge a parapet stands on) is walked with the OUTSIDE on its right.
- A **mass** (tower, gatehouse, flank tower, watchtower) has local X along the wall and local Z to the outside;
  `yaw` turns it about Y.
- Every part is a closed solid. Parts are sunk into each other with a real overlap (no face lies in a face of
  another part) and are NOT welded into one shell: there is no weld chain and no tolerance to tune.
- Wrangles hold rules only: where things stand, attributes, which faces. Geometry is made by SOPs: Sweep,
  PolyExtrude, Boolean, Copy to Points, PolyBevel, Divide, Fuse, Normal.

## Network

Since step 3 (2026-12-15) the archetype `kt::fort_piece` only puts eight L1 components together, one row per sticky;
the modules below live inside them, nodes unchanged (`otls/kt_fort_<name>.hda/`, 1.0):

| Component | Modules | Inputs -> outputs |
|---|---|---|
| (archetype) | RING, the Merge of ASSEMBLE, PUBLISH (`OUT`, `output_main`), `OUT_QA` | the curves of the hip (until step 4) |
| `kt::fort_plan` | PLAN, PATHS, GATE_PLAN | OUT_RING, OUT_RING_TOWERS, OUT_RING_GATES -> OUT_PLAN, OUT_PLAN_SLITS, OUT_PATHS, OUT_GATE_PLAN, OUT_GATE_PLAN_BLOCKS |
| `kt::fort_wall` | WALL, WALL_EDGES | OUT_PATHS -> OUT_WALL, OUT_WALL_EDGES |
| `kt::fort_mass` | CUTTERS, MASS | OUT_PLAN, OUT_PLAN_SLITS, OUT_PATHS, OUT_GATE_PLAN -> OUT_MASS, OUT_MASS_TOPS |
| `kt::fort_parapet` | PARAPET | OUT_WALL_EDGES, OUT_MASS_TOPS -> OUT_PARAPET |
| `kt::fort_top` | TOP_PLAN, BELFRY | OUT_MASS_TOPS -> OUT_BELFRY, OUT_TOP_PLAN_BLOCKS |
| `kt::fort_gate` | GATE | OUT_GATE_PLAN -> OUT_GATE |
| `kt::fort_blocks` | BLOCKS | OUT_GATE_PLAN_BLOCKS, OUT_TOP_PLAN_BLOCKS -> OUT_BLOCKS |
| `kt::fort_finish` | ASSEMBLE (after the Merge), BEVEL, FINISH, QA | the merged parts -> OUT_PUBLISH (output 0), OUT_QA |

A component's parameters carry the names of the archetype's and are linked to them with `ch("../name")`, so the
expressions inside did not change. Two parameters of the tab Look are read by no node: `dirt_h`, `seed`.

The network before step 3: six rows, 18 modules (one network box each, ending in a null `OUT_<MODULE>`), 133 nodes. A module reads another
one only at an `OUT_` null. The sticky note `readme` in the network says how to read it; one note names each row.
Checked with the project's lint (`hb.py validate`): 0 errors, 0 "reads from inside a module", 0 module without an
OUT null, no node message on any of the 12 pieces. Boxes checked after a reload of the hip: none overlaps. No
semicolon in a box comment (the rule of the building hip).

| Row | Module | What it does |
|---|---|---|
| 1 PLAN | RING | reads the three curves of the tab Ring. `ring_orient`: the wall line as one flat polyline walked with the outside on the right, `cum` = length walked, `gy` = ground height |
| | PLAN | `plan_points`: one point per mass with all its sizes as attributes (group `masses`), one point per arrow slit (group `cuts`). The parameter `kind` decides what stands where |
| | PATHS | `plan_paths`: the centre lines of the walls. `h` = height of the wall walk, `ground`, `end` = free end. Ring: the wall line with the stretch inside every tower and gate left out |
| | GATE_PLAN | `gate_plan`: for every mass with an arched opening, the cutter outline, the curves of the stone ring, the lines of the portcullis, the outline of the door leaf, the points of the timber posts |
| 2 WALL | WALL | `wall_profile` (ONE closed outline: plinth, wall, band, wall walk) -> Sweep along the paths, mitred at corners -> `wall_parts` (part of a face = the outline edge it came from) -> `wall_heights` (foot to the ground, top to `h`: this is how a ramp and uneven ground work) |
| | WALL_EDGES | the lines the parapets of a wall stand on: outer edge of the band (battlements), inner edge of the walk (rail) |
| | CUTTERS | closed solids that are cut out of the masses: a box per slit and per corridor (`cut_doors`: where a wall ends at a tower), the arch outline extruded through the gatehouse |
| 3 MASS | MASS | a For-Each loop over the mass points. Each pass: footprint (Grid or Circle) -> five PolyExtrudes (foundation + plinth, sloped plinth top, shaft with batter as inset, flare out to the band, band) -> placed -> Boolean minus the cutters of this mass -> Fuse. Node parameters read the mass point: `point("../mass_pt", 0, "w", 0)`. The platform face also leaves as the top outline (`OUT_MASS_TOPS`) |
| | PARAPET | wall edges + top outlines -> `par_spans` (where merlons stand) -> Sweep of the parapet section -> PolyExtrude of the merlon top faces -> `par_heights` |
| | TOP_PLAN | from the top outlines: points of the corbels, the belfry posts and the finial, the line of the beams, the eave outline of the roof |
| 4 DRESSING | GATE | Sweep of a rectangle along the arch curves (stone ring), Sweep of a square bar along the portcullis lines, PolyExtrude of the door leaf |
| | BELFRY | Sweep of the beam along its line, PolyExtrude of the roof outline (eave thickness, then inset to the apex) |
| | BLOCKS | Copy to Points of one unit box onto every block point (scale and orient of the point): timber posts, iron straps, corbels, belfry posts, finial |
| 5 FINISH | ASSEMBLE | merge of the six solid modules |
| | BEVEL | edges sharper than `bevel_angle` -> PolyBevel, one chamfer; `bevel` off = straight through |
| | FINISH | weld of points 1 mm apart inside one solid, concave faces cut convex (Divide), piece ids, `fin_look` (mat_id and colour from part), `fin_uv`, normals |
| 6 DELIVER | PUBLISH, QA | output 0; `qa_counts` writes the counters as detail attributes |

Each solid module ends in a small wrangle `<module>_keep`: only the attributes the next module reads leave it
(`part`, and `mr` / `mc` = radius and centre of a round mass), and they exist even on empty geometry. Without it
every Merge shows an attribute-mismatch warning, most of all on the pieces where a branch is empty.

### Rules worth knowing

- **Merlons** (`par_spans`). Between two corners (a turn sharper than `corner_min`, 30 degrees) or free ends, a
  whole number of gaps and merlons is fitted by stretching both a little; a block stands on every corner and every
  free end. A line with no sharp corner (a round tower: 24 turns of 15 degrees) gets an even rhythm all the way
  round. A merlon end closer than 15 cm to a vertex of the line moves onto it (no sliver at the mitre).
- **Heights.** Everything is swept flat at y = 0 and lifted afterwards from attributes of the path (`h`, `ground`),
  so the same network makes a level wall, a ramp and a wall on uneven ground. A ramp never goes below plinth +
  band + 0.3 m: it connects two wall heights, it does not reach the ground.
- **Corridor.** Where a wall ends at a tower (ring, or `stub_len` > 0), a box cutter runs from that end to the
  middle of the tower at the height of the wall walk, 3 cm above it; two walls give two legs that meet in the
  middle. A tower too low for it (platform < walk + `walk_door_h` + 0.6 m) gets none.
- **Arch.** `arch_pts` (in `gate_plan`): two jambs and a half circle of `arch_seg` segments; lower than half its
  width it becomes a flat arc. The cutter starts 0.5 m in front of the plinth and ends 0.5 m behind it; through
  passages also go 0.5 m below the mass, so the road shows.
- **Orientation of solids.** The Sweep puts +x of the section on the LEFT of the path, and a section listed
  clockwise gives faces that look outwards. A Houdini polygon looks to the side from which its points run
  clockwise. `qa_inverted` counts solids that look inwards (it found the arch cutters and the stone ring).

## Parameters (tabs)

Every parameter has a help text in the hip. Summary:

| Tab | Parameters |
|---|---|
| Piece | `kind` (Wall, Tower, Gate, Watchtower, Ring), `stub_len` (piece of wall on both sides of a tower / gate), `found_d` (depth below ground) |
| Wall | `wall_len`, `wall_h`, `wall_t`, `wall_drop` (ramp), `corner`, `corner_angle`, `corner_len`, `plinth_h/out/ch`, `band_h/out`, `flare_h`, `rail`, `rail_h` |
| Parapet | `par_h`, `par_t`, `par_lip`, `par_sink`, `merlons`, `merlon_w`, `merlon_h`, `crenel_w`, `corner_min` (shared by walls and masses) |
| Tower | `tower_shape` (square / round), `tower_w`, `tower_d`, `tower_sides`, `tower_h`, `tower_batter`, `tower_top_out`, `tower_plinth_h/out`, slits (`slit_n`, `slit_rows`, `slit_w/h/d`), corridor (`walk_door`, `walk_door_w/h`) |
| Gate | passage `gate_w`, `gate_h`, `arch_seg`; gatehouse `gate_jamb`, `gate_block_d`, `gate_block_h`; flank towers `gate_tower`, `gate_tower_w/d/h/fwd`; stone ring `ring_w/d/in`; `portcullis`, `port_open`, `port_z`, `bar_w`, `bar_gap`; `gate_frame`, `frame_w/d`, `strap_n` |
| Watchtower | `watch_w`, `watch_h`, `watch_batter`, `watch_top_out`, `watch_plinth_h/out`, door `watch_door_w/h/d`, `corbel`, `corbel_w/h/gap`, `belfry`, `bel_inset`, `bel_post_w/h`, `bel_mid`, `bel_beam`, `bel_roof_h/over`, `bel_eave` |
| Ring | `ring_layout` (a file of `data/layout`, since 1.1), `ring_gate_kinds` ("main" or "side" per gate point; default: the kinds of the layout's gates), `ring_embed`, `side_gate_w/h` |
| Look | `bevel`, `bevel_w`, `bevel_angle`, `uv_tile`, `uv_tile_wood`, `dirt_h`, `seed`, colours `col_stone/trim/paving/timber/metal/roof/door/dark` (linear albedo: the game material multiplies its tint map by them) |

## Kits (step 5, kt::fort_piece 1.2)

Five kit modules, `TDGAssets/Houdini/fortification/data/kit/kit_manifest.json` (status `blockout`): `fort_corbel`,
`fort_finial`, `fort_strap` (the iron straps of a gate), `fort_door_leaf` (round top, two battens), `fort_slit_frame`
(a stone frame on the outside face round every arrow slit). Every kit fits a box: pivot = its centre, x = width,
y = height, z = length, +z outwards; it is stretched to its socket's box.

| What | Where |
|---|---|
| blockouts | `kit/source/fort_kit/fort_kit_blockout.hip` (native SOPs, sizes = expressions on the manifest and on `_shared/standards`; its ROPs write `kit/source/<kit_id>/blockout_01.fbx`, `kit/export/<kit_id>/SM_KT_Fort_<Name>_01.fbx` (the blockout until the Maya step), `preview_01.bgeo.sc`, `proxy_01.bgeo.sc`) |
| sockets | `kt::fort_sockets`: corbel, finial, gate_strap from the block points of PLAN / TOP (same box as the old block); the door from the gate's `door` faces (their box: x along, y up, +z outwards); a slit frame over every slit, on the outside face a ray just over the slit meets (tilted with the batter; `standards.fortification.slit_frame_border_m` 0.12, `slit_frame_proud_m` 0.06). Its output 1 is the gate and the blocks without the parts the kits stand for |
| placing | `kt::fort_kit_place`: Export Mode 0 = each kit's preview stretched to its socket (into ASSEMBLE, so FINISH bevels and maps it like any part; the slit frame is `trim`); Export Mode 1 = no kit in output 0, one point per kit in output 1 (`s@unreal_instance` from `unreal_path`, `p@orient`, `v@scale` = socket box / kit box) for Houdini Engine |
| before / after | `TDGAssets/UnrealEngine_Render/RenderTests/Fortification/houdini_kit/` (`<piece>_before.png`, `_after.png`, `_after_close.png`, `_after_viewport.jpg`) |

Triangles with the kits (Export Mode 0, 2026-12-15; the four wall pieces have no kit and did not change):

| Preset | Before | With kits | Kits |
|---|---|---|---|
| `fort_gate_main` | 6506 | 6890 | 6 straps, 4 slit frames |
| `fort_gate_side` | 2526 | 2526 | 6 straps (the same boxes) |
| `fort_tower_high` / `_low` / `_round` | 1616 / 1344 / 3420 | 2384 / 1728 / 4956 | 8 / 4 / 16 slit frames |
| `fort_wall_tower_high` | 1840 | 2992 | 12 slit frames |
| `fort_watchtower` | 4176 | 6178 | 32 corbels, finial, door leaf, 4 slit frames |
| `fort_ring_kingdom` | 94588 | 106108 | 24 straps, 120 slit frames |

Every `qa_*` = 0, every bounding box unchanged. The HDAs must all be listed in the hip's libraries
(`.OPlibraries`, they are since 2026-12-15): hython and Houdini Engine do not scan `$HIP/otls` the way the GUI does.

## Houdini Engine (step 6)

- `fortification_master.hip` holds one object per preset, `/obj/<piece_id>/piece` (a `kt::fort_piece::1.2` node set to
  its preset), in a row from x = 40 m, the ring at z = 500 m, like `medieval_building_master.hip`.
- Export Mode 1: output 0 is the body, every face with `s@unreal_material` = `standards.fortification.unreal.material`
  (`/Game/Fortification/Materials/MI_Fort_<mat_id>`); output 1 one point per kit (`unreal_instance`
  `/Game/Fortification/Kit/SM_KT_Fort_<Name>_01`, orient, scale).
- For Unreal the 12 HDAs are collapsed into one library: `hotl -l` each `otls/kt_fort_*.hda` folder, `hotl -M` them into
  `TDGAssets/UnrealEngine_Render/SourceAssets/Fortification/hda/kt_fort_piece.hda` (git-ignored, made again from the folders).
  In Unreal set Data Root to `<repo>/TDGAssets/Houdini/fortification/data` (the asset is loaded from elsewhere).
- Numbers to meet in Unreal (Houdini, Export Mode 1): body triangles gate_main 6242, gate_side 2262, ring 93532,
  tower_high / low / round 1616 / 1344 / 3420, the four walls as in Export Mode 0, wall_tower_high 1840, watchtower
  2600; kit instances as in the section Kits.
- Unreal (2026-12-15, done in the editor through its Python console): `/Game/Fortification/Materials/MI_Fort_<mat_id>`
  (8, copies of the review pieces' instances), `/Game/Fortification/Kit/SM_KT_Fort_<Name>_01` (the 5 blockout FBX,
  sizes checked in cm), `/Game/Fortification/HDA/kt_fort_piece` (the archetype alone: a library with all 12 types makes
  Houdini Engine ask which one to make), the baked bodies in `/Game/Fortification/Baked/<piece>/`, one Blueprint per
  piece `/Game/Fortification/Pieces/BP_KT_<piece>` (the body a StaticMeshComponent, each kit an
  InstancedStaticMeshComponent: Houdini Engine's Blueprint bake made one Blueprint per output, so the Blueprint is built
  from the actor bake), placed in a row in `/Game/Fortification/Maps/L_Fortification_Pieces` (the ring at y = 600 m).
  All 12 match Houdini: body triangles, instances per kit mesh, materials. Captures:
  `TDGAssets/UnrealEngine_Render/RenderTests/Fortification/unreal_hda/` (far, mid, near) and its `bake_report.json`.
- To cook again in Unreal: start the editor with `HOUDINI_OTLSCAN_PATH=<repo>/TDGAssets/Houdini/fortification/otls;&`
  (the components), set Data Root on the asset, Export Mode 1. The old FBX meshes `/Game/Fortification/<piece>/SM_<piece>`
  were deleted on 2026-12-16 at the owner's word, with the 12 actors that showed them in `L_Fortification_Review`; their
  material instances `MI_<piece>_*` and the rest of that map stay.

## The ring

Since step 4 (kt::fort_piece 1.1) the ring is a layout file, the standard's L4:
`TDGAssets/Houdini/fortification/data/layout/fort_ring.json` (`wall`: closed, 21 points; `towers`: 12 points; `gates`: 4
points with their kind, west postern = side). The preset `fort_ring_kingdom` names it in `ring_layout`; the component
`kt::fort_ring` reads it (three Python SOPs, outputs wall / towers / gates) where the archetype had three Object Merges.
The file was written point for point from the hip's curves below (same float32 values, the ring cooks the same 94588
triangles). To change the ring, edit the file (or draw new curves and write their points into it).

Before step 4, `/obj/fortification_ring` held three Add SOPs (every point a row of numbers; a hand-drawn Curve SOP can be wired
into an `OUT_` null instead): `wall` 21 vertices, closed; `towers` 12 points; `gates` 4 points. They were taken
from `TDGAssets/UnrealEngine_Render/SourceAssets/Kingdom/kingdom_layout.json` (the `KD_Wall_*`, `KD_Tower_*`, `KD_Gate_*_Lintel`
props of the blockout): vertex = start of a wall span, y = the ground height the blockout wall stood on (mean of
the two pieces that meet there); tower y = prop z - 5; gate y = lintel z - 9.5.
Frame: Houdini X = east, Z = south (-north), Y = up, origin = the central fountain. The Unreal layout has
X = north, Y = east: a point (north, east, up) is (east, up, -north) here.
Gate kinds (in the layout since step 4): `side main main main` (west postern, south, harbor, north).
A closed wall line is walked with the outside on the right whichever way it was drawn; an open one as drawn.
A vertex of the line closer than `wall_t / 2 + band_out + 0.5` m to the end of a wall piece is left out (the
mitred wall would fold over itself there).

## Export

The buttons of the tab "Fortification" in Houdini (Export) write `TDGAssets/UnrealEngine_Render/SourceAssets/Fortification/<piece>/`. One FBX per piece, centimetres,
triangles (Divide, avoid small angles), authored vertex normals, one material slot `M_<mat_id>` per material id.
UV0 in metres: 1 UV = `uv_tile` 2 m (stone, roof), `uv_tile_wood` 1 m along the member (timber, iron, door). A wall
face: U along it, V = height. A flat top (wall walk, platform, top of a merlon): U along its longest edge, so the
paving follows the wall whichever way it runs. The shaft of a round tower: U runs round it.
Material ids (`fin_look`, from the part of a face): `stone` wall, plinth, parapet, passage; `trim` band, arch
ring, corbel; `paving` wall walk and platforms; `timber` posts, beams, finial; `metal` portcullis, straps; `roof`;
`door`; `dark` the inside of a slit.
Vertex colour as on the buildings: R = bevel strips, G = recess (slits, passages), B = ground dirt up to `dirt_h`,
Alpha = random per solid. `game.json` next to the FBX: triangles per material, size, colours, sha256.
Checked on the 12 files of 2026-11-30: no non-finite position / normal / UV, no bad index, no degenerate triangle, all
triangles.

## Materials (Substance Designer, 2026-11-30)

Asked by the owner: "Làm texture stylized trong Substance Designer". Three procedural graphs, built by Designer
from a JSON description by a tool of that day (since removed; the graphs `TDGAssets/SubstanceDesigner/castle_*.sbs` are
the source now, their rendered textures are in `TDGAssets/UnrealEngine_Render/SourceAssets/Fortification/Materials/`), no sculpt behind them:

| Material | Slot | Tile | What |
|---|---|---|---|
| `castle_stone` | stone | 8 m, rendered at 4096 | ashlar: 10 courses of 0.8 m, blocks of about 1.6 m of uneven length; a merlon is about one block |
| `castle_paving` | paving | 4 m, 2048 | flagstones of uneven size, about 0.8 m, lower relief |
| `castle_trim` | trim | 4 m, 2048 | dressed stone: tall blocks about 1 m wide in two courses, finer relief |

The graph (the same for the three, different numbers): the library node Tile Random 2 makes the bevelled block
shapes and a flood-fill map; from it every block gets its own height (`id_level`), lean (`tilt`), and three
colour draws (lighter / darker / warmer); a little crystal noise and clouds on the faces, a Slope Blur for
chipped edges, a soft blur so the planes stay clean. Normal, AO and curvature come from that height; the base
colour is the usual TINT MAP round mid grey (light and dark blocks, warm blocks, a light gradient across each
block, cool shadow in the joints, light edges), so the colour of a piece is its `col_*` parameter. Roughness
0.88, 0.66 on the edges.
The other slots used the materials of the old buildings (`wood`, `roof_shingles`), removed on 2026-12-14 with them:
they are flat colours until the fortification gets its own; `metal` and `dark` are flat colours.
Three things found while building them: the Kuwahara "paint" filter of the other materials leaves black cracks
along the blocks here (no filter is used); an enum of a library graph cannot be set through `SDValueEnum` (see
`game_pipeline.md`); with blocks of 0.5 m (the first try, tile 4 m) a 17 m tower read as brickwork, with 0.8 m it
reads as the chunky stone of the sheet.

## Unreal review (TDKProps, 2026-11-30)

Since 2026-12-16 the meshes this section made are deleted (the pieces are the Blueprints `BP_KT_<piece>`, section
Houdini Engine); it stays as the way a game FBX of the tab Fortification goes into Unreal by hand. By hand since 2026-12-14: export the piece in Houdini, import its FBX into `/Game/Fortification/<piece>/` in Unreal and
give its slots the existing `MI_<piece>_<mat_id>` instances. What the import tool of 2026-11-30 did (removed, in git
history; it read the request keys: `source`, `out`, `materials`, `folder`, `ground_m`, `shots`,
`render`). Result: `/Game/Fortification/<piece>/SM_<piece>` with one instance
`MI_<piece>_<mat_id>` per slot of `/Game/Fortification/_Shared/M_HB_Tile` (the tiling material of the buildings,
a copy of its own), the piece on its spot of `/Game/Fortification/Maps/L_Fortification_Review`, five captures
(`persp_a/b/c`, `close_wall`, `close_roof`) plus the `shots` of the layout in
`TDGAssets/UnrealEngine_Render/RenderTests/Fortification/<piece>/`, and `report.json`.
- `fort_materials.json`: mat_id -> material (see above), mask strengths, dirt colour; `flat_normal`: a slot
  without textures gets a flat normal and no occlusion (on the buildings such a slot still samples the default
  normal and AO: not changed there).
- `fort_layout.json`: the eleven single pieces on a 60 m grid, the ring on its own 640 m slab; `render` = the
  lighting of the map (sun direction / colour / intensity, sky light, height fog, exposure compensation) and the
  colour of the ground slabs. The lights are replaced on every run from these numbers.
- Axes: an imported piece has Unreal X = Houdini X and Unreal Y = Houdini Z (its front looks to +Y;
  `report.json` gives `centre_m`, the centre of the mesh, to check). For the ring that is X = east, Y = south; the
  Kingdom layout uses X = north, Y = east. The sun of the layout lights the +Y and +X faces, so `persp_b` is the
  lit view of the front of a piece and `persp_a` shows its city side against the light.
About 90 s per piece (ring 110 s). The editor is started and closed per piece; do not run it while the owner's
editor has TDKProps open.

## QA

In Houdini: choose the piece, look at the detail attributes of `OUT_QA` (Geometry Spreadsheet) and the node errors.
Blocking counters (all 0 on the 12 pieces, 2026-11-30):
`qa_open`, `qa_nonmanifold` (edges with one / more than two faces), `qa_nonfinite`, `qa_inverted` (solids that look
inwards), `qa_concave`, `qa_zero_uv` (faces over 1 cm2 whose UVs cover no area). Listed: `qa_tris`, `qa_pieces`.
The whole set cooks in about 6 s.
Captures: in the Houdini viewport (the capture tools of 2026-11-30 are in git history).

## Limits (2026-11-30)

- In Unreal the pieces stand in their own review map only. The Kingdom map still shows the blockout boxes: the
  ring was not placed there and not laid over its terrain.
- No UV checker capture and no topology report (`topo_report.py`) was run. `check_fbx.py` lists 56 .. 727 "long
  thin" triangles per piece (5421 on the ring): the chamfer strips.
- The stone courses are measured from y = 0 of the world: they do not start at the wall walk, so a bed joint can
  run through a merlon or just under the band. Two faces that meet at a corner do not continue each other's
  joints. The texture repeats every 8 m along a wall.
- Portcullis and straps are a flat dark colour, slits a flat near-black: no iron texture was made.
- On the round tower one facet keeps a narrow distorted strip of texture between its two slits (seen in
  `RenderTests/Fortification/fort_tower_round/`, not looked into). Before the rule "a face is round when one of its
  points is" every facet with a slit was streaked.
- Last Unreal run (2026-11-30): 12 of 12 pieces pass, the triangle count in Unreal equals the exported one on
  all, 65 captures. The captures were looked at for the main gate, the side gate in the ring, the watchtower, the
  round tower, the corner wall and the ring; the other pieces only by their report.
- Scale follows the Kingdom blockout, as chosen: the proportions are heavier than on sheet 01 (wall 9 x 4 m).
- Not built: banners, flag, bell, braziers, plants and rocks (owner's choice); the shield above the main arch;
  the end pilasters of "Tường thẳng"; the stepped base, the stairs and the arched windows of the watchtower (its
  windows are the rectangular slits of the towers); the stone balustrade of the watchtower is a low parapet with
  small merlons.
- Walkable means geometry only: wall walk, inner rail, corridor through a wall tower. No stairs anywhere: the
  platform of a gatehouse (12 m) is not reached from the wall walk (9 m); flank towers and the watchtower are
  solid. No collision mesh was authored.
- The ring is ONE mesh of 94588 triangles (26 MB FBX). Its ground heights come from the blockout pieces, not
  from the terrain: it was not laid over the Kingdom terrain. The dirt mask (vertex colour B) is measured from
  y = 0, so on the ring, whose ground is at 2 .. 7 m, it is almost empty.
- The faces of a mass round a slit, a corridor or an arch are triangles (Boolean with "detriangulate: only
  unchanged polygons"; with "all" the Divide that follows made non-manifold edges on rotated gates).
- A bar of the portcullis is 0.14 m with a 0.06 m chamfer on each edge: it is nearly an octagon. Lower `bevel_w`
  for a square bar.
- A square tower in the ring is turned along the wall line at its point; a wall that arrives at a sharp angle
  enters its face obliquely (only round towers are used in the Kingdom preset).

## Facts met on the way (Houdini 22.0.368)

- Sweep 2.0: `transformbyattribs` reads `scale` / `orient` of the BACKBONE points; a stray `scale` attribute of 0
  (block points in the same geometry) collapses every cross-section to nothing. It is off on every Sweep here.
- Sweep 2.0: `stretcharoundturns` mitres a polyline corner; a closed polygon is a closed backbone; backbone point
  and primitive attributes reach the swept points / faces; `reversecrosssections` turns a Grid section the right
  way round; `upvectortype` attribute `start_up` (primitive attribute) fixes the frame of a curve in a wall plane.
- PolyExtrude on a missing group only warns on empty geometry; `i@group_x = 0` in a wrangle creates the group.
- Boolean keeps the primitive attributes of both inputs (`part` of the cutter becomes the part of the cut faces)
  and accepts an empty B.
- Curve SOP 2.0 does not keep points pushed in from an input ("update from input") once the input is gone: the
  ring uses Add SOPs.
- VEX: no `<<`; `foreach` over a `detailintrinsic()` or `append(arr, point(...))` is ambiguous (assign to a typed
  variable first); a function that returns an array needs the keyword `function`; `ch()` as an attribute value
  needs `float()`.
- A wrangle that does not compile shows its message as a WARNING of the node, and `geometry()` of what is
  downstream returns None: the QA tool treats missing counters as an error.
- A float UV 100 units from the origin has too few digits for the area of a small face measured about the
  origin: `qa_zero_uv` measures from the first corner of the face.
