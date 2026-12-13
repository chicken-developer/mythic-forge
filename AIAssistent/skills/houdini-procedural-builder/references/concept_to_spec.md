# Reading concept art for a procedural build

Work from big to small, and write down every estimate with its anchor — the user's team must be able to
see why a number was chosen.

## 1. Collect views
List each image and what it shows (perspective, front ortho, detail sheet, palette, dimensions table).
Concept sheets often contain a dimension table: **numbers in text beat measurements from the drawing.**
AI-generated sheets frequently disagree between views (e.g. 4 windows in perspective, 3 in front view):
note the conflict, pick the view the user calls primary (usually the hero perspective) and say so.

## 2. Scale anchors
door 2.1–2.4 m · storey 2.8–3.5 m (ground floor often 3.5–4.5 m for shops) · window sill 0.8–1.0 m ·
stair riser 0.15–0.18 m · railing 1.0–1.1 m · person 1.75 m. Measure ratios in pixels on the most
orthographic view, convert with one anchor, cross-check with a second.

## 3. Massing
Footprint shape (rectangle? L? curve → footprint_mode 1), floor count and heights, roof type and pitch
(measure the slope angle on a front/side view), overhang, wall thickness (window reveal depth).

## 4. Facade grammar
For each facade and floor, list bays left→right as tokens (`W0 W D S` + any new ones). Look for rhythm:
repeated bays → short pattern ("W"), symmetric → centre door, special bays → exact token list.
Corners: pilasters/quoins? Bands between floors? Cornice?

## 5. Module inventory and gaps
For each element say which existing module + parms produce it, or describe the gap precisely:
"arched window: like W but semicircular top, keystone" → new module `WA`; "timber framing on upper
floors" → new overlay module; "balcony on floor 2 only" → new module `B` + pattern token.
Prioritise gaps by silhouette impact; texture-only details go to the material notes, not geometry.

## 6. Palette
`python tools/sample_palette.py concept.png --box x0 y0 x1 y1` on a clean patch of each material.
Use the linear values for `col_*`. These are viewport colours for comparison only; real materials come
from Substance/Unreal.

## 7. Output
`specs/<asset>.md` (template in assets/spec_template.md) + a short message to the user: dimensions,
module mapping, gaps and what you propose to build for them, open questions.
