# Presets

`presets/<asset>.json`:
```json
{ "name": "townhouse_a",
  "generator": "bldg::building_generator::1.0",
  "concept": ["concepts/townhouse_a/front.png"],
  "notes": "anchors: door 2.3 m; back facade not shown → mirrored front",
  "parms": { "width": 10.0, "floor_n": 2, "upper_front": "W", "col_wall": [0.55, 0.42, 0.28] } }
```
- `parms` may be partial; missing parms keep HDA defaults. Prefer complete presets for shipped assets
  (copy from the closest preset) so later default changes cannot alter them.
- Colours are linear RGB lists. Menus are ints (`roof_type`: 0 flat, 1 gable, 2 hip). Toggles 0/1.
- `hb.py embed-presets --hda hda/<lib>.hda` embeds all presets of `presets/` into the HDA (section
  `presets.json`, through the edit pipeline: backup, snapshot, changelog), so the HDA's Presets tab
  (Preset menu + Apply) works in Houdini and in Unreal.
- Values tuned by hand on the node (in the GUI, or by `edit` ops on the hip) come back with
  `hython tools/hb.py preset-pull --hip hip/<asset>.hip --node /obj/<asset>/generator --name <asset>`:
  it writes every interface parm (or only non-default ones with `--non-default`) into
  `presets/<name>.json`, keeps `concept` / `notes`, and reports what changed. Never ask the user to edit
  the JSON by hand. `hou.phm().save_preset(node, "name")` inside Houdini stores values in the HDA section;
  pull them to the file the same way.
- `hbuild.presets.validate()` reports unknown parms and out-of-range values (`preset_issues` in hb.py
  output), checked against the interface read from the HDA itself (`presets.specs_from_node`). If the HDA
  differs from the bootstrap `spec.PARMS`, the HDA is right; `interface_drift` lists the difference.
  Unknown parms usually mean a renamed parm → fix the preset, not the check.
- `hb.py asset` applies a preset to a hip that already exists only with `--apply-preset`; each changed
  parm becomes a changelog line.
