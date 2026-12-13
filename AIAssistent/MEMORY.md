# Project memory

Updated: 2026-12-14 evening (Asia/Saigon).

## By hand, the assistant helps through the desktop (2026-12-14, evening)

Owner: "tôi muốn làm manual nhiều hơn và AI hỗ trợ qua MCP điều khiển desktop là đủ. Hãy cleanup các file AI hoặc script
có thể làm ảnh hưởng đến pipeline mới này". Chose "Xoá hết script ghi asset": removed the kit chain (Maya, Blender,
`tools/kt`), `TDGAssets/Tools/KT` (bake, Blueprints), the Kingdom map builder, the fortification import, the DreamDemo
build steps and `bp_generator`, and `SourceAssets/KinhThanh/buildings.json`. Kept: DreamDemo's read-only captures
(`capture_all.py`, `tools/`, `ue/pie_tour.py`, `ue/autorun/`) and `repo_tools/sync_design_docs.py`.
- The manual steps for a kit and a building are in `docs/kt_pipeline.md` ("By hand, step by step").
- Known left-over of the Kingdom rebuild: the five `KD_*` lights lost the DreamDemo tags `DreamState` / `State_Day`;
  re-tag them by hand.
- The owner asked to remove the whole `AIAssistent/` folder but to review the list first: pending, nothing of the folder
  removed except the scripts.

## Cleanup: Houdini only in the GUI, old pipeline gone, merged into master (2026-12-14)

Owner: "dọn dẹp hết các script python để việc bảo trì và nâng cấp các file houdini sẽ chỉ làm qua MCP ... Sau đó,
xoá hết các file/ folders / nhánh không cần thiết, merge toàn bộ về master". Answers to my questions: delete nearly all
Python (keep the Unreal import tools and the Maya / Blender kit chain); Houdini work happens in the Houdini GUI (no
Houdini MCP exists here: the assistant drives the GUI through computer use); delete the whole old building pipeline
and re-import the Kingdom map with the new buildings; push master and delete the remote branches.
- Kept Python: `AIAssistent/tools/kt/{maya,blender}`, `ktpaths.py`; `AIAssistent/repo_tools/sync_design_docs.py`;
  `TDGAssets/Tools/{KT,Kingdom,Fortification}` and DreamDemo's Unreal scripts. Everything else went: hbuild 0.1 / 0.2,
  hb.py, master-hip tools, QA and capture tools, diagnostics, specs, the old skill, the Substance / ZBrush / Blender /
  Maya trials, TestNewPipeline*, the kit pilot. `docs/topology_rules.md` was kept from the old skill.
- Unreal: `run_unreal.py` now also makes a Blueprint per building (`/Game/KinhThanh/Buildings/BP_KT_<id>`: body +
  instanced kits with the building's materials, via SubobjectDataSubsystem) and `SourceAssets/KinhThanh/buildings.json`;
  `--blueprints-only` redoes them from the baked samples. The Kingdom map places 195 of them (captures in
  `RenderTests/Kingdom`). `/Game/HBuildGame`, `/Game/KitPilot`, `/Game/Kingdom/Buildings` deleted.
- Fortification: tools moved to `TDGAssets/Tools/Fortification` (import only; export the FBX in Houdini), its
  textures to `SourceAssets/Fortification/Materials`.
- Left on disk, ignored by git, for the owner to delete (the auto-mode classifier refused): `Assets/ZBrush/`
  (537 MB of `*_high.obj` and `.ZTL.prev`; the `.ZTL` sources are in git history).

## The kt pipeline replaces the master hip for the buildings; HDAs edited in place (2026-12-13 / 14)

Owner, 2026-12-13: review of TestNewPipelineP2 renders (tiles on a flat plane instead of a frame, roof inside the
timber, windows too small for the concept, chimney pots without a hole, timber out of place, shutters in the wall,
timber joints offset / overlapping), then "Sửa toàn bộ và thay pipeline mới vào TDGAssets, sau đó viết 1
cleanup_plan.md" and, mid-way, "update lại workflow và các houdini project theo skill mới tại update_skill.md".
- Pipeline moved from TestNewPipelineP2 into `Assets/data`, `Assets/kit`, `Assets/Houdini/otls|tests`,
  `AIAssistent/tools/kt` (`ktpaths.py`), `TDGAssets/Tools/KT` (TDKProps, `/Game/KinhThanh`). Doc:
  `docs/kt_pipeline.md`; history `docs/changelog/kt_pipeline.md` + one file per HDA.
- kt::med_house 1.3 (roof frame: rafters on the wall top, deck, battens per tile course, purlins, king post / collar,
  eave boards, one bent verge; canopies on ledgers, posts under the beam, struts on free wall else tie rods;
  openings between posts; `variant_max` -> kt::kit_place 1.2), standards 4 (`roof_frame`), kit manifest 3 (bigger
  windows, 0.10 m frames, shutters on the wall face, open chimney pots). QA 14/14 pass; Unreal run in TDGAssets pass
  (run by another model, "Neon", which also made the balcony fix of 01:26 and the full captures).
- Workflow (hbuild 0.2, skills rewritten from `update_skill.md`, sources `AIAssistent/skills/<name>/`, packages
  `skills/dist/`): HDAs/hips are the source, `AIAssistent/tools/hbedit/hb.py inspect / snapshot / edit` with ops files
  in `AIAssistent/edits/`, snapshots in `AIAssistent/snapshots/`, backups `Assets/Houdini/otls/_backup` (git-ignored),
  config `Assets/Houdini/hbuild.json`. Found on H22: an edit copy must sit beside the library (HDAs find data from
  their install path); expanded libraries keep a stale folder of a replaced definition (tool prunes it); a ';' in a
  network box comment breaks the box on save (tool refuses it); Houdini writes `otls/backup/<copy>_bakN.hda` of the
  edit copy (tool removes them). Edits of components without inputs / with wip kits need `--allow-errors` (the
  probe instance cannot cook them); QA is the real check.
- Not done / open: tile saw-tooth past the verge on gables (no half tiles); `cleanup_plan.md` sections 1 - 3
  (deleting TestNewPipeline*, the kit pilot, the master-hip building pipeline after the Kingdom map is switched; merge).
  Nothing committed.

## Maya as a stage between Houdini and the engines: tried, not recommended (2026-12-01 / 04)

Owner: "UV đang là vấn đề khi gặp khá nhiều lỗi, cân nhắc đề xuất dùng Maya làm trung gian giữa Houdini và Game
Engine, bake và xử lý toàn bộ hip file ở Maya trước. Tạo project tại E:\Repos\mythic-forge\Assets\Maya".
Everything is in `docs/maya_stage.md` (numbers, recommendation); raw data `docs/maya_uv_before.json`,
`docs/maya_stage.json`. The owner has NOT answered the recommendation yet.
- Made: Maya project `Assets/Maya` (`workspace.mel`; scenes of `med_tavern` and `med_herbal_store` only, 18.2 and
  6.4 MB; `images/uv/*_atlas.png`), tools `tools/maya/{mayalib,uvqa,uv_report,maya_stage}.py`, exports
  `TDGAssets/SourceAssets/MayaGame/<b>/` (git-ignored). `Assets/.gitattributes`: `*.mb`, `*.ma` to LFS;
  `Assets/.gitignore`: Maya's incremental saves. Nothing committed. Maya 2026.3.2 is `E:/Autodesks/Maya2026`
  (mayapy has numpy 1.26; plug-ins fbxmaya, Unfold3D load headless; Houdini Engine for Maya is installed under
  `E:/SideFX/Houdini Engine/Maya` but needs an HDA, not used).
- UV defects measured on the 14 game FBX (`mayapy tools/maya/uv_report.py`): wall, stone, trim, glass, fabric
  clean; 0 triangles without UV area. WOOD (timber, frame, door) has 2 m per UV unit in the mesh while
  `game_materials.json` (`uv_m` 1.0) and `uv_tile_wood` say 1 m: the wood texture is drawn twice too large in
  Unreal. ROOF: tops of the courses clean; fronts / sides of courses (1.6 % of the roof surface)
  66 % stretched; undersides (47 % of the roof surface, 20,476 of the tavern's 53,904 triangles) 50 % mirrored.
  Same shares on every building: rules of the generator. Not fixed (asked for a proposal, not for the fix).
- Maya on two buildings: Unfold3D / u3dLayout refuse the hip's game mesh (144 non-manifold vertices on the
  tavern; the herbal store also has 8 non-manifold edges and 6 lamina faces, which the hip's QA does not count on
  the game output); after Maya's Cleanup (vertices 28,802 -> 30,486, 0 mm, normals <= 0.03 deg) the atlas is
  valid (0 overlap, 60 % coverage, 11,178 shells, 39 texels / m at 2048), 76 - 258 s per building. MAYA'S FBX
  EXPORT: 109 s for 19,050 triangles, 1,640 s for 53,904; five option variants did not find the cause. The FBX
  equals the hip's (0 mm, normals <= 0.026 deg, colours identical) and a second FBX reader got both UV sets. The tiling
  UV defects came through Maya unchanged. Unreal import of Maya's FBX not tried.
- Facts: `maya.standalone.uninitialize()` aborts with a GIL error once plug-ins are loaded (`mayalib.finish` ends
  with `os._exit`); API 2.0 `MFnMesh.getFaceVertexNormals` wants a face id, use `getNormals` + `getNormalIds`.

## "Quy chuẩn pipeline building — Kinh thành" v1.0: adopted, HDAs come back (2026-12-04)

DECISION, owner, 2026-12-04, to my question whether this standard replaces the decision of 2026-11-28 to drop
HDAs: "Có, quay lại HDA". The document is now `AIAssistent/design/QUY_CHUAN_PIPELINE_BUILDING.md` (a byte copy
of the owner's file) and AGENTS.md names it as the standard. The rule "do not bring back an HDA" is lifted. Not
changed by that answer: the two master hips are still the only working generators; nothing is migrated.
Four more rulings the same day (my questions, the owner chose the option I recommended each time): content stays
"Trung cổ châu Âu" (table 1.3 of the document to be rewritten); HDAs are "Dựng tay trong Houdini" (the `.hda` is
the source, expanded form; rule 6.5 dropped); into Unreal by "Houdini Engine như quy chuẩn"; migration by "Thử
một component trước" (roof tiles of med_tavern as instances, measured in Unreal, master hips untouched).
Folder mapping (mine, in AGENTS.md): `Assets/data`, `Assets/Houdini/otls`, `Assets/Houdini/tests`, `Assets/kit`.

THE TRIAL RAN (2026-12-04 / 05); everything about it is `docs/kit_pipeline.md`. Made: `Assets/data/standards/
standards.json` (status "proposed"), `Assets/data/kit/kit_manifest.json` (kit `roof_tile_plain`, status "blockout"),
the blockout scene `Assets/kit/source/roof_tile_plain/roof_tile_plain_blockout.hip` and its exports, the expanded
HDAs `Assets/Houdini/otls/kt_roof_tiles.hda/` (`kt::roof_tiles::1.0`) and `kt_pilot_tavern_roof.hda/` (trial
stand-in), test input `Assets/Houdini/tests/data/med_tavern_shell.bgeo.sc` (LOW shell of the tavern from the
master hip, group `roof_plane`), `TDGAssets/Tools/Kit/{run_kit_pilot,kit_pilot}.py` (tracked through a new line
in `TDGAssets/.gitignore`), Unreal content `/Game/KinhThanh` (3 kit meshes, 1 material instance) and
`/Game/KitPilot` (tavern body without roof courses, map `L_KitPilot`, the HDA asset). Nothing committed; the
master hips were opened read-only.
- Houdini: 1,434 tiles on med_tavern (= the master hip's own tile module), 0 duplicate `eid`, variants 482 /
  470 / 482; removing one roof plane leaves the other 1,298 tiles identical; an unapproved kit stops the cook.
- Unreal: Houdini Engine (project plugin built for H22.0.466, Houdini 22.0.368, no version warning) cooked in
  0.8 s and baked 1,434 instances into 3 `InstancedStaticMeshComponent`s. Frame time of the kit tavern against the
  merged tavern in the same map: 6.86 / 6.86 ms against 7.74 / 6.69 ms at project defaults, 4.75 against 4.69 ms
  at low: NO difference the measurement can show (the merged case alone moves by 1 ms between runs).
- Seen in the captures: the blockout roof looks WORSE than the merged roof (uniform colour because `M_HB_Tile`
  does not read per-instance custom data; whole tiles leave a jagged gap at valleys and hips; 0.30 m exposure
  against 0.20 m courses), and the building has more triangles (86,379 against 53,904).
- 2026-12-05, owner to my question what follows: "Dựng component mái". Made `Assets/Houdini/otls/kt_roof.hda/`
  (`kt::roof::1.0`: roof volumes in -> slabs with named planes `<volume>/slope_a|slope_b|slope`, group
  `roof_plane`, 18 sockets on the tavern, and output 2 "roof spaces"), `kt::roof_tiles` edited ON THE HDA through
  HOM to 1.1 (optional input 1 = roof spaces: tiles inside another volume's space are left out; without it the
  1.0 result is unchanged, checked), trial HDA 1.2 (volumes -> roof -> tiles), test input
  `tests/data/med_tavern_roof_plan.bgeo.sc` + `.json`. Tavern: 4 closed solids, 0 open / non-manifold edges, all 6
  planes in the master hip's planes (offset 0.000 m), 1,432 tiles against the hip's 1,434 (1,552 before the
  spaces), a steeper cross gable leaves every tile of the far slope, the lean-to and the canopy unchanged.
  Unreal re-run: cook 0.7 s, 1,432 instances baked. Gable and shed only; slabs not cut at valleys; run on
  med_tavern only.
- 2026-12-05, owner to my question what follows the roof component: "Module bờ nóc" (over my suggestion to run
  the roof on all 14 buildings first). Made: four ridge kits in the manifest by ROLE (`ridge_seg_clay` 0.40 m x3
  variants, `ridge_half_clay`, `ridge_quarter_clay`, `ridge_end_clay`; one blockout scene for all four:
  `Assets/kit/source/ridge_seg_clay/ridge_clay_blockout.hip`), `Assets/Houdini/otls/kt_ridge.hda/`
  (`kt::ridge::1.0`: consumes the sockets `ridge_center` and `ridge_end_*` of `kt::roof`, 9-slice rule = end,
  segments stretched by at most `standards.kit.repeat_stretch_max`, fillers only where needed, end; a ridge is cut
  where it enters another volume's roof space; output 1 = a cover box per run that tiles keep clear of; parameter
  Suppress takes eid patterns), trial HDA edited on the HDA to 1.3 (roof -> ridge and tiles, output = both).
  Tavern: 41 pieces in 2 runs (27 + 2 ends on the main ridge, 11 + 1 end on the cross gable), stretch 1.009 and
  1.026, 0 duplicate eid; tiles 1,415 (the cover is wider than the hip's ridge beam it replaces). Ridges of 1.25 m
  or shorter cannot always be kept within 5 % (smallest filler 0.10 m): `qa_overstretched` reports them.
  The tavern body for Unreal is now exported with `ridge_w` 0 as well (no hip ridge beam), in memory only.
  Unreal (full `run_kit_pilot.py`): 9 kit meshes imported, cook 1.0 s, 1,456 instances in 7 components (1,415
  tiles + 41 ridge pieces), status pass; frame times not measured again. Seen: caps on both ridges, joints hardly
  read (2 cm lip, flat colour), a dark strip of deck under the rim on the 48 degree cross gable (`Sink` is one
  number, the socket carries no pitch).
- 2026-12-06, owner: "Có, sửa" to my question whether to fix the gap under the ridge on the steep roof. Edited ON
  THE HDAs through HOM: `kt::roof` 1.1 (every socket carries `pitch`, degrees; nothing else changed), `kt::ridge`
  1.1 (with `pitch` on the socket the rim sinks to `Seat` 0.04 m above the roof plane, the crown keeps `Crown
  Clearance` 0.05 m above the ridge line; `qa_rim_gap_max`; sockets without pitch give the 1.0 result, checked),
  trial HDA 1.4 (inner node types changed in place with `changeNodeType`). Tavern: the cross gable's rim went from
  0.03 m above the tiles to 0.02 m inside them (sink 0.08 -> 0.13), main ridge 0.080 -> 0.073; 41 pieces and 1,415
  tiles as before. Unreal re-run (`--skip-body`): pass, cook 1.0 s, 1,456 instances; the dark strip is gone in
  the capture. Limit: a half-round cannot seat on roofs steeper than about 45 degrees (rim gap 0.03 m at 48), and
  the top course ends only 0.009 m under the crown there.
- 2026-12-06, owner: a gothic fantasy building in 3 samples through the new pipeline, rendered in UE 5.8, everything
  in `TestNewPipeline/` (self-contained test in the standard's own folder tree; read its `README.md` and
  `docs/pipeline_test.md`). Made: 17 blockout kits (20 meshes), `kt::rotunda_shell` 1.0, `kt::kit_place` 1.0, archetype
  `kt::sky_rotunda` 1.0, presets simple / normal / complex, Houdini QA gate (all pass), Unreal project
  `unreal/SkyCity` (plugin from `TDGAssets/Plugins`), Houdini Engine cook + bake (64 / 135 / 728 instances, as in
  Houdini), final renders in `renders/` (look = `tools/unreal/look.json`, `run_unreal.py --render-only` redoes sky
  and renders). Path audit passes. The "colour banding" I chased for five renders was NOT in the files: a large PNG
  shown to me downscaled shows contour bands; judge renders on native-resolution crops (`hoiiotool in.png --cut
  WxH+X+Y -o crop.png`) or measure pixel steps before changing the scene.
  Facts: Revolve keeps per-segment prim attributes but its faces look inwards (Reverse after it); a tick callback
  that calls Houdini Engine must guard against re-entry (bake pumps the message loop: stack overflow); baked HE
  meshes must be saved (`save_directory`) or they are gone on reopening; the engine's cloud material shows only at
  its own layer (5-15 km): move the planet (SkyAtmosphere transform mode) instead of the layer.
- 2026-12-06 (later), owner on TestNewPipeline: wants a kit preview in Houdini, the kits cleaned in ZBrush / Maya
  (smooth, bevel) under the topology rules, asked where final UVs are checked, textures stay for later. Done: the kit
  scene rebuilt (every part a closed solid named `<level>__<mat_id>__<part>`, nothing coplanar, quads on curved
  surfaces) -> `tools/maya/kit_cleanup.py` (mayapy: weld, bevel 12 mm, soft edges, Unfold3D UVs at 2 m per UV, `.ma`
  + FBX) -> `tools/maya/validate_kit.py` and `tools/houdini/kit_preview.py` (the repository's topoqa on the FBX: every
  must-be-zero counter 0 on all 20). `kt::kit_place` 1.1 / `kt::sky_rotunda` 1.1: Preview Detail = Kit meshes;
  `kt::rotunda_shell` 1.1: rib-side UVs. `run_unreal.py --uv-check`: checkerboard renders. Houdini viewport
  captures: `tools/houdini/run_gui_capture.py` (reuses the hook `tools/hgui/houdini_path/scripts/456.py` with the
  project's own `capture.py`).
  Facts: the topology check must read POLYGONS (a triangulated FBX reads as triangles on curved surfaces);
  `MFnMesh.setUVs` on a mesh with construction history is lost, use `polyEditUV`; an FBX import already brings the
  material `M_x`, so ask it for its shading group; `hou.hipFile.clear()` forgets installed HDAs; a ROP FBX with
  `buildfrompath` + `pathattrib` writes one mesh per `name`.
- 2026-12-06 (later still), owner on TestNewPipeline: "add ZBrush", then: ZBrush has a licence problem, use Blender
  for the time being. ZBrush 2027 started, ran 229 s and left without a log; `tools/zbrush/kit_sculpt_job.py` is
  written and has NEVER run (no launcher). The kit chain is now four steps (manifest 3, keys `base`, `sculpt_base`,
  `sculpt_scene`, `high`): kit scene (stone solids in quads of ~10 cm, `standards.kit.sculpt_cell_m`) ->
  `tools/maya/kit_cleanup.py` (`base_<v>.fbx` = the modelled mesh, `sculpt_base_<v>.obj` = its stone) ->
  `tools/blender/kit_sculpt.py` (Blender headless: creases on hard edges, border-fade vertex group, Subsurf 3,
  two Displace noise layers; all modifiers, `.blend` kept, `--export-only` after hand work; settings
  `data/kit/kit_sculpt.json`) -> `tools/maya/kit_finish.py` (polyReduce to 12 %, merges with the other solids,
  writes the final FBX). Checks: `validate_kit.py` (final + base), `kit_preview.py` (topology counters on the
  BASE, previews from the final). It is surface noise of a few millimetres, not hand sculpting. When ZBrush works
  again the owner may want step 3 moved back to it (not asked yet).
  Facts: Blender's Decimate (collapse) stretches UVs (17 % of the surface over 5 % stretch; Maya's polyReduce with
  keepMapBorder: 3.5 %, 3.3 % before reducing), so reduce in Maya; Catmull-Clark rounds an unbevelled corner by a
  whole polygon unless its edges are creased (`crease_edge` attribute); Unfold3D leaves UV shells tens of tiles
  away, where a small face has no UV area in single precision (move shells by whole tiles); polyReduce can leave a
  sliver with collinear UVs (collapse its shortest edge).
- 2026-12-06 (last), owner on TestNewPipeline: the Unreal map "is still basic shapes" -> asked for detail on the kit
  forms. Manifest 4: the kit scene rebuilt once more (one-off script, 546 solids instead of 167: plinths,
  colonnettes, arch orders, hood moulds, tracery, dentils, clustered piers, spirelets and crockets, blind panels);
  new `mat_id`s `stone_fine` (palette) and `stone_dark` on kits; bed joints every 0.5 m in the sculpt
  (`kit_sculpt.json` -> `joints`); budgets raised. All checks pass (validate 20 / 20, topology must-be-zero 0,
  preset QA). Still primitives by script: no profiled mouldings, no carving, no hand work.
  CORRECTION to the entry above: the Blender displacement of manifest 3 was 100 times too small (OBJ import leaves
  scale 0.01 on the object; a Displace modifier's strength is in the object's own units) - the "6 mm noise" was
  0.06 mm and changed nothing visible. `kit_sculpt.py` applies the transform now; `tools/blender/kit_look.py`
  renders a sculpt scene close up (EEVEE works headless here) - LOOK at a sculpt before reporting it.
  Facts: imported custom normals hide a sculpt in Blender's shading (clear them); the topology check's
  `topo_bevel_taper` also counts the narrow side faces of small cones and of spire tips (not bevels);
  `run_gui_capture.py kit:<kit_id>` captures one kit close.
  Unreal: the owner's editor was open on `unreal/SkyCity`, so the import waited until they closed it; then the full
  run passed (9 material instances, 20 kits, 64 / 135 / 728 instances) and `renders/` (final and `uv_check_*`)
  show manifest 4. The report's kit triangle counts are the Nanite fallback's, not the kit's.
- 2026-12-06 (after TestNewPipeline), owner: "Áp dụng quy trình trên, refactor generator của Medieval Building trong
  TDGAssets và tạo mới tại TestNewPipelineP2". `TDGAssets` holds no generator of its own (its medieval buildings come
  from the master hip), so I read it as: rebuild the medieval generator on the standard, as a new test project. The
  owner has NOT confirmed that reading. Made in `TestNewPipelineP2/` (read its `README.md`, `docs/pipeline_test.md`):
  archetype `kt::med_house` 1.0 (the plan rule is `plan()` in its PythonModule: preset -> seven streams of plain
  elements), new components `kt::wall_storeys` 1.0 (PolyExtrude + Clip in a For-Each + pocket PolyExtrude: walls with
  a pocket per opening, no Boolean), `kt::slabs` 1.0, `kt::members` 1.0 (Sweep + PolyBevel), copies of `kt::roof` /
  `kt::roof_tiles` / `kt::ridge` 1.1 (from `Assets/Houdini/otls`) and `kt::kit_place` 1.1 (from TestNewPipeline),
  18 kits (26 meshes) through the kit chain, 14 presets by `tools/convert_presets.py` (old parameter names kept;
  `source.not_migrated` lists what a building loses), a palette per building. Houdini QA: 14 of 14 pass. NOT built:
  towers, balcony, pilasters / quoins, cornice, interior; openings have kit sizes, not the preset's `win_w` / `win_h`.
  The master hip was not opened. Unreal project `unreal/MedTown`.
  Facts: Sweep 2.0 reads its up vector from a PRIMITIVE attribute; its U counts the sides of the section, not metres
  (V along the curve is metric); a Sweep with caps is already closed (a Fuse after it welds different members
  together); PolyBevel folds my per-face UVs onto a line on bevel faces (box UVs for faces without UV area); Clip
  with "All Primitives" keeps the mesh connected; a Merge warns unless every input has the same attributes (strip
  or add them before it); the inside of an Attribute Delete always says "no match"; vertex/point `Alpha` 0.5 shows
  as transparency in the viewport.
  Unreal (`unreal/MedTown`, `tools/run_unreal.py`): 14 of 14 cooked and baked through Houdini Engine, instance counts
  = Houdini's, 15 palettes x 12 mat_ids; kit components get the building's palette by script after the bake.
  LESSON: the first render showed every swept member INSIDE OUT (Sweep with a Grid section; Houdini's viewport draws
  both sides, Unreal does not). `qa_presets.py` now counts solids with the wrong sign of volume: check the sign of
  volume of any new solid generator before trusting a viewport capture. Second render: the eave beam ran through a
  wing's roof (fixed in the plan). Left open: tiles at valleys, no textures, the features listed as not built.
- 2026-12-06 (later), owner: "Có, dựng tiếp" (build the parts 1.0 left out). `TestNewPipelineP2` is now at
  `kt::med_house` 1.1: towers (`tower_<a|b>_*`: single, mirrored pair, every corner; a shaft is one more storey
  outline for `kt::wall_storeys`, its windows are bays, string courses and plinth are members), the new component
  `kt::tower_cap` 1.0 (outline -> slab; pyramid = the slab's top extruded with an inset equal to the apothem, apex
  welded; flue = top inset to a rim, mouth pushed down), balcony, pilasters / quoins (the bays of the body start
  `pilaster_w` from the corner, as the old generator does: its presets' `bay_w` were fitted to that), cornice. New
  numbers in `standards.json` (`trims`, `towers`, `balcony`, standards 2). Presets converted again (153 names). The
  library folder `kt_med_house.hda` holds 1.1 only (1.0 was never committed; the changelog says what it was). Houdini
  QA 14 of 14, Unreal 14 of 14 (instances = Houdini's), renders redone. Still not built: interior, tower pinnacles,
  tiles on a tower's pyramid; tower windows are the kit `window_s`, not the hip's slit (no slit kit yet).
  The tower menus were read from the master hip read-only (mode 0 single, 1 pair, 2 every corner; cap 0 flat,
  1 pyramid; shape 0 square, 1 polygon; mat 0 wall, 1 stone). How 1.0 became 1.1 through HOM: collapse the expanded
  library to a scratch file (`hotl -l`), install it, unlock an instance, edit, `updateFromNode`, `addSection`,
  `copyToHDAFile(new file, "kt::med_house::1.1")`, `setVersion`, expand (`hotl -t`) over the project folder.
  PolyExtrude 2.0: `uselocalinsetscaleattrib` / `localinsetscaleattrib` scale the inset per primitive; an inset
  equal to a regular outline's apothem closes it in its centre.
- 2026-12-06 (later still), owner: "Có, làm kit". `TestNewPipelineP2`: kit manifest 2 (20 kits, 28 meshes) with
  `window_slit_s` (socket `tower_window`) and `baluster_wood` (socket `baluster`), added to the kit scene through HOM
  with the helpers of the first builder, then the kit chain for those two only (no stone, so no Blender step).
  `kt::med_house` 1.2 (plan only): tower windows take `standards.towers.window_socket`, balusters are sockets
  between the rails (the foot rail lies where the kit ends). Standards 3. Houdini QA 14 of 14, Unreal 14 of 14
  (instances = Houdini's), renders redone. Open: kit meshes carry 2 m per UV unit on timber, the body's timber 1 m.
  LESSON: `validate_kit.py <kit ids>` used to overwrite `kit/export/kit_validate.json` with the named kits only, and
  the Houdini QA then reported 0 instance triangles without failing; the tool now keeps the other entries. After a
  filtered run of any kit tool, check that the report files still hold every kit.
- NOT decided by the owner: what follows the ridge. Open list in the doc (roof on all 14 buildings and the missing
  roof types, slabs cut at valleys, valley / hip / verge modules, the eave_tip sockets unused, per-instance tone
  in the material, budgets).
- HOM facts of the ridge work: `copytopoints::2.0` made through HOM has NO "attributes from target" entry (set
  `targetattribs` 1, `applyto1` 2 = primitives, `applyattribs1`); a string works as its piece attribute
  (`idattrib` = `unreal_instance`); Tube: `rad1` is the +axis end, `rad2` the end at the origin side; Clip keeps
  what is above the plane; PolyFill `fillmode` "none" closes a hole with one polygon; the trial HDA finds its test
  files from where its library is installed, so it cooks only when installed from `Assets/Houdini/otls`.
- HOM facts of the roof work: an HDA's folder is found with `ptg.findFolder("<label>")`, not by the name it was
  given; `old.copyToHDAFile(file, "<new type name>")` + `setVersion` + `setMaxNumInputs` + `updateFromNode` makes
  a new version from an edited instance; a node inside a locked HDA cannot be wired to one outside (use an Object
  Merge); an optional HDA input must be wired straight into the node that reads it (a Null in between fails to
  cook when nothing is connected); PolyExtrude 2.0 takes a per-primitive distance from `zscale`
  (`uselocalzscaleattrib`) and its side faces inherit the primitive attributes; in VEX a function must stand
  before the statements of a wrangle and an array literal in a `foreach` header is ambiguous.
- Facts: a Python SOP's code parameter eats backslashes (`"\\"` arrives as one backslash: use `os.sep`); a
  channel reference set on a parameter whose default is a Python expression must be given as hscript explicitly;
  `hotl -t <folder> <file>` expands and `hotl -l <folder> <file>` collapses an HDA; Houdini drops an `otls/backup/`
  folder when a definition is saved (ignored by `Assets/.gitignore`); `-game` keeps the scalability of its last
  run in `%LOCALAPPDATA%/UnrealEngine/5.8/Saved/Config/WindowsEditor/GameUserSettings.ini`, so every `sg.*` must
  be set in a benchmark (my first "default" runs of this trial were low; the 2026-12-01 default numbers were
  taken before any low run and stand); `SM.set_nanite_settings(mesh, settings, True)` enables Nanite from Python.

The owner attached `Downloads/Quy chuẩn pipeline building - Kinh thành.md` (v1.0, 04/12/2026) and asked for a
review of it and feedback on the current process. It prescribes: one source of truth
per kind of data (`standards.json`, `trim_rows.json`, `kit_manifest.json`, presets), layers L0 standards + kit ->
L1 component HDAs (`kt::roof`, `kt::roof_tiles` ...) -> L2 archetype HDAs -> L3 presets -> L4 city layout -> L5
Unreal staging (Houdini Engine cook -> bake -> Packed Level Actor) -> L6 main; kit modules from Maya / ZBrush
placed as instances (Nanite); stable element ids `eid` and seeds; sockets; versioning; a QA gate.
What I told the owner (my assessment, nothing was changed in the pipeline):
- It contradicts decisions of the last ten days and needs a ruling before any work: HDAs built from
  `tools/hbuild` Python + `.vfl` (here: no HDA, plain master hip, that source deleted on 2026-11-26); Houdini
  Engine in Unreal (here: FBX from the hip's ROP + `import_game.py`); instanced kit + Nanite (here: one merged
  mesh per building, every roof course as geometry by the owner's choice of 2026-11-29); its examples are a
  Vietnamese imperial citadel (điện Thái Hòa, ngói lưu ly) while `design/art_define_*.md` says "cozy medieval
  fantasy town" and the 14 buildings are half-timbered; its folders (`kinhthanh/`, `/Game/KinhThanh`).
- It agrees with what the measurements said: never hand-fix baked output, Maya only for kit modules (so not as
  a stage for whole buildings), one table of standards (the wood UV scale mismatch is exactly that failure).
- Gaps I named: no budgets or target hardware; nothing on the game's own needs (`MPC_Dream.WorldBlend`,
  district saturation states, collision, interiors); `eid` numbering not anchored; the 9-slice remainder on
  short runs; `unreal_material` duplicating `mat_id` + palette; QA must run on the exported mesh; no migration
  plan for the 14 buildings and the fortification.
Design facts read for this: third-person co-op action roguelite, 5 districts, Lumen in both worlds.

## Godot test: done and removed (2026-12-01, removed 2026-12-04)

Owner on 2026-12-04: "Các nội dung Godot đã test hoàn tất, hãy bỏ Godot và các nội dung liên quan, quay về với
Unreal Engine." Deleted that day: `TDGGodot/` (never committed), the Godot 4.7.2 install `E:/Repos/GodotEngine`,
the preview entry `.claude/launch.json`, and every mention in AGENTS.md, README.md and `audit_paths.py`. The
engine of this project is Unreal only: do not propose Godot or HEGo again unless the owner raises it.
What the test showed, for the record: the HEGo plugin (Houdini Engine in Godot) cooked all 14 game meshes from
the master hip without an HDA (a Houdini Engine server with the hip loaded, Godot attached over a named pipe;
triangle counts equal to the FBX exports), and a web demo ran.
What remains true about UNREAL from the comparison of that day (same 14 game meshes, 1920x1080 window, vsync
off, Threadripper 3990X + RX 6900 XT, 1200 frames, `UnrealEditor.exe TDKProps.uproject <map> -game` with the CSV
profiler on `L_HBuildGame_Review`): project defaults (Lumen GI + reflections, virtual shadow maps, TSR, Substrate)
6.5 / 6.2 ms per frame (tavern from 13 m / all 14 buildings; GPU 4.9 / 4.4 ms, of which TSR 1.2 and deferred
lighting 0.7 - 1.2); `sg.*` low with shadows on 3.57 / 3.56 ms (GPU 1.75 ms, render thread 3.55 ms: CPU-bound);
process peak 3.6 GB. Not a shipping build; 500k triangles measure the fixed cost per frame, not scaling.
Unreal facts met: `FOV` in `-game` is the horizontal angle at 4:3 with the vertical one kept (86.1 gives 70
degrees vertical); `-csvCaptureFrames=N -csvGpuStats -ExitAfterCsvProfiling` ends the run by itself and writes
the CSV (its complete header row is the LAST one); with the project path quoted the way my PowerShell runner
did, Unreal used `%LOCALAPPDATA%/UnrealEngine/5.8/Saved`, so the project's own `Saved` was not touched.

## Current layout (2026-11-26)

Repository: `E:/Repos/mythic-forge`. Prefer paths relative to the repository or the script's `__file__`; do not
rely on the shell's working directory.

| Purpose | Location |
| --- | --- |
| Main game project and C++ code | `ThreeDreamGolems/ThreeDreamGolems.uproject`, `ThreeDreamGolems/Source/`, docs in `ThreeDreamGolems/Docs/` |
| 3D workspace (artists review and fix by hand; tools write final results) | `Assets/`, one folder per software since 2026-11-26: `Houdini/` (`hip/building_master.hip` = the one master scene, `presets/`, `renders/`, `SampleHips/`, `houdini_env.json`, `temp/` git-ignored), `ZBrush/` (was `sculpt/`), `SubstanceDesigner/` (was `substance/`), `Blender/` (was `blenders/`, scratch in `Blender/temp/`), and `img_refs/`. No markdown, scripts or notes |
| Unreal asset review project | `TDGAssets/TDKProps.uproject` (was `Assets/_render`; project, module and `/Game/...` names unchanged). Import scripts `TDGAssets/Tools/`, exports `TDGAssets/SourceAssets/`, reports `TDGAssets/RenderTests/` |
| Assistant files | `AIAssistent/`: this `MEMORY.md`, `README.md` (index and commands), `tools/` (asset pipeline, was `Assets/tools`), `docs/` (was `Assets/docs`), `specs/` (was `Assets/specs`), `skills/` (was `.agents/skills`), `design/` (owner's `Dev.md`, `Overview.md` and briefs, were at the root), `repo_tools/` (was root `tools/`), `diagnostics/` (was `Assets/temp/scale_audit`, now tracked) |
| Root | only `AGENTS.md`, `README.md`, `.gitattributes` |

The Houdini tools take `Assets/Houdini` as `<project_root>` and are run from it:
`hython ../../AIAssistent/tools/hb.py ...`, `python ../../AIAssistent/tools/qa_gate.py .`. Sections below that say
`cd Assets`, `Assets/hip`, `sculpt/` or `substance/` were written before the move. What is outside the project root is resolved in
`AIAssistent/tools/hbuild/paths.py` (docs directory, Unreal project; `HB_UNREAL_PROJECT` overrides the latter).
`docs/mesh_qa.json` is written to `AIAssistent/docs`. Game meshes and bakes go to `TDGAssets/SourceAssets`.
`python AIAssistent/repo_tools/audit_paths.py` checks the layout and flags any `Assets/_render|tools|docs|specs`
reference in code or active manifests as retired.
Sections below written before 2026-11-24 keep the paths of their day where they tell history.

## Game: M1 core loop in code (2026-11-30)

State on 2026-12-06: branch `feature/m1-core-loop` (not pushed, not merged). The code of DEV_M0 .. DEV_M4 is written
and tested; none of them is "Đạt", because each passes only with people (playtest, three real machines, a gamepad in
hand, a new player through the opening). On 2026-12-06 the owner lifted the order rule for DEV_M2 .. DEV_M4 ("làm đến
khi hoàn thiện dev M4"); it still holds for DEV_M5 and later. The progress tables, what was checked and what was not
are in `ThreeDreamGolems/Docs/DEV_MILESTONES.md`; the current code is described in
`ThreeDreamGolems/Docs/CODE_BASELINE.md`.

- Milestones are two independent tracks since 2026-12-04 (owner: "chia thành các dev_milestone và art_milestone
  độc lập"): `DEV_MILESTONES.md` (R0, R1, DEV_M0..DEV_M7 and DEV_STEAM; its head maps the old M0..M4 onto them) and
  `ART_MILESTONES.md` (ART_M0..ART_M5; the owner approved the split on 2026-12-04, "Duyệt"). `MILESTONES.md` is the index:
  the contract between the tracks (slots with grey-box defaults against sizes and timings), the joints J1..J4 and
  the release gates G1, G2. A dev milestone never waits for art and is accepted on the grey-box; an art
  milestone is accepted in `TDGAssets`. `DEV_SPEC.md` section 17 still says M0..M4 (the owner's draft).
- Steam is a milestone of its own, DEV_STEAM (owner, 2026-12-04: "tách Steam Integration thành 1 milestone
  riêng"). DEV_M0..DEV_M7 are game logic and must not call Steam: rooms go through `IGolemSessionBackend` in
  `GolemOnline` (LAN backend on OnlineSubsystemNull, an in-process fake for tests); Steam code will be one module of
  its own (`GolemOnlineSteam`), and `Scripts\AuditModules.ps1` fails on a Steam include or module anywhere else.
  Owner's rulings of 2026-12-06: no friend invites before DEV_STEAM (the LAN backend answers `InviteUnsupported`);
  network checks on this machine may use host + 2 guests (three processes); UI text and dialogue are the assistant's
  working drafts in Vietnamese and English, edited in the text table, never in code.

- Default map: `/Game/Golem/Maps/Playables/L_Frontend` (the room screen; Bootstrap milestone 12). Opening a room
  travels to `L_M1_Market` (grey-box market, the day and night loop, game mode `AGolemDreamGameMode` in
  `Source/ThreeDreamGolems/Dream`). The M0 yard `L_M0_ColorArena` still opens.
- Design numbers are assets under `/Game/Golem/Definitions/Dream/` written by
  `Source/GolemDeveloper/Private/Commandlets/GolemDreamAssetAuthoring.cpp`:
  `Scripts\ContinuousRun.ps1 -Action Bootstrap -Milestone 11` rewrites them and the map (also the onboarding
  definition, Xeros and the two conversations of DEV_M4).
- Every word a player reads is a row of `ThreeDreamGolems/Content/Golem/Text/GolemText.csv` (columns Key, en, vi,
  Note); a test fails when a row misses a language. Scenario tests force the language to English.
- A new world starts with the opening dream (DEV_M4). Console variable `golem.SkipOnboarding 1` makes a new world
  start after the three story marks; the scenario tests and `Scripts\NetSmoke.ps1` set it.
- Tests: `Scripts\ContinuousRun.ps1 -Action Test -TestFilter 'Golem.'` (several groups: `'Golem.Dream+Golem.Phase'`).
  Last full run `M4-full-2` (2026-12-06): 105 tests, 0 failed; log in `ThreeDreamGolems/Saved/Evidence/ContinuousRun/`.
  `Scripts\NetSmoke.ps1` runs a host and two guests as three real processes on the LAN service.
- Captures: the same runner with `-Rendered` and the engine argument `-GolemDreamShots=<directory>`; the scenarios
  `Golem.Dream.ScreensOfTheLoop` and `Golem.Dream.OpeningDreamFirstDayFirstNight` write 13 captures with the
  interface. The last sets are in `ThreeDreamGolems/Saved/Evidence/DreamShots/M4-shots-3` and `M4-shots-4`
  (`Saved` is not in git).
- Validation limits: nobody has played by hand; the map and the interface were looked at through those captures only
  (one very wide window size); multiplayer was checked in one editor process and as three processes on one machine,
  never on several machines; no gamepad was held; no playtest has happened.
- Known defect: the floating labels of the grey-box posts (`UTextRenderComponent`) miss some Vietnamese glyphs.
- The old PartyArena test `Golem.AI.Arena.Playthrough` was flaky inside full runs on 2026-11-30 (cause not proven);
  it passed in the two full runs of 2026-12-06. Rerun it alone before reading a failure as a regression.
- Another session often runs an Unreal Editor on `TestNewPipeline/unreal/SkyCity`: never stop it; wait for it
  before a build, a Bootstrap or a test run of the game.

## Fortification hip: walls, towers, gates, watchtower, ring (2026-11-29 / 30, current)

Owner, with sheet 01 "Main Gate & Outer Wall, modular asset list", sheet 11 "Watchtower" and the numbered map:
"Tương tự hip của medieval generator, hãy làm cho tôi 1 generator cho phần cổng thành theo ref đính kèm. Đây là
phần thành bao quanh công trình." Their answers to my questions: a hip of its own; modules + laying along a
curve; all four groups (wall 5, tower 3, gate 2, watchtower); flat walls + tiling texture; scale of the Kingdom
blockout; the wall walk is walkable; of the extras only portcullis + timber posts (no banner, bell, brazier,
plants).
Made: `Assets/Houdini/hip/fortification_master.hip` (plain nodes, no HDA): `/obj/fortification/generator` (subnet,
133 nodes, 18 modules in 6 rows, 9 tabs, 134 parameters), `/obj/fortification_ring` (wall line 21 vertices, 12
tower points, 4 gate points, from `TDGAssets/SourceAssets/Kingdom/kingdom_layout.json`; Houdini X = east,
Z = -north), `/obj/fortification_game_fbx`, `/out/export_fortification_game`, `/mat/M_*`, session module
`hou.session.fort_*`. 12 presets in `Assets/Houdini/presets/fortification/` (a sub-folder on purpose: the building
tools and the Building menu list `presets/*.json` only). Concept sheets copied to
`Assets/img_refs/fortification_refs/`. Everything about it: `docs/fortification_generator.md`; network picture
`docs/fortification_generator_network.png`.
Tools (kept): `tools/fort_hip.py` list | qa | export, `tools/hbuild/fort.py`, `tools/hgui/fort_capture.py` (mode
"fort" of the 456.py hook, also screenshots the network editor in a floating window), `diagnostics/
run_fort_capture.py`. `audit_paths.py` requires the hip and `fort_hip.py`.
How it is built: parts are closed solids sunk into each other, never welded into one shell (no weld chain, no
tolerance). Wall = one closed outline swept along a path; a mass (tower, gatehouse, watchtower) = a For-Each over
mass points, footprint -> five PolyExtrudes -> Boolean minus cutters; battlements = one PARAPET module for wall
edges and mass tops (merlon rule in VEX, Sweep, PolyExtrude); dressing by Sweep / Copy to Points; one PolyBevel
at the end. Wrangles hold rules only.
Verified on the saved hip (2026-11-30): `fort_hip.py . qa` 12 of 12 ok (open, non-manifold, non-finite, inverted,
concave, zero-UV all 0); lint `hb.py validate` 0 errors, 0 "reads from inside", 205 "hard-coded" listed; no node
message on any piece; boxes do not overlap after a reload; tab exercised on a copy (12 menu items, save without a
change alters no preset, an edited value survives save -> other piece -> back); 12 FBX exported to
`TDGAssets/SourceAssets/Fortification/` (git-ignored) and `check_fbx.py` ok on all (0 degenerate, 0 non-finite);
viewport captures of the 12 pieces in `Assets/Houdini/renders/fortification/<piece>/`. Triangles: walls 412 ..
1116, towers 1344 .. 3420, gate main 6506, gate side 2526, watchtower 4176, ring 94588 (one mesh, 26 MB FBX).
NOT done: the Kingdom map still shows the blockout (the ring was not placed there and not laid over its terrain:
its ground heights are those of the blockout pieces); UV checker capture; `topo_report.py`; collision; stairs (a
ramp connects two wall heights, it does not reach the ground; a gatehouse platform is not reached from the wall
walk). Full list in the doc.

Textures and Unreal review (2026-11-30; owner: "Làm texture stylized trong Substance Designer, sau đó import và
setup render trong TDGProps"):
- Three procedural Designer graphs, `tools/substance/materials/castle_{stone,paving,trim}.json` (Tile Random 2 +
  flood fill: every block its own height, lean and colour; no Kuwahara filter, it left black cracks). Render:
  `hython tools/substance/render_material.py . castle_stone --size 4096` (tile 8 m: courses of 0.8 m; the first
  try with 0.5 m read as brickwork), `castle_paving` and `castle_trim` at the default 2048 (tile 4 m). Outputs in
  `Assets/SubstanceDesigner/castle_*.sbs|.sbsar` and `TDGAssets/SourceAssets/HBuildGame/Materials/castle_*/`.
- Hip edited through HOM and saved (three scratch edits): new material id `paving` (wall walk, platforms) with
  `col_paving` and `/mat/M_paving`; a flat top is mapped along its longest edge; a face counts as part of a
  round mass when ONE of its points carries `mr` (the Boolean's new points carry none: streaked UVs round the
  slits of a round tower in Unreal); the `col_*` defaults are now linear albedo (stone 0.62 0.53 0.39 ...): the
  first palette came out near white under a sun.
- `TDGAssets/Tools/HBuild/run_fort_batch.py` + `fort_layout.json` + `fort_materials.json`; `import_game.py` reads
  optional request keys (source, out, materials, folder, ground_m, shots, render) and is unchanged for the
  buildings without them. Result: `/Game/Fortification/<piece>` (12 meshes, instances of its own
  `_Shared/M_HB_Tile`), map `/Game/Fortification/Maps/L_Fortification_Review` (11 pieces on a 60 m grid, the ring
  on a 640 m slab; sun, sky light, fog and ground colour from `fort_layout.json`, replaced on every run),
  captures in `TDGAssets/RenderTests/Fortification/<piece>/` (git-ignored). Last run: 12 of 12 pass, triangles in
  Unreal = exported on all, 65 captures. `/Game/HBuildGame` was not touched.
- Axes of an imported piece: Unreal X = Houdini X, Unreal Y = Houdini Z (front to +Y); ring: X = east, Y = south.
  I first assumed Y = -Z from a picture and aimed the ring cameras at empty ground: `report.json` now carries
  `centre_m` to read it off.
- Seen in the captures and left: the bed joints of the stone start at world y = 0, not at the wall walk; joints
  do not continue round a corner; the texture repeats every 8 m; a narrow distorted strip between the two slits
  of one facet of the round tower; iron and slits are flat colours.
- Plugin `hbuild_sd_job`: an enum of a library graph cannot be made as SDValueEnum; it now tries the index as an
  int (accepted, effect not confirmed); the castle graphs do not set one.
The hip was created once by a scratch HOM script (not kept, as for the building hip): change it in Houdini or
through HOM on the nodes, then `fort_hip.py . qa`, captures, export.

## Canopy on a wing, network tidied (2026-11-29 evening)

Owner: "chỉ còn nhà tavern đang bị lỗi mái đâm ra từ tường" (with an Unreal close-up of the striped awning running
through the stone bay) and "logic trong generator đang rối và lồng vào nhau, rất khó để review: cleanup và
refactor lại để dễ đọc hơn" (with a screenshot of the network: boxes lying over each other).

Fix of the awning, in `building_master.hip`: new module CANOPY_PLAN (`canopy_plan_geo` -> `OUT_CANOPY_PLAN`, row 1)
decides where each canopy hangs; `layout_points` (input 3) and `canopy_geo` (input 1) read its polygons instead
of the canopy parameters. Rule `canopy_host` (tab Native, with `canopy_host_part` 0.5, `canopy_host_over` 0.15,
`canopy_host_min` 0.6): a canopy whose width lies mostly in front of a wing of the same side, a wing as tall as
the canopy, hangs on the wing's outer wall, no wider than that wall + the overhang, outer edge unchanged. Only
med_tavern has such a canopy (`canopy_a` 5.2 m over `wing_a` 3.8 x 0.8 m): awning 5.2 x 2.4 m on the main wall ->
4.1 x 1.6 m on the wing, 7 stripes, 3 posts (a post no longer stands in front of the door). No preset was edited.
`canopy_cut` stays for a canopy beside a wing. Details: `docs/building_generator.md`, "Canopy on a wing".

Network: nine rows in two columns (1 PLAN, 2 FACADE BAYS, 3 BODY, 4 ATTACHED PARTS, 5 ASSEMBLE on the left;
6 LOW, 7 HIGH SHELL, 8 HIGH FINISH, 9 DELIVER on the right), 41 boxes, none overlapping or nested, a sticky note
per row and a `readme`. No node was renamed or deleted and no snippet changed; seven pass-through nulls were
added so that a module reads another one only at an `OUT_` null (`OUT_ASSEMBLE`, `OUT_ROOF_TRIM`, `OUT_CLIP`,
`OUT_SOLIDS`, `OUT_ROOF_COURSES`, `OUT_GAME`, `OUT_CANOPY_PLAN`; `OUT_ROOF_TILES` now ends the instanced tiles and
`courses_select_tiles` sits in HIGH). The old box names `nb_native_*` are gone: `nb_roof_trim_1..4`,
`nb_roof_courses`, `nb_game`, `nb_canopy` (holds the cut and the window glass too), `nb_bevel_1..6`, `nb_clip`,
`nb_solids`, `nb_assemble`. Table and rules: `docs/building_generator.md`, section "Network"; picture
`docs/building_generator_network.png` (a screenshot of the real network editor).
THE MEASURE of "tidy" is the project's own lint: `MSYS_NO_PATHCONV=1 hython ../../AIAssistent/tools/hb.py validate
--hip hip/building_master.hip --node /obj/building/generator` (from Git Bash the variable is needed, or
`/obj/...` is rewritten to a Windows path). Before: 3 errors (nodes outside a box), 11 "reads ... from inside
module", 2 modules without an OUT null. After: 0 / 0 / 0. Left: 18 "default name" warnings (`*_inline1`, ...)
and 142 "hard-coded" ones (not touched).
ROOT CAUSE of the boxes over the whole network: a SEMICOLON in the comment of a network box. The hip stores the
box as `key := value;` lines; with `;` in the comment the box loads without comment, position and size (2.5 x 2.5
on the origin) and auto-fit stretches it from the origin to its nodes. It only shows after the hip is loaded
again, so check boxes after a reload, never in the session that made them.

Verified: geometry fingerprints (sorted points of outputs 1, 2 and the game variant, exact floats) of all 15
buildings. Fix against the hip of this morning: 14 identical, med_tavern different. Tidy against the fix: 15 of
15 identical. `qa_report.py` on all 15 + `qa_gate.py`: 14 of 14 medieval pass (tavern 5 unbevelled faces, as
before), example_townhouse fails as before. `check_timber.py` med_tavern: nothing. `check_roof_poke.py`
med_tavern: timber_plate / sill / timber_post over the lean-to of wing_b, the same lines as before the fix (not
caused by it, not fixed). Houdini captures: `Assets/Houdini/renders/med_tavern/` (5 views + `awning/` close-ups).
Game FBX of med_tavern exported: 53944 triangles (54125 before). `audit_paths.py`: 0 failures.
Unreal: the owner's editor had TDKProps open during the work, so only the FBX was exported at first. After they
closed Houdini and Unreal ("Đã tắt toàn bộ Unreal và Houdini, hãy kiểm tra lại"), `python
TDGAssets/Tools/HBuild/run_game_batch.py --assets med_tavern --skip-export` ran: pass, 53944 triangles in Unreal
= exported, size ok, 5 captures in `TDGAssets/RenderTests/HBuildGame/med_tavern/` (`persp_b` shows the awning on
the wing's front wall). The other 13 buildings were not re-imported: their geometry did not change.
The owner's Houdini had the hip open (since 18:35) while I worked on a copy; they chose "Ghi đè ngay" and the real
file was replaced at 19:16. Checked again after they closed it: the file still had the hash I wrote (their stale
session did not save over it), boxes fine after load, lint 0 errors, the 15 fingerprints unchanged.
LEAN-TO of med_tavern (same evening; owner, to my note that the sills of the upper storey still sat on the
lean-to of `wing_b`: "Sửa lại lỗi trên luôn"). What was wrong: a shed roof of a wing rose from the wing's wall
top INTO the storey above (upper edge at 4.10 m, across the timber plate 3.86 .. 4.18 m, 0.17 m under the sills).
Rule `wing_shed_under` (tab Native, on): on a wing lower than the body the shed's upper edge meets the main wall
at the top of the wing's storey and the outer wall is lower by the rise. `wing_plan_geo` writes `f@top` and
`f@eave`; `wings_geo` and `canopy_plan_geo` read them; `output_roof_clip` now keeps only points within
`roof_clip_shared` of a lean-to's high edge line (the wall it leans against), so the wing's own wall tops go
under the roof and its side walls follow the slope (window heights of the wing unchanged). Details and the limit
(rise up to `roof_clip` 0.6 m): `docs/building_generator.md`, "Lean-to under the storey above".
Verified: fingerprints, 14 of 15 identical to the tidy hip, med_tavern different; gate 14 of 14 medieval pass
(tavern 6 unbevelled faces, 5 before); `check_timber.py` nothing; lint 0 errors, boxes fine after reload; game
FBX 53904 triangles (53944); Unreal import pass, 53904 triangles (`persp_c` shows the roof under the plate);
Houdini close-ups `renders/med_tavern/leanto/`. The editors were closed, so the real hip was written directly.
`check_roof_poke.py` CHANGED: it no longer lists what is on the wall above a lean-to's high edge (the roof-clip
rule), so med_tavern reports nothing. It reported nothing for the OLD lean-to with that rule too: the check
works on points of the welded LOW mesh and cannot see a roof that cuts across a part. For such a joint measure
the heights (roof edge against plate and sill) or look at a capture; do not quote this check as proof.

Not refactored, seen on the way: every `*_geo` wrangle carries the same 610 lines of helper functions before its
own rules (20 copies), the weld clean-up wrangles (`*_inline*`, `*_spike`, `*_split`, 120 - 160 lines each) exist
about 20 times, and the tab Native mixes the switches of five modules. A plain hip has no place for shared VEX
other than a file on disk or an expression on the snippet parameter: the owner's call.
How it was done (scratch scripts, not kept): work copy of hip + presets under `Assets/Houdini/temp/work` (a
folder with `hip/` and `presets/` is a valid project root for every tool), HOM edits there, fingerprints per
building in one hython each, then the copy over the real file. A screenshot of the network editor: own Houdini
GUI process with a `456.py` hook, `NetworkEditor.setVisibleBounds` + `QScreen.grabWindow(mainWindow.winId())`.
HOM facts: `hou.NetworkBox` auto-fit is on by default for boxes made by HOM; `layoutChildren` was not needed (a
layered layout in Python: longest path = depth, side inputs one layer above their reader); a displayed node
comment longer than about 32 characters wraps over the node below.

## Review fixes in the master hip (2026-11-29 morning)

The owner sent seven Unreal close-ups with a list; all were fixed as nodes / rules in `building_master.hip` (HOM
edits from scratch scripts, then saved; the scripts are not kept). Switches and numbers are in the tab Native.

| Defect | Fix in the network |
| --- | --- |
| diagonal line across a roof; texture rows not on the courses | `nb_native_courses`: `courses_one_face` (Divide, remove shared edges: one face per roof plane), `courses_plane_data` drops the upside-down face a hole leaves (chimney) and stores eave height / course height, `courses_unit` -> bricker (size 1, no expression) -> `courses_world`: the bands are cut in a unit frame, so they start at the plane's own eave like the course numbers and the UV rows; `courses_no_slivers` (`course_min`) drops a last band thinner than 8 % of a course |
| "each shingle has a part that should be recessed" | `courses_notch` + `courses_fuse`: the front edge of a course is cut back at the joints of the roof texture (`tile_notch` 0 off / 1 eave course only / 2 every course; `tile_per_row`, `tile_rows`, `tile_jitter`, `tile_seed`, `tile_round` = tiles.json roof_shingles). `game_seen` keeps the roof deck, which shows in the cuts |
| wood hanging below the eave | `nb_native_roof_trim` (`rtrim_*`, after `output_merge`): a verge board whose end hangs below the underside of the eave beam next to it is cut level with it (`verge_tail`) |
| wood showing in a valley | same box: timber that passes THROUGH a roof plane (under it and more than `roof_trim_rise` 0.1 m above it) is cut at the deck by a Boolean with the prism above the roofs: `roof_trim_parts` (verge eave_beam corbel) always, `roof_trim_low_parts` (timber_plate timber_post timber_brace) only when it rises no more than `roof_trim_low` 0.6 m (the beam ends of a low cross-gable cheek) |
| awning across the windows | `canopy_geo` input 2 = glass of the facade modules (`canopy_windows` -> `canopy_window_glass`); rule in its VEX: the upper edge moves above (or below) the windows behind it, at most `canopy_win_raise` 0.9 m (`canopy_win_clear`, `canopy_win_gap`) |
| tower window under the roof | `tower_geo` input 2 = `tower_roofs` (OUT_ROOF + OUT_WINGS); rule in its VEX: a window with a roof within `tower_win_gap` 0.8 m in front of it, or through it, is left out (`tower_win_clear`) |

Numbers on the saved hip: QA gate 14 of 14 medieval pass (example_townhouse fails as before). Only
`med_toolmaker_workshop` needed a preset value: `roof_trim_low_parts: ""` (its cut frame timber made 91
non-manifold edges in the weld; its valley timber therefore still shows). Game triangles with `tile_notch` 2:
artisan 39944, craft_guild 41264, food_shop 20378, forgehouse 50124, general_store 23704, herbal 19050,
material_storage 23656, merchant 36193, mixed_shop 40322, normal_b 28748, normal_c 30994, tavern 54125,
toolmaker 44294, weapon_guild 46048: 9 of 14 are over the 30000 of `game_export.json` (the number is reported, not
enforced). Measured on a work copy with `tile_notch` 1: 7.0k .. 26.6k, all under it and below the counts before the
fixes (the merged roof faces save more than the eave cuts cost). The owner chose "Giữ mọi hàng" (every course) on 2026-11-29, knowing the counts: `tile_notch` 2 stays the default and the 30000 of `game_export.json` is exceeded on purpose (the file was not edited; it only reports).
Exported: 14 FBX + `game.json`. Houdini captures of the 14 buildings: `Assets/Houdini/renders/<building>/`.
Unreal: all 14 imported into `/Game/HBuildGame` (captures and reports in
`TDGAssets/RenderTests/HBuildGame/<building>/`): `med_artisan_house` first, alone, while the owner's editor was
open (see below); the other 13 after the owner closed it (`run_game_batch.py --skip-export`). 13 pass with the
exported triangle count; `med_normal_house_c` passes with 30976 triangles in Unreal against 30994 exported
(`tris_ok` false, 18 fewer, not looked into); `med_herbal_store` timed out on its first screenshot and passed
on a second run. In the captures the sunlit part of a roof is nearly white and the part each course shades is
blue, which gives a white / blue pattern per shingle at close range (weapon guild, artisan house): lighting or
material, seen before the fixes as white bands; not looked into.
Why: the owner's Unreal editor had TDKProps open and their Houdini had `building_master.hip` open while I worked;
my batch started a second editor before I saw it, I stopped the batch (my own python, not the owner's editor) and
let the one running import finish. My hython save of the hip happened while their Houdini had the older file
open: their session is stale, a save from it would undo the fixes (their file on disk had no change of theirs: it
was last written by me). CHECK FIRST next time: `Get-CimInstance Win32_Process` for houdini / UnrealEditor with
this hip / project before saving the hip or starting an import.
Left as they are, seen on the way: small plaster triangles in the cuts of the course in front of a dormer wall
(food_shop); 12 open edges between two faces of one course beside a chimney on normal_house_c; the top plate of a
wall rises 5 - 9 cm above the deck under its own eave (inside the courses); white patches on roofs in the Unreal
captures at a grazing sun (roughness of the roof texture is 0.86, so not gloss; not looked into); the tower roofs
have no courses.
New tool kept in the repo: `python AIAssistent/diagnostics/run_shots.py <job.json>` (mode `shots` of
`hgui/houdini_path/scripts/456.py`, `capture.capture_shots`): close-ups from cameras given by position and aim,
optionally on another hip (a work copy) and with the roof texture shown; use it to look at a reported defect before
and after. Non-textured faces show the viewport's UV checker when a texture is given.
Also: `Assets/ZBrush/README.md` (Vietnamese, asked for by the owner: how to replace the high-poly export after
editing a .ZTL); the only markdown allowed in `Assets/`.
HOM / VEX facts: Divide "remove shared edges" on a region with a hole returns the hole's outline as an extra face
with reversed winding (PolyExtrude of a connected set with mixed winding throws faces kilometres away); the Divide
bricker's `offset` did not put the cuts where a per-iteration `bbox()` expression said, a unit frame did; Boolean
output needs a Fuse (0.2 mm) or the seam edges count as open; Facet "remove inline points" after a Boolean makes
T-junctions (worse); `foreach (string s; array("a", "b"))` is ambiguous in VEX, declare the array first; Fuse 2.0's
distance parm is `tol3d`.

## Master hip, no HDA, no gothic (2026-11-28)

Owner, after asking why the master source was a `.hda`: "Bỏ hda, tôi muốn sử dụng HIP theo cách truyền thống", then
chose "one master hip" and added that the gothic buildings of Fey are no longer needed (game design dropped them).
`Assets/Houdini/hip/building_master.hip` is THE master and the only hip: `/obj/building/generator` is a plain
`subnet` holding the whole network (the former `bldg::building_generator::2.1` contents; the six instances of
`bldg::wall_bay` / `bldg::window` are plain subnets too: `mod_w_native_wall`, `mod_w_native_window`,
`mod_w_native_ground_wall`, `mod_w_native_ground_window`, `mod_d_native_wall`, `mod_d_native_door`, so the wall-bay
and the window logic each exist three times: a change of one must be repeated in the other two). Its interface is
spare parameters with the same names and defaults as before; the first tab is "Building": menu `building` (the
files of `$HIP/../presets`; choosing one = all parameters to defaults, then the file), Reload, Save Values To Preset
File, Export Game FBX (this / all game-ready). The Python behind it is the hip's session module (`hou.session`:
`bldg_names`, `bldg_menu`, `bldg_apply(node, name)`, `bldg_save(node)`, `bldg_export(names, node)`,
`bldg_export_all`), visible in Windows > Python Source Editor. Export nodes in the hip: `/obj/building/game_*` ->
`OUT_GAME_FBX`, `/obj/building_game_fbx`, `/mat/M_*`, ROP `/out/export_building_game` (take `game`, path
`$HIP/../../../TDGAssets/SourceAssets/HBuildGame/<building>/SM_<building>.fbx` from the `building` parm).
No `.hda` exists (`Assets/Houdini/hda/` deleted), no hip per building, no script that builds the network: it was
converted once with `node.changeNodeType("subnet", keep_network_contents=True)` + `setParmTemplateGroup` of the old
interface (the script was a scratch file, not kept). Change the network in Houdini, or through HOM on the nodes and
then save the hip.
Tools: `hbuild/master.py` (`FILE`, `GEN`, `ROP`, `load(root, building)` opens the hip in memory and chooses the
building, `names(root, gameready)`); `tools/master_hip.py <Assets/Houdini> export [building]|list` (presses the ROP,
writes `game.json`). Pointed at the master hip: `qa_report.py`, `topo_report.py`, `check_timber.py`,
`check_roof_poke.py`, `check_faces.py`, `qa_tune.py`, `verify_outputs.py`, `scale_audit.py`, `hgui/capture.py`
(`_open`: chooses the building and fits cameras `/obj/<asset>_cam_*` in memory) + `capture_batch.py`,
`diagnostics/{scale_audit,iso,measure_models,partdiff,snapshot}.py`, `TDGAssets/Tools/HBuild/run_game_batch.py`,
`TDGAssets/Tools/Kingdom/{export_hip_buildings,diag_buildings,build_kingdom_map}.py`. No tool saves the hip.
Deleted: `hda/bldg_building_master.hda`, the 18 hips `hip/<asset>.hip`, `tools/master_hda.py`, `hbuild/hda.py`,
`hbuild/presets.py`, `hbuild/hip_export.py`, `docs/master_report.json`; gothic: `presets/goth_*.json` (3),
`specs/goth_*.md` (3), their entries in `docs/mesh_qa.json`. NOT touched (other workstreams, owner's call): the
gothic placements of the Kingdom map and DreamDemo (`TDGAssets/Tools/Kingdom/kingdom_place.py`,
`Tools/DreamDemo/ue/dd_*.py`), `TDGAssets/SourceAssets/KingdomBlockout/goth_*`, `Assets/img_refs/gothics_moodboard`.
Verified against the HDA before it was deleted: QA numbers of the 14 medieval buildings identical (tris, creases,
every counter), 14 game FBX with the same triangle counts as the set imported into Unreal (not re-imported),
example_townhouse identical point for point. Presets name `"generator": "hip/building_master.hip"`.
A preset file must carry every value that differs from the defaults: choosing a building reverts all parameters
first, so a value typed on the node and not saved with "Save Values To Preset File" is lost at the next choice.
After the conversion, on the hip alone (2026-11-28/29): every tool listed above ran once; `qa_gate.py`: 14 of 14
medieval pass, example_townhouse FAILS as before (it has no `gameready` key, the default is 1; open 30,
non-manifold 25, back-to-back 16; never fixed, not a game building); the tab was exercised on a copy of hip +
presets (menu lists 15 buildings, Save without a change alters no preset value, an edited value survives save ->
other building -> back); GUI captures of the 14 buildings through `diagnostics/run_capture.py` (its ROOT pointed at
`Assets` since the regroup: now `Assets/Houdini`) are in `Assets/Houdini/renders/<building>/`.
HOM facts met on the way: `changeNodeType("subnet")` + `setParmTemplateGroup` leaves the interface wrapped in two
folders "Standard" / "Spare" (flatten: the folders of "Spare" to the top level, the subnet's own label parms hidden);
a Python menu script of a parameter is an EXPRESSION (`hou.session.bldg_menu()`, no `return`); a Toggle / Menu
template's `defaultValue()` is one value, not a tuple; `$HIP` must be set (`hou.hipFile.setName`) before anything
resolves `$HIP/../presets` in an unsaved scene; a session function that restores the chosen building after an export
means geometry read afterwards is that of the restored building.
Kingdom blockouts re-exported on 2026-11-29 (owner: "Xuất lại Kingdom"): the 14 medieval
`TDGAssets/SourceAssets/KingdomBlockout/med_*/{SM_<asset>_BLK.fbx, blockout.json}` now come from the master hip
(`export_hip_buildings.py . --quality high --assets <14 names>`, export_version 5; manifests name
`hip/building_master.hip`). Triangles, old -> new: artisan 18157 -> 20400, craft_guild 16957 -> 22301, food_shop
8981 -> 11471, forgehouse 15951 -> 24562, general_store 9631 -> 12374, herbal 7822 -> 9051, material_storage 5378 ->
7833, merchant 22085 -> 23034, mixed_shop 21514 -> 21290, normal_b 17241 -> 16734, normal_c 17024 -> 19038, tavern
26274 -> 30704, toolmaker 19363 -> 24641, weapon_guild 24721 -> 27951; sum 231099 -> 271384 (+17 %: doors, roof
courses, interior kept). `check_fbx.py` on tavern, food_shop, weapon_guild: 0 degenerate, 0 non-finite. NOT done:
the Unreal side. `/Game/Kingdom/Buildings` and `L_Kingdom_Main` still hold the meshes of 2026-11-24 until
`build_kingdom_map.py` runs in the Unreal editor. By its code it re-imports a building when the `fbx_sha256` of
`blockout.json` differs from its marker file, so the new FBX should be taken; not run, not seen in Unreal.
`run_kingdom_blockout.bat` pointed at `Assets\hip\*.hip`: now `Assets\Houdini` and one export per
`presets\med_*.json` (not run).
Gothic out of the Kingdom map tools on 2026-11-29 (owner: "Gỡ Gothic", to my question about placements and
blockouts): `TDGAssets/Tools/Kingdom/kingdom_place.py` `PALACE = []` (was cathedral, academy, chapel on plot 22),
so `ALL_MESHES` is the 14 medieval buildings and the layout's 15 `KD_Palace_*` basic-shape props
(`only_if_missing: palace_buildings`) will stand on the palace plot; the three folders
`TDGAssets/SourceAssets/KingdomBlockout/goth_*` were deleted (76 MB, not in git). Placement tested without Unreal:
with the sizes of the last Unreal build the 196 medieval buildings land exactly where they stood, 0 gothic.
`python AIAssistent/repo_tools/audit_paths.py`: PASSED, 0 failures.
NOT done, Unreal side (editor not run): `/Game/Kingdom/Maps/L_Kingdom_Main` still shows the 3 gothic buildings and
the medieval meshes of 2026-11-24 until `build_kingdom_map.py` runs in the editor; after that the three
`TDGAssets/Content/Kingdom/Buildings/SM_goth_*_BLK.uasset` have no user and can be deleted in the editor (the build
script does not delete them). `RenderTests/Kingdom/{report,placed_buildings}.json`, `diag/goth_*.json` and the
`imported_building_goth_*.json` markers are records of the old build, left as they are. DreamDemo
(`TDGAssets/Tools/DreamDemo/ue/dd_layout.py`: `BUILDING_PREFIXES` with `SM_goth_`, CAM_Wide "toward the fountain and
the cathedral") was not touched: whether its wide shot still reads without the cathedral is unchecked.
`Assets/img_refs/gothics_moodboard` (owner's references) stays.

Kept out of git on purpose (2026-11-29, ignore rules): `AIAssistent/Topology.pdf` (copyrighted ebook),
`Assets/Houdini/SampleHips/` (third-party course hips), `*.blend1`; and, by `TDGAssets/.gitignore` as before, every
export and report of the Unreal review project (`SourceAssets/HBuildGame`, `SourceAssets/KingdomBlockout`,
`SourceAssets/Kingdom`, `RenderTests/`): the game FBX and blockouts are regenerated with `master_hip.py . export`
and `export_hip_buildings.py`. `TDGAssets/Tools/Kingdom` was ignored until that day and is tracked now. Through
LFS since that day: `*.ZTL`, `*.blend`, `*.sbsar`, `*.glb` under `Assets/`.

## Master HDA and cleanup (2026-11-26, superseded 2026-11-28: the HDA and the hips per building are gone)

The owner asked where the master file is, agreed to one, and asked to clean up the old data.
`Assets/Houdini/hda/bldg_building_master.hda` is THE master and the only file in `hda/` (Houdini adds a
git-ignored `hda/backup/` copy at every save of the definition, safe to delete): it holds
`bldg::building_generator::2.1` (the 2.0 network + the native fixes of the section below as nodes, network boxes
`nb_mod_w`, `nb_mod_d`, `nb_native_canopy`, `nb_native_courses`, `nb_native_game`; their switches are the folder
"Native": `native_w`, `native_d`, `canopy_cut`, `roof_courses`, `course_len`, `course_t`, `keep_interior`,
`game_tail`, `game_free`), `bldg::wall_bay::1.0` and `bldg::window::1.0`, and all 18 presets in its Presets tab.
All 18 hips are LOCKED instances of 2.1 (a hip opens with only this file loaded); per-building values, including
the weld tolerances and `keep_interior` / `native_*` 0 that the search of the section below found, are in
`presets/<asset>.json` (`"generator": "bldg::building_generator::2.1"`). The four presets that are not game-ready
(3 gothic, example_townhouse) carry `native_w/native_d/canopy_cut/keep_interior` 0 and give the output of 2.0 point
for point (hash of sorted points, checked before 2.0 was deleted).
Tools: `hython tools/master_hda.py <Assets/Houdini> hips|export|presets` (hips from master + preset with QA ->
`docs/master_report.json`; export presses the hip's ROP and writes `game.json`; presets embeds the JSON files);
`hbuild/master.py` names file and type; `qa_report.py`, `topo_report.py`, `hgui/capture_batch.py` and
`TDGAssets/Tools/HBuild/run_game_batch.py` (its export step) were pointed at the master.
Verified: QA numbers of the 14 medieval buildings equal those of the unlocked native hips (tris, creases, every
counter); the 14 FBX exported from the locked hips have the same triangle counts as the set imported into Unreal
(not re-imported); `qa_gate.py` on the refreshed `docs/mesh_qa.json`: 14 medieval pass. example_townhouse is
counted as game-ready by the gate (no `gameready` key, the default is 1) and FAILS it (open 30, non-manifold 25,
back-to-back 16); it was never in the committed mesh_qa.json and its geometry is that of 2.0.
There is no build script for the master: it was made once (copy of the 2.0 definition, patches applied on an
unlocked instance, `definition.updateFromNode`; `matchCurrentDefinition` on that instance fails in H22.0.368 with
"Network box save failed", and a new instance fails to cook in the session that built it but cooks in a new
process). Change the network in Houdini or through HOM on the definition, then `master_hda.py . hips` + gate.
Deleted on the owner's choice (not in git, gone): `hda/bldg_building_generator.hda` (2.0; its source went the same day, see below), `bldg_building_generator_1.0.hda`, `bldg_native_modules.hda`,
`hda/backup/`, `_generator_dev.hip`, `Assets/Houdini/temp/`, `Assets/Blender/temp/`, the 288 viewport captures of
2026-11-24 in `renders/<asset>/` (only `renders/med_tavern/native` and `renders/med_herbal_store/native` remain;
the other 12 buildings have no Houdini capture of their current state), `tools/hip_native.py` + `.json`,
`tools/hip_relink.py`, `tools/pilot_native_*.py`, `native/modules.py`, `native/patches.py`,
`docs/hip_native_report.json`, `docs/pilot_native_window.json`. Sections below that name them tell history.
Second cleanup the same day, on the owner's "Xoá mã cũ" (tracked files `git rm`'d, staged, not committed; git
history is the archive): the 2.0 source `hbuild/generators/` (`build.py`, `spec.py`, 57 `vex/*.vfl`), `hbuild/net.py`,
`conventions.py`, `parms.py`, `hda.make_hda`, `tools/game_export.py`, `tools/bake_asset.py`, `tools/tests/`, the
`hb.py` commands generator / asset / regress / selftest / docs (hb.py keeps env, validate, netdump, apicheck,
inspect), and 40 files of `diagnostics/` (weld / bevel / QA-chain diagnosis scripts, `full_round.sh`,
`gr_pipeline.sh`). Kept in `diagnostics/`: the scale audit, snapshots, `run_capture.py`, `blender_full_round.sh`.
The in-hip export module is now `hbuild/hip_export.py` (it holds `MATS`). `tools/game_export.json` stays (take
overrides, triangle budget).
Kingdom: `TDGAssets/Tools/Kingdom/export_hip_buildings.py` lost `--build-hda` and reads the hips with the master
(it also resolved `AIAssistent/tools` from the Assets root, wrong since the regroup; now from `__file__`);
`build_kingdom_map.py` no longer builds a generator. Tested into a scratch folder only (goth_chapel 34934
triangles = the existing blockout; med_herbal_store 9051 against 7822, the building changed).
OPEN, my mistake: I also deleted `TDGAssets/SourceAssets/KingdomBlockout/_generator/` (the 2.0 copy that export
built; untracked, gone) although the 17 `KingdomBlockout/<asset>/blockout.json` manifests name it as
`generator_hda`. `audit_paths.py` therefore FAILS with 17 "missing manifest resource". The manifests were not
edited (they record the export of 2026-11-24 from 2.0). The fix that keeps them true is to re-export the Kingdom
blockouts from the master hips (`build_kingdom_map.py` with `force_export`, or `export_hip_buildings.py`), which
changes the medieval blockout meshes (new doors, roof courses, interior kept: heavier) and needs a re-import of the
Kingdom map: the owner's decision, not taken.

## Native hips, fixes of the Unreal review, Assets by software (2026-11-26)

Superseded the same day by the master HDA (section above): the hips are locked again and `hip_native.py`,
`hip_relink.py` and `hda/bldg_native_modules.hda` no longer exist. What the fixes are still holds.
Owner's instruction of this day: do NOT patch the old generator / export scripts for fixes; update the hip in the
native pattern and fix there. So the 14 medieval hips (`Assets/Houdini/hip/med_*.hip`) are written by
`hython tools/hip_native.py <Assets/Houdini> <asset>`: the generator instance is UNLOCKED in the hip and carries,
each behind a spare toggle on the instance: native window and door bays (`native_w`, `native_d`; sub-HDAs
`bldg::wall_bay` + `bldg::window` in `hda/bldg_native_modules.hda`), `canopy_cut` (a canopy is cut around a wing
by a per-piece Boolean subtract), `roof_courses` (with `roof_tiles` 0 the roof is laid in stepped courses:
For-Each roof plane, Divide bricker, PolyExtrude, tilt), `keep_interior` (skips `bevel_reunion`, the shell's
self-union, which removed floors and inner walls), `game_tail` (output 2 with `export_mode` 1: hidden faces culled
but rooms kept, triangulated with Avoid Small Angles). Door size follows `tools/hip_native.json` (68 % of the ground
storey, under plates and canopies) and is written to the preset. A weld tolerance is searched per hip and kept on
the instance; numbers in `docs/hip_native_report.json` (14 of 14 pass the gate; med_craft_guild_hall,
med_toolmaker_workshop and med_normal_house_c needed `keep_interior` 0, the last also the VEX window / door).
`hython tools/hip_relink.py <Assets/Houdini> [asset] [--render]` re-saves hips against the HDAs of the current
folders and builds the in-hip export (take `game`, `/obj/<asset>_game_fbx`, `/out/export_<asset>_game`) that writes
`TDGAssets/SourceAssets/HBuildGame/<asset>/SM_<asset>.fbx`. Not done: Unreal import (the owner's editor was open),
the gothic hips (still the locked HDA), `tools/game_export.py` (unchanged: its `remove_hidden` still drops the
interior, an edit of `game_export.json` was refused). `hb.py asset` and `full_round.sh` write locked-HDA hips over
native ones: do not run them on the medieval assets. Review captures: `Assets/Houdini/renders/<asset>/native/`.
Starting Houdini's GUI with a scratch folder full of `.py` files as working directory crashed it at start-up
(exit 139): launch captures from `Assets/Houdini`.

## Reference hips and generator review (2026-11-26)

`Assets/SampleHips/AllHipFIles/` holds 109 lesson hips (`.hiplc`) of a procedural house course; the last one,
`118 ...hiplc`, is the whole `jingtian::house` asset with its sub-HDAs embedded. The owner named it as the
reference for how the building generator should be modelled (native SOPs, sub-HDAs, inputs per part). Compared
with it on 2026-11-26, read-only: the generator emits its parts as boxes from VEX (153 emitter calls, no
PolyExtrude / PolyExpand2D / Clip / UV node, no sub-HDA, one input) and spends about 85 nodes on weld, repair and
QA. Nothing was changed. Loading a `.hiplc` puts hython into limited-commercial mode: never save from such a
session. An HDA instance has 0 children in hython until `node.syncDelayedDefinition()` is called.

## Topology rules (2026-11-26)

The owner supplied `AIAssistent/Topology.pdf` (ebook on topology and hard-surface modelling, Blender, 122 pages)
as the reference for topology. The project's rules drawn from it are in
`AIAssistent/skills/design-hda-building/references/topology-rules.md`: level A (flat, hard) / level B (curved,
subdivided, sculpted), polygon types, localized topology, poles, bevels, Booleans, manifold, curved surfaces,
export checklist, Blender -> Houdini node table, what mesh QA already counts, and where the generator deviates.
SKILL.md, implementation-contract.md and hybrid-sop-workflow.md point to it and it wins over them on bevel,
Boolean and weld. No code or QA limit was changed. The PDF cannot be opened by the Read tool here (over 20 MB, no
pdftoppm): text with `pdftotext -layout` (Git Bash), figures by carving the embedded JPEGs.

Topology check (same day): `AIAssistent/tools/hbuild/topoqa.py` + `hbuild/vex_topo/*.vfl` count the rules mesh QA
did not (n-gons / triangles / poles on curved faces, sliver and zero-area triangles after triangulation, uneven
density, bevel strips of uneven width, points in the middle of a straight hard edge). It runs on any SOP from
outside (temporary `/obj/_topoqa`), so the generator HDA was not rebuilt. Thresholds `tools/topo_qa.json`;
`hython tools/topo_report.py <Assets> [preset]` writes `docs/topology_qa.json` (stages "pieces" and "high"),
`--hip/--sop` checks any node, `--selftest` runs 8 shapes with known answers. Listed only, no gate reads them.
Only med_tavern has been measured. Finding to act on: the exporters triangulate with Divide defaults, which
makes zero-area triangles from faces with a point on an edge (76 on med_tavern HIGH); `avoidsmallangles` avoids
them but the exporters were not changed.

## Pilot: native window bay (2026-11-26)

Superseded the same day by the native hips (section above). The pilot's own hip and library were moved to
`Assets/Houdini/temp/pilot_superseded/` (the library defined the same node type names as
`hda/bldg_native_modules.hda`); `tools/pilot_native_window.py` is kept as a record only. What follows is the
state of the first trial:
A trial, not adopted: the generator HDA, the presets and the 17 hips are unchanged.
`AIAssistent/tools/hbuild/generators/building/native/` builds two sub-HDAs from SOPs (Grid, PolyExtrude inset,
Split, Dissolve, Box, Match Size; VEX only for rules): `bldg::wall_bay::1.0` (one closed wall bay with a real
opening, 16 faces; output 1 = the opening face) and `bldg::window::1.0` (input 0 = opening face, input 1 =
optional geometry that replaces frame + glass; frame, bars and glass are one closed solid).
`hython AIAssistent/tools/pilot_native_window.py Assets [preset]` writes `Assets/hda/pilot/bldg_native_modules.hda`
and `Assets/hip/pilot/<preset>_native_w.hip` (an UNLOCKED generator instance with the native bay in MOD_W behind
the spare toggle `native_w`, plus `/obj/native_modules_demo`) and the numbers in
`AIAssistent/docs/pilot_native_window.json`; `python AIAssistent/tools/pilot_native_capture.py Assets` captures
both builds into `Assets/renders/<preset>/pilot_native_w/`.
Result on med_tavern (VEX -> native): pieces per bay 14 -> 4, LOW faces 7135 -> 5788. Through the generator's
weld the outcome depends on `weld_inflate`: at the preset's 0.3 mm the wall union fails and every bay is
bevelled alone (tris +8 %, creases +15 %); at 0.2 mm it holds (creases 5272 -> 4079, tris -1.2 %, unbevelled
12 -> 13, but 2 non-manifold + 2 z-fight faces, so the gate would fail). The weld chain, not the module, decides
the QA numbers. Two things learnt: points left on the outer edges of a bay (a lattice over the wall face) stop
the union from stitching building corners; PolyExtrude with a NEGATIVE inset moves the front faces outwards over
the ring it makes (use a positive inset from the outline instead).

## Blender pipeline test (2026-11-25)

A second, separate asset flow next to hbuild: a building written as Python and built, baked and exported by
Blender in background mode. Blender is `E:/Blender/blender.exe` (5.3.0; numpy and OpenImageIO inside, no Pillow).
Code: `AIAssistent/tools/blender/` (`blib/` library, `bakery/` = the Food Shop / Bakery of concept sheet 04).
Results: `Assets/blenders/test/` (`bakery_gameready.blend`, `export/SM_Bakery.fbx|.glb`, `textures/`, `renders/`,
`ref/`); scratch and the procedural source blend: `Assets/temp/blender/bakery/`; numbers:
`AIAssistent/docs/blender_bakery_report.json`. Method, commands and limits: `AIAssistent/docs/blender_pipeline.md`.
Low-poly only with authored UV islands; detail is baked from procedural Cycles materials (bevel shader + bump),
no sculpt. Not imported into Unreal yet; no LODs.

## Unreal review project content (2026-11-24)

`TDGAssets` holds: `/Game/HBuildGame` (game meshes of the 14 medieval presets with the tiling materials; startup
map `/Game/HBuildGame/Maps/L_HBuildGame_Review`, one 60 m spot per building), `/Game/Kingdom` (city blockout with
the 17 buildings re-exported on 2026-11-24, flat colours) and `/Game/DreamDemo` on its map `L_Kingdom_Main`,
third-party `Stylized_Village` / `Stylized_Forest` (used by Kingdom and DreamDemo) and template content.
Removed on 2026-11-24 at the owner's request: `/Game/HBuild`, `/Game/Levels/NewMap`, `/Game/HBuildToony`,
`/Game/Toony_Tiny_RTS_Set_UE5`, `/Game/Medieval15`, `/Game/CatalogShared`, `SourceAssets/HBuild`,
`RenderTests/HBuild`, `Tools/HBuild/import_render.py` / `run_batch.py` / `atlas.json` / `layout.json` /
`diag_shadow.py`. Sections below that mention them are history.
Refresh the buildings: `python TDGAssets/Tools/HBuild/run_game_batch.py` (export + import, ~100 s each). Refresh
Kingdom: `hython TDGAssets/Tools/Kingdom/export_hip_buildings.py <repo>/Assets --build-hda`, then the same with
`--assets <name>` per building, then `build_kingdom_map.py` in the editor, then
`bash TDGAssets/Tools/DreamDemo/build_all.sh` (the Kingdom tool respawns the lighting DreamDemo tags).
Open points: game-variant QA has a few blocking faces on five buildings; part of some roof slopes is tagged as
bevel (lighter in Unreal). Both in `AIAssistent/docs/review_log.md`, last section.

## Layout before 2026-11-24 (superseded)


Repository: `E:/Repos/mythic-forge`. Prefer paths relative to the repository or
the script's `__file__`; do not rely on the shell's working directory.

| Purpose | Current location |
| --- | --- |
| Main game project and C++ code | `ThreeDreamGolems/ThreeDreamGolems.uproject`, `ThreeDreamGolems/Source/` (renamed from `ThreeDreamingKnights` on 2026-11-12; modules are `Golem*`, content is `/Game/Golem`) |
| Gothic HDA authoring | `Assets/hda_gothic_building/` |
| Medieval HDA authoring | `Assets/hda_medieval_building/` |
| Houdini reference assets | `Assets/hda_samples/AllHDAs/`, `Assets/hda_samples/AllHipFIles/` |
| Source skill ZIP | `Assets/skills/design-hda-building.zip` |
| Modular Houdini 22 skill ZIP | `Assets/skills/design-hda-building-modular-houdini22.zip` |
| Installed building skill | `.agents/skills/design-hda-building/SKILL.md` |
| Gothic Substance sources and exports | `Assets/texture_gothic/`, `Assets/texture_gothic/exports/` |
| Fountain reference | `Assets/3d_central_fountain/` |
| Unreal asset review project | `Assets/_render/TDKProps.uproject` |
| Review scripts, imported sources and results | `Assets/_render/Tools/`, `SourceAssets/`, `RenderTests/` |
| Day/Night/Dream visual demo (art define H) | `Assets/_render/Tools/DreamDemo/README.md`; assets `/Game/DreamDemo`; map `/Game/Kingdom/Maps/L_Kingdom_Main` |
| Unreal composition project | `Assets/_composition/TDKKingdomMap.uproject` |

`HoudiniWorkspace/gothic_building` and `HoudiniWorkspace/medieval_building` moved
to the two `Assets/hda_*` folders. `HoudiniWorkspace/samples` moved to
`Assets/hda_samples`. `SubstanceWorkspace/src` moved to `Assets/texture_gothic`.
The old root `TDKProps/` and `TDKKingdomMap/` directories moved to `_render` and
`_composition` under `Assets`. Those old filesystem paths are superseded.

The `.uproject` filenames, Unreal C++ module names and `/Game/...` package paths
remain valid. A source authoring HDA and a copy in
`Assets/_render/SourceAssets/Houdini/<family>/` have different roles; confirm the
intended workflow before publishing one over the other.

## Active Medieval workflow

Read `Assets/hda_medieval_building/AGENTS.md`, `README_VI.md` and `analysis.md`.
At the start of the current 2026-11-02 modeling task that source directory
contained only `medieval_building.hip`; the previously documented
`house_rebuild/function_refactor/` tree, asset definitions and preset files were
absent. Do not treat the earlier memory entry as proof those files still exist.
The intact HIP contained the 18 native `F_*` functions, typed local arguments,
declared geometry inputs and shared aperture/cutter streams. Their public
outputs and input ordering remain intact. Only caller bindings read
`CTRL_BUILDING`; do not add hidden controller dependencies inside functions.

The working scene remains `medieval_building.hip`, object
`/obj/medieval_building`. `scripts/update_model.py` updates named native nodes
and uses `sources/vex/`; it does not generate the mesh in Python.
`build_hda.py` is the public config/load/package API. The new portable asset is
`asset/medieval_house_layout.hda`, type `mythic::medieval_house::3.0`.
The starting HIP is retained in `backup/before_layout_20261102/`.

`manifest.json` maps the 15 supplied concept sheets to full JSON configs in
`datasets/`; a separate baseline and three validation-group manifests are also
provided. Two NormalHouse C sheets have identical bytes and are distinguished
by canopy/balcony preset choices. Native reference kits add four square guild
turrets, a Boolean furnace aperture, hollow industrial flue and supported hoists.
They are selected through explicit facade override slots. Bespoke emblems,
vegetation, fire simulation, the forge bell and unique props remain simplified.

The graph now aligns facade bays across floors, reserves frame/shutter
clearances, uses deterministic facade-module placement, short knee braces,
gable trusses and corresponding interior wall frames. Roof ridge axis and
rectangular/arched window controls are implemented. Controller and local
function ranges agree for the larger referenced buildings.

Use `scripts/check_configs.py`, `scripts/check_portable.py`, and
`scripts/bake_variants.py --no-render --resolution 4096`. Native UV Layout,
triangulation and semantic bevel produce low/high geometry; Copernicus bakes
actual DirectX/MikkT normals using temporarily separated connected parts.
Run `scripts/render_variant.py <id>` in a separate process. Mantra has no render
license, and mixing Copernicus with OpenGL in one process triggered an AMD
driver crash. Do not infer render or Unreal status from a successful cook.

New review exports: `Assets/_render/SourceAssets/Medieval15/`; Unreal tools:
`Assets/_render/Tools/Medieval15/`; reports/screenshots:
`Assets/_render/RenderTests/Medieval15/`. Target map:
`/Game/Medieval15/Maps/L_Medieval15_Review`. Materials use constant base colors
and high-to-low normal maps, with no albedo textures or SkyTown dependency.
Keep historical run reports unchanged; current results have independent hashes.

The Gothic authoring folder also contains only `gothic_building.hip` in the
current workspace. Its former Python builder is absent; the path audit now
requires the actual retained HIP source instead of that unavailable entry point.
Legacy generators/export copies in the review project are retired with the old
Gothic/Medieval/SkyTown review assets. This does not regenerate Gothic geometry.

## Versioned Medieval modular review — 2026-11-03

`output/modular_rebuild_v2/` contains a separate review package for the selected
Medieval authoring HIP. The original HIP/HDA, builder, schema, 16 JSON files and
VEX sources retain their recorded hashes. This output has not been promoted over
the authoring source or published into Unreal.

The new SOP HDA is `asset/medieval_building_modular.hda`, type
`mythic::medieval_house::4.0`. It retains the 18 typed native functions through
an explicit path migration, composed as 19 modules in 7 real stages. The public
entry is `build_hda.py`; factories, registry and audits are in `hda_builder/`.
`module_graph.json` comes from the same registry used by the builder. Nested
stage/module definitions are bundled into the main HDA; a relocated copy cooks
and responds to width changes without importing authoring scripts.

All 15 original variants plus a separate baseline have fresh cook, BGEO, HIP,
hero renders and reference/before/after comparisons. Graph audit and 17
regressions cover real connectors, window/host/frame/dressing recook, UV tiling,
determinism, invalid inputs, ranges and safe reruns. Pure-refactor parity was
recorded before deliberate duplicate/degenerate face cleanup and sloped UV fixes.
The cleanup Blast must use `grouptype=prims`; automatic group guessing removed
adjacent valid roof faces in a diagnostic run. Final results require preserved
valid surfaces and dimensions, zero exact duplicate/degenerate polygons, finite
UV/normals and unobstructed aperture rays. Preview/checker rendering uses one
hython process per image because changing models in one Vulkan context crashed.

Optional added UI controls are documented in `extension_schema.json`; original
datasets remain byte-identical. Arbitrary roof-junction graphs and T/courtyard
footprints are unsupported; the original body-trim roof grammar is retained.
Normal maps need rebaking for the corrected UVs. General all-angle roof/support,
collision/LOD, interior walkability and Unreal bake checks remain separate from
the measured geometry gates. See `evaluation.md`, `variant_mapping.json`,
`graph_audit.json` and `results/final_summary.json` in the package.

The 2026-11-03 repository static path audit reports 47 missing resources in two
pre-existing retired review manifests (Gothic FacadeReview and Medieval material
exports). The new audit is stored in the modular package's results; the older
`tools/path_audit_report.json` is retained as historical evidence. Package-local
syntax, dataset, module DAG, image and original-source integrity checks pass.

## Medieval roof / HIGH / GUI review — 2026-11-03

The follow-up review is `output/roof_high_gui_v3/`, with HDA
`mythic::medieval_house::4.1` in `asset/medieval_building_modular.hda` and scene
`scenes/medieval_building_roof_high_v3.hip`. It supersedes v2 for roof/HIGH
review only; the authoring HIP/HDA and all 16 source datasets remain unchanged.

For this workflow the user requires published previews to be screenshots from
the actual Houdini GUI, including HIGH geometry. Do not substitute hython +
OpenGL ROP images. Hython remains suitable for graph construction, geometry
cook/export and tests. `gui_bootstrap.py`, `gui_review.py` and
`capture_gui_batch.py` use a separate visible Houdini session and native window
capture. Viewport crops come from the same captured Houdini window pixels;
never capture the desktop or other applications. Restore a minimized window
before applying a review configuration to avoid a stale captured frame.
Explicitly reload/prefer the current bundled HDA after it changes, and compare
the GUI geometry position hash to the validated export; matching primitive
counts alone cannot detect stale cached helper definitions.

The v3 graph has 22 real modules in 7 stages and no Python SOP. Roof profiles
are skinned separately per role, then native Boolean roof volumes establish the
visible top domain. Dormer height/depth/cutter follow the host roof; dormer and
solid canopy roofs have tiles. Canopy tiles must be placed on source quads
before Boolean clipping changes them to ngons. Fabric awnings keep fabric.
The site module consumes actual balcony geometry through its declared
`overhead_access` input. Fabric awnings project at least 45 cm beyond its front
edge, and their posts/arms recook with balcony depth. The dedicated clearance
check covers all 8 awning-enabled configs and a 35 cm balcony-depth change.

`preview_quality` is visible at the top of the public UI and defaults to HIGH.
Public SOP outputs: 0 selected, 1 LOW, 2 HIGH. HIGH uses native PolyBevel on
appropriate orthogonal members with limits based on local edge lengths; avoid
beveling arbitrary Boolean polygons (a diagnostic version produced NaNs).
Both branches have separate BGEO exports and exact-face cleanup.

All 15 variants plus baseline passed the current roof/canopy, finite P/UV/N,
duplicate/degenerate and LOW/HIGH geometry gates. The 17 regression checks,
actual graph audit and relocated HDA-only portability test passed. Original
29-file hashes and byte-identical datasets are checked separately. Review
images and limits are in `review.html`, `evaluation.md` and `results/`.
HIGH is bevel geometry, not sculpted surface detail or final textures. Normal
rebake, Unreal bake/reimport, collision/LOD, interior walkability and arbitrary
T/courtyard roof graphs remain outside the completed checks.

## Runtime and checks

Installed Houdini observed during this review: `E:/SideFX/Houdini 22.0.368/`.
Its Python is `python313/python.exe`; Houdini CLI is `bin/hython.exe`.
The bare `python` command currently resolves to the Windows Store alias, so use
the installed executable explicitly if a normal Python environment is absent.
Both asset review `.uproject` files declare Unreal Engine `5.8`; the directory
refactor does not rename their projects or modules.

Run the static audit from any directory:

```powershell
& 'E:/SideFX/Houdini 22.0.368/python313/python.exe' -X utf8 E:/Repos/mythic-forge/tools/audit_paths.py
```

The audit checks source syntax, retired paths, resolved source roots and active
JSON/config files. Historical reports, checkpoints, archived authoring copies,
third-party plugins and generated Unreal files retain their original paths.
Do not rewrite their hashes or treat old successful runs as new validation.
Houdini HIP/HDA and Unreal binary assets need separate runtime checks for
embedded absolute paths; static validation cannot certify those dependencies.

## Path review completed 2026-11-02

`tools/audit_paths.py` passed for 272 Python files, 1,376 JSON files, 129 active
manifests, 183 resolved source roots and 290 manifest resource paths. Both
exporters and importers now treat mesh manifest `file` values as relative to
the repository root, including the `Assets/_render/` prefix.

`tools/audit_houdini_paths.py` passed in Houdini 22.0.368 for the two authoring
HIP scenes and five HDA instances. In `medieval_building.hip`, 48 broken texture
paths were changed to `$HIP/assets/textures/...`. The saved scene was reloaded;
all 424 node records, their connections and all other parameter values matched
the pre-edit snapshot. No geometry cook or render was forced.
The original scene is preserved in
`Assets/hda_medieval_building/backup/path_refactor_20261102/medieval_building.hip`.
The HDA definitions were inspected without saving changes to them.

Reports: `tools/path_audit_report.json`, `tools/houdini_path_audit_report.json`
and `tools/houdini_texture_path_repair.json`. Rerun the Houdini check in a separate
process, not inside the artist's GUI session:

```powershell
& 'E:/SideFX/Houdini 22.0.368/bin/hython.exe' E:/Repos/mythic-forge/tools/audit_houdini_paths.py
```

The active Medieval manifest's 8 representative configs passed the skill's
structural validator; it still reports the documented absence of `simple`
complexity coverage. All 24 compatibility presets remain present. Unreal editor
and binary `.uasset` reimport metadata were not validated in this path review.
Export manifests retain the hashes/version of their original export runs:
the SkyTown export scene hashes already differed from the current authoring HIP
before the texture-path repair. Do not replace these hashes with the new HIP
hash as if a new export or geometry verification had occurred.

## hbuild building generator (houdini-procedural-builder flow) — 2026-11-07

Branch `hbuild/building-generator`. A new, separate rebuild: the two original authoring HIPs
(`Assets/hda_medieval_building/medieval_building.hip`, `Assets/hda_gothic_building/gothic_building.hip`) are
read-only inputs; their sha256 are in `AIAssistent/docs/original_hip_hashes.json` and were re-checked after the work.
Project root of this flow is `Assets/`: `tools/` (hb.py + `hbuild/`, source of truth: Python + `.vfl`),
`hda/bldg_building_generator.hda` (type `bldg::building_generator::1.0`, one generator for medieval and gothic,
all presets embedded), `presets/*.json` (14 medieval + 3 gothic), `specs/*.md`, `hip/<asset>.hip`,
`renders/<asset>/` (GUI viewport screenshots + `compare_rN.png`), `docs/` (`building_generator.md`,
`hou_api_notes.md`, `source_analysis.md`, `review_log.md`). Outputs: 0 selected, 1 LOW, 2 HIGH (PolyBevel only on
hardsurface parts; walls/roof planes flat for Substance Designer).

Previews: no ROP/Karma/Mantra. `tools/hgui/capture_batch.py` starts one fresh Houdini GUI per asset
(`HOUDINI_PATH` hook `tools/hgui/houdini_path/scripts/456.py`, `HOUDINI_PACKAGE_SKIP=1`) and flipbooks the
SceneViewer; capturing many assets in one GUI session crashed, and `hou.exit()` from a deferred callback
segfaults, so the hook hard-exits. Git refuses this repo without `-c safe.directory=E:/Repos/mythic-forge`
(different owner SID); jobs pass it per command instead of changing global config. Houdini's own python has a
broken PIL, so compare sheets are built outside Houdini (`tools/compare_sheet.py`, Pillow).

References (`Assets/img_refs/`, reorganised by the user 2026-11-08): `medievals_refs/` = building concept sheets
(one preset each), `medievals_moodboard/` and `gothics_moodboard/` = mood/style only. Gothic has no building
concept sheets: the three gothic presets are style studies from moodboard images (`"ref_kind": "moodboard"`).

hbuild fixes 2026-11-08: OUTPUT / roof_clip pulls wall-mounted parts (timber, cornice, pilaster, sign, gable
triangles) 3 cm under pitched roofs near eave / verge (`tools/check_roof_poke.py` -> none left on all 17;
med_tavern only has windows standing 0.3 m above its lean-to). `interior = 1` on all presets: floor slabs,
ceiling, switchback stairs with Boolean holes (shell only, no furniture). Bake: `tools/bake_asset.py` ->
`TDGAssets/SourceAssets/HBuild/<asset>/` (LOW/HIGH FBX, DirectX normal 4096 via Copernicus, pieces isolated
by the generator's point i@piece; xyzdist-based piece transfer gave ~10% wrong texels). Unreal:
`TDGAssets/Tools/HBuild/import_render.py` (request `RenderTests/HBuild/request.json`) imports into
`/Game/HBuild/<asset>` and places LOW + HIGH in `/Game/Levels/NewMap` (Outliner folder HBuild/<asset>), captures
to `RenderTests/HBuild/<asset>/`.

## hbuild medieval scale fix — 2026-11-17

Unreal review found the 14 medieval hbuild assets too wide for their height and their timber too thin. Cause: the
concept sheets' plan labels span roof overhangs, awnings, wings and the yard, but the presets used them as wall
footprints; `timber_w` / `post_w` were one value for all. Reference is now the front view at the scale of its
own height label (ground -> chimney top); the sheets are not consistent between views.
`AIAssistent/tools/scale_audit.py` holds the measured pixel positions and draws concept vs. model at one scale
(`AIAssistent/diagnostics/`, git-ignored); `AIAssistent/tools/rescale_presets.py` holds the per-asset targets and
writes the presets. Generator parms added (default = old behaviour, gothic output unchanged): `ground_win_fit`,
`win_transom`, `sill_t`, `bay_w_side`. HDA and all 17 hips were rebuilt; the committed HDA had been older than
its `.vfl` sources. Artisan house and toolmaker workshop keep a 1.48x / 1.63x scale over their labels (the
labels give 2.2 m storeys). Details: `AIAssistent/docs/review_log.md` (Fixes 2026-11-17).

Second pass the same day (review of the rebuilt assets): the eave a front view shows is the lower edge of the
roof, so wall top and pitch are derived from eave edge + ridge; `vex/timber.vfl` was rewritten with butt joints
(no member through another, one corner post per corner, no doubled plates); verge boards were standing
`verge_w` above the roof on one rake of every gable (old sign bug, also on goth_chapel) and are now mitred
prisms under it; `pilaster_floors` keeps stone quoins on the ground storey. `AIAssistent/tools/check_timber.py`
counts overlapping timber, covered openings, glass above the eave edge and verge boards above the roof: run it
with `check_roof_poke.py` after any generator or preset change. Quick software previews are not evidence: use
the Houdini GUI captures (`tools/hgui/capture_batch.py` -> `Assets/renders/<asset>/`).

## hbuild clean joints, target look, Toony atlas — 2026-11-18

Review in Unreal showed loose cards, parts running into each other and saw-tooth edges. Generator toggle
`clean_joints` (on for the 14 medieval presets, off for gothic = unchanged output) makes parts closed solids
with real joints; new parms `quoin_h`, `ridge_boss`, `eave_beam`, `uv_mode`. `AIAssistent/tools/check_faces.py`
counts coplanar faces of different materials and loose cards. The stylised target (RTS kiosk) is approached
with heavy verge boards + ridge bosses, eave beams on corbels and quoin blocks, set in `rescale_presets.py`.
Unreal: `import_render.py` now builds material instances of `<dest_root>/_Shared/M_HB_Atlas` that sample patches
of the Toony Tiny RTS building atlas per material id (`TDGAssets/Tools/HBuild/atlas.json`);
`dest_root` and `map` come from `RenderTests/HBuild/request.json` (now `/Game/HBuildToony`,
`/Game/HBuildToony/Maps/L_HBuildToony_Review`). The older `/Game/HBuild` set on `/Game/Levels/NewMap` is the
untextured 2026-11-17 geometry. An open Unreal editor locks the uassets it has loaded: a second editor run
cannot replace them (import to another root, or close the editor). `diag_shadow.py` compares shadow methods on
one camera without saving anything.

## Workstation crashes during hbuild jobs — 2026-11-19

Three reboots while running the game-ready rebuild. Windows event 2004 named the cause: `hython.exe` committed
171 GB on this 64 GB machine. PolyBevel on the welded mesh of `med_toolmaker_workshop` placed vertices 670 km
away and the QA distance field (VDB, 2 cm voxels) voxelised that triangle. Thread count was not the cause.
Fixes: `high_finite.vfl` repairs any bevelled point outside the unbevelled bounding box, `qa_guard.vfl` removes
and counts runaway faces (`qa_runaway`) before the VDB, `bevel_edges.vfl` skips folded / degenerate edges.
`AIAssistent/tools/hbuild/polite.py` caps every Houdini process: hard memory limit by Windows job object (`HB_MEM_GB`,
default 24) and optional `HB_CPU_SHARE` (threads + Below Normal priority); `hb.py`, `qa_report.py`,
`bake_asset.py` and the GUI capture hook call it. Batch runs: `AIAssistent/diagnostics/gr_pipeline.sh` (one
preset per process, logs in `Assets/temp/hbuild/`). Try a new heavy node on one asset with
`AIAssistent/diagnostics/mem_diag.py` first.

## hbuild game-ready layer (generator 2.0) — 2026-11-19

`Assets/hda/bldg_building_generator.hda` is now type `bldg::building_generator::2.0` (1.0 kept as
`bldg_building_generator_1.0.hda`); all 17 hips were rebuilt on it. Folder GameReady, toggle `gameready`: on for
the 14 medieval presets (Boolean-welded shells, bevel on every hard edge, UVs recomputed after the bevel, vertex
normals, instanced roof tiles, QA branch OUT_QA), off for the three gothic presets (1.0 output). Mesh QA
(`tools/hbuild/meshqa.py`, `tools/qa_report.py`, `AIAssistent/docs/mesh_qa.json`) is NOT clean: the share of faces in
an error group fell but thousands remain (unbevelled, zero-area, face-to-face); see the table in
`AIAssistent/docs/review_log.md`. Previews per preset: `Assets/renders/<asset>/gameready_sheet.png` (+ `high_*.png`,
`uv_checker*.png`, `uv_layout.png`, `qa.png`), captured from the Houdini GUI. UV0 is a tiling / grain UV set
(overlapping by design), not a unique atlas. The Unreal bake / import still uses the 1.0 output
(`bake_asset.py`, `check_timber.py`, `check_faces.py` switch `gameready` off in memory); `/Game/HBuildToony`
holds the 2026-11-18 geometry.

## hbuild game-ready QA round 2 — 2026-11-22

The game-ready HIGH output is no longer "weld everything, then bevel". New module BEVEL in the generator: the
pieces of each part are welded into one solid (`s@solid`), every hard edge of those solids is bevelled (width
scaled where a part is thin: `bevel_fit`, `bevel_min_w`), then all solids are welded into one shell. Pieces grow
by `weld_inflate` (0.3 mm) before every union, because the Boolean does not join solids that only touch. New
VEX: `weld_solid`, `weld_inflate`, `weld_spike`, `weld_inline`, `weld_check`, `bevel_fill`, `_weld_shared`
(`AIAssistent/tools/hbuild/generators/building/vex/`). Mesh QA rule changed: a concave line where two different
solids cross is a crease (`qa_crease`, counted, not an error). QA totals of the 14 medieval presets fell from
54390 to 8190 but the gate (0 errors) is still not met, and open edges are new on med_forgehouse (428),
med_toolmaker_workshop (100) and med_weapon_guild (82). Table and open points: `AIAssistent/docs/review_log.md`,
section "Game-ready QA round 2". All 17 hips and `renders/<asset>/gameready_sheet.png` were rebuilt on
2026-11-22. Diagnostic scripts for this live in `AIAssistent/diagnostics/` (git-ignored): `chain_stat.py`
(defects after each weld node), `qa_edges.py`, `probe_nodes.py`, `try_bypass.py`, `qa_table.py`.

## hbuild production QA gate — 2026-11-24

Gate for the game-ready output: `python AIAssistent/tools/qa_gate.py Assets [--md]` reads `AIAssistent/docs/mesh_qa.json`
(written by `hython tools/qa_report.py . [preset]`) against `AIAssistent/tools/qa_gate.json`. State: 14 of 14
medieval presets pass (table and history: `AIAssistent/docs/review_log.md`, last two sections).
The QA counts errors only on faces seen from outside (`qa_seen.vfl`, ground plane included); hidden, thin,
coarse and crease are listed, not judged. BEVEL module order and the weld parms: `AIAssistent/docs/
building_generator.md`, "Production round".
Four passes are TUNED, not designed: med_artisan_house, med_toolmaker_workshop (`weld_tol` 0.0008),
med_mixed_shop (`weld_inflate` 0.0002), med_normal_house_c (`weld_sliver_w` 0.001) carry weld tolerances found
by `hython tools/qa_tune.py . <asset> [--write]`. They hold for one generator build: after ANY generator change
run the gate and tune the presets that fail. Other weld overrides in presets: med_forgehouse `weld_keep_parts`,
med_normal_house_c `weld_split_parts`, med_craft_guild_hall `weld_vary_parts` (all also in
`tools/rescale_presets.py`).
One command for a full round after a generator change (HDA, 17 hips, QA, captures, sheets, gate; ~40 min,
background, from `Assets/`): `bash AIAssistent/diagnostics/full_round.sh`. Diagnostics in `AIAssistent/diagnostics/`:
`blocking_dump.py <asset> [n] [-nb]`, `pieces_near.py`, `part_union.py`, `split_solids.py`, `try_grid.py`,
`try_fallback.py`, `try_piecevary.py`, `bevel_by_part.py`.
Known visual defect no QA class counts: hairline wall seams on med_weapon_guild and med_mixed_shop (wall part
welded piece by piece).

## hbuild game pipeline (Houdini -> ZBrush -> Substance Designer -> Unreal) — 2026-11-23

Owner decisions of 2026-11-22: game meshes use tiling + trim materials (no baked atlas per building); ZBrush is
driven by a scripted bridge with a basic demo sculpt and the owner may edit the saved `.ZTL` files; test building
`med_tavern`; preset palette kept (textures are neutral tint maps multiplied by the preset colour in the engine).
Everything is described in `AIAssistent/docs/game_pipeline.md`. New places:
- `AIAssistent/tools/game_export.py` + `game_export.json`: game mesh = generator output 2 with `roof_tiles` 0,
  `bevel_div` 1, `interior` 0, `export_mode` 1 -> `TDGAssets/SourceAssets/HBuildGame/<asset>/`.
- `AIAssistent/tools/tilesculpt/` (`tiles.json`, `blockout.py`, `zbrush_run.py`, `zbrush_job.py`, `bake_tile.py`) ->
  `Assets/sculpt/<tile>/` (blockout, `.ZTL`, height / id maps; `*_high.obj` and `*.prev` are git-ignored).
- `AIAssistent/tools/substance/` (`materials/*.json`, `sd_run.py`, `render_material.py`, plugin `hbuild_sd_job`) ->
  `Assets/substance/<material>.sbs/.sbsar` and `TDGAssets/SourceAssets/HBuildGame/Materials/<material>/`.
- `TDGAssets/Tools/HBuild/import_game.py` + `game_materials.json` -> `/Game/HBuildGame`, captures in
  `TDGAssets/RenderTests/HBuildGame/<asset>/`.
ZBrush 2027 (`C:\Program Files\Maxon ZBrush 2027`) and Substance 3D Designer 16.0.3 have no headless mode: both
windows open while a job runs and the launchers close only the process they started. Designer started from inside
hython needs a cleaned environment. Run on med_tavern only: 17722 triangles after `remove_hidden` (faces not
visible from outside are dropped at export; the generator's `interior` 0 is not used, it caused open edges).
Chimneys have flues since 2026-11-23: `chimney_flue` / `chimney_flue_d` (roof chimneys, 14 medieval presets) and
`tower_<s>_flue` (med_forgehouse stack). The generator's final union now inflates every solid by its own distance
(open edges med_forgehouse 428 -> 11); QA totals of the 14 medieval presets 8190 -> 8039 (after the flues), gate still not met.

