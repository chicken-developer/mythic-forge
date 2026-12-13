# Verification loop

Every `hb.py asset` run produces in `renders/<asset>/`:
`persp.png front.png side.png top.png` (one OpenGL ROP `/out/<asset>_gl_views`, one frame per view, Cd
colours from the Look tab), `network.json`, `validate.json`, and the hip. `hb.py render` re-renders the
same views from the hip as it is. Then build `network.png` (render_network.py) and `contact_sheet.png`.
Houdini 22.0.368 crashes on a second OpenGL render in one hython process, so a process renders once.

## What to check, in order
1. **Summary JSON**: `ok`, cook `errors` (fix first), `missing_parms`, `preset_issues`, `interface_drift`.
   For an `edit`: `changed_blocks` and the snapshot diff (`snapshot_diff`, also in `diff`) — read it every
   round; it must contain your change and nothing else. A line you did not expect means a hand edit you
   overwrote or an op that did more than meant: stop and look (the backup is in `backup`).
2. **Size**: `info.size` vs the spec dimensions (± 5 %). Wrong size = wrong anchor or parm.
3. **Silhouette & massing**: front/side ortho vs concept — roof shape and height, overhang, floor count.
4. **Rhythm**: number of bays per facade, door position, window proportions (win_w/win_h), sill line.
5. **Trims**: plinth, bands, cornice, pilasters present and proportionate.
6. **Palette**: only as a sanity check (viewport Cd vs concept, lighting differs).
7. **Network**: network.png — no red nodes, every node in a box, readable flow; validate warnings.

Write the delta list after each round as ops ("roof 15 % too low → `set_parm` roof_pitch 38→44"),
run `hb.py edit`, read the diff and the new changelog line, re-render with `hb.py render`.
Stop after the big shapes match; list what remains (needs new module / modelling / texturing).

## Regression
After any generator change: `hb.py regress --hda hda/<lib>.hda` and compare each preset's images with
the previous run (same views, same resolution). Any visible change in an untouched preset is a bug in
the change. Regress works on **copies**: each preset runs in its own hython process on a copy of
`hip/<preset>.hip` (or a new hip if there is none) in `renders/_regress/<stamp>/`; the project's hips
are never opened for writing, and no backup / changelog is written for the copies.

## When OpenGL ROP fails headless
Report the error. Options: run from a session with a GPU/display, or add a Karma CPU ROP with low
samples (note it in docs/hou_api_notes.md).
