# Repository working context

Everything an AI assistant writes for itself or needs to read first lives in
[AIAssistent/](AIAssistent/README.md). Read [AIAssistent/MEMORY.md](AIAssistent/MEMORY.md)
before working in this repository: it records the current layout, active entry
points and validation limits. Update it when these facts change.

## Layout (2026-11-26)

| Folder | What it is | Who works there |
| --- | --- | --- |
| `ThreeDreamGolems/` | the game (Unreal project, C++ and its `Docs/`) | game code |
| `Assets/` | 3D workspace only, one folder per software: `Houdini/` (`hip/building_master.hip`, `hip/fortification_master.hip`, `presets/`, `presets/fortification/`, `renders/`, `SampleHips/`, `houdini_env.json`), `ZBrush/` (tile sculpts), `SubstanceDesigner/` (`.sbs`, `.sbsar`), `Blender/`, `Maya/` (Maya project since 2026-12-01: `workspace.mel`, `scenes/buildings/<building>.mb`); since 2026-12-04 also the folders of the pipeline standard: `data/` (`standards/standards.json`, `standards/palettes.json`, `kit/kit_manifest.json`, `presets/med_*.json` = the buildings since 2026-12-14), `kit/` (`source/<kit_id>/`, `source/med_town/med_town_blockout.hip` = the kit scene, `export/<kit_id>/`), `Houdini/otls/` (expanded HDAs `kt_<component>.hda/`, `_backup/` ignored by git), `Houdini/tests/`, `Houdini/hbuild.json` (where `hb.py edit` writes); plus `img_refs/` (concept sheets, no software) | artists review and fix here by hand; tools write their final results here |
| `TDGAssets/` | Unreal asset review project (`TDKProps.uproject`); it was `Assets/_render` | artists and the import tools in `TDGAssets/Tools/` |
| `TestNewPipeline/` | a self-contained TEST of the pipeline standard, asked for by the owner on 2026-12-06: one gothic fantasy archetype (`kt::sky_rotunda`) with three presets (simple, normal, complex), in the document's own folder tree (`data/`, `kit/`, `houdini/otls`, `tools/`, `docs/`, `unreal/SkyCity` = its Unreal 5.8 staging project, `renders/`). Read `TestNewPipeline/README.md`. It is not part of the game's building pipeline (the game's gothic buildings stay dropped) | the assistant, on request |
| `TestNewPipelineP2/` | a second self-contained TEST, asked for by the owner on 2026-12-06: the generator of the 14 medieval buildings rebuilt on the pipeline standard (archetype `kt::med_house`, at 1.2 since the same day: towers, balcony, quoins, cornice; components `kt::wall_storeys`, `kt::slabs`, `kt::members`, `kt::tower_cap` plus copies of `kt::roof`, `kt::roof_tiles`, `kt::ridge`, `kt::kit_place`; 20 kits; presets converted from `Assets/Houdini/presets/med_*.json`), in the same folder tree as `TestNewPipeline/` (`unreal/MedTown` = its Unreal 5.8 staging project). Read `TestNewPipelineP2/README.md`. Since 2026-12-14 its content lives in the repository's folders (see "Asset pipeline": the kt pipeline) and the folder is waiting for `cleanup_plan.md` | the assistant, on request |
| `AIAssistent/` | `tools/` (asset pipeline: `kt/` = the building pipeline's tools, `hbedit/` = hbuild 0.2 for in-place HDA / hip edits, QA, export), `edits/` (ops files), `snapshots/` (text snapshots of HDAs), `docs/` (`docs/changelog/`), `specs/`, `skills/`, `design/`, `repo_tools/`, `diagnostics/`, `MEMORY.md` | the assistant |

Keep `Assets/` free of markdown, scripts and assistant notes. The one exception,
asked for by the owner on 2026-11-29: `Assets/ZBrush/README.md`, the artists' guide
(Vietnamese) to replacing a high-poly export after editing a `.ZTL`. No markdown at the
repository root except this file and `README.md`. Markdown that belongs to the
game (`ThreeDreamGolems/`) or to the Unreal review project (`TDGAssets/`) stays
with its project.

## Game

The game is **Three Dream Golems**. Its design, dev spec and milestones are
in `ThreeDreamGolems/Docs/`; read `ThreeDreamGolems/README.md` first.
The project, its modules, classes and content were renamed from Knight to
Golem on 2026-11-12 (milestone R0, see `ThreeDreamGolems/Docs/REFACTOR_REPORT.md`).
That rename covers the game project only.

The design is still a draft and changes often. The owner's latest exports are
`AIAssistent/design/Dev.md` and `AIAssistent/design/Overview.md`; they win over
the copies in `ThreeDreamGolems/Docs/`. Before milestone work, run
`python AIAssistent/repo_tools/sync_design_docs.py` and re-read what changed. Put
every design number in data so a changed draft is a data edit, not a code change.

## Asset pipeline

**Standard since 2026-12-04:** `AIAssistent/design/QUY_CHUAN_PIPELINE_BUILDING.md`
("Quy chuẩn pipeline building — Kinh thành", v1.0, the owner's document). The owner
ruled the same day that it replaces the decision of 2026-11-28 to drop HDAs: building
logic goes back into HDAs (components `kt::<component>`, archetypes on top, presets as
data, kit modules from Maya / ZBrush placed as instances, one file of standards). New
work follows that document.

**Buildings since 2026-12-14: the kt pipeline.** The owner asked on 2026-12-13 to fix the
defects of TestNewPipelineP2 and put that pipeline in place in TDGAssets. The 14 medieval
buildings are now made by `kt::med_house::1.3` and its components in `Assets/Houdini/otls/`,
from the presets `Assets/data/presets/med_*.json`, with the kit of `Assets/data/kit/` and
`Assets/kit/`, baked into TDGAssets (`/Game/KinhThanh`) by Houdini Engine. Read
`AIAssistent/docs/kt_pipeline.md` (layout, run commands, the roof frame, measurements) and
`AIAssistent/docs/changelog/`. The master hip `building_master.hip` below is retired as the
buildings' generator; it stays in the repository until `cleanup_plan.md` is carried out
(the Kingdom map still places its meshes). The fortification master hip is not affected.

**HDAs and hips are edited in place (since 2026-12-14, hbuild 0.2).** They are the source; nothing
regenerates them. Read first (`hython AIAssistent/tools/hbedit/hb.py inspect`), write the change as
an ops file in `AIAssistent/edits/`, apply it with `hb.py edit` (backup, snapshot before / after in
`AIAssistent/snapshots/`, one changelog line per change in `AIAssistent/docs/changelog/`, nothing
saved if an op fails). `Assets/Houdini/hbuild.json` sets these folders. One writer at a time: never
edit with hython a file a Houdini session has open. Deleting nodes needs the owner's OK. The skills
`houdini-procedural-builder` and `houdini-gameready-building` were rewritten for this
(`AIAssistent/skills/`, packages in `AIAssistent/skills/dist/`).

The owner's rulings of 2026-12-04 on where the document and the
repository disagreed (they win over the document's text):

- Content stays the medieval town of the art define; the document's Vietnamese citadel
  parts (its table 1.3) are examples and that table is to be rewritten for these parts.
- An HDA is authored by hand in Houdini (native SOPs, sub-HDAs) and the `.hda` is the
  source of truth, saved in the expanded (directory) form so that git can diff it. The
  document's rule 6.5 (Python + `.vfl` in `tools/hbuild` as the source) does not apply.
- Buildings reach Unreal through Houdini Engine in the staging project (`TDGAssets`),
  kit modules as instances, as the document says.
- Migration starts with ONE component as a trial (roof tiles of `med_tavern` as
  instances, measured in Unreal); the master hips are not touched until its numbers are in.
  That trial ran on 2026-12-04 / 05, and on 2026-12-05 the owner asked for the roof
  component next, then for the ridge module: `kt::roof::1.1` (roof volumes -> slabs, named
  roof planes, sockets, roof spaces), `kt::roof_tiles::1.1`, `kt::ridge::1.1` (the ridge
  kits on the roof's ridge sockets, by the 9-slice rule), the blockout kits `roof_tile_plain`
  and `ridge_seg_clay` / `ridge_half_clay` / `ridge_quarter_clay` / `ridge_end_clay` and the
  Unreal side are described, with the numbers, a changelog and what is open, in
  `AIAssistent/docs/kit_pipeline.md`. An HDA there is changed by editing it (in Houdini or
  through HOM) and saving a new version, not by regenerating it.

      python TDGAssets/Tools/Kit/run_kit_pilot.py      # kit import + Houdini Engine cook and bake + comparison map

The repository keeps its own folders; the document's tree maps onto them: `data/` ->
`Assets/data/` (`standards/standards.json`, `kit/kit_manifest.json`), `houdini/otls` ->
`Assets/Houdini/otls/`, `houdini/tests` -> `Assets/Houdini/tests/`, `kit/` ->
`Assets/kit/` (`source/<kit_id>/`, `export/<kit_id>/`), `tools/` -> `AIAssistent/tools/`.

What follows describes the master hip as it was until 2026-12-14 (retired for the buildings,
kept until the cleanup; the fortification hip works the same way and stays).
The old building generator and its pipeline are documented in
`AIAssistent/docs/building_generator.md` and `AIAssistent/docs/game_pipeline.md`.
Tools take `Assets/Houdini` as their project root and run from it:

    cd Assets/Houdini
    hython ../../AIAssistent/tools/master_hip.py . export [building]  # game FBX from the hip's own ROP
    hython ../../AIAssistent/tools/qa_report.py .
    python ../../AIAssistent/tools/qa_gate.py .

All the logic of the buildings is in ONE Houdini scene since 2026-11-28, the master
hip: `Assets/Houdini/hip/building_master.hip`. The owner asked for a hip used the
traditional way, not an HDA: the network is plain nodes in the subnet
`/obj/building/generator` (the native wall bay / window modules are subnets inside
it), edited in Houdini and saved with the hip. There is no `.hda` and no hip per
building. A building is a file `presets/<building>.json`, chosen in the tab
"Building" of the generator (defaults, then the values of the file); the same tab
saves the values back and exports the game FBX (`/out/export_building_game`, take
`game`). The Python behind the tab is the hip's session module (`hou.session.bldg_*`).
Tools open the hip read-only through `AIAssistent/tools/hbuild/master.py` and never
save it. Change the network in Houdini (or through HOM on the nodes, then save the
hip), then run the QA gate. Do not add a hip per building or a script that
regenerates the hip's network. The Python / VEX source of the old 2.0
generator was deleted on 2026-11-26; git history is its only archive. `hb.py` keeps
only read-only checks (validate, netdump, inspect, apicheck).

The gothic buildings of Fey were dropped by game design on 2026-11-28: no gothic
preset, hip or spec is kept in the building pipeline (14 medieval buildings and
`example_townhouse` remain), and the Kingdom map tools place no gothic building
(`TDGAssets/Tools/Kingdom/kingdom_place.py`: `PALACE = []`, the palace plot shows
its basic-shape stand-in).

The walls, towers, gates and the watchtower of the city are a SECOND hip of the same
kind since 2026-11-29, asked for by the owner as a hip of its own:
`Assets/Houdini/hip/fortification_master.hip`. Plain nodes in the subnet
`/obj/fortification/generator`, no HDA; a piece is a file
`presets/fortification/<piece>.json`, chosen in the tab "Fortification" (the Python
behind it is `hou.session.fort_*`); the kind "Ring" lays towers, gates and walls
along the curves of `/obj/fortification_ring`. It is documented in
`AIAssistent/docs/fortification_generator.md`. The same rules hold: edit the nodes
and save the hip, never a script that regenerates the network; keep it tidy (every
node in a box, a module read only at its `OUT_` null). Its tools:

    cd Assets/Houdini
    hython ../../AIAssistent/tools/fort_hip.py . qa [piece]       # counters, must all be 0
    hython ../../AIAssistent/tools/fort_hip.py . export [piece]   # game FBX from the hip's own ROP
    python ../../AIAssistent/diagnostics/run_fort_capture.py <piece>   # Houdini viewport captures
    hython ../../AIAssistent/tools/substance/render_material.py . castle_stone --size 4096   # its stone (also castle_paving, castle_trim)
    python ../../TDGAssets/Tools/HBuild/run_fort_batch.py [--pieces a,b]   # export + import into TDKProps, /Game/Fortification

Maya (2026-12-01, a trial asked for by the owner because of UV defects): `Assets/Maya` is a
Maya project and `AIAssistent/tools/maya/` reads the hip's game FBX into one scene per
building (UV sets `tiling` and `atlas`) and writes an FBX back. It is NOT a stage of the
pipeline: the trial's numbers and the recommendation (fix the UV rules in the hip, keep
Maya for hand work and the atlas) are in `AIAssistent/docs/maya_stage.md`. The UV check
is useful on its own:

    mayapy AIAssistent/tools/maya/uv_report.py              # UV defects of every game FBX, as numbers
    mayapy AIAssistent/tools/maya/maya_stage.py bake|export [building]

Follow `AIAssistent/skills/design-hda-building/SKILL.md` and its implementation
references when changing building sources. Preserve native SOP/VEX geometry and
existing parameter/preset contracts; directory maintenance is not geometry
regeneration.

## Paths

Resolve paths from `__file__` or an explicit project root
(`AIAssistent/tools/hbuild/paths.py` knows where `TDGAssets` and the docs are).
Keep the Unreal project and module names (`TDKProps`, `/Game/...`) unchanged when
only filesystem directories move. Do not edit third-party plugins or generated
Unreal output to repair source paths. Historical reports and review logs retain
their original paths and hashes; they are evidence of their recorded runs, not
current config.

Run `python AIAssistent/repo_tools/audit_paths.py` after path changes. This is a
static audit; report Houdini cook/render and Unreal editor checks separately
when executed.
