# Kingdom blockout map

Blockout of the Golem city for `TDKProps`, built from the two layout references in `Assets/img_refs`:
`Map.jpg` (district plan, walls, gates, harbour) and `Map_Overview.png` (0 / +2 / +4 m tiers, scale).

Result: `/Game/Kingdom/Maps/L_Kingdom_Main`. Scale 0.5 m per pixel of `Map.jpg` (walls about 480 m across),
Unreal X = north, Y = east, origin = central fountain.

## Run

The buildings are the Blueprints of the kt pipeline (`/Game/KinhThanh/Buildings/BP_KT_<building_id>`, listed with their
bounds in `SourceAssets/KinhThanh/buildings.json`): make them first with `python TDGAssets/Tools/KT/run_unreal.py`
(or `--blueprints-only`). Then, with TDGAssets closed:

    UnrealEditor.exe TDGAssets/TDKProps.uproject -ExecutePythonScript=TDGAssets/Tools/Kingdom/build_kingdom_map.py

It imports the terrain, places everything, saves the level, writes `RenderTests/Kingdom/report.json` and six captures.
A second run keeps unchanged imports and replaces only the actors in the Outliner folder `Kingdom`.

## What is in the level

| Part | How it is made |
| --- | --- |
| Terrain (tiers, roads, district plots, cliffs, sea bed) | one mesh, `SourceAssets/Kingdom/SM_KD_Terrain.glb`, 1 m grid, flat colours per surface type |
| Buildings | the 14 medieval buildings of the kt pipeline as Blueprints (body + instanced kits, the building's palette), facade to the street |
| Walls, towers, gates, fountain, lighthouse, piers, trees, sea | scaled `/Engine/BasicShapes` actors, one actor per block (listed in `kingdom_layout.json` -> `props`) |

Districts (numbers of `Map.jpg`): 7 8 13 14 15 18 19 commercial (+4 m), 9 11 12 17 21 residential (0 m),
10 16 20 23 craft (0 m), 22 palace (+4 m, basic-shape stand-in: the gothic buildings were dropped on 2026-11-29), 1-6 and 24-26 parks (+2 m), 27 harbour.
Hidden `KD_Label_*` text actors mark the plots.

## Files

- `kingdom_config.json`: map path, seed, `quit`, `captures`, `front_axis` (`+Y`: the Blueprints' facade), `front_flip`
  (`{"med_tavern": true}` turns one building type by 180 degrees), `skip_meshes`, the environment packs.
- `kingdom_place.py`: building placement (pure Python): which buildings go to which zone, palace layout.
- `SourceAssets/Kingdom/kingdom_layout.json`: plots, gates, towers, props. `manifest.json`: meshes and palette.
  The terrain `SM_KD_Terrain.glb` and the layout were made from `Map.jpg` by a generator removed on 2026-12-14 (git
  history keeps it); they are the source now.

## Limits

- Blockout only: flat colours, no textures, no collision tuning, no navmesh, no LODs, no gameplay actors.
- The terrain is a 1 m grid, so road and plot edges are stepped; banks between tiers are short slopes, stairs are
  ramps coloured as stairs.
- Tier heights follow the colours of `Map.jpg` and the legend of `Map_Overview.png`; the two references do not
  agree everywhere (east side), `Map.jpg` wins.
- `RenderTests/Kingdom/preview_*.png` are software previews of the generator data with box stand-ins for the
  buildings, not Unreal captures.
