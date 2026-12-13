# Repository working context

This file is the one place for an AI assistant's working rules in this repository. Project knowledge lives with
the projects: the game and its art in `ThreeDreamGolems/Docs/` (art in `ThreeDreamGolems/Docs/Art/`), the Unreal
asset project's notes in `TDGAssets/Tools/*/README.md`.

## Layout (2026-12-14)

| Folder | What it is | Who works there |
| --- | --- | --- |
| `ThreeDreamGolems/` | the game (Unreal project, C++ and its `Docs/`: `GAME_DESIGN.md`, `DEV_SPEC.md`, `DEV_MILESTONES.md`, `ART_MILESTONES.md`, `MILESTONES.md`; `Docs/Art/` = the pipeline standard, `kt_pipeline.md`, `fortification_generator.md`, `topology_rules.md`, art define, dream visuals, `changelog/`) | game code; documents |
| `Assets/` | 3D workspace: `data/` (`standards/standards.json`, `standards/palettes.json`, `kit/kit_manifest.json`, `presets/med_*.json` = the 14 buildings), `kit/` (`source/<kit_id>/` = Maya `.ma`, sculpt `.blend`, blockout / base FBX; `source/med_town/med_town_blockout.hip` = the kit scene; `export/<kit_id>/` = the final FBX and the Houdini previews), `Houdini/` (`otls/` = the expanded HDAs `kt_<component>.hda/`, `hip/fortification_master.hip`, `presets/fortification/`, `renders/fortification/`, `tests/` = the last QA results of 2026-12-14 and `kit_gallery.hip`, `SampleHips/` = reference hips, ignored by git), `SubstanceDesigner/` (`castle_*.sbs`), `img_refs/` (concept sheets) | the owner, by hand; an assistant through the desktop |
| `TDGAssets/` | Unreal asset project (`TDKProps.uproject`): `/Game/KinhThanh` (buildings: kit meshes, materials, HDA, baked samples, `Buildings/BP_KT_<id>`), `/Game/Kingdom` (the city map), `/Game/Fortification`, `/Game/DreamDemo`; `SourceAssets/` = files imported from; `Tools/DreamDemo` = read-only capture tools | the owner, by hand; an assistant through the desktop |

Keep `Assets/` free of markdown, scripts and notes. No markdown at the repository root except this file and
`README.md`. Markdown belongs with its project (`ThreeDreamGolems/Docs/`, `TDGAssets/Tools/*/README.md`).

## Game

The game is **Three Dream Golems**; read `ThreeDreamGolems/README.md` first. The design is a draft and changes
often: `ThreeDreamGolems/Docs/GAME_DESIGN.md` and `DEV_SPEC.md` are copies of the tabs Overview and Dev of the
owner's design document; when the owner gives a newer export, replace them and re-read what changed before milestone
work. Put every design number in data so a changed draft is a data edit, not a code change.

## Art: by hand, an assistant helps through the desktop

**Since 2026-12-14 the owner makes the art by hand** in Houdini, Maya, Blender, ZBrush, Substance and Unreal. An
assistant helps through the desktop-control MCP (computer use): it looks at the screen and clicks and types in those
programs, after the owner grants it each program. There are no scripts that build, edit, check, export or import
assets, and none may be added without the owner's word: every file in `Assets/` and every asset in `TDGAssets/` may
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
`kt::med_house::1.3` and its components in `Assets/Houdini/otls/`, one preset per building in `Assets/data/presets/`,
the kit of `Assets/data/kit/` and `Assets/kit/`. The city map `/Game/Kingdom/Maps/L_Kingdom_Main` holds 195 building
Blueprints `/Game/KinhThanh/Buildings/BP_KT_<id>` and is edited by hand (`TDGAssets/Tools/Kingdom/README.md`).

**Fortification** (`ThreeDreamGolems/Docs/Art/fortification_generator.md`):
`Assets/Houdini/hip/fortification_master.hip`, a piece is a file `presets/fortification/<piece>.json` chosen in the
tab "Fortification", which also exports its FBX; import it into `/Game/Fortification/<piece>` by hand.

Open items: the README stickies and PythonModule of some HDAs still name the old notes folder `AIAssistent/`; correct
them in Houdini when the HDA is next opened. The five `KD_*` lights of the Kingdom map need the DreamDemo tags back
(`TDGAssets/Tools/DreamDemo/README.md`).

## Paths

Keep the Unreal project and module names (`TDKProps`, `/Game/...`) unchanged when only filesystem folders move. Do
not edit third-party plugins or generated Unreal output to repair paths.
