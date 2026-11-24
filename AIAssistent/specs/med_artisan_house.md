# med_artisan_house — Artisan House

Concept: `img_refs/medievals_refs/ConceptArt_06_ArtisanHouse_v1.png`  
Generator: `bldg::building_generator::1.0` (shared by medieval + gothic); preset `presets/med_artisan_house.json`

## 1. Scale anchors
front view 5.8 m = ground to ridge (not the eave). At that scale the door is 1.7 m and a storey 2.2 m, so the building keeps the 1.48x scale of the first preset (eave 5.6 m): the gable front with the door is then 6.6 m wide, ridge 9.0 m, timber 0.45 m. Massing corrected: the main ridge runs front to back (gable over the door), not along the front (scale audit 2026-11-17)

## 2. Massing
6.6 x 8.0 m, 2 storeys (3.26 + 2.97 m), gable end with the round-arched door to the front (40 deg blue roof, ridge across the front edge); lean-to workshop porches left and right
- footprint 6.6 x 8.0 m; ground 3.26 m, 1 upper x 2.97 m; roof gable 39.6 deg (axis across front), overhang 0.45 m

## 3. Facades (tokens left -> right, bay 1.9 m)
| facade | storey | tokens | notes |
|---|---|---|---|
| front | ground | `W0 DA W0` | arched door in stone, centred under the gable |
| front | upper | `W W0 W` |  |
| sides (preset) | ground / upper | `W W0` / `W W` | |

## 4. Module inventory and gaps
- arched door -> MOD_DA round
- gable over the door -> main roof (roof_axis across the front); wing A is off
- side porches -> CANOPY a, b (roof slab + posts)
- quoins

## 5. Trims & details
plinth 0.45 m (stone), timber on (0.45 m members), quoins stone, chimneys 2, dormers 0

## 6. Palette (linear, from the concept's colour chips; viewport only)
wall [0.896, 0.716, 0.527], stone [0.672, 0.578, 0.445], timber [0.402, 0.191, 0.087], roof [0.072, 0.136, 0.309], glass [0.888, 0.527, 0.125], fabric [0.072, 0.136, 0.309], fabric2 [0.896, 0.716, 0.527]

## 7. Unknowns & decisions
- the 5.8 m label spans ground to ridge; the preset keeps the 1.48x scale of the first version (eave 5.6 m) so storeys stay walkable
- workbench, banner, barrels = props
- roofs and flat walls stay planar (detail from Substance Designer); props are not modelled
