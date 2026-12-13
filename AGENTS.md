# Repository working context

Everything an AI assistant writes for itself or needs to read first lives in
[AIAssistent/](AIAssistent/README.md). Read [AIAssistent/MEMORY.md](AIAssistent/MEMORY.md)
before working in this repository: it records the current layout, active entry
points and validation limits. Update it when these facts change.

## Layout (2026-12-14)

| Folder | What it is | Who works there |
| --- | --- | --- |
| `ThreeDreamGolems/` | the game (Unreal project, C++ and its `Docs/`) | game code |
| `Assets/` | 3D workspace only: `data/` (`standards/standards.json`, `standards/palettes.json`, `kit/kit_manifest.json`, `presets/med_*.json` = the 14 buildings), `kit/` (`source/<kit_id>/`, `source/med_town/med_town_blockout.hip` = the kit scene, `export/<kit_id>/`), `Houdini/` (`otls/` = the expanded HDAs `kt_<component>.hda/`, `hip/fortification_master.hip`, `presets/fortification/`, `renders/fortification/`, `tests/` = the last QA results and captures, `SampleHips/` = reference hips, ignored by git), `SubstanceDesigner/` (`castle_*.sbs` of the fortification), `img_refs/` (concept sheets) | artists and the assistant (in the Houdini GUI) |
| `TDGAssets/` | Unreal asset project (`TDKProps.uproject`): `/Game/KinhThanh` (the buildings: kit meshes, materials, baked samples, `Buildings/BP_KT_<id>`), `/Game/Kingdom` (the city map), `/Game/Fortification`, `/Game/DreamDemo`; `Tools/` = the Unreal-side tools | artists and the import tools in `TDGAssets/Tools/` |
| `AIAssistent/` | `MEMORY.md`, `docs/` (`kt_pipeline.md`, `fortification_generator.md`, `changelog/`), `design/` (the owner's exports and the pipeline standard), `tools/kt/` (the kit chain in Maya and Blender), `repo_tools/sync_design_docs.py`, `skills/dist/` (the two Houdini skill packages) | the assistant |

Keep `Assets/` free of markdown, scripts and assistant notes. No markdown at the
repository root except this file and `README.md`. Markdown that belongs to the
game (`ThreeDreamGolems/`) or to the Unreal project (`TDGAssets/`) stays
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

**Standard:** `AIAssistent/design/QUY_CHUAN_PIPELINE_BUILDING.md` ("Quy chuẩn pipeline
building — Kinh thành", v1.0, the owner's document, adopted 2026-12-04) with the owner's
rulings: content stays the medieval town of the art define; an HDA is authored by hand in
Houdini (native SOPs, sub-HDAs) and the expanded `.hda` folder is the source of truth (the
document's rule 6.5, Python + `.vfl` as source, does not apply); buildings reach Unreal
through Houdini Engine, kit modules as instances.

**Houdini files are changed only in the Houdini GUI (since 2026-12-14).** The owner removed
the Python tools that built, edited, checked or exported Houdini files. HDAs and hips are the
source; nobody regenerates them. The assistant works in the Houdini GUI through the
desktop-control MCP (computer use), like a technical artist:

1. Open the hip or the HDA in Houdini. Never open a file a Houdini session already has
   open in a second one; ask the owner to save and close first.
2. Read before changing: the network, the parameters, the wrangle code and the README sticky.
3. Make the smallest change in place: set a parameter, edit one wrangle, add a node in its
   box. Keep node names, positions, boxes and stickies. Deleting a module needs the owner's OK.
4. Save. For an HDA use "Save Node Type", or a new version from the Type Properties when
   the interface changes; the library stays expanded. Houdini keeps its own backups
   in `backup/`.
5. Write one line per change in `AIAssistent/docs/changelog/<asset>.md`: date, node or
   parameter, old -> new, why.
6. Check by eye in the viewport, then in Unreal (below).

**Buildings: the kt pipeline.** The 14 medieval buildings are `kt::med_house::1.3` and its
components in `Assets/Houdini/otls/`, one preset each in `Assets/data/presets/`, with the kit
of `Assets/data/kit/` and `Assets/kit/`. Read `AIAssistent/docs/kt_pipeline.md`. The tools
that remain:

    mayapy AIAssistent/tools/kt/maya/kit_cleanup.py [kit_id ...]        # kit: Maya welds, bevels, unwraps
    blender -b --factory-startup --python AIAssistent/tools/kt/blender/kit_sculpt.py -- [kit_id ...]   # stone sculpt
    mayapy AIAssistent/tools/kt/maya/kit_finish.py [kit_id ...]         # the FBX for Unreal
    mayapy AIAssistent/tools/kt/maya/validate_kit.py [kit_id ...]
    python TDGAssets/Tools/KT/run_unreal.py                             # TDGAssets: kit import, Houdini Engine cook + bake,
                                                                        # Blueprints BP_KT_<id>, renders
    python TDGAssets/Tools/KT/run_unreal.py --blueprints-only           # Blueprints again from the baked samples

`python` is `E:/SideFX/Houdini 22.0.368/python313/python.exe` on this machine. The kit
blockouts and the Houdini previews of the kit are made in the kit scene in the Houdini GUI
(its ROPs).

**The city map.** `TDGAssets/Tools/Kingdom/build_kingdom_map.py` (run in the Unreal editor)
places the building Blueprints on the district plots of `/Game/Kingdom/Maps/L_Kingdom_Main`;
see `TDGAssets/Tools/Kingdom/README.md`.

**Fortification.** The walls, towers, gates and the watchtower are
`Assets/Houdini/hip/fortification_master.hip` (plain nodes, a piece is a file
`presets/fortification/<piece>.json`, tab "Fortification"); see
`AIAssistent/docs/fortification_generator.md`. Export a piece's FBX in Houdini, then
`python TDGAssets/Tools/Fortification/run_fort_batch.py [--pieces a,b]` imports it into
`/Game/Fortification`.

The gothic buildings of Fey were dropped by game design on 2026-11-28 (the palace plot of
the Kingdom map shows its basic-shape stand-in).

## Paths

Resolve paths from `__file__` or an explicit project root (`AIAssistent/tools/kt/ktpaths.py`
for the kit chain). Keep the Unreal project and module names (`TDKProps`, `/Game/...`)
unchanged when only filesystem directories move. Do not edit third-party plugins or
generated Unreal output to repair source paths.
