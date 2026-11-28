# Repository working context

Everything an AI assistant writes for itself or needs to read first lives in
[AIAssistent/](AIAssistent/README.md). Read [AIAssistent/MEMORY.md](AIAssistent/MEMORY.md)
before working in this repository: it records the current layout, active entry
points and validation limits. Update it when these facts change.

## Layout (2026-11-26)

| Folder | What it is | Who works there |
| --- | --- | --- |
| `ThreeDreamGolems/` | the game (Unreal project, C++ and its `Docs/`) | game code |
| `Assets/` | 3D workspace only, one folder per software: `Houdini/` (`hip/building_master.hip`, `presets/`, `renders/`, `SampleHips/`, `houdini_env.json`), `ZBrush/` (tile sculpts), `SubstanceDesigner/` (`.sbs`, `.sbsar`), `Blender/`; plus `img_refs/` (concept sheets, no software) | artists review and fix here by hand; tools write their final results here |
| `TDGAssets/` | Unreal asset review project (`TDKProps.uproject`); it was `Assets/_render` | artists and the import tools in `TDGAssets/Tools/` |
| `AIAssistent/` | `tools/` (asset pipeline: generator source, QA, export), `docs/`, `specs/`, `skills/`, `design/`, `repo_tools/`, `diagnostics/`, `MEMORY.md` | the assistant |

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

The building generator and its pipeline are documented in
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
hip), then run the QA gate. Do not bring back an HDA, a hip per building, or a
script that regenerates the network. The Python / VEX source of the old 2.0
generator was deleted on 2026-11-26; git history is its only archive. `hb.py` keeps
only read-only checks (validate, netdump, inspect, apicheck).

The gothic buildings of Fey were dropped by game design on 2026-11-28: no gothic
preset, hip or spec is kept in the building pipeline (14 medieval buildings and
`example_townhouse` remain), and the Kingdom map tools place no gothic building
(`TDGAssets/Tools/Kingdom/kingdom_place.py`: `PALACE = []`, the palace plot shows
its basic-shape stand-in).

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
