# Blender pipeline (headless, scripted)

Started 2026-11-25 as a test next to the Houdini `hbuild` flow: one building is
written as Python, built and baked by Blender in background mode, and exported
as a game-ready mesh with one PBR texture set per object.

Blender: `E:/Blender/blender.exe` (5.3.0, Python 3.13, numpy and OpenImageIO
inside; no Pillow). Everything runs with `-b --factory-startup`, Cycles on CPU.
`HB_CPU_SHARE` (default 0.7) sets the render / bake threads.

## Where things are

| What | Where |
| --- | --- |
| Library | `AIAssistent/tools/blender/blib/`: `meshkit.py` (parts, UV islands, packer), `nodekit.py` + `materials.py` (procedural source materials), `bakekit.py` (bake, texture post, QA numbers), `scenekit.py` (preview lights / cameras) |
| Bakery asset | `AIAssistent/tools/blender/bakery/`: `model.py` (geometry), `run.py` (stages), `stages.py` (bake / export / render), `verify.py` (re-import check) |
| Results | `Assets/Blender/test/`: `bakery_gameready.blend`, `export/SM_Bakery.fbx` + `.glb`, `textures/T_Bakery_*_{BC,N,N_DX,ORM,E}.png` (no `E` for a set in which nothing glows), `renders/`, `ref/` |
| Scratch | `Assets/Blender/temp/bakery/` (source blend with the procedural materials, logs, test renders; git-ignored) |
| Numbers | `AIAssistent/docs/blender_bakery_report.json` (written by the bake stage) |

## Run

From the repository root, one stage per process:

```bash
B=/e/Blender/blender.exe; R=AIAssistent/tools/blender/bakery/run.py
"$B" -b --factory-startup --python $R -- build [--preview hero front left back]
"$B" -b --factory-startup --python $R -- bake [--scale 0.25]
"$B" -b --factory-startup --python $R -- export
"$B" -b --factory-startup --python $R -- render [hero back front left rear top close] [--samples 192]
"$B" -b --factory-startup --python AIAssistent/tools/blender/bakery/verify.py
```

`--scale 0.25` bakes at a quarter of the texture size (under a minute) to check a
change before the full bake. A full round (build, 4K + 2K bake, export, 7 renders,
sheets) takes about 15 minutes on this workstation at 70 % of the threads; the
script for it is `bash AIAssistent/diagnostics/blender_full_round.sh` (run it in the background).

## How the asset is made

1. **Low-poly only, written as parts.** `meshkit.Part` collects boxes, prisms,
   lathes and raw faces. There is no high-poly mesh. Hidden faces (backs of
   timber, bottoms) are not created.
2. **UVs are authored with the geometry.** Every face belongs to an island whose
   UVs are in metres, so one texel density holds for the whole set
   (`td` scales an island down, e.g. soffits). Every hard edge is an island
   border. A skyline packer places the island rectangles on whole pixels with a
   fixed gap. Placing a part twice makes an instance: it shares the texels of
   the first copy (crates, loaves, bushes, lanterns).
3. **Detail comes from procedural Cycles materials**, evaluated in two corner
   attributes written by meshkit: `lp` (3D position, grain along x) and `pc`
   (face-local metres + one random per piece). Rounded edges are the Bevel
   shader node, relief is bump, edge wear / cavity dirt use Bevel + AO nodes.
4. **Bake** (mesh triangulated first, MikkTSpace): base colour, roughness /
   metallic / coverage and emission as EMIT bakes of named reroutes, tangent
   normal, AO of the assembled scene. numpy then multiplies half of the AO into
   the base colour, packs ORM (AO, roughness, metallic), dilates the islands and
   writes PNGs. `N` is OpenGL (Blender, glTF); `N_DX` has the green channel
   flipped for Unreal.
5. **Game-ready blend**: two meshes (`SM_Bakery_Building` 4K set,
   `SM_Bakery_Props` 2K set), one material each, plus two `UCX_` collision hulls.
6. **Previews** are rendered from that blend, i.e. from the baked low-poly, not
   from the procedural source.

Topology of the parts follows `AIAssistent/skills/design-hda-building/references/topology-rules.md`
(2026-11-26). This flow is its level A case with two stated exceptions: the bevel exists only in the
normal map (Bevel shader, rule 4.1), and faces that are never seen are left out (rule 6, exception).
Curved parts made by a lathe are level B: quads, even segments, no fan pole on a visible smooth cap.

## Checks that are part of a round

- `build` prints, per set: islands, texel density, hard edges, faces dropped as duplicates.
  Hard edges must not be 0 (it was once: bmesh faces have no normal until `normal_update()`).
- `bake` writes triangle / vertex counts, UV coverage, texel density percentiles, degenerate
  triangles and UVs outside 0-1 to `blender_bakery_report.json`. Open edges are expected:
  backs of timber and bottoms of props are left out on purpose.
- `verify.py` re-imports FBX and GLB into empty scenes and compares counts, UV layers,
  materials, scale and size, then renders the re-imported GLB.
- Look at `renders/bakery_vs_concept.png`, `bakery_close.png` and `bakery_wire.png`.

## Limits

- Normal maps hold bevels and procedural relief only; nothing is sculpted.
- No LODs and no lightmap UV channel (UV0 has stacked instances); the engine has
  to generate them.
- Foliage is an opaque low-poly volume with loose single-sided leaves, not alpha cards. In an
  engine the props material should be two-sided, or leaves seen from behind are culled.
- The paved pad in the renders (`Preview_Ground`) is preview-only and is not exported.
- Not imported into Unreal yet: `verify.py` only re-imports FBX / GLB into Blender.
