# Repository working context

Everything an AI assistant writes for itself or needs to read first lives in
[AIAssistent/](AIAssistent/README.md). Read [AIAssistent/MEMORY.md](AIAssistent/MEMORY.md)
before working in this repository: it records the current layout, active entry
points and validation limits. Update it when these facts change.

## Layout (2026-11-24)

| Folder | What it is | Who works there |
| --- | --- | --- |
| `ThreeDreamGolems/` | the game (Unreal project, C++ and its `Docs/`) | game code |
| `Assets/` | 3D workspace only: `hip/`, `hda/`, `presets/`, `renders/`, `sculpt/`, `substance/`, `img_refs/`, `3d_central_fountain/` | artists review and fix here by hand; tools write their final results here |
| `TDGAssets/` | Unreal asset review project (`TDKProps.uproject`); it was `Assets/_render` | artists and the import tools in `TDGAssets/Tools/` |
| `AIAssistent/` | `tools/` (asset pipeline: generator source, QA, export), `docs/`, `specs/`, `skills/`, `design/`, `repo_tools/`, `diagnostics/`, `MEMORY.md` | the assistant |

Keep `Assets/` free of markdown, scripts and assistant notes. No markdown at the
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
Tools take the 3D workspace as their project root and run from it:

    cd Assets
    hython ../AIAssistent/tools/hb.py generator --hda hda/bldg_building_generator.hda --presets-dir presets
    python ../AIAssistent/tools/qa_gate.py .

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
