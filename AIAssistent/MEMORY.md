# Project memory

Updated: 2026-11-24 (Asia/Saigon).

## Current layout (2026-11-24)

Repository: `E:/Repos/mythic-forge`. Prefer paths relative to the repository or the script's `__file__`; do not
rely on the shell's working directory.

| Purpose | Location |
| --- | --- |
| Main game project and C++ code | `ThreeDreamGolems/ThreeDreamGolems.uproject`, `ThreeDreamGolems/Source/`, docs in `ThreeDreamGolems/Docs/` |
| 3D workspace (artists review and fix by hand; tools write final results) | `Assets/`: `hip/`, `hda/`, `presets/`, `renders/`, `sculpt/`, `substance/`, `img_refs/`, `3d_central_fountain/`, `houdini_env.json`, `temp/` (git-ignored). No markdown, scripts or notes |
| Unreal asset review project | `TDGAssets/TDKProps.uproject` (was `Assets/_render`; project, module and `/Game/...` names unchanged). Import scripts `TDGAssets/Tools/`, exports `TDGAssets/SourceAssets/`, reports `TDGAssets/RenderTests/` |
| Assistant files | `AIAssistent/`: this `MEMORY.md`, `README.md` (index and commands), `tools/` (asset pipeline, was `Assets/tools`), `docs/` (was `Assets/docs`), `specs/` (was `Assets/specs`), `skills/` (was `.agents/skills`), `design/` (owner's `Dev.md`, `Overview.md` and briefs, were at the root), `repo_tools/` (was root `tools/`), `diagnostics/` (was `Assets/temp/scale_audit`, now tracked) |
| Root | only `AGENTS.md`, `README.md`, `.gitattributes` |

The tools take `Assets` as `<project_root>` and are run from it: `hython ../AIAssistent/tools/hb.py ...`,
`python ../AIAssistent/tools/qa_gate.py .`. What is outside the project root is resolved in
`AIAssistent/tools/hbuild/paths.py` (docs directory, Unreal project; `HB_UNREAL_PROJECT` overrides the latter).
`docs/mesh_qa.json` is written to `AIAssistent/docs`. Game meshes and bakes go to `TDGAssets/SourceAssets`.
`python AIAssistent/repo_tools/audit_paths.py` checks the layout and flags any `Assets/_render|tools|docs|specs`
reference in code or active manifests as retired.
Sections below written before 2026-11-24 keep the paths of their day where they tell history.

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

