# med_forgehouse — Main Forge (Area 07)

Concept: `img_refs/medievals_refs/ConceptArt_07_Forgehouse_V1.png`  
Generator: `bldg::building_generator::1.0` (shared by medieval + gothic); preset `presets/med_forgehouse.json`

## 1. Scale anchors
no height label; plan 13.6 x 11.2 m gives 14.3 px/m (both axes agree). One storey + mezzanine under the roof: eave 3.6 m, main ridge 8.0 m, bell tower apex 10.8 m, flue top 10.1 m, posts 0.45 m. The first preset had two full storeys (eave 6.6 m, ridge 12.4 m) (scale audit 2026-11-17)

## 2. Massing
11.0 x 8.0 m, one storey (4.33 m) + mezzanine under a steep 42 deg blue roof; front cross gable with a big round forge arch (wing A); round stone flue tower (TOWER b); belvedere on the ridge (TOWER a); red awning; side lean-to
- footprint 11.0 x 8.0 m; ground 4.33 m, 0 upper x 4.33 m; roof gable 42.5 deg (axis along front), overhang 0.45 m

## 3. Facades (tokens left -> right, bay 2.75 m)
| facade | storey | tokens | notes |
|---|---|---|---|
| front | ground | `W W0 W0 W` |  |
| wing A | ground | `DA` | forge arch |
| sides (preset) | ground / upper | `W W0 W` / `W W0` | |

## 4. Module inventory and gaps
- cross gable -> WINGS a
- flue -> TOWER b (polygon, flat cap)
- belvedere -> TOWER a (square + pyramid)
- awning -> CANOPY a

## 5. Trims & details
plinth 0.60 m (stone), timber on (0.45 m members), quoins no, chimneys 0, dormers 0

## 6. Palette (linear, from the concept's colour chips; viewport only)
wall [0.973, 0.768, 0.558], stone [0.651, 0.565, 0.434], timber [0.347, 0.117, 0.041], roof [0.065, 0.136, 0.314], glass [0.991, 0.552, 0.15], fabric [0.665, 0.12, 0.084], fabric2 [0.665, 0.12, 0.084]

## 7. Unknowns & decisions
- curved/flared eaves, bell, weather vane, fire, smoke = not modelled (straight roofs)
- annex plan simplified to a rectangle
- roofs and flat walls stay planar (detail from Substance Designer); props are not modelled
