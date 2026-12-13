# Changelog of the kt building pipeline (HDAs, kit, standards)

One line per change: date, what (type, node, parm, file), old -> new where it applies, why. Since 2026-12-14 the HDAs
and hips are edited in place (`hb.py edit`, see `ThreeDreamGolems/Docs/Art/kt_pipeline.md`): every such edit adds its own lines
here and in `ThreeDreamGolems/Docs/Art/changelog/<asset>.md`, with the backup and the snapshots it wrote.

## Before the move into Assets/ (TestNewPipelineP2, 2026-12-06)

| Date | Type | Change |
| --- | --- | --- |
| 2026-12-06 | `kt::wall_storeys::1.0` | first version: storey outlines -> closed solids, cut round the openings, pockets pushed in |
| 2026-12-06 | `kt::slabs::1.0` | first version: flat outlines with a thickness -> closed solids |
| 2026-12-06 | `kt::members::1.0` | first version: bars swept along centre lines, bevelled, metric UVs |
| 2026-12-06 | `kt::med_house::1.0` | first version: the plan rule of the medieval house and the seven components |
| 2026-12-06 | `kt::roof::1.1`, `kt::roof_tiles::1.1`, `kt::ridge::1.1` | copies of `Assets/Houdini/otls` at these versions, unchanged |
| 2026-12-06 | `kt::kit_place::1.1` | copy of `TestNewPipeline/houdini/otls` at this version, unchanged |
| 2026-12-06 | kit manifest 1 | 18 kits, 26 meshes, all "wip": windows S / M / L (two variants: plain, with shutters), round and pointed arched window, doors M (two variants) and L, round and pointed arched door, shop front, chimney, dormer, ridge boss; roof tile and the four ridge kits with the sizes of `Assets/data/kit/kit_manifest.json`, modelled again in this project's kit scene |
| 2026-12-06 | kit manifest 1 | still unreleased: `window_s` `sill_m` 0.95 -> 0.85 (data only, the mesh is the same), so that it fits a 2.4 m storey under the lowered top plate |
| 2026-12-06 | `kt::tower_cap::1.0` | first version: one outline per tower top -> a slab; by `cap_kind` a pyramid on it (the top extruded with an inset to one point), a flue sunk into it, or the slab alone |
| 2026-12-06 | `kt::med_house::1.1` | towers (`tower_<a|b>_*`: single, pair, every corner; a shaft is a storey of `kt::wall_storeys`, its windows are bays, its top a cap of `kt::tower_cap`; string courses and plinth are members), balcony (`balcony*`), pilasters / quoins (`pilaster_*`, `quoin_h`: the bays of the body now start `pilaster_w` from the corner, so the four buildings with quoins changed their bays), cornice (`cornice_*`). New plan stream `caps`, new node `caps`, one more input of the body. The library folder holds 1.1 only; every preset names 1.1. Presets converted again (`tools/convert_presets.py`: 153 parameter names instead of 102) |
| 2026-12-06 | standards 2 | new sections `trims`, `towers`, `balcony` (the numbers the plan needs for 1.1) |
| 2026-12-06 | QA baseline | the bounding boxes of craft_guild_hall and forgehouse accepted anew (their towers) |
| 2026-12-06 | kit manifest 2 | two kits, both "wip": `window_slit_s` (socket `tower_window`, 0.40 x 1.20 m, round-headed light with a dressed surround and a sill; 1,820 triangles) and `baluster_wood` (socket `baluster`, 0.07 x 0.84 x 0.07 m, turned timber; 344 triangles). Added to the kit scene by hand-style nodes like the others, then Maya cleanup, finish, validation, preview. No stone: no sculpt step |
| 2026-12-06 | `kt::med_house::1.2` | plan only: a tower window asks for the socket `standards.towers.window_socket` (`window_slit_s`) instead of `bay_window` (`window_s`); the balusters of a balcony are sockets for `standards.balcony.baluster_socket` (kit instances) instead of swept bars, and the foot rail lies where the kit ends. The library folder holds 1.2 only; every preset names 1.2 |
| 2026-12-06 | standards 3 | `towers.window_socket`; `balcony`: `baluster_socket`, `baluster_sink_m`, `foot_rail_min_m`, `foot_rail_max_m` (`baluster_share` gone) |
| 2026-12-06 | tools | `tools/maya/validate_kit.py` run for some kits keeps the other kits' entries in `kit/export/kit_validate.json` (it used to write only the named ones, which zeroed the instance triangles in the Houdini QA) |

## 2026-12-14: moved into the repository's folders, the defects of the 2026-12-13 review

| Date | Type | Change |
| --- | --- | --- |
| 2026-12-14 | layout | TestNewPipelineP2 copied into the repository's standard folders: `data/` -> `Assets/data/`, `kit/` -> `Assets/kit/`, `houdini/otls` -> `Assets/Houdini/otls`, `houdini/tests` -> `Assets/Houdini/tests`, `tools/` -> `AIAssistent/tools/kt/` (one paths module `ktpaths.py`), the Unreal side -> `TDGAssets/Tools/KT/` (TDKProps instead of MedTown). The HDAs were copied unchanged; the QA gate gave the same numbers in the new place (14 of 14 pass, same triangles and instances). The pilot's `Assets/data/kit/kit_manifest.json`, `standards.json` and roof kits were replaced by these (same kit ids). |
| 2026-12-14 | standards 4 | new section `roof_frame` (rafters, deck, battens, purlins, canopy rafters, eave block, ledger, tile overlap / lift, ridge seat); `openings.shutter_clear_m` |
| 2026-12-14 | kit manifest 3 | `window_s` 0.80 x 1.00 (sill 0.85) -> 0.95 x 1.20 (sill 0.62), `window_m` 0.95 x 1.25 (sill 1.00) -> 1.10 x 1.45 (sill 0.80), `window_l` 1.10 x 1.60 (sill 1.10) -> 1.25 x 1.80 (sill 0.90): the concept's windows fill the timber bay; frames 0.07 -> 0.10 m, mullion and transom 0.04 -> 0.06 m, sill and header 0.08 m past the pocket on each side (was 0.12 - 0.14), shutters moved from the wall's middle plane (half in the plaster) onto the wall face; new field `variant_reach_m`. `chimney_m`: each clay pot open at the top (a flue 0.24 m deep; it was a closed tube). `roof_tile_plain` `joint` 0.06 -> 0.016 (the number of the mesh; the mesh is unchanged). Kit scene `Assets/kit/source/med_town/med_town_blockout.hip` edited through HOM (backup `med_town_blockout_v001.hip`); kit chain run again for the four kits |
| 2026-12-14 | tools | Houdini files are changed only in the Houdini GUI (owner): hbuild 0.2 (`hb.py`), the QA, capture, blockout and preview tools of the kt pipeline removed; the ops files and snapshots of the 1.3 edits stay in git history |
| 2026-12-14 | Unreal | `run_unreal.py` makes a Blueprint per building (`BP_KT_<id>`) and `SourceAssets/KinhThanh/buildings.json`; the Kingdom map places 195 Blueprints instead of the master hip's FBX meshes |
| 2026-12-14 | cleanup | removed: the master hip and its presets, `/Game/HBuildGame`, the kit pilot, TestNewPipeline and TestNewPipelineP2 |
| 2026-12-14 | tools | the owner works by hand, the assistant helps through the desktop: the kit chain scripts (Maya, Blender), the Unreal bake / Blueprint tool, the Kingdom map builder, the fortification import and the DreamDemo build steps removed (git history keeps them); only read-only DreamDemo captures and `sync_design_docs.py` remain |
| 2026-12-14 | paths | after the move of `Assets/` into `TDGAssets/Houdini/fortification/` and of the Unreal project into `TDGAssets/UnrealEngine_Render/`: data_root() of kt_members, kt_ridge, kt_roof, kt_roof_tiles, kt_slabs, kt_tower_cap, kt_wall_storeys (and kt_med_house, kt_kit_place) `<otls>/../../data` -> `<otls>/../data`; `.gitattributes` keeps the expanded HDAs `-text` at their new path; concept refs -> `TDGAssets/Refs/`; the DreamDemo bakes and reports tracked again under `UnrealEngine_Render/` |
| 2026-12-14 | layout | the buildings split from the fortification: `otls/`, `data/`, `kit/` moved from `TDGAssets/Houdini/fortification/` to `TDGAssets/Houdini/medieval_building/`; the fortification keeps `fortification_master.hip` and `presets/`. Relative paths (HDA data_root, the kit hips' `$HIP/../../..`, the manifest's paths) unchanged; `.gitattributes`, `.OPfallbacks`, help texts updated |
| 2026-12-14 | scene | `TDGAssets/Houdini/medieval_building/medieval_building_master.hip`: the 14 buildings side by side, one `kt::med_house` per preset; the docs (AGENTS.md, README.md, kt_pipeline.md, fortification_generator.md, ART_MILESTONES.md, MILESTONES.md) follow the layout `TDGAssets/Houdini/{medieval_building,fortification}`, `TDGAssets/UnrealEngine_Render` |
