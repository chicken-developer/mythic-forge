# Maya between Houdini and the engines: trial and recommendation (2026-12-01 / 04)

Owner: "UV đang là vấn đề khi gặp khá nhiều lỗi, cân nhắc đề xuất dùng Maya làm trung gian giữa Houdini và Game
Engine, bake và xử lý toàn bộ hip file ở Maya trước. Tạo project tại Assets/Maya."

Short answer: **do not put every building through Maya.** The UV defects that can be measured are a few rule
errors of the generator; Maya does not know those rules and left them exactly as they were. Maya is worth
keeping for two things: a unique (atlas) UV set when baked maps are wanted, and hand work on a chosen building.
The numbers behind this are below; raw data in `maya_uv_before.json` and `maya_stage.json` next to this file.

## What exists

| Thing | Where |
| --- | --- |
| Maya project (Maya 2026.3, `E:/Autodesks/Maya2026`) | `Assets/Maya`: `workspace.mel`, `scenes/buildings/<b>.mb`, `images/uv/<b>_atlas.png`, `sourceimages/`, `data/` |
| UV checks, as numbers | `tools/maya/uvqa.py` (numpy only), `tools/maya/uv_report.py` (reads any FBX / Maya scene in mayapy) |
| The stage | `tools/maya/maya_stage.py project | bake | export | list`, helpers `tools/maya/mayalib.py` |
| What an engine imports from it | `TDGAssets/SourceAssets/MayaGame/<b>/SM_<b>.fbx` + `maya.json` (git-ignored, like the hip's FBX) |

    mayapy AIAssistent/tools/maya/uv_report.py                          # all game FBX of the hip, one line each
    mayapy AIAssistent/tools/maya/uv_report.py <file.fbx|.mb> --atlas atlas
    mayapy AIAssistent/tools/maya/maya_stage.py bake med_tavern         # hip's FBX -> Maya scene, UV sets tiling + atlas
    mayapy AIAssistent/tools/maya/maya_stage.py export med_tavern       # scene -> FBX, compared with the hip's FBX

`mayapy` is `E:/Autodesks/Maya2026/bin/mayapy.exe`. `bake` does not replace a scene an artist has saved since
its bake (hash recorded in `maya_stage.json`); `--force` does. `export` reads the scene as it is.
Baked in the trial: `med_tavern` and `med_herbal_store` only.

## 1. The UV defects, measured on the 14 game meshes

The game mesh carries metric tiling UVs (one UV unit = 2 m of surface). `uv_report.py` counts, per material, the
share of surface whose texture is the wrong size, stretched, tilted, upside down or mirrored, and the length of
seams (what each number means: the header of `uvqa.py`). Sum of the 14 buildings:

| mat_id | surface m2 | m per UV | size wrong | stretched | tilted | upside down | mirrored |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| wall | 5024 | 2.00 | 0.1 % | 0.1 % | 0.0 % | 0.0 % | 0.0 % |
| roof | 4702 | 2.00 | 3.7 % | 7.7 % | 7.9 % | 2.1 % | 22.7 % |
| timber | 2700 | 2.00 | **100 %** | 0.1 % | - | - | 0.0 % |
| stone | 1294 | 2.00 | 0.1 % | 0.1 % | 0.0 % | 0.0 % | 0.0 % |
| frame | 545 | 2.00 | **100 %** | 0.0 % | - | - | 0.0 % |
| glass, trim, fabric, door | 692 | 2.00 | door 100 % | <= 0.1 % | <= 1 % | 0 % | 0 % |

No triangle without UV area on any building. Every building shows the same shares (stretched 1.8 - 3.4 %,
mirrored 3.6 - 10.3 % of its whole surface): these are rules of the generator, not accidents.

- **Wood is drawn at twice its size.** The mesh has 2 m per UV unit on timber, frame and door; the material table
  (`TDGAssets/Tools/HBuild/game_materials.json`, `uv_m` 1.0, and `game.json`'s `uv_tile_wood_m` 1.0) says 1 m.
  Unreal's `UVScale` is computed from the table, so one tile of the wood texture covers 2 m instead of 1 m. Either the generator does not apply `uv_tile_wood` in the game output or
  the table is wrong; one of the two has to change.
- **Roof, by kind of face (med_tavern):** the tops of the courses, which is what one sees, are clean (0 %
  mirrored, about 1 % stretched). The defects are on the fronts / sides of the courses (1.6 % of the roof
  surface: 66 % stretched, 41 % mirrored, 31 % wrong size) and on the undersides (47 % of the roof surface: 50 %
  mirrored, 13 % stretched).
- Seen on the way, not a UV matter: those undersides are 20,476 of the tavern's 53,904 triangles. Whether a
  camera can ever see them was not checked; if not, they are most of the distance to the 30,000 budget.
- Wood has 15,000 m of seams inside flat faces (the random offset per piece of the grain UVs); stone and wall
  have almost none. Listed, not judged: it may be what is wanted for planks.

Not measured: anything that needs eyes (a joint of the texture in an ugly place, courses of stone not meeting at
a corner; `corner_seam_m` only counts their length). **If the errors you see are not in this list, one capture
of one of them would tell me what to measure next.**

## 2. What Maya did with two buildings

| | med_herbal_store (19,050 tri) | med_tavern (53,904 tri) |
| --- | ---: | ---: |
| Non-manifold in the hip's game mesh | 36 vertices, 8 edges, 25 UVs, 6 lamina faces | 144 vertices, 57 UVs |
| Vertices after Maya's Cleanup | 9,748 -> 10,295 | 28,802 -> 30,486 |
| Unfold3D + layout of the atlas | 11 s + 54 s | 166 s + 73 s |
| Atlas: shells, coverage, overlap, outside 0-1 | 3,628, 61 %, 0, 0 | 11,178, 60 %, 0, 0 |
| Atlas texels per metre at 2048 px | 66 | 39 |
| Scene `.mb` | 6.4 MB | 18.2 MB |
| **Maya writing the FBX** | **109 s** | **1,640 s (27 min)** |
| FBX against the hip's FBX | 0 mm, normals <= 0.026 deg, colours identical | the same |
| Tiling UV defects after Maya | unchanged | unchanged |

- Unfold3D and its layout REFUSE the mesh as the hip writes it ("Mesh has non-manifold vertices"). Maya's
  Cleanup (non-manifold, cleanup only) makes it acceptable by splitting vertices; it moved nothing (0 mm) and
  turned normals by at most 0.03 degrees. The lamina faces and non-manifold edges of the herbal store are
  defects of the game mesh that the hip's QA does not report on that output.
- The atlas is valid, not good: a building is thousands of separate pieces (every course of the roof is one), so
  the atlas is thousands of slivers at 60 % coverage (`Assets/Maya/images/uv/*_atlas.png`). A cleaner atlas needs
  fewer, larger pieces from the generator, not a different packer.
- Maya's FBX export is the bottleneck. 109 s for 19,000 triangles and 27 minutes for 54,000 is steeper than
  quadratic. Five variants on the herbal store (plug-in defaults, one material, no colour set, no atlas set,
  normals unlocked: 84 - 160 s, measured while another export ran) did not find a cause; smoothing groups off
  did not help. By that scaling the 14 buildings would take about 2.5 hours to write and the fortification ring
  (94,588 triangles) about 2 hours alone. This is an extrapolation from two points. Untried: one mesh per
  material, USD instead of FBX.
- Read back by a second FBX reader (the Godot test project of that week, removed on 2026-12-04): both UV sets
  (the atlas inside 0-1), 10 surfaces `M_<mat_id>`, normals and vertex colours arrive. Unreal was not tried: the
  import would write into the review project.

## 3. Recommendation

1. **Fix the measured defects where the rules are, in the master hip**, and rerun `uv_report.py` as the check:
   the wood scale (or the table), a projection of their own for the fronts and sides of roof courses, and a
   decision on the undersides (cull them if no camera sees them, else give them the slope's UVs). Maya has no
   notion of "course", "eave" or "grain along the member"; in the trial it passed every one of these through.
2. **Count non-manifold vertices / edges and lamina faces on the game output** in the hip's QA: they exist there
   today and any DCC with a stricter kernel than Unreal's importer will stumble on them.
3. **Keep Maya as an optional station, not a stage**: for a building that needs hand-made UVs, and for the atlas
   set once baked maps (lightmaps, unique AO) are actually wanted. A mandatory Maya step costs minutes to hours
   per regeneration, adds a clean-up that changes vertex counts, and makes every hand edit something a rebake of
   the hip has to preserve or throw away.
4. `uv_report.py` is worth keeping whatever is decided: it is what found the wood scale.

Not decided here: whether the wood table or the generator is right; whether the scenes of `Assets/Maya` are
committed (`*.mb` / `*.ma` are set to LFS in `Assets/.gitattributes`, nothing is committed).
