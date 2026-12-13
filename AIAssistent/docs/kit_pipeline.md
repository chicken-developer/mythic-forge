# Kit pipeline: the first three components and their trial (2026-12-04 / 06)

The standard is `AIAssistent/design/QUY_CHUAN_PIPELINE_BUILDING.md`; the owner's rulings on it are in AGENTS.md.
This file records what exists of it in the repository and what the first trial measured. The two master hips are
unchanged and still make every building: nothing here replaces them yet.

## What exists

| Layer of the standard | In the repository | State |
| --- | --- | --- |
| L0 standards | `Assets/data/standards/standards.json` | first version, status "proposed": the numbers the pipeline already uses, with where each comes from |
| L0 kit manifest | `Assets/data/kit/kit_manifest.json` | five kits, all status "blockout": `roof_tile_plain`, and the ridge by role: `ridge_seg_clay` (repeats, 3 variants), `ridge_half_clay` and `ridge_quarter_clay` (fillers), `ridge_end_clay` (fixed end) |
| L0 kit | `Assets/kit/source/roof_tile_plain/roof_tile_plain_blockout.hip` -> `Assets/kit/export/roof_tile_plain/` (`SM_KT_Roof_TilePlain_0v.fbx` in cm, `proxy_0v.bgeo.sc` in m) | Houdini blockout, 3 variants of 44 triangles; the Maya / ZBrush version replaces the exports at the same paths |
| L0 kit | `Assets/kit/source/ridge_seg_clay/ridge_clay_blockout.hip` -> `Assets/kit/export/ridge_{seg,half,quarter,end}_clay/` | one Houdini blockout scene for the four ridge kits (they share the profile): half-round pieces of 24 triangles, closed, the wide end at x = 0 takes the narrow end of the next piece |
| L1 component | `Assets/Houdini/otls/kt_roof.hda/` (expanded HDA, `kt::roof::1.1`) | roof slabs, named roof planes, sockets and roof spaces from roof volumes; README sticky inside |
| L1 component | `Assets/Houdini/otls/kt_roof_tiles.hda/` (expanded HDA, `kt::roof_tiles::1.1`) | places kit tiles on roof planes; README sticky inside |
| L1 component | `Assets/Houdini/otls/kt_ridge.hda/` (expanded HDA, `kt::ridge::1.1`) | lays the ridge kits on the roof's ridge sockets (the 9-slice rule); README sticky inside |
| trial stand-in for L2 | `Assets/Houdini/otls/kt_pilot_tavern_roof.hda/` (`kt::pilot_tavern_roof::1.4`) | reads the test inputs of `Assets/Houdini/tests/data/` (`med_tavern_roof_plan.bgeo.sc` + `.json`: the roof volumes; `med_tavern_shell.bgeo.sc`: the hip's shell, used as obstacles) and runs roof -> ridge and tiles; to be deleted when an archetype exists |
| L5 Unreal staging | `TDGAssets/Tools/Kit/run_kit_pilot.py`, `kit_pilot.py` | kit import, Houdini Engine cook and bake, comparison map `/Game/KitPilot/Maps/L_KitPilot` |

The HDAs were authored once through HOM (the script is not kept) and are the source from now on: edit them in
Houdini. They are stored expanded (`hotl -t`); the node network of each is the text file `Contents.dir/Contents.mime`.
Unreal imports a collapsed copy that `run_kit_pilot.py` makes with `hotl -l` into `TDGAssets/SourceAssets/KitPilot/hda/`.

    python TDGAssets/Tools/Kit/run_kit_pilot.py [--skip-body]      # the Unreal half of the trial (python = Houdini's python313)

## kt::roof 1.0 (now 1.1), checked in Houdini

Input 0 is one polygon per ROOF VOLUME: the outline of its walls at wall-top height, with optional prim
attributes `eid`, `roof_type` (gable | shed), `pitch`, `overhang`, `ext_front` / `ext_back` (how far the slab runs
past the outline at the two ends of the ridge: an overhang, or a cross gable's run back into the main roof),
`thickness`, `ridge_dir` or `fall_dir`. The node's parameters fill in what a volume does not carry.
How it is built: one rule resolves each volume's frame (`frame_rule`), one rule writes two cross-section polygons
per volume (`profile_build`), PolyExtrude turns them into solids, a Split separates slabs from spaces, a rule
names the faces by where they look, then Connectivity, UV (scale from `standards.json`), Normal. No Boolean: the
slabs are closed solids sunk into each other.

- Output 0, the slabs: `part` (slope | soffit | roof_edge), `mat_id`, `volume`, `eid` = `<volume>/<face>`
  (`roof1/slope_a` ...), `piece`, vertex `N` and `uv`; prim group `roof_plane` = the up-facing faces.
- Output 1, sockets: `socket`, `orient`, `socket_size`, `size_class`, `eid`, and since 1.1 `pitch` (degrees, of the
  volume: what a kit on the socket needs to sit on the slopes). A gable gives `ridge_center`,
  `ridge_end_front|back`, `eave_tip_{front,back}_{a,b}`; a shed gives `eave_tip_front|back`.
- Output 2, roof spaces: per volume a closed solid of everything under its top surface (prim string `volume`).
  `kt::roof_tiles` 1.1 takes it on input 1 and leaves out tiles that lie inside ANOTHER volume's space.

Measured on med_tavern (4 volumes read off the master hip: main gable, cross gable `wing_a`, lean-to `wing_b`,
tiled canopy `canopy_b`):

- 28 primitives in 4 closed solids: 0 open edges, 0 non-manifold edges, no node message. 18 sockets.
- Each of its 6 roof planes lies in the plane of the master hip's roof (normal equal, offset difference 0.000 m);
  ridge heights 8.45 m and 8.37 m and the eave heights are the hip's. Its planes are larger (main slopes 52.7 m2
  against 47.6 / 49.3): the hip trims its slabs where roofs meet, this component does not cut them yet.
- Not reproduced: the two chamfer strips of the hip at the cross gable's ridge (0.9 m2 each).
- Tiles on these planes through `kt::roof_tiles` 1.1 with the roof spaces: 1,432 (the hip: 1,434), 0 duplicate
  `eid`, now `roof1/slope_a/r0/c-19`. Without the spaces it was 1,552: 120 tiles hidden inside the other roof.
- Stability: with the cross gable's pitch changed to 55 degrees, every tile of `roof1/slope_b`, `wing_b` and
  `canopy_b` is unchanged; on `roof1/slope_a`, which the cross gable meets, 459 of 485 are.

## kt::ridge 1.0 (now 1.1), checked in Houdini

Input 0 is the sockets of `kt::roof` (its output 1), input 1 (optional) its roof spaces. The component consumes
`ridge_center` (orient +X along the ridge, `socket_size.x` = the ridge's length, `size_class`) and
`ridge_end_front` / `ridge_end_back`, and finds the sockets of one ridge by the volume in their `eid`, never by
point number. One kit per ROLE, each a `kit_id` of the manifest: segment (required), half filler, quarter filler,
end; a kit made for another socket, or one that is not `approved`, stops the cook.

The rule (`ridge_run`, the standard's 1.2): the ridge line is cut where it enters another volume's roof space; each
visible stretch is a run. A free end of a run takes the end kit on its socket; a hidden end lets the run go on
`Embed` (0.10 m) into the roof it disappears in. Between the ends: whole segments if their stretch stays within
`standards.kit.repeat_stretch_max` (5 %), otherwise with the fewest fillers (quarter, half, both) that bring it
within; every piece of a run has the same stretch, on its long axis only. `eid` = `<volume>/ridge/seg<nn>`
(counted from the front end), `.../fill_half`, `.../fill_quarter`, `.../end_front`, `.../end_back`; variant and
tone from hash(`building_id`, `eid`, `seed`). `Suppress` takes `eid` patterns (a preset's overrides).

- Output 0: the kits' proxies (Export Mode 0) or bare points for Houdini Engine's instancer (Export Mode 1), with
  the same point attributes as the tiles; `scale.x` = the stretch.
- Output 1, the cover: per run one closed box that its pieces fill (`part` = `ridge`, `eid` = `<volume>/ridge`),
  for components that must keep clear of the ridge. The trial merges it into the input of `kt::roof_tiles`: it
  takes the place of the hip's timber ridge beam, which is no longer among the obstacles.

Measured on med_tavern in a fresh session (expanded HDAs installed from `otls/`):

- 41 pieces in 2 runs, 0 duplicate `eid`, no node message. Main ridge (11.30 m, both ends free): end + 27
  segments + end, stretch 1.009. Cross gable `wing_a` (4.71 m, its back end inside the main roof): end + 11
  segments, stretch 1.026, no end piece at the hidden end. No filler was needed.
- Tiles with the ridge's cover as an obstacle: 1,415 (1,432 with the hip's ridge beam): the cover is 0.36 m wide,
  the beam was 0.30 m. 0 duplicate `eid` over tiles and ridge together (1,456 points, 7 meshes).
- Stability: a steeper cross gable (55 degrees, its ridge then stands above the main roof) changes no piece of the
  main ridge (29 of 29); the cross gable's run is laid again (13 pieces, its back end now free). Suppressing
  `roof1/ridge/seg05` and `wing_a/ridge/end_*` removes exactly those two and moves nothing. Another seed changes
  the variant of 24 of 38 segments and no position.
- The rule over lengths: a gable of its own with ridges from 0.50 m to 8.00 m in steps of 1 cm (751 ridges, two
  ends each): 568 need no filler, 82 a quarter, 66 a half, 35 both. 36 ridges, all of 1.25 m or shorter, cannot be
  brought within 5 % (the smallest filler is 0.10 m) and are reported by `qa_overstretched`; from 1.26 m on every
  ridge is within.
- Refused, each with a message that names the cause: blockout kits without `Allow Unapproved Kits`, the end kit in
  the segment role, a `kit_id` that is not in the manifest, no segment kit.

Since 1.1 the pieces sit by the roof's pitch (2026-12-06; 1.0 sank every ridge by the one number `Sink`, 0.08 m,
and on the 48 degree cross gable the rim stood 0.03 m above the tiles and 0.12 m above the deck, a dark slot in
the capture). With `pitch` on the socket the pieces sink until their rim is `Seat` (0.04 m, plumb) above the roof
plane, that is inside the tiles; the crown keeps `Crown Clearance` (0.05 m) above the ridge line, so that the
slabs' apex and the upper ends of the top course stay under the cap. A half-round cannot do both on a roof steeper
than about 45 degrees: the rim then stays above its seat and `qa_rim_gap_max` says by how much. A socket without
`pitch` (`kt::roof` 1.0) gives the result of 1.0, checked piece by piece.

| med_tavern | pitch | sink 1.0 -> 1.1 | rim against the top of the tiles 1.0 -> 1.1 | top course under the crown, 1.1 |
| --- | ---: | ---: | ---: | ---: |
| main ridge | 32.1 | 0.080 -> 0.073 m | 0.038 -> 0.031 m inside | 0.066 m below |
| cross gable `wing_a` | 48.0 | 0.080 -> 0.130 m | 0.030 m ABOVE -> 0.020 m inside | 0.009 m and 0.038 m below |

(Computed from the placed points and the kit's sizes, segment variant 01; `qa_rim_gap_max` 0.030 m, the cross
gable.) Nothing else moved: 41 pieces, the same `eid`, variant, stretch and position along the ridge; 1,415 tiles.

## kt::roof_tiles 1.0 (now 1.1), checked in Houdini

Input 0 is the building shell with the prim group `roof_plane`; output 0 is the kit's proxies (Export Mode 0) or
bare points for Houdini Engine's instancer (Export Mode 1) with `orient`, `scale`, `eid`, `kit_id`, `variant`,
`unreal_instance`, one per-instance custom float (tone), and the trace attributes on detail. Tile size, variant
count, proxy and Unreal paths come from the manifest entry of `Kit Id`; a kit that is not `approved` stops the
cook unless `Allow Unapproved Kits` is on. The placement rule is the one of the master hip's module `roof_tiles_*`.

Measured on med_tavern in a fresh session (expanded HDAs installed from `otls/`):

- 1,434 tiles, the same count as the master hip's own tile module; 7 roof planes; 0 duplicate `eid`; no node
  message.
- Variants 482 / 470 / 482 (integer hash of `building_id`, `eid`, `seed`).
- Stability: with one roof plane removed from the input (136 tiles), the other 1,298 tiles keep `eid`, variant,
  tone and position exactly. A different seed changes the variant of 859 of 1,298 tiles.
- A kit with status `blockout` is refused when `Allow Unapproved Kits` is off.

## The same tavern in Unreal: instanced kit tiles against the merged mesh

`L_KitPilot`: at the origin the tavern body exported from the master hip with `roof_courses` 0 and `roof_tiles` 0
(23,283 triangles) plus the tiles baked by Houdini Engine; 200 m east the tavern as the one mesh of today
(53,904 triangles). Same view of each (13 m in front, 1920x1080 window, vsync off, `-game` with the CSV
profiler, mean of 1,200 frames, Threadripper 3990X + RX 6900 XT).

| | Kit tiles | Merged mesh |
| --- | ---: | ---: |
| Triangles of the building | 23,283 + 1,434 x 44 = 86,379 | 53,904 |
| Roof | 3 instanced components (Nanite), 1,434 instances | 31,232 triangles inside the mesh |
| Static mesh assets | body 1.05 MB + 3 tiles of 0.07 MB (shared by every building) | 1.95 MB per building |
| Draw calls, project defaults | 125 | 116 |
| Frame, project defaults (two runs) | 6.86, 6.86 ms | 7.74, 6.69 ms |
| GPU, project defaults | 4.60 ms | 4.68 - 4.76 ms |
| Frame, low scalability | 4.75 ms | 4.69 ms |
| Houdini Engine cook of the tiles | 0.8 s | - |

- **No difference in frame time that the measurement can show**: the merged case alone varies by 1 ms between two
  runs. One building is too little to see what instancing does to a district.
- Houdini Engine worked on the first run: session up, parameters set from Python, cook 0.8 s, bake to three
  `InstancedStaticMeshComponent`s with one custom float each, no warning about versions (the project's plugin is
  built for Houdini 22.0.466, Houdini is 22.0.368).
- **The blockout roof looks worse than today's roof** (`TDGAssets/RenderTests/KitPilot/pilot_kit_roof.png` against
  `pilot_merged_roof.png`): every tile has the same flat colour (the per-instance tone arrives, `M_HB_Tile` does
  not read it), tiles are not cut at valleys and hips so the deck shows in a jagged line there, and a tile covers
  0.30 m of slope where the courses of the merged roof are 0.20 m.
- More triangles, not fewer, with a 44-triangle tile; at the manifest's budget of 2,000 a tile this roof would be
  2.9 million triangles, which only Nanite can carry.

## Changelog

| Date | Type | Change |
| --- | --- | --- |
| 2026-12-04 | `kt::roof_tiles::1.0` | first version |
| 2026-12-05 | `kt::roof::1.0` | first version |
| 2026-12-05 | `kt::roof_tiles::1.1` | additive: optional input 1 (roof spaces) and parameter Space Ray. Checked: without input 1 the result on the 1.0 test is unchanged (1,434 tiles, variants 482 / 470 / 482). Edited on the HDA itself through HOM, not regenerated |
| 2026-12-05 | `kt::pilot_tavern_roof::1.2` | the trial stand-in now cooks roof volumes -> `kt::roof` -> `kt::roof_tiles` (1.0 read the roof planes from the hip's shell) |
| 2026-12-05 | `kt::ridge::1.0` | first version |
| 2026-12-06 | `kt::roof::1.1` | additive: every socket carries `pitch` (degrees). Checked: outputs 0 and 2 and the sockets' other attributes are those of 1.0 on the tavern. Edited on the HDA itself through HOM |
| 2026-12-06 | `kt::ridge::1.1` | additive: parameters Seat and Crown Clearance, QA value `qa_rim_gap_max`; Sink is now "Sink (no pitch)". Checked: on sockets without `pitch` all 41 pieces are those of 1.0; with `pitch` only their height changes. Edited on the HDA itself through HOM |
| 2026-12-06 | `kt::pilot_tavern_roof::1.4` | its components are `kt::roof::1.1` and `kt::ridge::1.1` (node types changed in place, wiring and parameter links kept) |
| 2026-12-05 | `kt::pilot_tavern_roof::1.3` | `kt::ridge` added on the roof's sockets and spaces; its cover joins the obstacles of `kt::roof_tiles`; output 0 = tiles + ridge pieces; default of Hip Roof Parts now also drops the hip's `ridge_beam`. Edited on the HDA itself through HOM |

After the roof component the Unreal half ran again (`run_kit_pilot.py --skip-body`): Houdini Engine cooked the chain
in 0.7 s and baked 1,432 instances (458 / 491 / 483 per variant, as in Houdini). Frame times were not measured
again: the instance count changed by two.

After the ridge component the whole Unreal half ran again (`run_kit_pilot.py`), with the tavern body exported from
the master hip with `ridge_w` 0 as well (no timber ridge beam: 23,214 triangles; the hip was opened in memory
only). The five kits of the manifest were imported (9 meshes), Houdini Engine cooked roof -> ridge and tiles in
1.0 s and baked 1,456 instances into 7 instanced components: 1,415 tiles (455 / 478 / 482) and 41 ridge pieces
(segments 11 / 15 / 12, 3 ends), the counts of Houdini. The building is 23,214 + 63,244 = 86,458 triangles. Frame
times were not measured again. Seen in `pilot_kit_roof.png`:

- Both ridges carry their caps from end to end; the cross gable's ridge runs into the main slope without an end
  piece, its front end sits behind the hip's timber ridge boss, which is still part of the body.
- The joints between segments hardly read: the blockout's lip is 2 cm and every piece has the same flat colour
  (the same material limit as the tiles).
- On the steep cross gable (48 degrees) a dark strip of deck shows under the cap's rim: `Sink` is one number
  (0.08 m) for every pitch, and the top course of tiles ends where the cover begins. On the main roof (32 degrees)
  the rim meets the tiles.

After `kt::roof` 1.1 and `kt::ridge` 1.1 (2026-12-06) the Unreal half ran again (`run_kit_pilot.py --skip-body`):
cook 1.0 s, 1,456 instances in 7 components, status pass. In the new `pilot_kit_roof.png` the dark strip under the
cross gable's cap is gone: the cap sits on the tiles of both slopes, and no tile shows through it. The main ridge
looks as before.

## Open before more components are built

1. Roof volumes still come from a one-off reading of the master hip (`tests/data/med_tavern_roof_plan.json` says
   where each number came from; the cross gable's overhang and run-back were MEASURED on the hip's geometry). An
   archetype, or a footprint component, has to supply them. `kt::roof` knows gable and shed only: no hip roof,
   no tower cap, no dormer type; it was run on med_tavern only.
2. Slabs are not cut where volumes meet, so a valley is not an edge yet, and valleys, hips and verges still
   need their own kit modules (or cut tiles): rule-laid whole tiles leave gaps. The ridge has its module
   (`kt::ridge`); the `eave_tip_*` sockets exist and nothing consumes them.
   Open on the ridge: a half-round kit cannot seat its rim on a roof steeper than about 45 degrees without the
   crown dropping under the apex (`qa_rim_gap_max`; a kit with deeper skirts or an angular one is the answer, and
   then a choice of kit by pitch); on the 48 degree cross gable the top course ends only 0.009 m under the crown
   of the widest variant, so a lower variant or another tile length can let a tile corner through;
   the top course of tiles is not laid to the ridge (a strip up to the cover's edge can stay bare); a run whose
   segments cover less than about 1 m cannot always be kept within 5 % (smallest filler 0.10 m); the hip's timber
   verge boards and ridge bosses are still in the body mesh, and nothing decides yet whether a ridge end or a boss
   closes a gable; a chimney or tower standing on a ridge is not seen by the rule (`Suppress` by `eid` is the only
   way to leave pieces out); `kt::ridge` ran on med_tavern only.
3. The building material has to read per-instance custom data for tone, or the tiles stay uniform.
4. Budgets (triangles and instances per building, per district) are not set; this trial gives one data point.
5. `standards.json` is a proposal until the owner fixes its numbers; the wood UV scale it records is still violated
   by the game meshes (`maya_stage.md`).
6. The proxy rule (at most 1 % of the triangles) cannot hold for a 44-triangle blockout: its proxy is a 12-triangle
   box.
7. `-game` keeps the scalability of its previous run in `%LOCALAPPDATA%/UnrealEngine/5.8/Saved/Config/
   WindowsEditor/GameUserSettings.ini`: a benchmark must set every `sg.*` group itself (the first "default" runs of
   this trial were in fact "low" for that reason and were run again).
