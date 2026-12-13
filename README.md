# mythic-forge

Game development and asset workspace of Three Dream Golems.

- [ThreeDreamGolems](ThreeDreamGolems/README.md): the Unreal game project. Its documents are in `ThreeDreamGolems/Docs/`:
  game design, dev spec, the dev and art milestones, and `Docs/Art/` (the building pipeline standard, the building and
  fortification pipelines, topology rules, art define, dream visuals, the changelog of every asset change).
- `Assets/`: the 3D workspace, worked on by hand. `data/` (standards, palettes, kit manifest, one preset per building),
  `kit/` (kit modules: Houdini kit scene, Maya scenes, sculpts, exports), `Houdini/` (the building HDAs in `otls/`, the
  fortification hip, renders), `SubstanceDesigner/`, concept sheets in `img_refs/`.
- `TDGAssets/`: the Unreal asset project (`TDKProps.uproject`): buildings, the Kingdom city map, fortification, DreamDemo.

The art is made by hand; an AI assistant may help by driving the programs through the desktop. Rules for assistants:
[AGENTS.md](AGENTS.md).
