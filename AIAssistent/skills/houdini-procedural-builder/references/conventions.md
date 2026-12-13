# Network conventions (enforced by hbuild/validate.py)

The person maintaining the HDA later opens it in Houdini, not in Python. Optimise for that reader.

1. **Modules = network boxes.** One job per box (FOOTPRINT, LAYOUT, MOD_W, TRIMS, ROOF, OUTPUT…). Box
   comment: `NAME - one line purpose`. Families and colours: `hbuild/conventions.py`.
2. **One exit per module:** a null `OUT_<NAME>`. Other modules read only `OUT_*` nodes. This makes any
   module replaceable, bypassable and inspectable (display flag on its OUT_).
3. **Names:** `<module>_<role>` lower case (`roof_geo`, `mod_w_pts`). No default names.
4. **No magic numbers.** Shape-defining values are HDA parms (`spec.PARMS`), read inside the HDA with
   `ch("../parm")` (VEX `ch/chi/chs/chv`). Literal numbers in VEX only for tolerances / fixed design
   ratios, with a comment. validate.py flags non-default SOP parms without expressions.
5. **VEX style:** a header comment saying what the wrangle makes and in which space; small functions;
   generated geometry carries `s@mat_id` and `s@part` (via add_poly/add_obox). One wrangle builds one
   coherent thing (one bay type, one roof) — never a whole building in one wrangle.
6. **Shared VEX helpers** (`add_poly`, `add_obox`, `add_box`) live in one file, `vex/_helpers.vfl`
   (or the project's `vex_helpers` in hbuild.json). Every wrangle that needs them keeps a copy between
   `// --- hbuild helpers v<version> ---` and `// --- end helpers ---`, so each wrangle is self-contained
   in Houdini and in Houdini Engine. To change a helper, edit that file and run `hb.py vex-sync --hda
   <lib>`: it rewrites only the marked block of every wrangle (option B; Houdini 22.0.368 cannot
   `#include` from an HDA section, and an include from HOUDINI_VEX_PATH would need that environment in
   every Houdini that cooks the HDA, Unreal included — see hou_api_notes.md). Never edit the block by hand.
7. **README sticky note** at the top of the network: data flow, attribute contract, and "the HDA is the
   source; changelog at docs/changelog". Keep it current with `set_sticky_text` when a module is added.
8. **Attribute contract** (between modules): footprint = one polygon, `cross(edge, up)` points outward;
   layout points: `P, orient, scale, s@module, i@floor, i@edge, i@bay`; output prims: `s@mat_id,
   s@part, v@Cd, s@unreal_material`, vertex `v@uv`, point/vertex `N`.
9. **Grid layout:** the bootstrap placed modules in rows on a fixed grid (`conventions.py` GRID_X /
   GRID_Y); data flows top→bottom, modules left→right. `create_node` places a new node under the node it
   reads from on that grid (a free cell to the right if taken) and never moves existing nodes: the user's
   layout is part of the file. Give `pos` when a module needs a specific place.
10. **Versioning:** additive changes keep the HDA type `::1.0`; breaking changes (renamed/removed parms,
    changed meaning) → new type `::2.0`, made by copying the definition (`hb.py edit --hda ...
    --new-version ns::name::2.0`) and editing the copy — not by rebuilding from Python — plus a migration
    note in the preset docs.
