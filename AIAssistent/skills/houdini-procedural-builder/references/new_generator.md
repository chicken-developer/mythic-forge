# A new generator (non-building asset: fountain, well, bridge, market stall…) - one-time bootstrap

A generator package builds a NEW generator HDA once. After that first `hb.py generator --hda
hda/<name>.hda` the `.hda` file is the source of truth: every later change is an `hb.py edit` on the HDA
(see editing.md), and `hb.py generator` refuses to overwrite it (`--force-rebuild` only when the user
explicitly asks; it backs up first). Put a "BOOTSTRAP ONLY" comment at the top of `build.py`.
If the first build needs a small fix, it is still fine to change build.py and rebuild **before anyone
edited the HDA**; once it has been opened and changed in Houdini, edit it in place.

Copy the building package structure:
```
tools/hbuild/generators/<name>/
  __init__.py   from .spec import TYPE_NAME, LABEL, PARMS; from .build import build
  spec.py       TYPE_NAME = "env::<name>::1.0", PARMS (ParmSpec list, folders = modules), registries
  vex/          _helpers.vfl (copy) + one .vfl per module
  build.py      build_network(parent) with NetBuilder modules → make_hda(...)
```
Register it in `hb.py` (`_generators()`). Presets name it in `"generator"`. Wrap shared helpers with
`vexsync.wrap()` (see building/build.py) so `hb.py vex-sync` can update them later.

Design steps
1. Break the concept into modules the way an artist would block it out (e.g. fountain: BASE, STAIRS,
   POOL_WALL, CORNERS, TIERS, WATER, CROWN, OUTPUT). Each module = box + OUT_ null.
2. Repetition = points + copytopoints (ring of wall stones, steps), like the facade layout.
3. Every dimension → a ParmSpec. Group parms in folders matching the modules.
4. Same attribute contract on output (mat_id, part, Cd, unreal_material, uv, N).
5. selftest-style preset in `presets/` reproducing the concept, then the normal verify loop.
