| date | what | old -> new | why |
| --- | --- | --- | --- |
| 2026-12-20 | `TDGAssets/Houdini/medieval_building.hip` rebuilt by `Tools/houdini_build/build_medieval.py` | subnet generator (277 nodes, presets in user data, FBX) -> `tdg::medieval_building::1.0` + 13 embedded modules `tdg::med_*`, presets in the HDA, tiles as instances, QA 0 on the 14 buildings; HDA for Unreal `SourceAssets/TestBuilding/tdg_medieval_building.hda` | owner 2026-12-20: one hip per building type (details in `TDGAssets/Houdini/medieval_building_README.md`) |
