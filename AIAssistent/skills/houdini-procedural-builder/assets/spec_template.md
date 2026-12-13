# <asset> — concept analysis (specs/<asset>.md)

Concept files: concepts/<asset>/...
Generator: bldg::building_generator::1.0   (or: new generator needed → why)

## 1. Scale anchors (how sizes were estimated)
| anchor in the image | assumed real size | derived |
|---|---|---|
| door height | 2.2–2.4 m | ground floor ≈ … m |
| ... | | |

## 2. Massing
- footprint: rectangle W × D = … (or curve: …)
- ground floor h …, upper floors n × h …
- roof: type …, pitch ≈ …°, overhang …

## 3. Facades (bays left → right as seen from outside)
| facade | floor | tokens | notes |
|---|---|---|---|
| front (edge 0) | ground | S D S | |
| front | upper | W | |
| sides | ground/upper | … | |

## 4. Module inventory
| element | existing module + parms | gap (needs new module / parm) |
|---|---|---|
| windows | W, win_w≈…, win_h≈… | arched top → new module "WA" |

## 5. Trims & details
plinth / bands / cornice / pilasters / chimney / extras …

## 6. Palette (from sample_palette.py, linear)
wall …, trim …, frame …, glass …, door …, roof …

## 7. Unknowns & decisions
- what the concept does not show (back facade…), and what was assumed
