---
name: "houdini-gameready-building"
description: "Make procedural Houdini buildings/environment assets game-ready for Unreal: welded topology, bevels, normals, UVs, instanced roof tiles/planks/stone, wear masks, mesh QA. Extends houdini-procedural-builder; works by editing the existing HDA/hip in place (hb.py edit), never by regenerating it."
---

# Houdini game-ready building

This skill is a **layer on top of `houdini-procedural-builder` (HPB)**. HPB gets the layout right
(massing, bays, trims, roof, readable HDA, presets). This skill makes the output **game-ready**:
clean topology, bevelled hard edges, authored normals, per-part UVs, instanced surface detail
(roof tiles, planks, stones), vertex-colour wear masks, and a **measured mesh QA gate**.

Why this exists: HPB judges results only by silhouette in flat-Cd OpenGL renders, and its
`validate.py` lints the *network*, not the *mesh*. Stacked boxes, internal faces, unbevelled
corners and missing normals/UVs are invisible there. Here they are measured, and a build with mesh
errors is not done.

## Inherited from HPB (unchanged, still binding)

Load `houdini-procedural-builder` first (Skill tool) and follow it (hbuild 0.2: `hb.py inspect`,
`snapshot`, `edit`, `references/editing.md`). If it is not available, these rules still apply and the
project's `tools/hbuild` is the tooling.

- **Generator vs preset.** One generator HDA, one preset JSON per concept. Game-ready settings are
  generator parms (folder `GameReady`) with good defaults; presets override only style values
  (e.g. chunkier bevels). Never fork the generator per building.
- **Readable networks.** Every new module is a network box with one `OUT_<NAME>` null, named
  nodes, no magic numbers (all values are HDA parms read with `ch("../parm")`), one wrangle builds
  one coherent thing, and the README sticky is updated (`set_sticky_text`).
- **Verify, don't claim**, now extended: cook OK, **mesh QA = 0 errors**, silhouette matches, and
  the shading renders were looked at. Say plainly what still differs.
- **Source of truth is the HDA and hip files** in the project (`hda/`, `hip/`). `tools/hbuild` is tooling
  (inspect, edit, render, validate, QA), not a generator to re-run. Never regenerate a network that already
  exists: hand edits in Houdini are as valid as yours and must survive every change you make.
- **Read before you edit.** Before every change, inspect the current state of the file (`hb.py inspect`):
  nodes, wires, non-default parms and expressions, wrangle code, HDA interface, boxes, stickies, errors.
  Never assume the file still matches what an earlier session built.
- **Surgical edits.** Make the smallest change that does the job: set a parm, rewrite one wrangle, insert
  and wire a few nodes, add one HDA parm. Keep existing node names, positions, boxes, colours and stickies.
  Deleting or rebuilding a module needs the user's explicit OK.
- **Every save is recoverable.** Before saving, back up the previous file (`<name>_v###.hip`, HDA backup in
  `hda/_backup/`), write a text snapshot before and after (`snapshots/<asset>/`), and append one line per
  change to `docs/changelog/<asset>.md` (node / parm, old → new, why).
- **One writer at a time.** If the file is open in a Houdini GUI session, edit it through that session
  (Houdini MCP) or ask the user to save and close it first. Never edit the same file with hython while the
  GUI has it open: the next GUI save would overwrite your change.
- **Houdini 22.** Confirm every SOP parm name used here (Boolean, Divide, Fuse, Clean, Group Create,
  PolyBevel, Normal, Sweep, Connectivity, VDB from Polygons, Copy to Points, Unpack) during the
  selftest, and confirm the VEX function signatures (`intersect_all`, `hedge_*`, `maketransform`).
  Log each one in `docs/hou_api_notes.md` as `H22.0.<build>: <call> - <changed / confirmed OK>`.
- **Additive changes + regress.** Changing the output geometry is a breaking change, so publish
  the game-ready generator as HDA type `::2.0` by **copying the `::1.0` definition and editing the copy**
  (`hb.py edit --hda hda/<lib>.hda --new-version bldg::building_generator::2.0 --ops ...`; without
  `--replace-old` both types stay in the library) and keep `::1.0` for comparison. Never rebuild `::2.0`
  from Python. `hb.py regress` (it runs on copies of the hips) must show the **same silhouette** (bbox
  within 1 %, same front/side outline). Only surface quality may change.

## Added ground rules

1. **Measure, don't eyeball.** Mesh errors do not show in flat-colour renders. QA counters decide.
2. **One solid, not stacked boxes.** Walls come from the footprint as one closed solid, and openings
   are *cut* with Boolean. Never build a wall from 4 boxes around a hole. Boxes are fine as
   construction input, but a module's OUT must be welded, cleaned geometry.
3. **Mitred corners come from sweeps.** Trims (plinth, bands, cornice) and frames are a profile
   swept along a closed curve, not boxes overlapping at corners.
4. **No 0 mm edges.** Every visible hard edge is bevelled. Glass and decals are the exception, listed
   in `qa_nobevel_parts`.
5. **Normals are authored.** Use vertex normals with a cusp angle and face-area weighting. Never
   leave normals for Unreal to guess.
6. **Repeated detail is instanced.** Roof tiles, ridge caps, planks, bricks and stones are packed
   prims of one prototype. Houdini Engine turns them into instanced static meshes.
7. **Geometry vs material.** If it changes the silhouette or catches light at grazing angles, it is
   geometry (tiles, eave planks, corner stones). If it is flat surface detail, it belongs to the
   material (tiling albedo/normal, trim sheet). Write this decision into the spec for each material.
8. **`Cd` means one thing at a time.** In preview mode `Cd` is the palette. In Unreal mode `Cd` and
   `Alpha` are the vertex-colour masks. `export_mode` switches between them.

## Attribute contract v2 (extends HPB section 8)

| class | attribute | meaning |
|---|---|---|
| prim | `s@mat_id`, `s@part`, `s@unreal_material` | as HPB |
| prim | `i@piece` | connected piece id (Connectivity SOP), used for random variation |
| prim | `v@gx`, `v@gorg` | long axis and origin of a box piece (written by `add_obox`), for wood grain |
| prim groups | `bevel_faces`, `recess_faces`, `roof_plane` | bevel strips, reveals/soffits, tile-able roof planes |
| vertex | `N` | authored normals |
| vertex | `uv` | UV0: tiling, grain or trim-sheet, depending on the part |
| vertex | `Cd`, `Alpha` (Unreal mode) | R = edge (bevel), G = recess, B = ground dirt (height), A = per-piece random |
| prim | `Cd` (preview mode) | palette, as HPB |

Vertex colours are written **per vertex, per face**, never per point. A big flat wall face then
stays 0 while its bevel strip is 1. Point colours would interpolate across the whole face. Unreal
keeps per-wedge vertex colours.

## New HDA parms (folder `GameReady`; starting defaults for the cute-stylized look)

| parm | default | use |
|---|---|---|
| `interior` | 0 | 0 = solid mass with recessed openings (cheap, exterior-only); 1 = hollow walls with through openings |
| `bevel_w`, `bevel_seg`, `bevel_min_angle` | 0.025 m, 2, 40 deg | PolyBevel offset, divisions, edge-angle threshold |
| `cusp` | 40 deg | Normal SOP cusp angle (above the bevel step angle, below the hard angle) |
| `uv_tile_wood`, `uv_tile_trim` | 1.0 m, 1.0 m | metres per UV unit for grain and trim parts (`uv_tile` from HPB stays for tiling parts) |
| `trim_rows` | `cornice:0:0.125 band:0.125:0.25 plinth:0.25:0.375 frame:0.375:0.5 sill:0.5:0.5625` | trim-sheet V band per part |
| `grain_parts` | `plank beam door` | parts that get along-axis grain UVs |
| `tile_w`, `tile_l`, `tile_t`, `tile_overlap` | 0.28, 0.42, 0.03, 0.12 m | roof tile size and course overlap |
| `tile_jitter`, `tile_lift`, `tile_edge` | 4 deg, 0.03 m, 0.35 | yaw randomness, height above the deck, edge margin (x tile_w) |
| `dirt_h`, `seed` | 1.2 m, 0 | ground-dirt fade height, random seed |
| `export_mode` | 0 | 0 = preview (palette Cd), 1 = Unreal (mask Cd/Alpha) |
| `qa_eps`, `qa_hard_angle`, `qa_voxel` | 0.001 m, 50 deg, 0.02 m | QA tolerances |
| `qa_open_parts`, `qa_nobevel_parts` | `""`, `glass` | parts allowed to be open or unbevelled |
| `qa_texel_spread` | 2.0 | max 95th/5th-percentile texel-density ratio within one `mat_id` |

With `bevel_seg` 2 on a 90 deg corner, each step is 30 deg. That is below `cusp` (40), so shading is
smooth across the bevel, and below `qa_hard_angle` (50), so QA passes. An unbevelled 90 deg edge fails.

## Workflow

### 0. Bootstrap
1. Do HPB step 0 (hython, `houdini_env.json`, copy `tools/hbuild`, selftest).
2. Install the game-ready layer into the project:
   - `tools/hbuild/meshqa.py` from **Reference snippets** below (it is tooling: it reads `OUT_QA`, it does not
     build nodes), and `GAMEREADY_VERSION = "1.0"` in `tools/hbuild/__init__.py`. Never overwrite a newer copy.
   - Add the QA module and new wrangles to the existing HDA with `hb.py edit` (one ops file per module):
     put each VEX snippet in `edits/snippets/<node>.vfl`, then `create_box` + `create_node` (+ `set_snippet`)
     + `connect` + `add_hda_parm` for its parms. Do not write them into `vex/` to rebuild the HDA.
3. Hook mesh QA into `hb.py asset` / `selftest` (a tooling change in `tools/hb.py`, `run_asset`): call
   `meshqa.check(hda_node)` after `validate.check`.
   Put the result in the summary JSON as `mesh_qa`, and set `ok = false` if `mesh_qa.errors` is non-empty.

### 1. Baseline before changing anything
`hb.py inspect --hda` the generator, then add only the QA module (below) with one ops file
(`edits/<stamp>_<generator>_qa.json`: box `QA`, nodes `qa_unpack qa_init qa_topo qa_vdb qa_buried qa_uv
qa_color OUT_QA` as a branch from `OUT`, the `qa_*` parms with `add_hda_parm` in folder `GameReady`).
Run `hb.py regress` and report the QA counters per building to the user. These are the numbers to beat,
and they show which modules cause most errors. Example of the first ops:
```json
{"asset": "building_generator", "reason": "game-ready step 1: mesh QA branch",
 "ops": [
  {"op": "add_hda_parm", "name": "qa_eps", "type": "float", "default": 0.001, "lo": 0, "hi": 0.1, "folder": "GameReady"},
  {"op": "create_box", "name": "nb_qa", "comment": "QA - mesh counters (branch, never feeds OUT)", "family": "output"},
  {"op": "create_node", "type": "unpack", "name": "qa_unpack", "inputs": ["OUT"], "box": "nb_qa"},
  {"op": "create_node", "type": "attribwrangle", "name": "qa_init", "inputs": ["qa_unpack"], "box": "nb_qa",
   "parms": {"class": 0}},
  {"op": "set_snippet", "node": "qa_init", "file": "edits/snippets/qa_init.vfl"}
 ]}
```

### 2. Spec: game-ready section
Add to `specs/<asset>.md`:
- target (stylized/realistic), triangle budget, Nanite yes/no, `interior` 0/1
- per material: geometry or material (rule 7), tiling vs trim sheet vs grain, texel density
- instanced detail list (tiles, ridge caps, planks, stones) and their prototypes
- wear look (stylized: clean bright edge strips; realistic: noisy chips)

### 3. Convert the generator, one module at a time (QA + regress after each)
Each module = one ops file applied to the `::2.0` copy with `hb.py edit --hda` + its snapshot diff (read
`changed_blocks`: only that module's box, the OUTPUT merge and the interface) + mesh QA + `hb.py regress`
+ one changelog block. Inspect the module before writing its ops: the user may have changed it by hand.
1. **WALLS.** Build a solid from `OUT_FOOTPRINT` (PolyExtrude to the wall height, both caps on).
   - For `interior=1`, subtract a solid from the footprint inset by `wall_t` (reuse the mitre logic of `core.vfl`).
   - Copy cutter boxes to the layout points of W/D/S, sized from `win_w/win_h/door_*`. Cutter depth is
     the reveal depth for `interior=0`, or through the wall for `interior=1`.
   - Boolean subtract, with the output group *B inside A* named `recess_faces`.
   - Then Divide (convex polygons, max 4 sides), Fuse (`qa_eps`), and Clean (degenerate).
   - Remove the wall boxes from `mod_w/mod_d/mod_s` with `replace_text` on their code (only the wall
     lines), so those modules build only frames, glass, sills and headers. Whole nodes that become
     unused are removed with `delete_node` and `--allow-delete` only after the user agreed to the
     list (name the nodes when you ask).
2. **TRIMS.** Plinth, bands and cornice are a profile curve (from parms) swept along the footprint
   offset curve (closed, quads, UVs on). This gives mitred corners for free.
   Pilasters and quoins stay separate parts embedded 1-2 cm into the wall, with no coplanar faces.
3. **FRAMES.** Sweep the frame profile along the opening rectangle, giving one shell per frame.
   Glass sits behind it, not coplanar with anything.
4. **ROOF.** Keep HPB's roof shapes but output a closed deck with thickness and overhang.
   - Tag the slope faces `roof_plane` and the soffits `recess_faces`.
   - Add **ROOF_TILES**: `roof_tiles.vfl` makes points, then Copy to Points (pack and instance) of `TILE_PROTO`.
   - `TILE_PROTO` is one curved tile in tile space (X across, Y = normal, Z down-slope): an arc
     profile swept along Z, `tile_t` thick, bevelled, grain UV along Z, normals and masks done inside the prototype.
   - **RIDGE_CAPS**: points every `tile_w` along edges shared by two `roof_plane` faces, oriented along the edge, instancing `RIDGE_PROTO`.
5. **DETAIL (as the spec requires).**
   - Planks: split wood faces into strips, each one an `add_obox` piece with a gap.
   - Stone and brick: a block pattern of separate pieces, with Labs Edge Damage only on silhouette pieces (corners, quoins).
   - Each new detail module is its own box, can be bypassed, and reads `OUT_LAYOUT`/`OUT_FOOTPRINT`.
6. **BEVEL.** For each module before its OUT, apply Group Create (edges, min edge angle =
   `bevel_min_angle`, only parts not in `qa_nobevel_parts`) and then PolyBevel.
   PolyBevel settings: offset `bevel_w`, divisions `bevel_seg`, ignore flat edges, prevent
   intersections, output group `bevel_faces`.
7. **OUTPUT** (replaces HPB's `look -> uv -> normal`):
   `merge -> look -> piece (Connectivity, prims, attr piece) -> uv (HPB box projection, tiling parts)
   -> uv_grain -> uv_trim -> normals (vertices, cusp = ch("../cusp"), weighting by face area)
   -> masks -> export (Switch on export_mode) -> OUT`.
8. **QA module** (a branch from OUT, so it never changes OUT):
   `OUT -> qa_unpack (Unpack, transfer all attribs) -> qa_init -> qa_topo -> qa_buried (input 1: VDB from
   Polygons of qa_unpack, voxel qa_voxel, name surface) -> qa_uv -> qa_color -> OUT_QA`.

Extend HPB's `add_obox` helper additively: for every prim it creates, also
`setprimattrib(0, "gx", pr, X); setprimattrib(0, "gorg", pr, c);`. Change the project's helper file
(`vex/_helpers.vfl` or `vex_helpers` in hbuild.json) and run `hb.py vex-sync --hda hda/<lib>.hda`: it
rewrites only the marked helpers block of every wrangle.

### 4. Verify loop (HPB loop plus these)
1. `mesh_qa.errors` must be empty **before** visual rounds count. Fix the module named by the
   `qa_*` group: display `OUT_QA`, where offenders are red. Each fix is an ops file (`set_parm`,
   `replace_text`, `create_node ... after`), with its snapshot diff and changelog line.
2. Silhouette: HPB views, compared with the `::1.0` render of the same preset.
3. Shading renders (extend `scene.py`):
   - lit neutral gray (`export_mode` 0 with `Cd` overridden to 0.6 gray)
   - wireframe (Convert Line of OUT; use the ROP's wire mode instead if H22 has one, and log it)
   - QA colours from `OUT_QA`
   - close-up cameras on a building corner, one window bay and one eave
4. Add these to the contact sheet: concept | preview | lit gray | wire | QA | close-ups.
5. Shading checklist:
   - corners show a thin highlight strip, with no black seams or smeared gradients on flat walls
   - tiles overlap downhill without gaps or floating
   - no z-fighting where a trim meets a wall
   - the reveal depth reads in silhouette
6. Stop when QA is clean, the silhouette matches, and the checklist passes. List what remains (e.g. needs a texture).

### 5. Unreal
- `export_mode` = 1. Packed prims become instanced static meshes. Enable Nanite on the module and
  prototype meshes.
- Build settings: **Recompute Normals off**, tangents MikkTSpace. Set this in the plugin's
  generated-mesh settings or on the baked mesh. Check that vertex colours were imported.
- `M_Building_Master` (one master, one MI per `mat_id`):
  - UV0 drives the tiling / trim / grain albedo, normal and ORM, plus a detail normal.
  - VertexColor.R: edge wear. Lerp toward `EdgeTint` and lower roughness, broken up by world-space noise.
    For stylized, a clean bright strip.
  - VertexColor.G: recess darkening.
  - VertexColor.B: ground dirt (`DirtColor` x noise).
  - VertexColor.A: per-piece hue/brightness variation (tiles, planks, stones).
- Check scale, materials, that the tiles are instanced (not merged), the per-building draw calls, and
  how the building looks under Lumen.

### 6. Hand-over (HPB report plus)
- HPB's edit report: backup paths, snapshot diffs, new changelog lines, hand edits found and kept.
- QA table per preset: every counter, the baseline from step 1 against now.
- Unique triangles vs instanced, instance counts per prototype.
- Texel density per `mat_id`, which parms the preset overrides, and what still needs texturing or modelling.

## Reference snippets

The VEX and Python below are templates, not a source to rebuild from. VEX goes into the existing HDA:
save it as `edits/snippets/<node>.vfl` and add it with `create_node` + `set_snippet` (or `replace_text`
on an existing wrangle) through `hb.py edit`; from then on the code inside the HDA is the version that
counts (`hb.py inspect` shows it). `meshqa.py` is a tooling file in `tools/hbuild` (it reads OUT_QA
and builds no network), so it is written into the project as a file.

### `edits/snippets/qa_init.vfl` (run over detail)
```c
// QA / init: zero every counter so meshqa.py always finds them.
string names[] = {"qa_open", "qa_nonmanifold", "qa_zero_area", "qa_concave", "qa_zfight",
                  "qa_backtoback", "qa_unbevelled", "qa_no_material", "qa_zero_uv",
                  "qa_buried", "qa_ngon"};
foreach (string nm; names) setdetailattrib(0, nm, 0, "set");
```

### `edits/snippets/qa_topo.vfl` (run over primitives, unpacked final output)
```c
// QA / topo: flags offending prims into groups qa_* and counts them (detail attrib, add mode).
// Needs fused points: hedge_equivcount 1 = open edge, 2 = manifold, >2 = non-manifold.
void flag(string name; int pr) { setprimgroup(0, name, pr, 1); setdetailattrib(0, name, 1, "add"); }

float eps     = chf("../qa_eps");
float hard    = radians(chf("../qa_hard_angle"));
int   open_ok = find(split(chs("../qa_open_parts")), s@part) >= 0;
int   nobevel = find(split(chs("../qa_nobevel_parts")), s@part) >= 0;
vector n = prim_normal(0, @primnum, 0.5, 0.5);
vector c = prim(0, "P", @primnum);                 // average of the prim's points
int   nv = primvertexcount(0, @primnum);

if (primintrinsic(0, "measuredarea", @primnum) < eps * eps) flag("qa_zero_area", @primnum);
if (s@unreal_material == "") flag("qa_no_material", @primnum);

if (nv > 4) {                                       // n-gons: warning; concave n-gons: error
    setdetailattrib(0, "qa_ngon", 1, "add");
    for (int i = 0; i < nv; i++) {
        vector a = point(0, "P", primpoint(0, @primnum, i));
        vector b = point(0, "P", primpoint(0, @primnum, (i + 1) % nv));
        vector d = point(0, "P", primpoint(0, @primnum, (i + 2) % nv));
        // Houdini winding: a convex turn points along -N (see add_poly in _helpers.vfl)
        if (dot(cross(b - a, d - b), n) > eps * eps) { flag("qa_concave", @primnum); break; }
    }
}

int h0 = primhedge(0, @primnum);
int h = h0;
do {
    if (hedge_isprimary(0, h)) {
        int k = hedge_equivcount(0, h);
        if (k == 1 && !open_ok) flag("qa_open", @primnum);           // also reveals T-junctions
        else if (k > 2) flag("qa_nonmanifold", @primnum);
        else if (k == 2 && !nobevel) {
            vector n2 = prim_normal(0, hedge_prim(0, hedge_nextequiv(0, h)), 0.5, 0.5);
            if (acos(clamp(dot(n, n2), -1, 1)) > hard) flag("qa_unbevelled", @primnum);
        }
    }
    h = hedge_next(0, h);
} while (h != h0);

// coplanar faces of other shells at the centroid: same facing = z-fight, opposite = touching
// face to face (internal faces from stacked boxes). Centroid sampling misses partial overlaps.
vector hp[]; int hpr[]; vector huvw[];
intersect_all(0, "", c + n * eps, -n * (2 * eps), hp, hpr, huvw, eps * 0.1, eps * 0.1);
foreach (int p; hpr) {
    if (p == @primnum) continue;
    float dn = dot(prim_normal(0, p, 0.5, 0.5), n);
    if (dn > 0.99) flag("qa_zfight", @primnum);
    else if (dn < -0.99) flag("qa_backtoback", @primnum);
}
```

### `edits/snippets/qa_buried.vfl` (run over primitives; input 1 = SDF `surface` of the output)
```c
// QA / buried: faces whose outside lies inside another solid are hidden: wasted triangles and a
// sign of stacked boxes. Warning only (embedded pilasters/frames are allowed). Needs closed shells.
vector n = prim_normal(0, @primnum, 0.5, 0.5);
vector c = prim(0, "P", @primnum);
float  e = 2.0 * chf("../qa_voxel");
if (volumesample(1, "surface", c + n * e) < -0.5 * e) {
    setprimgroup(0, "qa_buried", @primnum, 1);
    setdetailattrib(0, "qa_buried", 1, "add");
}
```

### `edits/snippets/qa_uv.vfl` (run over primitives)
```c
// QA / uv: f@qa_texel = sqrt(UV area / 3D area) (UV units per metre); zero-UV faces are errors.
int nv = primvertexcount(0, @primnum);
float a2 = 0;
for (int i = 0; i < nv; i++) {
    vector p = vertex(0, "uv", primvertex(0, @primnum, i));
    vector q = vertex(0, "uv", primvertex(0, @primnum, (i + 1) % nv));
    a2 += p.x * q.y - q.x * p.y;
}
float uva  = abs(a2) * 0.5;
float area = primintrinsic(0, "measuredarea", @primnum);
float eps  = chf("../qa_eps");
f@qa_texel = area > 0 ? sqrt(uva / area) : 0;
if (area > eps * eps && uva < 1e-10) {
    setprimgroup(0, "qa_zero_uv", @primnum, 1);
    setdetailattrib(0, "qa_zero_uv", 1, "add");
}
```

### `edits/snippets/qa_color.vfl` (run over primitives)
```c
// QA / color: red = error group, orange = warning group, gray = clean. For the QA render.
string errs[] = {"qa_open", "qa_nonmanifold", "qa_zero_area", "qa_concave", "qa_zfight",
                 "qa_backtoback", "qa_unbevelled", "qa_no_material", "qa_zero_uv"};
v@Cd = {0.6, 0.6, 0.6};
if (inprimgroup(0, "qa_buried", @primnum)) v@Cd = {1.0, 0.55, 0.1};
foreach (string g; errs) if (inprimgroup(0, g, @primnum)) v@Cd = {1.0, 0.05, 0.05};
```

### `edits/snippets/roof_tiles.vfl` (run over primitives of group `roof_plane`)
```c
// ROOF_TILES / tile_pts: one point per tile, courses from the eave up to the ridge.
// Tile space: X across the slope, Y = roof normal, Z = down-slope. The plane prims are removed.
int inside(vector q; vector poly[]) {
    int c = 0;
    int n = len(poly);
    for (int i = 0; i < n; i++) {
        vector p0 = poly[i];
        vector p1 = poly[(i + 1) % n];
        if ((p0.y > q.y) != (p1.y > q.y) &&
            q.x < (p1.x - p0.x) * (q.y - p0.y) / (p1.y - p0.y) + p0.x) c = !c;
    }
    return c;
}
float edgedist(vector q; vector poly[]) {
    float d = 1e9;
    int n = len(poly);
    for (int i = 0; i < n; i++) {
        vector p0 = poly[i];
        vector e = poly[(i + 1) % n] - p0;
        float t = clamp(dot(q - p0, e) / max(dot(e, e), 1e-12), 0, 1);
        d = min(d, length(q - (p0 + e * t)));
    }
    return d;
}

float tw = ch("../tile_w");
float tl = ch("../tile_l");
float step = max(tl - ch("../tile_overlap"), 1e-3);
float jit  = radians(ch("../tile_jitter"));
float tilt = atan(ch("../tile_t") / step);          // lower end rests on the course below
float lift = ch("../tile_lift");
float margin = ch("../tile_edge") * tw;

vector n = prim_normal(0, @primnum, 0.5, 0.5);
vector s = normalize(set(0, 1, 0) - n * n.y);      // up-slope
vector a = normalize(cross(s, n));                  // across
int pts[] = primpoints(0, @primnum);
vector o = point(0, "P", pts[0]);
vector poly[];
float x0 = 1e9; float x1 = -1e9; float y0 = 1e9; float y1 = -1e9;
foreach (int pt; pts) {
    vector d = point(0, "P", pt) - o;
    vector q = set(dot(d, a), dot(d, s), 0);
    append(poly, q);
    x0 = min(x0, q.x); x1 = max(x1, q.x); y0 = min(y0, q.y); y1 = max(y1, q.y);
}

int row = 0;
for (float y = y0 + tl * 0.5; y <= y1; y += step) {
    float off = (row % 2) ? tw * 0.5 : 0.0;
    for (float x = x0 + off; x <= x1; x += tw) {
        vector q = set(x, y, 0);
        if (!inside(q, poly) || edgedist(q, poly) < margin) continue;
        float r = rand(set(@primnum, row, x * 13.1) + chi("../seed"));
        matrix3 m = maketransform(-s, n);           // Z down-slope, Y = normal
        rotate(m, tilt, a);                         // check visually: flip the sign if tiles dig in
        rotate(m, (r - 0.5) * 2 * jit, n);
        int np = addpoint(0, o + a * x + s * y + n * lift);
        setpointattrib(0, "orient", np, quaternion(m));
        setpointattrib(0, "rand", np, r);
        setpointattrib(0, "row", np, row);
    }
    row++;
}
removeprim(0, @primnum, 1);
```

### `edits/snippets/uv_grain.vfl` (run over vertices)
```c
// UV_GRAIN: wood grain runs along the piece's long axis v@gx (from add_obox); a random offset per
// piece stops planks repeating. End-grain faces use another in-plane axis.
if (find(split(chs("../grain_parts")), s@part) >= 0) {
    vector n  = prim_normal(0, @primnum, 0.5, 0.5);
    vector gx = normalize(prim(0, "gx", @primnum));
    vector o  = prim(0, "gorg", @primnum);
    float  k  = 1.0 / max(ch("../uv_tile_wood"), 1e-3);
    vector side = cross(n, gx);
    if (length(side) < 0.3) { gx = abs(n.y) < 0.9 ? set(0, 1, 0) : set(1, 0, 0); side = cross(n, gx); }
    side = normalize(side);
    vector d = @P - o;
    float  r = rand(i@piece + chi("../seed") * 7919);
    v@uv = set(dot(d, gx) * k + r * 7.0, dot(d, side) * k + r * 3.0, 0);
}
```

### `edits/snippets/uv_trim.vfl` (run over vertices of swept trims)
```c
// UV_TRIM: sweep V (0..1 across the profile) goes into this part's trim-sheet row; U (length-based
// from Sweep, in metres; if Sweep gives 0..1, multiply by the curve length first) / uv_tile_trim.
foreach (string row; split(chs("../trim_rows"))) {
    string f[] = split(row, ":");
    if (len(f) == 3 && f[0] == s@part) {
        vector uv = v@uv;
        v@uv = set(uv.x / max(ch("../uv_tile_trim"), 1e-3), fit01(uv.y, atof(f[1]), atof(f[2])), 0);
    }
}
```

### `edits/snippets/masks.vfl` (run over vertices)
```c
// MASKS (Unreal mode): per-vertex-per-face colours so flat faces stay clean.
// R edge = bevel strip, G recess = reveals/soffits, B ground dirt (linear in height, so it
// interpolates correctly), Alpha = per-piece random for colour variation.
float h = clamp(@P.y / max(ch("../dirt_h"), 1e-3), 0, 1);
v@Cd = set(inprimgroup(0, "bevel_faces", @primnum), inprimgroup(0, "recess_faces", @primnum), 1.0 - h);
f@Alpha = rand(i@piece + chi("../seed") * 7919);
```
The export Switch removes prim `Cd` in Unreal mode, and removes vertex `Cd`/`Alpha` in preview mode.
(Build it with `create_node` of `attribdelete` nodes and a `switch` whose `input` parm gets
`set_expr` `ch("../export_mode")`.)

### `tools/hbuild/meshqa.py`
```python
"""Mesh QA: turn the counters on OUT_QA (QA module) into errors/warnings for the summary JSON."""

ERRORS = {
    "qa_open": "open edges on parts that must be closed (often T-junctions or missing caps)",
    "qa_nonmanifold": "edges shared by more than two faces",
    "qa_zero_area": "zero-area faces",
    "qa_concave": "concave n-gons (Divide: convex polygons)",
    "qa_zfight": "coplanar overlapping faces facing the same way (z-fighting)",
    "qa_backtoback": "shells touching face to face (internal faces: union or cut, don't stack)",
    "qa_unbevelled": "hard edges without a bevel",
    "qa_no_material": "faces without unreal_material",
    "qa_zero_uv": "faces with zero UV area",
}
WARNINGS = {
    "qa_buried": "faces hidden inside another solid (wasted triangles)",
    "qa_ngon": "n-gons (allowed if convex and planar)",
}


def check(hda_node):
    import hou
    rep = {"errors": [], "warnings": [], "stats": {}}
    qa = hda_node.node("OUT_QA")
    if qa is None:
        rep["errors"].append("no OUT_QA node: QA module missing")
        return rep
    geo = qa.geometry()

    def count(name):
        return int(geo.attribValue(name)) if geo.findGlobalAttrib(name) else 0

    for table, bucket in ((ERRORS, rep["errors"]), (WARNINGS, rep["warnings"])):
        for key, msg in table.items():
            c = count(key)
            rep["stats"][key] = c
            if c:
                bucket.append("%s: %d - %s (group %s on OUT_QA)" % (key, c, msg, key))

    for name in ("N", "uv"):
        if geo.findVertexAttrib(name) is None and geo.findPointAttrib(name) is None:
            rep["errors"].append("missing attribute %s" % name)

    spread = hda_node.parm("qa_texel_spread").eval() if hda_node.parm("qa_texel_spread") else 2.0
    if geo.findPrimAttrib("qa_texel") and geo.findPrimAttrib("mat_id"):
        by_mat = {}
        for t, m in zip(geo.primFloatAttribValues("qa_texel"), geo.primStringAttribValues("mat_id")):
            if t > 0:
                by_mat.setdefault(m, []).append(t)
        for m, v in by_mat.items():
            v.sort()
            lo, hi = v[len(v) // 20], v[-1 - len(v) // 20]          # 5th / 95th percentile
            rep["stats"]["texel_" + m] = [round(lo, 4), round(hi, 4)]
            if lo > 0 and hi / lo > spread:
                rep["warnings"].append("texel density spread %.1fx in mat_id %s" % (hi / lo, m))

    rep["stats"]["tris_unpacked"] = sum(len(p.vertices()) - 2 for p in geo.prims())
    out = hda_node.node("OUT")
    if out is not None:
        rep["stats"]["packed_instances"] = sum(1 for p in out.geometry().prims()
                                               if isinstance(p, hou.PackedPrim))
    return rep
```

None of these snippets has been run on Houdini 22 yet. When an ops file adds one, `hb.py edit` cooks it
and refuses to save on a new cook error; fix the signatures and parm names that differ in the snippet
file, rerun the edit, and log them (inherited H22 rule).