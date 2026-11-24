# med_material_storage — Material Storage Building

Concept: `img_refs/medievals_refs/ConceptArt_06_MarterialStorageBuilding_v1.png`  
Generator: `bldg::building_generator::1.0` (shared by medieval + gothic); preset `presets/med_material_storage.json`

## 1. Scale anchors
no height label; scale from the gable roof span = 6.8 m. Gable front (barn door side) 5.8 m wide, long side about 8 m, eave 3.4 m, ridge 6.6 m, barn door 3.2 x 3.0 m, timber 0.39 m. The first preset had the gable on the 9.2 m side (scale audit 2026-11-17)

## 2. Massing
5.8 x 8.0 m barn, one tall storey (3.95 m), gable end to the front (41 deg blue), big double barn door, timber frame on a stone base; lean-to shed on the left
- footprint 5.8 x 8.0 m; ground 3.95 m, 0 upper x 3.95 m; roof gable 41.3 deg (axis across front), overhang 0.45 m

## 3. Facades (tokens left -> right, bay 5.8 m)
| facade | storey | tokens | notes |
|---|---|---|---|
| front | ground | `D` | barn door 3.2 x 3.0 m in one 5.8 m bay |
| sides (preset) | ground / upper | `W0` / `W W0` | side bays 2.0 m (`bay_w_side`), cross braced |

## 4. Module inventory and gaps
- lean-to -> CANOPY a (roof slab + posts)
- timber -> TIMBER (cross braces)

## 5. Trims & details
plinth 0.70 m (stone), timber on (0.39 m members), quoins no, chimneys 0, dormers 0

## 6. Palette (linear, from the concept's colour chips; viewport only)
wall [0.871, 0.738, 0.597], stone [0.651, 0.565, 0.434], timber [0.309, 0.133, 0.053], roof [0.098, 0.175, 0.356], glass [0.888, 0.527, 0.125], fabric [0.098, 0.175, 0.356], fabric2 [0.871, 0.738, 0.597]

## 7. Unknowns & decisions
- hoist crane + hanging crate, crates, barrels, logs = props
- gable window not modelled
- roofs and flat walls stay planar (detail from Substance Designer); props are not modelled
