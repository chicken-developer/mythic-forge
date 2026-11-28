# The 3D workspace (`Assets/`) and the Unreal review project (`TDGAssets/`)

`Assets/` holds only what an artist opens, reviews or fixes by hand, and the
final results the tools write. No markdown, no scripts, no assistant notes.

| Directory | Purpose |
| --- | --- |
| `Assets/Houdini/hip/building_master.hip` | THE MASTER (since 2026-11-28): one Houdini scene with all the logic of the buildings as plain nodes, no HDA. `/obj/building/generator` is the network (dive in, edit, save the hip); its tab "Building" chooses a building, saves the values to its preset file and exports the game FBX through `/out/export_building_game`. No script rebuilds it and there is no hip per building |
| `Assets/Houdini/presets/` | one JSON per building: the parameter values the master hip applies when that building is chosen (14 medieval buildings and `example_townhouse`; the gothic ones were dropped on 2026-11-28) |
| `Assets/Houdini/renders/` | previews per asset (viewport captures). The captures of the 2.0 generator were deleted on 2026-11-26; `tools/hgui/capture_batch.py` writes new ones |
| `Assets/ZBrush/` | tile sculpts: Houdini blockout, ZBrush `.ZTL` (editable by hand), baked height / id maps |
| `Assets/SubstanceDesigner/` | Substance Designer materials (`.sbs`, `.sbsar`) built from the sculpts |
| `Assets/img_refs/` | concept references and moodboards |
| `Assets/Houdini/houdini_env.json` | where Houdini is installed on this machine |
| `Assets/Houdini/temp/`, `Assets/Blender/temp/` | job logs and scratch; git-ignored, safe to delete |

| Directory | Purpose |
| --- | --- |
| `TDGAssets/TDKProps.uproject` | Unreal asset review project (module `TDKProps`). Content: `/Game/HBuildGame` (the 14 medieval buildings, startup map `Maps/L_HBuildGame_Review`), `/Game/Kingdom` + `/Game/DreamDemo` (city blockout and the Day/Night/Dream demo), third-party packs `Stylized_Village`, `Stylized_Forest`, template content |
| `TDGAssets/Tools/HBuild/` | Unreal-side import of the game meshes: `run_game_batch.py` (export + import of every game-ready preset), `import_game.py`, `game_materials.json`, `game_layout.json` |
| `TDGAssets/SourceAssets/` | what the pipeline exports for Unreal: `HBuildGame/` (game meshes and tiling materials), `Kingdom` and `KingdomBlockout` (map terrain, building blockouts), `DreamDemo` |
| `TDGAssets/RenderTests/` | import reports and captures per asset |
| `TDGAssets/Tools/Kingdom/`, `Tools/DreamDemo/` | Kingdom blockout map and the Day/Night/Dream demo, with their own READMEs |

The tools, documentation and specs of the building generator are in
`AIAssistent/` (`tools/`, `docs/`, `specs/`); start at
[building_generator.md](building_generator.md) and [game_pipeline.md](game_pipeline.md).
