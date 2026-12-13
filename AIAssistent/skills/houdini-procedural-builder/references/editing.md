# Editing existing HDA / hip files in place (hbuild 0.2)

The HDA and hip files are the source. Every change follows: **inspect → ops file → edit → read the
diff → changelog**. Never rebuild a network that exists; never re-run an old ops file to "build" a file.

## Inspect first

```
hython tools/hb.py inspect --hip hip/a.hip --node /obj/a/generator --format text     # preset level
hython tools/hb.py inspect --hda hda/lib.hda --format text                            # generator level
hython tools/hb.py inspect --hda hda/lib.hda --node roof_geo --format json --out x.json
```
JSON keys: `hda` (type, label, version, inputs, `interface` = every parm template with folder path,
default, range, menu, help, callback, conditions; `sections` = text of PythonModule, Help, presets.json,
custom sections), `nodes` (root first as "."; `type pos color comment flags inputs box parms code spare
library locked_hda errors warnings`), `boxes`, `stickies`. `parms` holds only values that differ from the
parm's default, with `expr` + `lang` when an expression is set. `code` holds wrangle / Python SOP code
verbatim. Locked sub-HDAs below the root are listed but not descended into (inspect their own library).
Houdini-managed sections (DialogScript, Contents ...) appear only with `--all-sections`.

Read it for: hand edits (non-default parms you did not set, code that differs from what you remember,
nodes you do not know), node names to target, the box a new node belongs in, cook errors already there.

## Where an edit goes

| change | target |
|---|---|
| a value for one asset (pitch, width, colours) | `--hip hip/<asset>.hip --node /obj/<asset>/generator`, op `set_parm` on `"."` |
| the generator network, a default, the interface, PythonModule / Help | `--hda hda/<lib>.hda` |
| a node inside a locked HDA instance in a hip | refused in hip mode: edit the HDA |
| a new version of an HDA type | `--hda ... --new-version ns::name::1.1 [--replace-old]` |
| a sub-HDA instance moved to a new version | `change_type` (hip or HDA), `--otl` for the library of the new type |

## Ops (all fields; `hb.py ops-schema` prints the same table)

Every op may also carry `"why"`; it replaces the file's `reason` in that op's changelog lines.
Node paths are relative to `--node` (`"."` = that node; `"sub/x"` = deeper); absolute paths must stay
under it.

| op | required | optional | notes |
|---|---|---|---|
| `set_parm` | node, parm, value | | list value for a parm tuple (`t`, `col_wall`); menu by index or token; removes an expression first |
| `set_expr` | node, parm, expr | language (`hscript` / `python`) | single parm (`tx`, not `t`) |
| `set_snippet` | node | file \| code, parm | whole code of a wrangle / Python SOP; `file` relative to the ops file, the project root or `edits/` |
| `replace_text` | node, find, replace | parm, count | surgical code edit; `find` must occur exactly `count` times (default 1; 0 = any number) |
| `replace_block` | node, begin, end, text | parm, begin_regex | replace from the line starting with `begin` to the line starting with `end` (both included) |
| `create_node` | type, name | parent, after, only_to, inputs, box, pos, parms, exprs, color, color_role, comment, display | `after`: inserted into the existing wire (`after` → new → every node that read `after`, or only `only_to`); placed under its input on the module grid, a free cell to the right if taken — existing nodes never move; joins `box` (name or comment prefix such as `ROOF`) or the box of `after`; boxes grow, never shrink |
| `connect` | from, to | input, output | |
| `disconnect` | to | input | |
| `rename` | node, name | | Houdini updates relative references |
| `delete_node` | node | bridge | **needs `--allow-delete` and the user's OK**; `bridge` rewires input 0 to the outputs |
| `move_node` | node | pos \| by | |
| `set_flag` | node, flag, value | | flag: display, render, bypass, template |
| `set_color` | node \| box \| sticky | color, color_role | role from `conventions.py` (ROLE_COLORS / BOX_COLORS) |
| `set_comment` | text, node \| box | show | node comment is shown in the network |
| `set_sticky_text` | sticky, text | parent, create, pos, size | |
| `create_box` | name | parent, comment, nodes, family, color | |
| `add_to_box` | nodes, box | parent | |
| `add_hda_parm` | name, type | label, default, folder, lo, hi, menu, help, callback, menu_script, after_parm, node | type: float int toggle menu string color button; `--hda`: added to the definition's interface (folder created if missing); in a hip: a spare parm |
| `set_hda_parm` | name | label, default, lo, hi, menu, help, callback, node | changes a template of the interface |
| `set_section` | section, file \| text | | `--hda` only; PythonModule / On* sections are flagged as Python |
| `remove_section` | section | | **needs `--allow-delete`** |
| `change_type` | node, type | keep_parms, keep_contents | parms kept; an HDA target takes its contents from its definition (keep_contents false) |

## What `edit` does

1. Checks the whole ops list (unknown ops / fields, destructive ops without `--allow-delete`) before
   loading anything.
2. `--hip`: refuses a hip whose name shows in a running Houdini window title (`--ignore-gui` only after the
   user confirmed), loads it. `--hda`: copies the library (single file or expanded folder) to a temp
   folder, installs the copy, makes an instance and `allowEditingOfContents()`. Libraries in
   `otl_paths` / `--otl` are installed first (sub-HDAs).
3. Snapshot before (after a cook), apply the ops in order. The first failing op stops everything: nothing
   is saved (hip: never saved; HDA: the temp copy is thrown away — HDADefinition calls write to their
   library file at once, which is why the real library is never touched until the end).
4. Cooks the root and every touched node; new cook errors abort the save (`--allow-errors` to override).
5. `--hda`: `definition.updateFromNode(instance)`, `matchCurrentDefinition()`, backup of the library to
   `backup_dir/<lib>_v###.hda` (a folder for an expanded library), then the edited copy replaces the
   library in the same form. `--hip`: backup `<name>_v###.hip` (next to it or in `hip_backup_dir`), save.
6. Writes `snapshots/<asset>/<stamp>_before.txt`, `_after.txt`, `<stamp>.diff`, appends one line per
   change to `docs/changelog/<asset>.md`:
   `- 2026-12-14 10:22 | townhouse_a | generator.roof_pitch: 38.0 -> 44 | roof too low | edits/x.json`.
7. Summary: `ok saved backup changes changed_blocks diff (first 120 lines) diff_lines new_errors warnings
   used_in_hips snapshot_* changelog_lines`. `--dry-run` stops before saving and still prints the diff.

`changed_blocks` lists every `== node / box / sticky / hda` block of the snapshot that differs. If it
names a block you did not mean to touch, stop and look.

## Versions (`--new-version`)

`definition.copyToHDAFile(<temp lib>, new_name)` copies the type inside the same library, the ops are
applied to the copy and the copy is saved; `--replace-old` (or `"new_version": {"replace_old": true}` in the
ops file) then removes the old type from the library. Keep the old type while hips still use it
(`used_in_hips`), then move them with `change_type`.

## Shared VEX helpers

Wrangles keep their own copy of the helpers between `// --- hbuild helpers v<version> ---` and
`// --- end helpers ---` (an HDA section cannot be `#include`d in Houdini 22, see hou_api_notes).
Change the helper file, then `hb.py vex-sync --hda <lib>`: it plans one `replace_block` per wrangle that
holds a block and runs a normal edit (backup, diff, changelog). Text outside the markers is never touched.

## In a GUI session (Houdini MCP)

Same order of work with the MCP's tools: read the node(s), change one thing, save with a copy of the
previous file, capture the viewport. Write the snapshot text before / after with
`import sys; sys.path.insert(0, "<project>/tools"); from hbuild import snapshot; snapshot.take(hou.node(...))`
in that session, and the changelog line by hand in the same format.
