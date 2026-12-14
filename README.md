# mythic-forge

Game development and asset workspace of Three Dream Golems.

- [ThreeDreamGolems](ThreeDreamGolems/README.md): the Unreal game project. Its documents are in `ThreeDreamGolems/Docs/`:
  game design, dev spec, the dev and art milestones, and `Docs/Art/` (the building pipeline standard, the building and
  fortification pipelines, topology rules, art define, dream visuals, the changelog of every asset change).
- `TDGAssets/`: the 3D workspace, worked on by hand.
  - `Houdini/medieval_building/`: the 14 buildings. `medieval_building_master.hip`, the building HDAs in `otls/`,
    `data/` (kit manifest, one preset per building), `kit/` (kit modules: Houdini kit scene, Maya
    scenes, sculpts, exports).
  - `Houdini/fortification/`: walls, towers and gates. `fortification_master.hip`, the HDA `kt::fort_piece` in `otls/`, its `data/presets/`.
  - `Houdini/_shared/standards/`: the numbers and palettes both share (`standards.json`, `palettes.json`).
  - `Refs/` (concept sheets, moodboards), `SubstanceDesigner/`, `Zbrush_Maya/`.
  - `UnrealEngine_Render/`: the Unreal asset project (`TDKProps.uproject`): buildings, the Kingdom city map,
    fortification, DreamDemo.

The art is made by hand; an AI assistant may help by driving the programs through the desktop. Rules for assistants:
[AGENTS.md](AGENTS.md).
