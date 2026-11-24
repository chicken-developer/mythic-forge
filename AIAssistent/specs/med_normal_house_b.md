# med_normal_house_b — Nha Dan (Loai B)

Concept: `img_refs/medievals_refs/ConceptArt_05_NormalHouse_02_V1.png`  
Generator: `bldg::building_generator::1.0` (shared by medieval + gothic); preset `presets/med_normal_house_b.json`

## 1. Scale anchors
front view 8.9 m = ground to chimney top, 8.2 m = roof incl. overhang; walls 6.6-7.2 m wide (the two labels differ by 8%), eave 6.15 m (ground storey 3.9 m), ridge 8.2 m, corner posts 0.45 m (scale audit 2026-11-17)

## 2. Massing
6.9 x 5.7 m, 2 storeys (3.87 + 2.75 m), 28 deg terracotta gable along the front, stone quoins and ground, blue fabric door canopy on brackets
- footprint 6.9 x 5.7 m; ground 3.87 m, 1 upper x 2.75 m; roof gable 28.5 deg (axis along front), overhang 0.45 m

## 3. Facades (tokens left -> right, bay 1.97 m)
| facade | storey | tokens | notes |
|---|---|---|---|
| front | ground | `W D W` | double door centred |
| front | upper | `W` | 3 windows |
| sides | both | `W W` |  |
| sides (preset) | ground / upper | `W W` / `W W` | |

## 4. Module inventory and gaps
- blue door canopy -> CANOPY a (fabric, plain blue)
- corner awnings -> CANOPY b, c
- quoins -> pilasters stone

## 5. Trims & details
plinth 0.45 m (stone), timber on (0.42 m members), quoins stone, chimneys 1, dormers 0

## 6. Palette (linear, from the concept's colour chips; viewport only)
wall [0.965, 0.745, 0.497], stone [0.716, 0.61, 0.456], timber [0.258, 0.1, 0.037], roof [0.701, 0.178, 0.045], glass [0.107, 0.191, 0.407], fabric [0.107, 0.191, 0.407], fabric2 [0.107, 0.191, 0.407]

## 7. Unknowns & decisions
- flower boxes, barrel, lanterns = props
- roofs and flat walls stay planar (detail from Substance Designer); props are not modelled
