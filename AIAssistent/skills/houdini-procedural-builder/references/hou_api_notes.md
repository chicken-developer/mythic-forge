# hou API notes — confirmed on Houdini 22.0.368 (Windows, hython / Python 3.13.10)

Checked on 2026-12-14 while building hbuild 0.2 (selftest, real edits on scratch projects). On another
build, re-check whatever fails and log it in the project's docs/hou_api_notes.md as
`H22.0.<build>: <call> — <result>`.

## Bootstrap assumptions (from the Houdini 21 era) — still valid

| where | call | H22.0.368 |
|---|---|---|
| net.Module.wrangle | attribwrangle parms `class` (0 detail, 1 prims, 2 points, 3 vertices) and `snippet` | OK |
| hda.make_hda | `subnet.createDigitalAsset(name, hda_file_name, description, min_num_inputs, max_num_inputs)`; `definition().setParmTemplateGroup()`, `addSection()`, `setExtraFileOption("PythonModule/IsPython", True)`, `save(path, node)` | OK |
| parms._template | Menu / String (item_generator_script) / Float color templates | OK |
| scene.cameras | cam parms `resx resy projection("ortho") orthowidth`; Euler XYZ, camera looks down −Z | OK |
| build.py | `subnet.indirectInputs()[0]` wired with `setInput` | OK |
| VEX | user functions in wrangles; `setpointattrib` vector4 `orient`; `chv("../col_" + s@mat_id)` | OK |

## Editing in place (hbuild 0.2)

- **Definition calls write to disk at once.** `HDADefinition.addSection`, `setParmTemplateGroup`,
  `updateFromNode` and `copyToHDAFile` rewrite the library file immediately (no separate save). Rollback
  is therefore impossible on the real file: `hb.py edit --hda` works on a temp copy of the library and
  replaces the real one only after every op succeeded and the cook check passed.
- **Expanded (directory) libraries** (`hotl -t <folder>.hda <file>.hda`: `houdini.hdalibrary`,
  `INDEX__SECTION`, `Sections.list`, `<ns_8_8Sop_1name_8_8ver>/Contents.dir/Contents.mime` ...):
  `hou.hda.installFile(<folder>)` and `definitionsInFile(<folder>)` accept the folder; the four calls
  above write straight into it and keep it expanded (only the changed files change: e.g. an
  `updateFromNode` rewrites `INDEX__SECTION` and `Contents.dir/{Contents.mime, .OPdummydefs,
  Contents.createtimes, Contents.modtimes}`; `setParmTemplateGroup` rewrites `DialogScript`;
  `copyToHDAFile` adds a sibling type folder). No `hotl -l` / `hotl -t` round trip is needed. hb.py copies
  the folder to a temp folder, edits it there and swaps it in (rename), so the result stays expanded.
- Saving a definition makes Houdini write a `backup/` folder next to the library it saved (for the temp
  copy that lands in the temp folder and is deleted with it).
- `node.allowEditingOfContents()` + `definition.updateFromNode(node)` + `node.matchCurrentDefinition()`
  worked on 22.0.368 for the example HDA (an older note of another project saw "Network box save failed"
  from `matchCurrentDefinition`; hb.py reports that as a warning — the definition is saved before it).
- **Locked HDA contents are created lazily**: right after `hou.hipFile.load`, `node.children()` of a locked
  HDA instance is empty. `node.syncDelayedDefinition()` (or a cook) creates them; `netinspect.inspect`
  calls it first. `isDelayedDefinition()` returned False all the same.
- `node.isNetwork()` is False for most SOPs (`copytopoints`, `polybevel`, `python` ...) and
  `node.networkBoxes()` then raises `OperationFailed`: walk only networks. Stock wrangles are locked HDAs
  (`OPlibSop.hda`, under $HFS) with an internal `attribvop1`; do not descend into them.
- Wires from a subnet input: `node.inputConnections()[i].inputItem()` is a `hou.SubnetIndirectInput`
  (class name `OpSubnetIndirectInput`), with `.number()`.
- **Network boxes:** `box.addNode(n)` grows the box to include `n` without moving anything.
  `box.setPosition()` moves every node inside the box; `box.setBounds(hou.BoundingRect(...))` and
  `box.setSize()` change only the frame. hb.py grows boxes with `setBounds` and never moves user nodes.
- `node.changeNodeType(type, keep_name, keep_parms, keep_network_contents=True)` on an HDA instance
  keeps the OLD contents and leaves the new instance unlocked; for a version swap of an HDA use
  `keep_network_contents=False` (hb.py's default when the new type is an HDA). Parm values and expressions
  survive with `keep_parms=True`.
- `hou.HDADefinition.copyToHDAFile(file, new_name=...)` into the same library adds the new type;
  `setVersion("1.1")` sets the version field; `definition.destroy()` removes a type from its library.
- String parms: `unexpandedString()` keeps `$HIP` / backticks; it raises when the parm has an expression
  (use `expression()` / `expressionLanguage()` then).
- `parm.isAtDefault(compare_temporary_defaults=True, compare_expressions=True)` is accepted.
- Code parms are recognised by template tags: `editor: "1"` and `editorlang: "VEX"` (wrangles) or
  `"python"` (Python SOP `python`).

## Rendering

- **A second OpenGL ROP render in the same hython process crashes** (segmentation fault), whether it is
  another ROP or the same ROP again. One render call with several frames works. hb.py therefore renders
  all check views with ONE ROP (`/out/<asset>_gl_views`, frame i = view i, camera and file name chosen
  by hscript `arg("front side persp top", $F-1)`), refuses a second render in one process, and `regress`
  runs each preset in its own hython process.
- The OpenGL ROP renders headless in hython on this machine (GPU present); ~1.5 s for 4 views at 1280×960.

## VEX helpers (skill section 4.4)

- Option A, `#include` from an HDA section: `#include "opdef:..?helpers.vfl"`, `"opdef:.?helpers.vfl"` and
  `"opdef:/Sop/<type>?helpers.vfl"` all fail in a wrangle inside the HDA ("Unable to include").
- `#include "<absolute path>.h"` works; `#include "name.h"` works when the file is directly in a folder
  of `HOUDINI_VEX_PATH` (not in an `include/` subfolder of it). That makes every Houdini that cooks the
  HDA (GUI, hython, Houdini Engine in Unreal) depend on that environment, so it is not used by default.
- Option B is used: a marked copy per wrangle (`// --- hbuild helpers v<version> ---` …
  `// --- end helpers ---`), updated by `hb.py vex-sync` (tested: 7 wrangles updated, text outside the
  markers unchanged, second run "every helpers block is current").

## Environment

- `hython` is `sys.executable` inside hython (`E:\SideFX\Houdini 22.0.368\bin\hython.exe`); `HFS` is set.
- Git Bash on Windows rewrites arguments that start with `/` (`/obj/a/generator` becomes
  `C:/Program Files/Git/obj/...`): set `MSYS_NO_PATHCONV=1` or use PowerShell when passing node paths.
- `tasklist /v` (window titles of every process) can take more than 20 s; hb.py lists processes without
  `/v` and asks PowerShell for the titles of Houdini processes only.

- **';' in a network box comment** (found 2026-12-14 on an expanded HDA): `updateFromNode` saves the definition but the box is written broken (its comment becomes its name, its bounds grow over other boxes) and `matchCurrentDefinition` reports "Network box save failed". `set_comment` / `create_box` refuse such a comment.

- **Where the edit copy lives** (found 2026-12-14 on a project whose HDAs read `<lib folder>/../../data`): `edit --hda`
  copies the library to a hidden sibling `.hb_edit_<pid>_<name>` in the SAME folder, not to the system temp folder, so
  paths an HDA derives from its install location stay valid and the copy cooks like the original.
- **A replaced definition leaves a folder behind** in an expanded library: Houdini 22 drops it from `Sections.list` but
  keeps `<type folder>/Contents.dir/Contents.*` metadata. `edit` prunes top-level folders `Sections.list` no longer names.
- **Automatic HDA backups of the edit copy**: saving the copy makes Houdini write `<folder>/backup/<copy>_bak<N>.hda`.
  `edit` deletes those with the copy (they back up a throwaway file); the real backup is the one in `backup_dir`.
- **Probe cooks need the asset's own switches**: an HDA that refuses unapproved data unless a toggle is on, or a
  component cooked without its inputs, reports cook errors on the probe instance before and after an edit. Use
  `--allow-errors` only after checking that the same errors exist on the unedited library, then run the project's QA.
