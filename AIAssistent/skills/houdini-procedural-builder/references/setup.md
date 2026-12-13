# Setup: connecting Claude to Houdini

## Recommended: Claude Code (desktop app, Code tab) opened on the project folder
Claude runs `hython` directly in a local shell. Headless, reproducible, no plugin. Renders, long cooks and
file writes happen on the user's machine where Houdini and the licence are.

Alternative: a claude.ai chat linked to the computer (device bridge) with a working shell tool — same
commands, but every file passes through the bridge; fine for small assets, slower for renders.
Optional: a Houdini MCP server to drive a live GUI session (viewport screenshots, interactive tweaks);
with it, edit the open scene through the MCP instead of hython (SKILL.md, "Live mode"). Not required.
Never let hython write a hip that a GUI session has open: the GUI's next save would overwrite it.

## Find hython
| OS | typical path |
|---|---|
| Windows | `C:\Program Files\Side Effects Software\Houdini 22.0.<build>\bin\hython.exe` (or a custom folder, e.g. `E:/SideFX/Houdini 22.0.368/bin/hython.exe`) |
| macOS | `/Applications/Houdini/Houdini22.0.<build>/Frameworks/Houdini.framework/Versions/Current/Resources/bin/hython` |
| Linux | `/opt/hfs22.0.<build>/bin/hython` |

Search (do not guess the build number), then verify: `"<hython>" tools/hb.py env`.
Write it to `houdini_env.json` at the project root so later sessions reuse it:

```json
{ "hython": "C:/Program Files/Side Effects Software/Houdini 22.0.368/bin/hython.exe",
  "hotl": "C:/Program Files/Side Effects Software/Houdini 22.0.368/bin/hotl.exe",
  "python": "python", "houdini_version": "22.0.368" }
```

`python` = an interpreter with matplotlib + numpy for render_network.py / contact_sheet.py /
sample_palette.py (install with pip if missing). hython can run them too if it has matplotlib.

## Project layout
```
<project>/
  houdini_env.json
  tools/            hb.py, hbuild/, render_network.py, contact_sheet.py, sample_palette.py  (from the skill)
  concepts/<asset>/ concept images
  specs/<asset>.md  concept analysis
  presets/<asset>.json
  hda/              bldg_building_generator.hda (+ other generators; a file or an expanded folder)
  hda/_backup/      <lib>_v###.hda backups written by hb.py edit
  hip/<asset>.hip   (+ <asset>_v###.hip backups next to it)
  edits/            <stamp>_<asset>.json ops files, edits/snippets/ code they load
  snapshots/<asset>/  <stamp>_before.txt, _after.txt, .diff of every edit
  renders/<asset>/  persp/front/side/top.png, network.json/.png, validate.json, contact_sheet.png
  docs/changelog/<asset>.md   one line per change
  docs/hou_api_notes.md   fixes discovered on this machine
  hbuild.json       optional: other folders for backups / snapshots / edits / changelogs
```
Every folder written by hb.py can be moved with `hbuild.json` (see `assets/hbuild.example.json`) or
per-command flags: e.g. a repository that keeps notes out of its asset tree sets
`"snapshots_dir": "../notes/snapshots", "changelog_dir": "../notes/changelog"`.
Suggest git for `tools/`, `specs/`, `presets/`, `edits/`, `snapshots/`, `docs/` (text = diffable). HDA
libraries diff best in the expanded form (`hotl -t <folder>.hda <file>.hda`; hb.py keeps that form when
it saves); single-file HDAs and hips can go to git LFS. Keep `hda/_backup/` and `*_v###.hip` out of git.

## Licence notes
hython uses a Houdini licence (Core/FX/Indie as installed). OpenGL ROP needs a GPU context; on a
headless Linux box without one, report it and fall back to Karma CPU with a low sample count.
