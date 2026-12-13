# Unreal via Houdini Engine

The generator is a SOP-level HDA with one optional input (footprint curve) — the shape Houdini Engine
for Unreal handles well.

- **Parameters** appear in the Details panel in the same folders (tabs). Keep names stable: Unreal
  levels store parm values by name.
- **Presets**: the Presets tab (string menu + Apply button) runs the HDA PythonModule inside the
  Houdini Engine session. After applying, the HDA recooks with the preset values.
- **Footprint from Unreal**: set `footprint_mode` = Input curve, plug a Houdini Engine curve input or
  a spline component into input 1. Curve order is normalised by FOOTPRINT, so any winding works.
- **Materials**: prim attribute `unreal_material` (set from the Unreal tab `ue_<mat_id>`, an asset
  path such as `/Game/Env/Materials/MI_Wall.MI_Wall`). `mat_id` stays on the geometry for other DCCs.
- **UVs**: world-space box UVs (`uv_tile` metres per tile) so tileable trim sheets line up across
  modules. Add a second UV set for lightmaps only if the project does not use Lumen/virtual textures.
- **Baking**: in Unreal use the Houdini Engine Bake to Static Mesh / Actor once the look is final.
  Keep the HDA instance (or the preset) so the building can be regenerated.
- **Check in Unreal**: correct scale (Houdini m → Unreal cm handled by the plugin), materials resolve,
  no flipped faces (all faces are generated with outward winding by add_poly).

Attribute names and plugin behaviour vary with plugin versions — when something does not map, check
the installed Houdini Engine for Unreal docs and note the finding in docs/hou_api_notes.md.

## Editing an HDA that Unreal uses
- Change it with `hb.py edit --hda` like any other change; then reimport / rebuild the HDA asset in
  Unreal. Parm renames break stored values in levels: publish a new version (`--new-version`) instead.
- An expanded (folder) library is for git; give Unreal a single-file copy made with
  `hotl -l <folder>.hda <file>.hda` unless the plugin build is known to load folders.
- VEX helpers are copied into each wrangle (no `#include`), so the HDA cooks in Houdini Engine without
  any project environment.
