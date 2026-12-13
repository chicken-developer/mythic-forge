# The building pipeline (kt): HDAs, kit modules, presets, Houdini Engine into TDGAssets

Since 2026-12-14 this is the pipeline of the 14 medieval buildings. It is the generator tested in `TestNewPipelineP2/`
(2026-12-06, on the owner's standard `AIAssistent/design/QUY_CHUAN_PIPELINE_BUILDING.md`), moved into the
repository's folders and fixed after the owner's review of 2026-12-13. It replaces the master hip
`Assets/Houdini/hip/building_master.hip` as the buildings' generator; what is left of the old pipeline and how to take
it away is in `cleanup_plan.md` at the repository root. The fortification (`fortification_master.hip`) is not part of
it and stays as it is.

## Where everything is

| Layer of the standard | Here |
| --- | --- |
| L0 standards | `Assets/data/standards/standards.json` (units, UV, kit and body numbers, openings, trims, towers, balcony, roof frame, Unreal paths), `Assets/data/standards/palettes.json` (base palette `town`, one palette per building) |
| L0 kit | `Assets/data/kit/kit_manifest.json` (manifest 3: 20 kits, 28 meshes, all "wip"), `Assets/data/kit/kit_sculpt.json`. Scene `Assets/kit/source/med_town/med_town_blockout.hip` -> Maya cleanup -> sculpt of the stone (Blender for now) -> Maya finish -> `Assets/kit/export/<kit_id>/SM_KT_*.fbx`, with `preview_<v>.bgeo.sc` and `proxy_<v>.bgeo.sc` for Houdini. Paths in the manifest are relative to `Assets/` |
| L1 components | `Assets/Houdini/otls/`: `kt_wall_storeys.hda/`, `kt_slabs.hda/`, `kt_members.hda/`, `kt_tower_cap.hda/`, `kt_roof.hda/` (1.1), `kt_roof_tiles.hda/` (1.1), `kt_ridge.hda/` (1.1), `kt_kit_place.hda/` (1.2) |
| L2 archetype | `Assets/Houdini/otls/kt_med_house.hda/` (`kt::med_house::1.3`) |
| L3 presets | `Assets/data/presets/med_*.json` (14) |
| L5 Unreal | `TDGAssets` (TDKProps, UE 5.8), content under `/Game/KinhThanh`, driven by `TDGAssets/Tools/KT/run_unreal.py` |
| tools | `AIAssistent/tools/kt/` (`ktpaths.py` knows every folder; `env.json` the programs), `AIAssistent/tools/hbuild/` + `AIAssistent/tools/hb.py` (inspect, snapshot, edit of HDAs and hips) |
| results | `TDGAssets/RenderTests/KinhThanh/*.png` and `unreal_report.json`, `Assets/Houdini/tests/qa_<building_id>.json`, `kit_topology.json`, `captures/*.png`, `Assets/kit/export/kit_*.json` |
| history | `AIAssistent/docs/changelog/kt_pipeline.md` (every change), `AIAssistent/docs/changelog/<asset>.md` (written by `hb.py edit`), `AIAssistent/snapshots/<asset>/` (text snapshots before and after each edit), `AIAssistent/edits/` (the ops files and snippets of each edit) |

## How the HDAs and hips are changed (since 2026-12-14)

The HDA folders and the hips are the source. Nothing regenerates them. A change is made the way a technical artist
makes it, on the file as it is now:

1. Read it first: `hython AIAssistent/tools/hb.py inspect --hda Assets/Houdini/otls/<x>.hda ...` (nodes, wires,
   non-default parms and expressions, wrangle code, sections such as `PythonModule`, the interface).
2. Write the change as an ops file in `AIAssistent/edits/<stamp>_<asset>.json` (set a parm, replace a snippet or a
   section, insert and wire a node, change a sub-HDA's version, copy the definition to a new version).
3. `hython AIAssistent/tools/hb.py edit ... --ops <file>`: it applies the ops, cooks and validates, backs the old file
   up (`_backup/`, ignored by git), writes a snapshot before and after, appends the changelog lines, saves. An op that
   fails saves nothing.
4. QA, captures, Unreal (below).

The owner edits the same files in Houdini: those edits are as valid as the tool's and survive it. One writer at a
time: never edit with hython a file that a Houdini session has open; close it there first. A deletion of a node or a
module needs the owner's OK (`--allow-delete`). A preset is data only: values changed by hand on a node are pulled
back with `hb.py preset-pull`.

## How a building is put together (kt::med_house 1.3)

    Assets/data/presets/<id>.json                  L3  values only (the master hip's parameter names)
            |
    kt::med_house 1.3 (archetype)                  L2  PLAN: plain elements in eight streams
            |-- kt::wall_storeys 1.0               L1  storeys + bays + cuts  -> walls and tower shafts with pockets
            |-- kt::slabs 1.0                      L1  slabs                  -> gables, lean-to wedges, awning cloth
            |-- kt::members 1.0                    L1  paths                  -> timber, roof frame, plinth, boards, posts,
            |                                                                    quoins, cornice, balcony, tower bands
            |-- kt::tower_cap 1.0                  L1  caps                   -> pyramid, coping, coping with a flue
            |-- kt::roof 1.1 -> kt::ridge 1.1, kt::roof_tiles 1.1  roofs  -> the boarded deck, ridge and tile instances
            |-- kt::kit_place 1.2                  L1  bays + sockets         -> opening, tower window, baluster,
            |                                                                    chimney, dormer, boss kits
            |
    output 0 body mesh, output 1 instance points  ->  Houdini Engine in TDGAssets  ->  bake  ->  renders

What 1.0 to 1.2 built (storeys, jetty, pockets, half-timbering, gables, wings, canopies, towers, balcony, quoins,
cornice, chimneys, dormers, tiles) is described in `TestNewPipelineP2/docs/pipeline_test.md` until that folder is
removed; this section keeps what a reader needs today.

### The roof is a frame (1.3)

Outwards from the wall top: **rafters** whose underside rests on the wall top at the wall face (one swept path eave -
ridge - eave each, mitred at the ridge; `roof_frame.rafter_*`, no more than `rafter_spacing_m` apart; a gable rafter on
each gable face in the layer of the wall's timber, a fly rafter under each end of the deck), a **boarded deck** on
them (kt::roof's slab, `deck_t_m` thick, timber), a **batten** under the head of every tile course (the course grid of
kt::roof_tiles, so a tile hangs on its batten; `tile_overlap_m`, `tile_lift_m` are set on kt::roof_tiles from the
standards), and the **tiles**. The **ridge beam** and a **purlin** half way down each slope carry the rafters and
show at the gables; on a timbered gable the **king post** rises from the top plate to the ridge beam and the
**collar** carries the purlins. A board (`eave_block`) closes each eave wall between the rafters. The **verge board**
is one board per gable, bent at the ridge, in front of the deck's end and a little over the tiles.

So no roof part hangs in front of a wall any more: in 1.2 the slab's top surface passed through the wall top and its
0.23 m hung in front of every eave wall, swallowing the top plates (11 - 15 cm), the eave beams (wholly), the gable
collars (22 - 27 cm) and the verge boards. The eave beam of the old generator is not built: the rafters' tails carry
the eave (the plan notes it).

Wings: a cross gable is framed like the main roof; a lean-to gets rafters from the body's wall to its eave, battens
and an eave board. Where a wing's roof stands in front of the body, the body's posts start over it and its rails,
braces and openings are left out there (`wing_cover`). A tiled canopy gets small rafters (`canopy_rafter_*`), deck and
battens.

### Canopies and awnings hang on a ledger (1.3)

A canopy, an awning or a pergola starts at a **ledger** standing `ledger_out_m` in front of what is on the wall (its
timber, or the plaster), so nothing of it runs into the wall's posts and braces. Posts stand under the canopy's outer
beam, inside its edge (1.2 pushed them 15 cm out, past the eave). A canopy without posts gets a strut under each end,
placed on free wall next to the openings; where there is none, an iron tie rod hangs that end from the wall.

### Openings (1.3)

A bay's opening stands in the middle of the wall between its posts (a corner post is wider and stands wholly inside
the end bay). A kit fits when its pocket keeps 5 cm from the posts (a door or a shop front may meet them) and its sill
and header reach no further than the posts; its second variant (shutters) only where the shutters keep
`shutter_clear_m` from every post. The plan writes `variant_max` on the bay and kt::kit_place 1.2 chooses among those
variants only. No kit may reach a canopy's ledger. The window kits are larger since manifest 3 (S 0.95 x 1.20,
M 1.10 x 1.45, L 1.25 x 1.80, frames 0.10 m) and their shutters stand on the wall face.

## Run

Programs are named in `AIAssistent/tools/kt/env.json`. Houdini, Maya and Unreal jobs run one after the other.

    hython AIAssistent/tools/kt/houdini/kit_blockout.py [kit_id ...]    # kit: blockouts for Maya + proxies, from the kit scene
    mayapy AIAssistent/tools/kt/maya/kit_cleanup.py [kit_id ...]        # Maya welds, bevels, shades, unwraps
    blender -b --factory-startup --python AIAssistent/tools/kt/blender/kit_sculpt.py -- [kit_id ...]   # stone only
    mayapy AIAssistent/tools/kt/maya/kit_finish.py [kit_id ...]         # the FBX for Unreal
    mayapy AIAssistent/tools/kt/maya/validate_kit.py [kit_id ...]
    hython AIAssistent/tools/kt/houdini/kit_preview.py [kit_id ...]     # previews, topology counters, kit gallery
    hython AIAssistent/tools/kt/houdini/qa_presets.py [building_id ...] # QA gate: cooks every preset, exit 1 on a failure
    python AIAssistent/tools/kt/houdini/run_gui_capture.py all          # Houdini viewport captures (or a building id, gallery, kit:<id>)
    python TDGAssets/Tools/KT/run_unreal.py                             # TDGAssets: materials, kit import, cook + bake, renders
    python TDGAssets/Tools/KT/run_unreal.py --render-only --uv-check

`python` is `E:/SideFX/Houdini 22.0.368/python313/python.exe` on this machine. The Unreal run needs TDGAssets closed
in the editor.

## Measured (2026-12-14, kt::med_house 1.3, kit manifest 3, standards 4)

QA gate (`qa_presets.py`): 14 of 14 pass (0 open / non-manifold edges, 0 inside-out solids, UV and texel density in
limits, every bay has its pocket and kit, seeds stable). The bounding-box baselines were accepted anew for 1.3 (the roof
now stands on the wall top and the verge boards in front of the deck: 1.3 - 4.8 % against 1.2; the sizes came closer to
the master hip's). Unreal (`run_unreal.py` in TDGAssets): status pass, 14 buildings cooked and baked, instance counts
equal Houdini's, renders in `TDGAssets/RenderTests/KinhThanh/`.

| building | QA | size m (X x Y x Z) | body triangles 1.2 -> 1.3 | instances 1.2 -> 1.3 | openings 1.2 -> 1.3 |
| --- | --- | --- | --- | --- | --- |
| artisan_house | pass | 10.4 x 9.3 x 9.3 | 4,900 -> 8,988 | 1,184 -> 1,202 | 20 -> 20 |
| craft_guild_hall | pass | 13.0 x 8.9 x 11.3 | 2,812 -> 6,152 | 1,625 -> 1,693 | 26 -> 26 |
| food_shop | pass | 6.9 x 6.2 x 7.1 | 2,724 -> 4,968 | 568 -> 522 | 6 -> 6 |
| forgehouse | pass | 13.6 x 11.0 x 10.2 | 4,290 -> 9,518 | 1,763 -> 1,766 | 10 -> 10 |
| general_store | pass | 8.7 x 6.2 x 7.9 | 2,932 -> 5,488 | 718 -> 774 | 7 -> 7 |
| herbal_store | pass | 7.3 x 5.9 x 7.3 | 2,556 -> 4,612 | 545 -> 545 | 6 -> 6 |
| material_storage | pass | 8.8 x 6.9 x 9.3 | 2,580 -> 5,852 | 1,002 -> 1,002 | 1 -> 1 |
| merchant_house | pass | 8.0 x 8.4 x 7.2 | 5,328 -> 8,184 | 799 -> 747 | 24 -> 24 |
| mixed_shop | pass | 10.2 x 8.7 x 9.9 | 4,288 -> 7,344 | 1,176 -> 1,176 | 26 -> 26 |
| normal_house_b | pass | 8.2 x 8.5 x 7.5 | 4,504 -> 6,804 | 704 -> 648 | 20 -> 20 |
| normal_house_c | pass | 8.5 x 9.4 x 7.8 | 5,028 -> 7,312 | 658 -> 706 | 13 -> 13 |
| tavern | pass | 13.5 x 8.8 x 10.0 | 5,308 -> 10,372 | 1,473 -> 1,417 | 29 -> 28 |
| toolmaker_workshop | pass | 11.3 x 8.7 x 10.6 | 4,464 -> 8,736 | 1,150 -> 1,197 | 22 -> 22 |
| weapon_guild | pass | 10.7 x 7.8 x 10.2 | 5,076 -> 8,964 | 1,272 -> 1,209 | 18 -> 19 |

The body roughly doubles: the roof frame (rafters, battens, purlins, eave boards) is 40 - 60 % of it. The tavern's lost
opening stood against the side wall of its wing once it moved to the middle of the free wall; weapon_guild gained the
upper bay that did not fit before.

The defects of the owner's review of 2026-12-13, measured on the 14 buildings (read-only hython, ray tests):

| defect | 1.2 | 1.3 |
| --- | --- | --- |
| timber inside a roof slab (plates, collars, verges, eave beams, braces, posts) | 11 - 16 members per building, up to 32 cm deep | none; left: the rafters and eave boards touch the deck by design, 4 members cross a valley between a wing's roof and the main roof (hidden) |
| shutters / sills overlapping posts, braces, struts, rails | 36 overlaps on 9 buildings, up to 32 cm | 0 (after the balcony fix of 01:26) |
| canopy posts outside their roof | every canopy with posts, 10 cm past the eave | 0: under the beam, inside the edge |
| chimney pots | closed tubes | open, a flue 0.24 m deep |
| window frames | 0.07 m, S 0.80 x 1.00 | 0.10 m, S 0.95 x 1.20, M 1.10 x 1.45, L 1.25 x 1.80 |

Open, seen in the renders: on a gable the tile courses end in a saw-tooth past the verge board (half tiles at the verge
are not modelled); tiles at a valley end in a saw-tooth (as in 1.2). Tile triangles dominate the instances (a 44-triangle
kit tile).
