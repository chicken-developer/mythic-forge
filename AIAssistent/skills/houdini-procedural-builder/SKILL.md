---
name: "houdini-procedural-builder"
description: "Turn concept art of buildings and environment details into clean, maintainable procedural Houdini assets (HDA + presets + hip) and verify them with OpenGL viewport renders; after the first build, edit existing hip/HDA files in place (inspect, surgical ops, backup, snapshot diff, changelog) and never regenerate them. Use whenever the user wants a procedural building, facade, house, shop, tower or environment prop in Houdini from concept images; wants to create, inspect or update a Houdini HDA, preset, hip file or node network for an environment asset; wants to match a procedural asset to a concept; or mentions Houdini Engine / Unreal for buildings - even if they do not name this skill."
compatibility: Houdini 22.x with hython on the user's machine (Claude Code or a chat linked to the computer). Python 3 with matplotlib for the diagram/contact-sheet helpers.
---

# Houdini procedural builder

Goal: concept art → **generator HDA** (modular, parameter-driven) → **preset** per concept → **verified** hip
with renders, that a technical artist can open, read and extend by hand later. The generator HDA is built
from Python **once** (bootstrap); after that first build every change is a surgical edit of the existing
HDA / hip, made the way a technical artist would: open the file, read its current state, change exactly
what is needed, save with a backup, check. The tooling lives in the user's project (`tools/hbuild`), not
only in this skill, so it is versioned with the project.

## Ground rules (why they matter)

- **Generator vs preset.** A generator is reusable (one HDA for many buildings); a concept becomes a preset
  (a JSON of parm values). Only extend the generator when a concept needs something no parm can express —
  every extension then benefits all future buildings. Never fork the generator per building.
- **Readable networks.** Follow `references/conventions.md`: one network box per module, `OUT_<MODULE>`
  nulls, named nodes, every number an HDA parm. `hb.py validate` checks this; fix its warnings before
  handing over, because the user maintains these networks manually afterwards.
- **Verify, don't claim.** Nothing is done until it cooked without errors in hython and the renders were
  looked at next to the concept. Say plainly what still differs.
- **Source of truth is the HDA and hip files** in the project (`hda/`, `hip/`). `tools/hbuild` is tooling
  (inspect, edit, render, validate, QA), not a generator to re-run. Never regenerate a network that already
  exists: hand edits in Houdini are as valid as yours and must survive every change you make.
- **Read before you edit.** Before every change, inspect the current state of the file (`hb.py inspect`):
  nodes, wires, non-default parms and expressions, wrangle code, HDA interface, boxes, stickies, errors.
  Never assume the file still matches what an earlier session built.
- **Surgical edits.** Make the smallest change that does the job: set a parm, rewrite one wrangle, insert
  and wire a few nodes, add one HDA parm. Keep existing node names, positions, boxes, colours and stickies.
  Deleting or rebuilding a module needs the user's explicit OK.
- **Every save is recoverable.** Before saving, back up the previous file (`<name>_v###.hip`, HDA backup in
  `hda/_backup/`), write a text snapshot before and after (`snapshots/<asset>/`), and append one line per
  change to `docs/changelog/<asset>.md` (node / parm, old → new, why).
- **One writer at a time.** If the file is open in a Houdini GUI session, edit it through that session
  (Houdini MCP) or ask the user to save and close it first. Never edit the same file with hython while the
  GUI has it open: the next GUI save would overwrite your change.

`hb.py edit` does the backup, snapshots and changelog for you; folders are configurable (below), so a
project that keeps notes out of its asset folders can point them elsewhere.

## Houdini 22 (target version)

This skill targets **Houdini 22.x** (checked on 22.0.368). `references/setup.md` lists paths; Houdini may
also be installed in a custom folder (e.g. `E:/SideFX/Houdini 22.0.368/bin/hython.exe`) — search for it,
never guess the build number.
- `hb.py env` must report a `houdini` version starting with `22.`; if it reports another major version,
  stop and tell the user instead of continuing.
- `houdini_env.json` records the 22.x path and `"houdini_version": "22.0.<build>"`.
- `references/hou_api_notes.md` lists what was confirmed on 22.0.368 (HDA libraries, expanded folders,
  delayed contents, OpenGL render limits, VEX includes). On another build, re-check anything that fails
  and log it in the project's `docs/hou_api_notes.md` as `H22.0.<build>: <call> — <result>`.
- HDAs saved by Houdini 22 may not load in older Houdini or Houdini Engine builds: check that the Unreal
  Houdini Engine plugin matches the installed 22.x build (see `references/unreal_engine.md`).

## Commands (`hython tools/hb.py <cmd>`; each prints a JSON summary on its last line)

| command | what it does |
|---|---|
| `inspect --hip F --node P` / `inspect --hda F [--type T] [--node sub]` `[--depth N] [--format json\|text] [--out f]` | read the current state: nodes, wires, non-default parms + expressions, code of every wrangle, HDA interface and sections (PythonModule, Help ...), boxes, stickies, flags, errors |
| `snapshot` (same target flags) `[--out snapshots/<asset>/<stamp>.txt]` | stable text, sorted by node path, for `git diff` / `hb.py diff a b` |
| `edit --hip F --node P --ops edits/<stamp>_<asset>.json` | apply ops to a hip; refuses nodes inside a locked HDA (edit the HDA instead) |
| `edit --hda F [--type T] [--node sub] --ops ... [--new-version ns::name::1.1 [--replace-old]]` | apply ops inside an HDA definition (works on a temp copy of the library, then puts it in place) |
| edit flags | `--allow-delete` (needed by `delete_node` / `remove_section`), `--dry-run`, `--allow-errors`, `--ignore-gui`, `--otl lib` (sub-HDA libraries) |
| `asset --hda F --hip F --renders D [--preset P [--apply-preset]]` | open an existing hip (or create it from the preset), add only what is missing (instance, cameras, ROP), save with backup, render |
| `render --hip F --node P --renders D [--save] [--reframe]` | re-render the check views from the file as it is |
| `preset-pull --hip F --node P --name N [--out f] [--non-default]` | hand-tuned values on the node → `presets/<name>.json` |
| `embed-presets --hda F` | presets folder → HDA section `presets.json` (through the edit pipeline) |
| `vex-sync --hda F [--helpers f.vfl]` | rewrite the shared VEX helpers block in every wrangle, nothing else |
| `regress --hda F` | every preset in its own process, on copies in `renders/_regress/<stamp>/` |
| `validate`, `netdump`, `diff`, `ops-schema`, `docs`, `env` | read-only checks and helpers |
| `generator --hda F` · `selftest --project .` | bootstrap only (see 0); `generator` refuses an existing `.hda` |

Exit code 0 ok, 1 failed, 2 refused (delete without `--allow-delete`, `generator` on an existing HDA).

**Ops file** (`edits/<stamp>_<asset>.json`, a one-shot change record, never re-run to build a file;
schema: `hb.py ops-schema`, details in `references/editing.md`):

```json
{ "asset": "townhouse_a", "reason": "roof too low vs concept",
  "ops": [
    {"op": "set_parm",    "node": ".", "parm": "roof_pitch", "value": 44},
    {"op": "set_expr",    "node": "trims_band", "parm": "dist", "expr": "ch(\"../band_h\")"},
    {"op": "set_snippet", "node": "roof_tiles_pts", "file": "edits/snippets/roof_tiles_pts.vfl"},
    {"op": "create_node", "type": "polybevel::3.0", "name": "walls_bevel", "after": "walls_clean", "box": "WALLS"},
    {"op": "connect",     "from": "walls_bevel", "to": "OUT_WALLS", "input": 0},
    {"op": "add_hda_parm","name": "bevel_w", "type": "float", "default": 0.025, "folder": "GameReady"},
    {"op": "rename",      "node": "box1", "name": "walls_box"},
    {"op": "delete_node", "node": "old_wall_boxes"} ] }
```
Ops: `set_parm set_expr set_snippet replace_text replace_block create_node connect disconnect rename
delete_node move_node set_flag set_color set_comment set_sticky_text create_box add_to_box add_hda_parm
set_hda_parm set_section remove_section change_type`. Paths are relative to `--node`. Any op may carry
`"why"` (goes into its changelog line). The first failing op aborts the edit and nothing is saved.

**Folders** (defaults; override in `<project>/hbuild.json` or per command with `--backup-dir
--hip-backup-dir --snapshots-dir --edits-dir --changelog-dir --presets-dir`): `backup_dir hda/_backup`,
`hip_backup_dir` next to the hip, `snapshots_dir snapshots`, `edits_dir edits`, `changelog_dir
docs/changelog`, `presets_dir presets`, `regress_dir renders/_regress`, `hip_dirs ["hip"]` (scanned to
report which hips use an edited HDA), `otl_paths []` (libraries installed before an edit).

## 0. Bootstrap (once per project / machine)

1. Read `references/setup.md`: find hython, create `houdini_env.json`, project folders, optional `hbuild.json`.
2. Copy this skill's `scripts/` into `<project>/tools/` if `tools/hbuild/__init__.py` is missing or its
   `VERSION` is older than this skill's (`scripts/hbuild/__init__.py`, 0.2.0). Never overwrite a newer project copy.
3. Run `hython tools/hb.py selftest --project .` → builds the example generator HDA if it does not exist
   yet (a valid bootstrap), the example hip and renders, then checks `inspect`, `snapshot` and `edit` on
   scratch copies (`renders/_selftest/edit_check/`: a hip edit must change only the edited parm, an HDA edit
   must save with a backup, `delete_node` without `--allow-delete` must be refused). Look at
   `renders/_selftest/*.png` and `edit_check` in the summary. If anything fails, fix it in `tools/hbuild` and
   record the fix in the project's `docs/hou_api_notes.md` so it is not rediscovered.
4. A project built by hbuild 0.1 (HDA rebuilt from Python): follow "Migrating a project built by hbuild 0.1" below.

## 1. Concept → spec

Read `references/concept_to_spec.md`. For each asset write `specs/<asset>.md` from `assets/spec_template.md`:
scale anchors, massing, facade bay tokens per floor/side, module inventory with **gaps**, trims, palette
(`python tools/sample_palette.py <image>`), unknowns. Show the user the spec summary and the gaps before
building anything expensive — gaps decide whether the generator must be extended.

## 2. Extend the generator (only for gaps)

Read `references/module_library.md` (existing modules, module space, adding a module with ops) and
`references/conventions.md`. Keep changes additive: new parms default to values that leave existing
presets unchanged.
1. `hb.py inspect --hda hda/<generator>.hda --format text` — the current network, including hand edits.
2. Design the new module as an ops file (`edits/<stamp>_<generator>.json`): `create_box`, `create_node`
   (+ `set_snippet` for wrangles), `connect` into the OUTPUT merge, `add_hda_parm` for every new number,
   `set_sticky_text` for the README. Try it with `--dry-run` and read the diff.
3. `hb.py edit --hda hda/<generator>.hda --ops edits/...json` — read `changed_blocks` and the diff:
   only the blocks you meant to touch may appear.
4. `hb.py regress --hda ...` and compare old presets' renders — a generator change must not silently
   alter shipped buildings.
Breaking change (renamed / removed parms, changed meaning): publish a new type with
`--new-version ns::name::2.0` (copies the definition, applies the ops to the copy; `--replace-old` drops the
old type from the library, otherwise both stay). Tell the user which hips use the old type (`used_in_hips`).

New asset *type* that is not a building (fountain, bridge, well…): read `references/new_generator.md`. Its
`build.py` is a one-time bootstrap; after the first `hb.py generator` the HDA is edited like any other.

## 3. Preset

Write `presets/<asset>.json` (format in `references/presets.md`, start from the closest existing preset).
Then:

```
hython tools/hb.py asset --hda hda/bldg_building_generator.hda --preset presets/<asset>.json \
       --hip hip/<asset>.hip --renders renders/<asset>        # new hip: created; existing hip: opened
python tools/render_network.py renders/<asset>/network.json renders/<asset>/network.png
python tools/contact_sheet.py --concept concepts/<asset>/*.png --renders renders/<asset> \
       --out renders/<asset>/contact_sheet.png --title "<asset> vN"
```
On an existing hip `asset` keeps everything the user added (nodes, cameras, ROPs), reuses existing
cameras, and applies the preset only with `--apply-preset`. Values tuned by hand in Houdini come back to
the preset file with `hb.py preset-pull` — never ask the user to edit JSON.

## 4. Verify loop (`references/verification.md`)

1. Read the JSON summary: `ok`, `errors`, `warnings`, `preset_issues`, `missing_parms`,
   `interface_drift`, bbox `size`.
2. Open (Read) `contact_sheet.png` and `network.png`. Compare silhouette, floor count, bay rhythm,
   roof, trims, palette — in that order (big shapes first).
3. Write the delta list as ops, e.g. "roof 15 % too low → `set_parm` roof_pitch 38→44", run `hb.py edit`
   (preset-level values on the hip's instance, generator changes on the HDA), then `hb.py render`.
   After each round read the snapshot diff (`snapshot_diff` in the summary) — it must show only your
   change — and the new changelog line. Usually 2–4 rounds.
4. Stop when the remaining differences need modelling or texturing work, and list them.

## 5. Hand-over

Report: hip/HDA/preset paths, the contact sheet and network diagram, what matches, what does not and
why, validate warnings left (with reasons), and for this session:
- the backup paths (`backup` of each edit);
- the snapshot diff(s) of the session (`snapshots/<asset>/<stamp>.diff`);
- the new changelog lines;
- the hand edits by the user that you found in `inspect` / the snapshots and kept unchanged.
Embedded presets are selectable in the HDA's Presets tab (also in Unreal). For Unreal specifics read
`references/unreal_engine.md`.

## Live mode (Houdini MCP)

If the session has a Houdini MCP connected to a running Houdini, use its read / edit tools for the same
loop on the open scene: inspect → change one thing at a time → save with a backup (copy the file to
`<name>_v###` first) → viewport capture. Snapshots and changelog are still required: write the snapshot
text with `hbuild.snapshot.take(node)` inside that session (or ask the user to save, then run `hb.py
snapshot`) before and after, and append the changelog line. Without MCP, use `hython tools/hb.py` on
files the GUI does not have open (`edit` and `asset` refuse a hip whose name shows in a Houdini window
title; `--ignore-gui` only after the user confirmed).

## Migrating a project built by hbuild 0.1

1. Run `inspect` + `snapshot` on the current HDA (and the hips). This is baseline 0.
2. If possible, rebuild temporarily from the old Python into a temp folder
   (`hb.py generator --hda <tmp>/x.hda`), snapshot it, and diff with baseline 0
   (`hb.py diff`). Every difference is a hand edit → **the HDA wins**. Write the list into
   `docs/changelog/<asset>.md` as "pre-migration hand edits".
3. Mark `build.py` as bootstrap only (comment at the top of the file). Do not delete it.
4. From then on every change follows this skill: inspect → ops → edit → snapshot diff → changelog.
Wrangles built by 0.1 carry the helpers between `// ===== hbuild shared helpers` and
`// ===== end helpers =====`; `vex-sync` recognises them and converts them to the 0.2 markers.

## Files

- `scripts/hb.py` CLI (hython) · `scripts/hbuild/` tooling: `netinspect`, `snapshot`, `ops`, `session`,
  `library`, `config`, `guard`, `vexsync`, `scene`, `validate`, `presets`, `netdump`
- `scripts/hbuild/generators/building/` bootstrap-only generator (`build.py`, `spec.py`, `vex/`)
- `scripts/render_network.py`, `contact_sheet.py`, `sample_palette.py` (plain Python + matplotlib)
- `scripts/tests/dry_run.py` + `mock_hou.py` — tooling and edit-pipeline tests without Houdini
- `assets/presets/example_townhouse.json`, `assets/spec_template.md`, `assets/hbuild.example.json`
- `references/`: setup, editing, conventions, concept_to_spec, module_library, presets, verification,
  unreal_engine, new_generator, hou_api_notes
