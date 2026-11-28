# mythic-forge

Game development and procedural asset authoring workspace.

- [ThreeDreamGolems](ThreeDreamGolems/README.md): main Unreal game project,
  Three Dream Golems (renamed from ThreeDreamingKnights on 2026-11-12).
- `Assets/`: the 3D workspace, one folder per software. `Houdini/`: the master
  scene of the buildings (`hip/building_master.hip`, plain nodes, one preset file
  per building in `presets/`) and previews (`renders/`); `ZBrush/` sculpts,
  `SubstanceDesigner/` materials, `Blender/`, concept sheets in `img_refs/`.
  Open, review and fix by hand here.
- `TDGAssets/`: Unreal asset review project (`TDKProps.uproject`).
- [AIAssistent](AIAssistent/README.md): the assistant's tools, documents,
  specs, skills and project memory.

Check source paths with `python AIAssistent/repo_tools/audit_paths.py` (Python 3.10+).
