# The 3D workspace (`Assets/`) and the Unreal review project (`TDGAssets/`)

`Assets/` holds only what an artist opens, reviews or fixes by hand, and the
final results the tools write. No markdown, no scripts, no assistant notes.

| Directory | Purpose |
| --- | --- |
| `Assets/hip/` | one Houdini scene per building preset (`<asset>.hip`), built by `tools/hb.py asset` |
| `Assets/hda/` | the building generator `bldg_building_generator.hda` (type 2.0) and `bldg_building_generator_1.0.hda` (before the game-ready layer). The HDA is BUILT from `AIAssistent/tools/hbuild`: port hand edits back to that source or the next build loses them |
| `Assets/presets/` | one JSON per building: the parameter values of the generator |
| `Assets/renders/` | previews per asset (viewport captures, `gameready_sheet.png`) |
| `Assets/sculpt/` | tile sculpts: Houdini blockout, ZBrush `.ZTL` (editable by hand), baked height / id maps |
| `Assets/substance/` | Substance Designer materials (`.sbs`, `.sbsar`) built from the sculpts |
| `Assets/img_refs/` | concept references and moodboards |
| `Assets/3d_central_fountain/` | fountain reference asset (Maya) |
| `Assets/houdini_env.json` | where Houdini is installed on this machine |
| `Assets/temp/` | job logs and scratch; git-ignored, safe to delete |

| Directory | Purpose |
| --- | --- |
| `TDGAssets/TDKProps.uproject` | Unreal asset review project (module `TDKProps`, content under `/Game/...`) |
| `TDGAssets/Tools/HBuild/` | Unreal-side import scripts for the buildings (`import_render.py`, `import_game.py`, `run_batch.py`) |
| `TDGAssets/SourceAssets/` | what the pipeline exports for Unreal: `HBuild/` (LOW / HIGH bakes), `HBuildGame/` (game meshes and tiling materials), `Kingdom*`, `DreamDemo` |
| `TDGAssets/RenderTests/` | import reports and captures per asset |
| `TDGAssets/Tools/Kingdom/`, `Tools/DreamDemo/` | Kingdom blockout map and the Day/Night/Dream demo, with their own READMEs |

The tools, documentation and specs of the building generator are in
`AIAssistent/` (`tools/`, `docs/`, `specs/`); start at
[building_generator.md](building_generator.md) and [game_pipeline.md](game_pipeline.md).
