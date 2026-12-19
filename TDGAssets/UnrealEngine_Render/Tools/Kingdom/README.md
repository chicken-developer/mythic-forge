# Kingdom map

The Golem city in `TDKProps`: `/Game/Kingdom/Maps/L_Kingdom_Main`, laid out from the two references in `TDGAssets/Refs`:
`Map.jpg` (district plan, walls, gates, harbour) and `Map_Overview.png` (0 / +2 / +4 m tiers, scale). Scale 0.5 m per pixel
of `Map.jpg` (walls about 480 m across), Unreal X = north, Y = east, origin = the central fountain.

**Edited by hand since 2026-12-14.** The map was built by scripts (terrain from a generator, buildings and props placed
by `build_kingdom_map.py`); the owner removed them so that hand work on the level is never overwritten. They are in git
history. The last scripted build (2026-12-14) placed the 14 buildings of the kt pipeline as Blueprints; on 2026-12-20
they were swapped for the one-hip pipeline's Blueprints (`AIWorkspace/houdini_build/unreal_kingdom_swap.py`, same transforms).

## What is in the level

| Part | What it is |
| --- | --- |
| Terrain (tiers, roads, district plots, cliffs, sea bed) | one mesh `SM_KD_Terrain` (source `SourceAssets/Kingdom/SM_KD_Terrain.glb`, 1 m grid), materials `M_KD_T_*` from the environment packs |
| Buildings | 195 Blueprints `/Game/TestBuilding/Buildings/BP_TB_<building_id>` (body + instanced kits, baked from `TDGAssets/Houdini/medieval_building.hip`), in the Outliner folder `Kingdom/Buildings/Plot_<nn>_<zone>`, facade to the street |
| Walls, towers, gates, fountain, lighthouse, piers, sea | scaled `/Engine/BasicShapes` actors (the fortification Blueprints `/Game/TestBuilding/Buildings/BP_TB_fort_*` are not placed yet) |
| Trees | meshes of `/Game/Stylized_Forest` |
| Light, sky, cameras | `KD_*` actors; six cameras `KD_CAM_*`; a PlayerStart inside the north gate |
| Labels | hidden `KD_Label_*` text actors on the plots |

Districts (numbers of `Map.jpg`): 7 8 13 14 15 18 19 commercial (+4 m), 9 11 12 17 21 residential (0 m),
10 16 20 23 craft (0 m), 22 palace (+4 m, basic-shape stand-in: the gothic buildings were dropped on 2026-11-28),
1-6 and 24-26 parks (+2 m), 27 harbour. The plots, gates and props are listed in `SourceAssets/Kingdom/kingdom_layout.json`.

## Changing it

- A building: select its actor, swap the Blueprint class or move it; a building changed in Houdini reaches the map
  through its Blueprint (rebake the Blueprint, the actors follow).
- The DreamDemo lights: the five `KD_*` light actors need the tags `DreamState` and `State_Day` (see
  `Tools/DreamDemo/README.md`).
- Captures: the six `KD_CAM_*` cameras (High Resolution Screenshot from each); the last scripted ones are in
  `RenderTests/Kingdom/kingdom_<view>.png`.

## Limits

- Blockout parts remain: walls, towers, gates and the palace are basic shapes; no collision tuning, navmesh or LODs.
- The terrain is a 1 m grid, so road and plot edges are stepped; banks between tiers are short slopes, stairs are ramps.
- Tier heights follow the colours of `Map.jpg` and the legend of `Map_Overview.png`; the two references do not agree
  everywhere (east side), `Map.jpg` wins.
