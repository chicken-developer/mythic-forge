# Repository working context

Everything an AI assistant writes for itself or needs to read first lives in
[AIAssistent/](AIAssistent/README.md). Read [AIAssistent/MEMORY.md](AIAssistent/MEMORY.md)
before working in this repository. Update it when the facts below change.

## Layout (2026-12-14)

| Folder | What it is | Who works there |
| --- | --- | --- |
| `ThreeDreamGolems/` | the game (Unreal project, C++ and its `Docs/`) | game code |
| `Assets/` | 3D workspace: `data/` (`standards/standards.json`, `standards/palettes.json`, `kit/kit_manifest.json`, `presets/med_*.json` = the 14 buildings), `kit/` (`source/<kit_id>/` = Maya `.ma`, sculpt `.blend`, blockout / base FBX; `source/med_town/med_town_blockout.hip` = the kit scene; `export/<kit_id>/` = the final FBX and the Houdini previews), `Houdini/` (`otls/` = the expanded HDAs `kt_<component>.hda/`, `hip/fortification_master.hip`, `presets/fortification/`, `renders/fortification/`, `tests/` = the last QA results of 2026-12-14 and `kit_gallery.hip`, `SampleHips/` = reference hips, ignored by git), `SubstanceDesigner/` (`castle_*.sbs`), `img_refs/` (concept sheets) | the owner, by hand; the assistant through the desktop |
| `TDGAssets/` | Unreal asset project (`TDKProps.uproject`): `/Game/KinhThanh` (buildings: kit meshes, materials, HDA, baked samples, `Buildings/BP_KT_<id>`), `/Game/Kingdom` (the city map), `/Game/Fortification`, `/Game/DreamDemo`; `SourceAssets/` = files imported from; `Tools/DreamDemo` = read-only capture tools | the owner, by hand; the assistant through the desktop |
| `AIAssistent/` | `MEMORY.md`, `docs/` (`kt_pipeline.md`, `fortification_generator.md`, `topology_rules.md`, `changelog/`), `design/` (the owner's exports and the pipeline standard), `repo_tools/sync_design_docs.py`, `skills/dist/` | the assistant (under review by the owner, 2026-12-14: the folder may be removed) |

Keep `Assets/` free of markdown, scripts and assistant notes. No markdown at the
repository root except this file and `README.md`. Markdown that belongs to the
game (`ThreeDreamGolems/`) or to the Unreal project (`TDGAssets/`) stays
with its project.

## Game

The game is **Three Dream Golems**. Its design, dev spec and milestones are
in `ThreeDreamGolems/Docs/` (`DEV_MILESTONES.md`, `ART_MILESTONES.md`); read
`ThreeDreamGolems/README.md` first. The design is still a draft and changes often.
The owner's latest exports are `AIAssistent/design/Dev.md` and
`AIAssistent/design/Overview.md`; they win over the copies in
`ThreeDreamGolems/Docs/`. Before milestone work, run
`python AIAssistent/repo_tools/sync_design_docs.py` and re-read what changed. Put
every design number in data so a changed draft is a data edit, not a code change.

## Asset pipeline: by hand, the assistant helps through the desktop

**Since 2026-12-14 the owner works on the art by hand** in Houdini, Maya, Blender, ZBrush,
Substance and Unreal. The assistant helps through the desktop-control MCP (computer use):
it looks at the screen and clicks and types in those programs, after the owner grants it
each program. There are no scripts that build, edit, check, export or import assets any
more, and none may be added without the owner's word: every file in `Assets/` and every
asset in `TDGAssets/` may carry hand work that a script would overwrite. No other MCP for
these programs is installed.

Rules for the assistant:

1. **Ask before acting in a program.** Say what will be changed and where; wait for the go.
2. **One user of a file at a time.** Before opening a file, check whether the owner has it
   open; if so, work in that session with the owner's OK, or ask to save and close it.
3. **Read before changing**: the network / scene / level as it is now, its README sticky or
   notes. The owner's edits are as valid as anything written down.
4. **Smallest change in place.** Keep names, layout, boxes, stickies, folders. Deleting
   nodes, actors or assets needs the owner's OK.
5. **Save the way the program does it** (Houdini: Save Node Type, a new HDA version from
   Type Properties when the interface changes; Unreal: Save All) and write one line per
   change in `AIAssistent/docs/changelog/<asset>.md`: date, what, old -> new, why.
6. **Check by eye**: the viewport, then Unreal. Say what was not checked.

The standard: `AIAssistent/design/QUY_CHUAN_PIPELINE_BUILDING.md` (v1.0, adopted
2026-12-04) with the owner's rulings: medieval content; an HDA is authored by hand in
Houdini and the expanded `.hda` folder is the source of truth; buildings reach Unreal
through Houdini Engine, kit modules as instances.

**Buildings** (`AIAssistent/docs/kt_pipeline.md`): the archetype `kt::med_house::1.3` and its
components in `Assets/Houdini/otls/`, one preset per building in `Assets/data/presets/`,
the kit of `Assets/data/kit/` and `Assets/kit/`. Into Unreal: save the HDAs as single-file
`.hda` into `TDGAssets/SourceAssets/KinhThanh/hda/`, reimport `/Game/KinhThanh/HDA/kt_med_house`,
place it, set the preset and Export Mode 1, cook, bake into `/Game/KinhThanh/Baked/...` or a
Blueprint `/Game/KinhThanh/Buildings/BP_KT_<id>`. The city map `/Game/Kingdom/Maps/L_Kingdom_Main`
holds 195 of those Blueprints, placed by a script on 2026-12-14; it is edited by hand now.

**Fortification** (`AIAssistent/docs/fortification_generator.md`):
`Assets/Houdini/hip/fortification_master.hip`, a piece is a file `presets/fortification/<piece>.json`
chosen in the tab "Fortification", which also exports its FBX; import it into
`/Game/Fortification/<piece>` by hand.

The gothic buildings of Fey were dropped by game design on 2026-11-28 (the palace plot of
the Kingdom map shows a basic-shape stand-in).

## Paths

Keep the Unreal project and module names (`TDKProps`, `/Game/...`) unchanged when only
filesystem folders move. Do not edit third-party plugins or generated Unreal output to
repair paths.
