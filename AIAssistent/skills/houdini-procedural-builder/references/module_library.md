# Building generator: modules and how to extend them

Source of truth: the generator HDA (`hda/bldg_building_generator.hda`); `hb.py inspect --hda` shows it.
`tools/hbuild/generators/building/` (`spec.py`, `vex/*.vfl`, `build.py`) only bootstrapped it once.
Parameter table of the bootstrap interface: `hython tools/hb.py docs` (the HDA's own interface wins).

## Module space (all facade modules)
Origin = bottom-centre of one bay on the exterior wall plane. X along the facade, Y up, +Z out of the
building. Wall body z ∈ [-wall_t, 0]. Width = `bay_w`, height = the module's nominal height
(`floor_h` for W0/W, `ground_h` for D/S). Layout scales each copy by (fitted bay width / bay_w,
floor height / nominal) — keep modules close to nominal size so frames are not visibly stretched.

| token | module | key parms |
|---|---|---|
| W0 | plain wall | wall_t |
| W | window: wall around opening, frame, mullion, glass, sill, header | win_w (×bay), win_h (×floor), sill_h, frame_w, frame_d, sill_out, win_header |
| D | door: opening to the ground, frame, slab, header | door_w, door_h, frame_*, win_header |
| S | shopfront: piers, bulkhead, glazing, mullion, sign band | shop_pier, shop_bulkhead, shop_sign_h |

Non-bay modules: TRIMS (plinth, bands per upper floor, two-step cornice, L-shaped corner pilasters),
CORE (inset closed volume, flat roof surface), ROOF (flat+parapet+coping / gable with gable walls /
hip, chimney). Pitched roofs use the oriented bounding rectangle from edge 0.

## Facade patterns
Space-separated tokens per bay. If the token count equals the bay count → exact; otherwise repeated.
`center_door` + one `D` in a ground pattern → door on the centre bay, the other tokens repeat around it.
Bay count per facade = round((edge length − 2·pilaster_w) / bay_w).

## Add a facade module (example: arched window "WA") - with ops, on the existing HDA

The HDA is the source: add the module by editing it in place, not by changing `build.py`.
1. `hython tools/hb.py inspect --hda hda/bldg_building_generator.hda --format text` - see the current
   MOD_W box (node names, positions, the code of `mod_w_geo`, hand edits) and the OUTPUT merge inputs.
2. Write the bay code: `edits/snippets/mod_wa_geo.vfl` builds ONE bay in module space with
   `add_box/add_obox/add_poly`. Start it with the helpers block copied from `mod_w_geo` (between the
   `// --- hbuild helpers v...` markers) so `vex-sync` keeps it current. Read sizes only from HDA parms;
   header comment: what it builds + nominal height. Arches: the arch ring as N small boxes along the arc
   (`add_obox` with tangent X) or polygons with `add_poly`; keep the opening rectangle identical to W.
3. Ops file `edits/<stamp>_building_generator.json`:
   ```json
   {"asset": "building_generator", "reason": "arched windows for townhouse_b (spec gap)",
    "ops": [
     {"op": "add_hda_parm", "name": "arch_rise", "type": "float", "default": 0.35, "lo": 0, "hi": 2,
      "folder": "Modules", "help": "arch height above the opening (WA)"},
     {"op": "create_box", "name": "nb_mod_wa", "comment": "MOD_WA - Arched window bay", "family": "module"},
     {"op": "create_node", "type": "attribwrangle", "name": "mod_wa_geo", "box": "nb_mod_wa",
      "pos": [42.0, 0.0], "parms": {"class": 0}, "color_role": "generate"},
     {"op": "set_snippet", "node": "mod_wa_geo", "file": "edits/snippets/mod_wa_geo.vfl"},
     {"op": "create_node", "type": "attribwrangle", "name": "mod_wa_pts", "box": "nb_mod_wa",
      "pos": [43.3, 0.0], "inputs": ["OUT_LAYOUT"], "parms": {"class": 2}, "color_role": "filter"},
     {"op": "set_snippet", "node": "mod_wa_pts",
      "code": "// keep only the bays that use module \"WA\"\nif (s@module != \"WA\") removepoint(0, @ptnum);\n"},
     {"op": "create_node", "type": "copytopoints::2.0", "name": "mod_wa_copy", "box": "nb_mod_wa",
      "inputs": ["mod_wa_geo", "mod_wa_pts"], "color_role": "copy"},
     {"op": "create_node", "type": "null", "name": "OUT_MOD_WA", "box": "nb_mod_wa", "inputs": ["mod_wa_copy"],
      "color_role": "out"},
     {"op": "connect", "from": "OUT_MOD_WA", "to": "output_merge", "input": 7},
     {"op": "set_sticky_text", "sticky": "readme", "text": "<README with the WA token added>"}
    ]}
   ```
   Use the next free input of `output_merge` (inspect shows its inputs). If the module is not
   floor_h/ground_h nominal, also change the nominal choice in `layout_points` with `replace_text`.
4. `hb.py edit --hda ... --ops ... --dry-run`, read the diff; then without `--dry-run`. Check
   `changed_blocks`: the new nodes and box, `output_merge`, `layout_points` if touched, the interface,
   the sticky - nothing else.
5. `hb.py regress --hda ...`; old presets must render identically (new parms default to "off").
6. Document the token in this file's table (project copy).

## Add a non-bay feature (balcony slab on floor 2, dormers, awnings…)
New module box reading `OUT_FOOTPRINT` and/or `OUT_LAYOUT` (e.g. filter layout points by `i@floor`,
`s@module`) → its own `OUT_<NAME>` → `connect` it to a free input of `output_merge`. Toggle parm
(`add_hda_parm` type toggle, default 0) to disable. Same ops pattern as above.

## Overlays (timber framing, quoins, ivy…)
Prefer a separate module that reads OUT_LAYOUT (bay frames are known) rather than editing W/W0, so
the base modules stay simple and the overlay can be bypassed (`set_flag` bypass).

## Changing an existing module
`replace_text` for a few lines of a wrangle (the `find` text must be unique), `set_snippet` only when the
whole code changes, `set_parm` / `set_expr` for SOP parms, `create_node` with `after` to insert a step
into an existing wire. Removing nodes (`delete_node`) needs the user's OK and `--allow-delete`.
