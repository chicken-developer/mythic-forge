# Game pipeline: Houdini -> ZBrush -> Substance Designer -> Unreal (2026-11-23)

> MASTER HIP since 2026-11-28: the game mesh is written by the master hip itself
> (`Assets/Houdini/hip/building_master.hip`, plain nodes, no HDA). In Houdini: choose the building in the tab
> "Building" of `/obj/building/generator` and press Export Game FBX (ROP `/out/export_building_game`, take
> `game`). From the command line: `hython tools/master_hip.py . export [building]`, which also writes
> `game.json`; `TDGAssets/Tools/HBuild/run_game_batch.py` calls it. Hidden faces are culled in the generator
> network with the rooms kept. `tools/game_export.py` of section 1 and `tools/bake_asset.py` were deleted on
> 2026-11-26. The overrides of the take come from `tools/game_export.json` (they are stored in the hip's take
> `game`: after a change of that file, set them again in the take).

> Layout since 2026-11-26: the Houdini files are in `Assets/Houdini` (hip, hda, presets, renders, temp), which is
> the project root of the tools: `cd Assets/Houdini; hython ../../AIAssistent/tools/hb.py ...`. Sculpts are in
> `Assets/ZBrush`, Substance files in `Assets/SubstanceDesigner`. Where the text below says `cd Assets`,
> `sculpt/` or `substance/`, read these.

> Layout since 2026-11-24: this file is in `AIAssistent/docs`, the tools in `AIAssistent/tools`, the 3D
> workspace (hip, hda, presets, renders, sculpt, substance) in `Assets`, the Unreal review project in
> `TDGAssets`. Commands run from `Assets/` with the tool path spelled out, e.g.
> `hython ../AIAssistent/tools/hb.py ...`; below, `tools/...` means `AIAssistent/tools/...` and a path such
> as `hip/`, `hda/`, `presets/`, `renders/`, `temp/` is relative to `Assets/`.

One building generator, tiling materials, no unique bake per building. Decisions (owner, 2026-11-22): the game
mesh uses tiling + trim materials (not a baked atlas per building); ZBrush is used through a scripted bridge with
a basic demo sculpt, and the saved ZBrush tools can be edited by hand; the test building is `med_tavern`; the
preset palette stays (textures are neutral tint maps).

```
presets/<asset>.json --hb.py asset--> hip/<asset>.hip --tools/game_export.py--> SM_<asset>.fbx + game.json
tools/tilesculpt/tiles.json --blockout.py--> sculpt/<tile>/<tile>_blockout.obj
        --zbrush_run.py sculpt--> <tile>_high.obj + <tile>.ZTL --bake_tile.py--> <tile>_height.png + <tile>_id.png
tools/substance/materials/<m>.json --render_material.py--> substance/<m>.sbs (+ .sbsar)
        --> TDGAssets/SourceAssets/HBuildGame/Materials/<m>/T_<m>_{BC,N,ORM}.png
TDGAssets/Tools/HBuild/import_game.py --> /Game/HBuildGame/... + RenderTests/HBuildGame/<asset>/*.png
```

## 1. Game mesh (`tools/game_export.py`, `tools/game_export.json`)
`hython tools/game_export.py . med_tavern` — output 2 of the generator (module BEVEL) cooked with the overrides in
`game_export.json` (in memory only): `roof_tiles` 0 (the roof is one slab; shingles are in the material),
`bevel_div` 1 (one chamfer; with the authored vertex normals it shades as a soft edge), `export_mode` 1 (vertex
colour R edge, G recess, B ground dirt, A random per piece). Then `remove_hidden`: every triangle that cannot be
seen from outside is dropped (4 points per triangle, 32 rays over the hemisphere of its normal; a face is seen
when a ray leaves the building; one ring of neighbours of seen faces is kept). Rooms, stairs and floors go this
way. The generator's `interior` parm is NOT used for it: with `interior` 0 the core is built as solid volumes in
the planes of the walls and the union leaves open edges (med_tavern: open 0 -> 251); the rooms are not separate
shells either (the welded mesh is one connected shell), so a signed-volume test finds nothing.
Result: `TDGAssets/SourceAssets/HBuildGame/<asset>/SM_<asset>.fbx` (triangulated, cm, UV0 = metric tiling UVs: 1 UV =
`uv_tile` 2 m, grain parts 1 UV = `uv_tile_wood` 1 m along the member, one slot `M_<mat_id>` per material) and
`game.json` (triangles per material, hidden triangles removed, bounds, preset colours, mesh QA of the generator
output it was cut from).
med_tavern (2026-11-23, after the production QA round): 17158 triangles (9116 hidden ones removed; budget
30000 in the json), roof 593. QA of exactly this mesh in `game.json`: blocking classes 0, 2214.8 m of bevel
against 4.56 m of hard edge. The edge mask (vertex colour R) covers every chamfer since `bevel_tag.vfl` tests
the length of `n0`; before that 5 chamfers of 6 had no mask.

## 2. Tile sculpts (`tools/tilesculpt/`, data in `tiles.json`)
| step | command | result |
|---|---|---|
| blockout | `hython tools/tilesculpt/blockout.py . <tile>` | `sculpt/<tile>/<tile>_blockout.obj`: separate closed blocks with even quads (`cell`), rounded edges (`edge_r`), uneven faces (`wobble`); the pattern repeats over `size`. Blocks crossing the border are not duplicated |
| ZBrush | `python tools/tilesculpt/zbrush_run.py . sculpt <tile>` | starts ZBrush with `zbrush_job.py`: import, `divide` smooth subdivisions, the `ops` list (palette buttons / sliders), export `<tile>_high.obj`, save `<tile>.ZTL`. About 15 s; the window opens and is closed again (`--keep-open` leaves it) |
| bake | `hython tools/tilesculpt/bake_tile.py . <tile>` | `<tile>_height.png` (16 bit), `<tile>_id.png` (random grey per block), `<tile>_preview.png` (2 x 2 tiled, lit), `bake.json`. Every pixel also looks at whole-tile shifts, so the maps repeat whatever was sculpted |

Hand sculpting: open `sculpt/<tile>/<tile>.ZTL` in ZBrush, sculpt, `Tool > Export` over `<tile>_high.obj`, run the
bake and `render_material.py` again. Keep the blocks separate pieces and do not move the tool (the bake checks the
bounds against the blockout: `bounds_drift_m`).
ZBrush facts (2027, Python SDK 2026.1): `ZBrush.exe -script <py> <args>`; no headless mode, no quit call (the
launcher ends the process it started); no brush strokes from Python, only interface items by path
(`zbrush.commands.press / set`); `set_next_filename` presets the file of the next Import / Export / Save As;
Geometry / Deformation / Masking items only exist once a mesh is imported.
Tiles now: `stone_wall`, `roof_shingles` (2 x 2 m). `_high.obj` (150-200 MB) and `*.prev` are git-ignored; the
`.ZTL` files (25-30 MB each) are the editable sources.

The roof mesh follows the layout of `roof_shingles` (2026-11-29): one roof course = one row of the tile (course
length 0.2 m = 2 m / `rows` 10, rows counted from the eave of each roof plane), and the front edge of a course is
cut back at the joints between two shingles. The joints are computed in the master hip (`courses_notch`) with the
same `rand()` calls as `blockout.py` SHINGLES, from the parameters of the tab Native: Shingles Per Row / Shingle
Rows / Joint Jitter / Shingle Seed / Rounded End = `per_row` / `rows` / `width_jitter` / `seed` / `round` of
`tiles.json`. Change the two together, or the cuts leave the painted joints. Sculpting the surface of the shingles
does not move the joints. The artists' steps for a new high-poly export are in `Assets/ZBrush/README.md`.

## 3. Materials (`tools/substance/`, graphs in `materials/*.json`)
`hython tools/substance/render_material.py . <material>`:
1. `sd_run.py build` starts Substance 3D Designer with the plugin `tools/substance/plugin/hbuild_sd_job` (found
   through `SBS_DESIGNER_PYTHON_PATH` for that one process, nothing is installed). The plugin builds the graph from
   the JSON with the `sd` API, saves `substance/<material>.sbs` and exports `.sbsar`. About 10 s.
2. `sbsrender` renders the outputs; the script packs `T_<m>_BC.png` (tint map), `T_<m>_N.png` (DirectX),
   `T_<m>_ORM.png` (R AO, G roughness, B height), `preview.png`, `material.json`.
Base colour is a TINT MAP centred on mid grey: the engine multiplies it by 2 x the preset colour, so one texture
set serves every palette. `stone_wall` and `roof_shingles` read the sculpt maps as linked bitmaps (the `.sbs`
opens in Designer with them); `plaster` and `wood` are procedural (wood: grain along U, tile 1 m).
The fortification has three more graphs, all procedural (2026-11-30): `castle_stone` (tile 8 m, render with
`--size 4096`), `castle_paving`, `castle_trim` (tile 4 m): blocks from the library node Tile Random 2, whose
flood-fill output gives every block its own height, lean and colour. They have no Kuwahara "paint" filter: on the
even colour of a joint it left black cracks along the blocks. See `fortification_generator.md`, "Materials".
An enum of a library graph (the `mode` of Slope Blur) cannot be set as `SDValueEnum` (ItemNotFound, by name or by
number): the plugin now falls back to the index as an int, which the node accepts without an error. The one try
("Min" = index 1) gave a result that looked like the wrong mode (block tops went to full white), so this is not
confirmed; the castle graphs leave the mode at its default (Blur).
Designer facts (16.0.3): no headless Python and no standalone `sd`; `APIException` derives from BaseException
(catch BaseException); enum values are set by name as listed by `getEnumerators()` or by number; started from
inside hython it needs a clean environment (`render_material.clean_env`) or it dies with 0xC0000409 and restarts
itself as a detached process.

## 4. Unreal (`TDGAssets/Tools/HBuild/import_game.py`, `game_materials.json`)
`UnrealEditor.exe TDKProps.uproject -ExecutePythonScript=.../import_game.py` with
`RenderTests/HBuildGame/request.json`. Imports the textures, rebuilds `/Game/HBuildGame/_Shared/M_HB_Tile`,
imports the FBX (authored normals, vertex colours), makes one instance per slot (`game_materials.json`: mat_id ->
material, UV metres, mask strengths), places the mesh in `/Game/HBuildGame/Maps/L_HBuildGame_Review`, takes five
screenshots into `RenderTests/HBuildGame/<asset>/` and writes `report.json`.
`M_HB_Tile`: BaseColor = BC x 2 x Tint, then vertex colour A (brightness per piece), G (recess darker), R (edge
wear lighter), B (ground dirt); Normal = N; Roughness = ORM.G; AO = ORM.R; `UseTex` 0 = flat Tint (glass, cloth).
The ORM sampler must be Masks with a TC_MASKS default texture: an sRGB engine texture there fails the compile and
the mesh shows the default checker.

## State and limits (2026-11-23)
- Run end to end on `med_tavern` only; the other 13 presets were not exported. Captures looked at after the last
  export: persp b / c and close roof: no holes seen, the chimney shows its flue. The export is an open mesh by
  design (hidden faces removed). Mesh QA of the generator output behind it (`game.json`): open 0, non-manifold
  106, face-to-face 59, unbevelled 1095 (one chamfer per edge leaves more edges over the 60 degree limit than the
  2-step bevel: 648 on the same preset).
- The visibility test samples 4 points per triangle: a large face seen only through a narrow gap could be dropped.
  None seen on med_tavern; look at the captures of every new asset.
- The sculpts are scripted (subdivision, noise, inflate, polish on rounded blockouts), not hand sculpts; plaster is
  nearly flat; cloth and glass are flat colours; no moss / plaster-over-brick blending yet.
- One texture set is 2048 px for 2 m (1024 px/m); the roof silhouette is a flat slab.
- The Unreal editor returns exit code 139 while quitting after a passed run (report and captures are written).

## All buildings at once (2026-11-24)

`python TDGAssets/Tools/HBuild/run_game_batch.py [--assets a,b] [--skip-export]` runs step 1 (game mesh) and step
4 (Unreal import) for every preset with `gameready` 1, one after the other. Spots in the review map come from
`Tools/HBuild/game_layout.json`. About 100 s per building. The 14 medieval buildings are imported this way
(5 222 - 18 051 triangles each). The LOW / HIGH bake import (`import_render.py`, `/Game/HBuild`, Toony atlas) was
removed on 2026-11-24; `tools/bake_asset.py` stays as the library `game_export.py` uses.

