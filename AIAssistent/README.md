# AIAssistent

What the AI assistant writes and reads. Nothing here is opened by an artist; the
3D workspace is `../Assets` (one folder per software: `Houdini`, `ZBrush`, `SubstanceDesigner`, `Blender`; plus
`img_refs`), the Unreal review project is `../TDGAssets`.

| Folder / file | Content |
| --- | --- |
| [MEMORY.md](MEMORY.md) | project memory: current layout, entry points, state of each workstream. Read first. |
| `design/` | the owner's design exports (`Dev.md`, `Overview.md`: they win over `ThreeDreamGolems/Docs`), art / tech briefs, and `QUY_CHUAN_PIPELINE_BUILDING.md`, the building pipeline standard since 2026-12-04 |
| `docs/` | asset pipeline documentation: [building_generator.md](docs/building_generator.md), [fortification_generator.md](docs/fortification_generator.md), [game_pipeline.md](docs/game_pipeline.md), [kit_pipeline.md](docs/kit_pipeline.md) (the pipeline standard's first component and its trial), [maya_stage.md](docs/maya_stage.md), [review_log.md](docs/review_log.md), [hou_api_notes.md](docs/hou_api_notes.md), [assets_layout.md](docs/assets_layout.md); `mesh_qa.json` is written by the QA tools |
| `specs/` | one spec per building preset |
| `tools/` | asset pipeline code: `master_hip.py` (game export from the master hip; `hbuild/master.py` opens the hip and chooses a building), `hbuild/` (helpers: scene cameras, in-hip export nodes, QA counters; no generator source since 2026-11-26), `hb.py` (read-only checks: validate, netdump, inspect, apicheck), mesh QA (`qa_report.py`, `qa_gate.py`, `qa_tune.py`), topology check for any mesh (`topo_report.py`, `hbuild/topoqa.py`, thresholds `topo_qa.json`), exports (`bake_asset.py`, `game_export.py`), `tilesculpt/` (ZBrush), `substance/` (Substance Designer), `hgui/` (Houdini GUI captures) |
| `tools/maya/` | Maya without its window (mayapy, Maya 2026 in `E:/Autodesks/Maya2026`): `uv_report.py` + `uvqa.py` (UV defects of any FBX / scene as numbers), `maya_stage.py` (hip's game FBX -> `Assets/Maya/scenes/buildings/<b>.mb` with an atlas UV set -> FBX), `mayalib.py`; the trial and what it recommends: [maya_stage.md](docs/maya_stage.md). `build_central_fountain.py` is older and unrelated |
| `tools/blender/` | scripted Blender pipeline (headless build, bake, export): `blib/` library, `bakery/` asset; see [blender_pipeline.md](docs/blender_pipeline.md) |
| `repo_tools/` | repository checks: `audit_paths.py`, `sync_design_docs.py` |
| `diagnostics/` | scale audit of the buildings against their concepts (`scale_audit.py`, `measure_models.py`, `crop_grid.py`, `iso.py`, results), hip fingerprints (`snapshot.py`, `partdiff.py`), `run_capture.py` (Houdini GUI captures), `run_shots.py` (close-ups from any camera, for a reported defect), `blender_full_round.sh`. The weld / bevel diagnosis scripts and the rounds of the 2.0 generator were deleted on 2026-11-26 |
| `skills/` | `design-hda-building` skill; its [topology-rules.md](skills/design-hda-building/references/topology-rules.md) holds the topology rules for every mesh the pipelines make (drawn from `Topology.pdf` in this folder) |

## Running the asset pipeline

Every Houdini tool takes `Assets/Houdini` as its project root. Run from there:

The logic of the buildings is in ONE Houdini scene since 2026-11-28, the master hip:
`Assets/Houdini/hip/building_master.hip`, network as plain nodes in `/obj/building/generator` (no HDA, no hip per
building). It is edited in Houdini and saved with the hip. A building is a file `presets/<building>.json`, chosen in
the tab "Building" of the generator, which also saves the values back and exports the game FBX. The tools open the
hip read-only (`hbuild/master.py`) and never save it.

```bash
cd Assets/Houdini
hython ../../AIAssistent/tools/master_hip.py . list                # the buildings (preset files)
hython ../../AIAssistent/tools/master_hip.py . export med_tavern   # the hip's ROP -> TDGAssets/SourceAssets/HBuildGame
hython ../../AIAssistent/tools/qa_report.py . med_tavern           # measures the master hip with that building chosen
python ../../AIAssistent/tools/qa_gate.py .
hython ../../AIAssistent/tools/topo_report.py . med_tavern
```

The Python / VEX source of the 2.0 generator (the origin of the master), `game_export.py`, `bake_asset.py` and the
`hb.py generator|asset|regress|selftest|docs` commands were deleted on 2026-11-26; git history keeps them.

Results land in the workspace (`Assets/Houdini/presets`, `renders`; `Assets/ZBrush`;
`Assets/SubstanceDesigner`; `Assets/Blender`) and in `TDGAssets/SourceAssets`; reports for the
assistant land in `AIAssistent/docs`. Scratch files and logs go to `Assets/Houdini/temp` and
`Assets/Blender/temp` (git-ignored). `hbuild/paths.py` knows these folders.

A round after a change of the master hip (saved in Houdini): `qa_report.py .`, `qa_gate.py .`, captures with
`python AIAssistent/diagnostics/run_capture.py <asset>`, then `master_hip.py . export`.

The walls, towers, gates and the watchtower of the city are a second hip of the same kind since 2026-11-29:
`Assets/Houdini/hip/fortification_master.hip`, network in `/obj/fortification/generator`, a piece = a file of
`presets/fortification`, chosen in the tab "Fortification". See [fortification_generator.md](docs/fortification_generator.md).

```bash
cd Assets/Houdini
hython ../../AIAssistent/tools/fort_hip.py . list                  # the pieces (preset files)
hython ../../AIAssistent/tools/fort_hip.py . qa                    # counters of every piece -> docs/fortification_qa.json
hython ../../AIAssistent/tools/fort_hip.py . export fort_gate_main # the hip's ROP -> TDGAssets/SourceAssets/Fortification
python ../../AIAssistent/diagnostics/run_fort_capture.py fort_gate_main   # Houdini viewport captures -> renders/fortification
```

The review log and older sections of MEMORY.md keep the paths of their day
(`Assets/tools`, `Assets/docs`, `Assets/_render`, `temp/scale_audit`): read them
as `AIAssistent/tools`, `AIAssistent/docs`, `TDGAssets`, `AIAssistent/diagnostics`.
