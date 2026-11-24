# med_toolmaker_workshop — Toolmaker Workshop

Concept: `img_refs/medievals_refs/ConceptArt_06_ToolmakerWorkshop_v1.png`  
Generator: `bldg::building_generator::1.0` (shared by medieval + gothic); preset `presets/med_toolmaker_workshop.json`

## 1. Scale anchors
front view 5.6 m = ground to ridge (not the eave). The first preset's 1.63x scale is kept (door 2.3 m); at that scale the walls are 9.05 m wide and the ridge 8.4 m, i.e. the massing already matched. Only the members changed: timber 0.42 m, awning posts 0.32 m (scale audit 2026-11-17)

## 2. Massing
8.8 x 7.6 m, stone ground (3.2 m) + timber upper (2.9 m), 31 deg blue gable along the front; front cross gable with the gear emblem (wing A); canvas canopy on posts; lean-to on the left; big stone chimney
- footprint 8.8 x 7.6 m; ground 3.2 m, 1 upper x 2.9 m; roof gable 31.1 deg (axis along front), overhang 0.45 m

## 3. Facades (tokens left -> right, bay 2.2 m)
| facade | storey | tokens | notes |
|---|---|---|---|
| front | ground | `W W S S` |  |
| wing A | ground | `D` |  |
| sides (preset) | ground / upper | `W W0` / `W W` | |

## 4. Module inventory and gaps
- cross gable -> WINGS a
- canvas canopy -> CANOPY a
- lean-to -> CANOPY b

## 5. Trims & details
plinth 0.45 m (stone), timber on (0.42 m members), quoins no, chimneys 1, dormers 0

## 6. Palette (linear, from the concept's colour chips; viewport only)
wall [0.913, 0.701, 0.527], stone [0.672, 0.578, 0.445], timber [0.292, 0.136, 0.061], roof [0.082, 0.127, 0.283], glass [0.888, 0.527, 0.125], fabric [0.896, 0.761, 0.565], fabric2 [0.896, 0.761, 0.565]

## 7. Unknowns & decisions
- hoist arm, anvils, workbenches, tool racks = props
- roofs and flat walls stay planar (detail from Substance Designer); props are not modelled
