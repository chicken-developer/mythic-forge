# mythic-forge

Game development and procedural asset authoring workspace.

- [ThreeDreamGolems](ThreeDreamGolems/README.md): main Unreal game project,
  Three Dream Golems (renamed from ThreeDreamingKnights on 2026-11-12).
- `Assets/`: the 3D workspace. Houdini scenes (`hip/`), the building generator
  HDA (`hda/`), presets, previews (`renders/`), ZBrush sculpts and Substance
  materials. Open, review and fix by hand here.
- `TDGAssets/`: Unreal asset review project (`TDKProps.uproject`).
- [AIAssistent](AIAssistent/README.md): the assistant's tools, documents,
  specs, skills and project memory.

Check source paths with `python AIAssistent/repo_tools/audit_paths.py` (Python 3.10+).
