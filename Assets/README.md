# Assets

| Directory | Purpose |
| --- | --- |
| `hda_gothic_building/` | Original gothic building HIP (kept as reference, not edited) |
| `hda_medieval_building/` | Original medieval building HIP (kept as reference, not edited) |
| `img_refs/` | Concept refs (`medievals_refs`) and moodboards (`medievals_moodboard`, `gothics_moodboard`) |
| `3d_central_fountain/` | Fountain reference assets |
| `_render/` | [TDKProps Unreal project](_render/TDKProps.uproject); hbuild import tooling in `Tools/HBuild`, exports in `SourceAssets/HBuild`, checks in `RenderTests/HBuild`; level `/Game/Levels/NewMap`. Day/Night/Dream visual demo on `/Game/Kingdom/Maps/L_Kingdom_Main`: [Tools/DreamDemo](_render/Tools/DreamDemo/README.md) (pure Blueprint, press Play and use keys 1/2/3) |
| `_composition/` | [TDKKingdomMap Unreal project](_composition/TDKKingdomMap.uproject) |
| `tools/`, `hda/`, `presets/`, `specs/`, `hip/`, `renders/`, `docs/` | hbuild building generator (medieval + gothic, one HDA); start at [docs/building_generator.md](docs/building_generator.md) |

`temp/` (job logs, scratch) is git-ignored and safe to delete.
| `sculpt/`, `substance/` | Tile sculpts (Houdini blockout, ZBrush `.ZTL`, baked height / id maps) and the Substance Designer materials built from them; game pipeline in [docs/game_pipeline.md](docs/game_pipeline.md), game exports in `_render/SourceAssets/HBuildGame`, Unreal test renders in `_render/RenderTests/HBuildGame` |
