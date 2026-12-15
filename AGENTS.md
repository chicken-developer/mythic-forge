# Repository working context

This file is the one place for an AI assistant's working rules in this repository. Project knowledge lives with
the projects: the game and its art in `ThreeDreamGolems/Docs/` (art in `ThreeDreamGolems/Docs/Art/`), the Unreal
asset project's notes in `TDGAssets/UnrealEngine_Render/Tools/*/README.md`.

## Layout (2026-12-14)

| Folder | What it is | Who works there |
| --- | --- | --- |
| `ThreeDreamGolems/` | the game (Unreal project, C++ and its `Docs/`: `GAME_DESIGN.md`, `DEV_SPEC.md`, `DEV_MILESTONES.md`, `ART_MILESTONES.md`, `MILESTONES.md`; `Docs/Art/` = the pipeline standard, `kt_pipeline.md`, `fortification_generator.md`, `topology_rules.md`, art define, dream visuals, `changelog/`) | game code; documents |
| `TDGAssets/Houdini/_shared/` | `standards/standards.json`, `standards/palettes.json`: the numbers and palettes the buildings and the fortification share (L0 of the standard) | the owner, by hand; an assistant through the desktop |
| `TDGAssets/Houdini/medieval_building/` | the 14 medieval buildings: `medieval_building_master.hip` (one object per building, each a `kt::med_house` node; the HDAs are found in `$HIP/otls`), `otls/` = the expanded HDAs `kt_<component>.hda/`, `data/` (`kit/kit_manifest.json`, `presets/med_*.json` = the 14 buildings; standards and palettes from `../_shared/standards/`), `kit/` (`source/<kit_id>/` = Maya `.ma`, sculpt `.blend`, blockout / base FBX; `source/med_town/med_town_blockout.hip` = the kit scene; `export/<kit_id>/` = the final FBX and the Houdini previews) | the owner, by hand; an assistant through the desktop |
| `TDGAssets/Houdini/fortification/` | walls, towers, gates: `fortification_master.hip` (`/obj/fortification/generator` = a `kt::fort_piece` node), `otls/kt_fort_piece.hda/` (the archetype) and `otls/kt_fort_<component>.hda/` (8 components L1), expanded, `data/presets/<piece>.json` (12 pieces, the standard's preset 3.5), `data/layout/fort_ring.json`, `data/kit/kit_manifest.json`, `kit/` (`source/fort_kit/fort_kit_blockout.hip`, `source/<kit_id>/`, `export/<kit_id>/`) | the owner, by hand; an assistant through the desktop |
| `TDGAssets/Houdini/medieval_building_legacy.hip` | the old one-hip medieval generator (git ba1bc805, 2026-11-29), restored 2026-12-16 for reference: all logic in `/obj/building/generator`, the 14 presets stored in the hip, FBX to `SourceAssets/MedievalLegacy/`, in Unreal `/Game/MedievalLegacy` (map `Overview_Legacy`) | the owner, by hand; not part of the game pipeline |
| `TDGAssets/` (other) | `Refs/` (concept sheets, moodboards, the city map references), `SubstanceDesigner/` (`castle_*.sbs` / `.sbsar`), `Zbrush_Maya/`, `Houdini/todo_assets/` (placeholders) | the owner, by hand |
| `TDGAssets/UnrealEngine_Render/` | Unreal asset project (`TDKProps.uproject`): `/Game/KinhThanh` (buildings: kit meshes, materials, HDA, baked samples, `Buildings/BP_KT_<id>`), `/Game/Kingdom` (the city map), `/Game/Fortification`, `/Game/DreamDemo`; `SourceAssets/` = files imported from; `RenderTests/` = captures; `Tools/DreamDemo` = read-only capture tools | the owner, by hand; an assistant through the desktop |

Keep the art folders of `TDGAssets/` free of markdown, scripts and notes (the READMEs of `UnrealEngine_Render/Tools/` excepted). No markdown at the repository root except this file and
`README.md`. Markdown belongs with its project (`ThreeDreamGolems/Docs/`, `TDGAssets/UnrealEngine_Render/Tools/*/README.md`).

## Game

The game is **Three Dream Golems**; read `ThreeDreamGolems/README.md` first. The design is a draft and changes
often: `ThreeDreamGolems/Docs/GAME_DESIGN.md` and `DEV_SPEC.md` are copies of the tabs Overview and Dev of the
owner's design document; when the owner gives a newer export, replace them and re-read what changed before milestone
work. Put every design number in data so a changed draft is a data edit, not a code change.

## Art: by hand, an assistant helps through the desktop

**Since 2026-12-14 the owner makes the art by hand** in Houdini, Maya, Blender, ZBrush, Substance and Unreal. An
assistant helps through the desktop-control MCP (computer use): it looks at the screen and clicks and types in those
programs, after the owner grants it each program. There are no scripts that build, edit, check, export or import
assets, and none may be added without the owner's word: every file and every Unreal asset in `TDGAssets/` may
carry hand work that a script would overwrite. No other MCP for these programs is installed.

Rules:

1. **Ask before acting in a program.** Say what will change and where; wait for the go.
2. **One user of a file at a time.** Before opening a file, check whether the owner has it open; if so, work in that
   session with the owner's OK, or ask to save and close it.
3. **Read before changing**: the network / scene / level as it is now, its README sticky or notes. The owner's edits
   are as valid as anything written down.
4. **Smallest change in place.** Keep names, layout, boxes, stickies, folders. Deleting nodes, actors or assets needs
   the owner's OK. No `;` in a Houdini network box comment (Houdini cannot save the box).
5. **Save the way the program does it** (Houdini: Save Node Type, a new HDA version from Type Properties when the
   interface changes; Unreal: Save All) and add one line per change to
   `ThreeDreamGolems/Docs/Art/changelog/<asset>.md`: date, what, old -> new, why.
6. **Check by eye**: the viewport, then Unreal. Say what was not checked.

The standard: `ThreeDreamGolems/Docs/Art/QUY_CHUAN_PIPELINE_BUILDING.md` (v1.0, adopted 2026-12-04) with the owner's
rulings: medieval content; an HDA is authored by hand in Houdini and the expanded `.hda` folder is the source of
truth; buildings reach Unreal through Houdini Engine, kit modules as instances.

**Buildings** (`ThreeDreamGolems/Docs/Art/kt_pipeline.md`, section "By hand, step by step"): the archetype
`kt::med_house::1.3` and its components in `TDGAssets/Houdini/medieval_building/otls/`, one preset per building in
`TDGAssets/Houdini/medieval_building/data/presets/`, the kit of `data/kit/` and `kit/` there, all 14 buildings side by
side in `TDGAssets/Houdini/medieval_building/medieval_building_master.hip`. The city map `/Game/Kingdom/Maps/L_Kingdom_Main` holds 195 building
Blueprints `/Game/KinhThanh/Buildings/BP_KT_<id>` and is edited by hand (`TDGAssets/UnrealEngine_Render/Tools/Kingdom/README.md`).

**Fortification** (`ThreeDreamGolems/Docs/Art/fortification_generator.md`):
`TDGAssets/Houdini/fortification/fortification_master.hip`, a piece is a file `data/presets/<piece>.json` chosen in the
tab "Fortification", which also exports its FBX; import it into `/Game/Fortification/<piece>` by hand. Since
2026-12-15 the pieces also reach Unreal through Houdini Engine like the buildings: `kt::fort_piece::1.2` and its
components in `TDGAssets/Houdini/fortification/otls/`, baked to `/Game/Fortification/Pieces/BP_KT_<piece>`
(map `/Game/Fortification/Maps/L_Fortification_Pieces`); start Unreal with `HOUDINI_OTLSCAN_PATH` on that `otls/`.

Open items (the full list: `ThreeDreamGolems/Docs/Art/todo.md`): the five `KD_*` lights of the Kingdom map need the DreamDemo tags back
(`TDGAssets/UnrealEngine_Render/Tools/DreamDemo/README.md`).

## Paths

Keep the Unreal project and module names (`TDKProps`, `/Game/...`) unchanged when only filesystem folders move. Do
not edit third-party plugins or generated Unreal output to repair paths.
