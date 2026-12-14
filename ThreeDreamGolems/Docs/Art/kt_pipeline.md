# The building pipeline (kt): HDAs, kit modules, presets, Houdini Engine into TDGAssets

Since 2026-12-14 this is the pipeline of the 14 medieval buildings. It is the generator tested in `TestNewPipelineP2/`
(2026-12-06, on the owner's standard `ThreeDreamGolems/Docs/Art/QUY_CHUAN_PIPELINE_BUILDING.md`), moved into the
repository's folders and fixed after the owner's review of 2026-12-13. It replaced the master hip
`building_master.hip` as the buildings' generator; the master hip, its tools and its Unreal content were removed on
2026-12-14 (git history keeps them). The fortification (`TDGAssets/Houdini/fortification/fortification_master.hip`) is
not part of it. Since 2026-12-14 everything of the buildings is in `TDGAssets/Houdini/medieval_building/`, and
`medieval_building_master.hip` there shows the 14 buildings side by side.

## Where everything is

| Layer of the standard | Here |
| --- | --- |
| L0 standards | `TDGAssets/Houdini/_shared/standards/standards.json` (units, UV, kit and body numbers, openings, trims, towers, balcony, roof frame, Unreal paths; `fortification` for the walls), `TDGAssets/Houdini/_shared/standards/palettes.json` (base palette `town`, one palette per building, `fortification`): shared with the fortification since 2026-12-15 (standards 5), found two folders above Data Root (`standards_root()` in `kt_med_house`) |
| L0 kit | `TDGAssets/Houdini/medieval_building/data/kit/kit_manifest.json` (manifest 3: 20 kits, 28 meshes, all "wip"), `TDGAssets/Houdini/medieval_building/data/kit/kit_sculpt.json`. Scene `TDGAssets/Houdini/medieval_building/kit/source/med_town/med_town_blockout.hip` -> Maya (`source/<kit_id>/<kit_id>_0v.ma`: weld, bevel, UV) -> sculpt of the stone (`.blend`, Blender until ZBrush works) -> Maya -> `TDGAssets/Houdini/medieval_building/kit/export/<kit_id>/SM_KT_*.fbx`, with `preview_<v>.bgeo.sc` and `proxy_<v>.bgeo.sc` for Houdini. Paths in the manifest are relative to `TDGAssets/Houdini/medieval_building/` |
| L1 components | `TDGAssets/Houdini/medieval_building/otls/`: `kt_wall_storeys.hda/`, `kt_slabs.hda/`, `kt_members.hda/`, `kt_tower_cap.hda/`, `kt_roof.hda/` (1.1), `kt_roof_tiles.hda/` (1.1), `kt_ridge.hda/` (1.1), `kt_kit_place.hda/` (1.2) |
| L2 archetype | `TDGAssets/Houdini/medieval_building/otls/kt_med_house.hda/` (`kt::med_house::1.3`) |
| L3 presets | `TDGAssets/Houdini/medieval_building/data/presets/med_*.json` (14) |
| scene | `TDGAssets/Houdini/medieval_building/medieval_building_master.hip`: one object `/obj/<building_id>` per preset, each holding a `kt::med_house` node `house` with its Preset File; the HDAs are not embedded by path, Houdini finds them in `$HIP/otls` |
| L5 Unreal | `TDGAssets/UnrealEngine_Render` (TDKProps, UE 5.8), content under `/Game/KinhThanh`: `Kit/` (kit meshes), `Materials/` (`M_Building_Master`, `MI_KT_<mat_id>_<palette>`), `HDA/kt_med_house` (Houdini Engine asset, imported from `SourceAssets/KinhThanh/hda/kt_med_house.hda`), `Baked/Samples/<id>/`, `Buildings/BP_KT_<id>`, map `Maps/L_MedTown_Samples` |
| tools | none: every step is done by hand in its program since 2026-12-14 (the scripts that did the kit chain, the Unreal bake and the city map are in git history) |
| results | the last scripted runs of 2026-12-14: `TDGAssets/UnrealEngine_Render/RenderTests/KinhThanh/*.png` and `unreal_report.json`; the last Houdini QA of 2026-12-14 (`qa_<building_id>.json`, `kit_topology.json`, `captures/`, `kit_gallery.hip`) was in `Assets/Houdini/tests/` and is in git history only (removed with the move into `TDGAssets`); `TDGAssets/Houdini/medieval_building/kit/export/kit_*.json` |
| history | `ThreeDreamGolems/Docs/Art/changelog/kt_pipeline.md` (every change), `ThreeDreamGolems/Docs/Art/changelog/<asset>.md` (one line per change of an HDA); the ops files and snapshots of the edits of 2026-12-14 are in git history (commit "feat(kt)") |

## How the HDAs and hips are changed

By hand in the Houdini GUI: the owner, or the assistant through the desktop with the owner's go (the owner's decision of
2026-12-14; every script that edited, checked, exported or imported assets was removed). The HDA folders and the hips are the source; nothing regenerates them. Open the file in Houdini,
read the network and the README sticky, change it in place (a parameter, one wrangle, a node in its box), save ("Save
Node Type"; a new version from Type Properties when the interface changes), add a line to
`ThreeDreamGolems/Docs/Art/changelog/<asset>.md`, check in the viewport (`TDGAssets/Houdini/medieval_building/medieval_building_master.hip` shows every building),
then in Unreal. Never open a file that a Houdini session already has open. Deleting a node or a module needs the
owner's OK. A preset is data only: change the values in `TDGAssets/Houdini/medieval_building/data/presets/<id>.json` (or on the archetype's node and
copy them back) and press Reload Data.

## How a building is put together (kt::med_house 1.3)

    TDGAssets/Houdini/medieval_building/data/presets/<id>.json                  L3  values only (the master hip's parameter names)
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

- **Plan** (`plan()` in the archetype's PythonModule, plain Python, no shape): from the preset it works out the storeys
  (an upper storey stands `proud_m` plus the jetty in front of the one below), the bays of every wall (the token
  pattern of the old generator: `W` `WA` `D` `DA` `S`, the door centred), the kit of each opening, the cutting planes
  round it, the gables, the roof volumes, the centre line of every swept member and the sockets of chimneys, dormers,
  ridge bosses and balusters. Eight Python SOPs `plan_<stream>` lay the streams out as geometry.
- **Walls** (`kt::wall_storeys`): each storey outline extruded to a closed solid, divided by the planes round its
  openings, the faces inside an opening pushed in by the reveal: no hole, no Boolean.
- **Members** (`kt::members`): a unit square swept along each centre line, mitred at bends, capped, bevelled; timber,
  the roof frame, plinth, quoins, cornice, balcony, tower string courses.
- **Openings**: a kit of fixed size in a pocket of the wall (classes S / M / L by storey height; nothing is stretched).
- **Towers** (since 1.1): a shaft is one more storey of `kt::wall_storeys`, its windows the kit `window_slit_s`, its
  top `kt::tower_cap` (pyramid, coping, coping with a flue). Also since 1.1: balcony (balusters are kit instances),
  pilasters / quoins on the corners of the body (the bays start after them), cornice.
- Not built: the interior, corner pinnacles of a tower, tiles on a tower's pyramid (a preset lists what its building
  loses under `source.not_migrated`).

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

## By hand, step by step

**A kit module** (window, door, chimney, tile ...):
1. Houdini: the kit scene `TDGAssets/Houdini/medieval_building/kit/source/med_town/med_town_blockout.hip`, object `/obj/<kit_id>`: change the boxes and
   wrangles, press its `export_blockout_v0N` and `export_proxy_v0N` ROPs (blockout FBX in cm for Maya, proxy box for
   Houdini). Change `width` / `height` / `sill_m` / `variant_reach_m` in `TDGAssets/Houdini/medieval_building/data/kit/kit_manifest.json` if the size
   changed (the plan fits kits by these numbers).
2. Maya: `TDGAssets/Houdini/medieval_building/kit/source/<kit_id>/<kit_id>_0v.ma`: import the new blockout, weld, bevel (`standards.kit.bevel_m`),
   soften edges up to `soft_angle_deg`, unwrap at 2 m per UV unit (1 m on timber), one material per `mat_id`.
3. Stone only: sculpt in Blender (`<kit_id>_0v.blend`) or ZBrush when it works; bring the high mesh back to Maya and
   reduce it.
4. Maya: export `TDGAssets/Houdini/medieval_building/kit/export/<kit_id>/SM_KT_<Name>_0v.fbx` (cm, Y up, triangles, normals).
5. Houdini: a File SOP on that FBX -> ROP Geometry Output `TDGAssets/Houdini/medieval_building/kit/export/<kit_id>/preview_0v.bgeo.sc` (the archetype
   shows previews with Preview Detail = Kit meshes). `medieval_building_master.hip` shows them on every building.
6. Unreal: reimport `/Game/KinhThanh/Kit/.../SM_KT_<Name>_0v` from the new FBX (keep its material slots).

**A building**: change its preset `TDGAssets/Houdini/medieval_building/data/presets/<id>.json` (values only) or the archetype in Houdini (see above).
Then in Unreal:
1. Houdini: save each changed HDA as one file into `TDGAssets/UnrealEngine_Render/SourceAssets/KinhThanh/hda/` (Type Properties -> Save to
   a library file, or `hotl -l <folder>.hda <file>.hda`).
2. Unreal: reimport `/Game/KinhThanh/HDA/kt_med_house`; drag it into `/Game/KinhThanh/Maps/L_MedTown_Samples`; set
   `preset_file` to the preset, Export Mode 1, Allow Unapproved Kits on; Recook.
3. Bake to actors into `/Game/KinhThanh/Baked/Samples/<id>/` (or straight to a Blueprint). The kit components come with
   the base palette `town`: give them the building's `MI_KT_<mat_id>_<palette>`.
4. The Blueprint `/Game/KinhThanh/Buildings/BP_KT_<id>`: replace its components with the new bake (body as a static mesh
   component, each kit as an instanced static mesh component, the building's materials). The 195 buildings of the Kingdom
   map are instances of these Blueprints and follow.

**Checks** (no QA script any more): the archetype's `OUT_QA` node (Geometry Spreadsheet, detail attributes: open and
non-manifold edges, faces without UV, kits that do not fit, duplicate eids must be 0) and its node errors in Houdini; the
instance count of the bake in Unreal against Houdini's; a look from every side.

## Measured (2026-12-14, kt::med_house 1.3, kit manifest 3, standards 4)

QA gate (the Houdini QA tool of that day, since removed): 14 of 14 pass (0 open / non-manifold edges, 0 inside-out solids, UV and texel density in
limits, every bay has its pocket and kit, seeds stable). The bounding-box baselines were accepted anew for 1.3 (the roof
now stands on the wall top and the verge boards in front of the deck: 1.3 - 4.8 % against 1.2; the sizes came closer to
the master hip's). Unreal (`run_unreal.py` in TDGAssets): status pass, 14 buildings cooked and baked, instance counts
equal Houdini's, renders in `TDGAssets/UnrealEngine_Render/RenderTests/KinhThanh/`. The Kingdom map places 195 of the buildings' Blueprints (`TDGAssets/UnrealEngine_Render/RenderTests/Kingdom/kingdom_*.png`).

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

The defects of the owner's review of 2026-12-13, measured on the 14 buildings (read-only Houdini ray tests of 2026-12-14):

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
