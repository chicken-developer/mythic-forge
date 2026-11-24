# AIAssistent

What the AI assistant writes and reads. Nothing here is opened by an artist; the
3D workspace is `../Assets`, the Unreal review project is `../TDGAssets`.

| Folder / file | Content |
| --- | --- |
| [MEMORY.md](MEMORY.md) | project memory: current layout, entry points, state of each workstream. Read first. |
| `design/` | the owner's design exports (`Dev.md`, `Overview.md`: they win over `ThreeDreamGolems/Docs`) and art / tech briefs |
| `docs/` | asset pipeline documentation: [building_generator.md](docs/building_generator.md), [game_pipeline.md](docs/game_pipeline.md), [review_log.md](docs/review_log.md), [hou_api_notes.md](docs/hou_api_notes.md), [assets_layout.md](docs/assets_layout.md); `mesh_qa.json` is written by the QA tools |
| `specs/` | one spec per building preset |
| `tools/` | asset pipeline code: `hbuild/` (Python + VEX source of the building generator HDA), `hb.py`, mesh QA (`qa_report.py`, `qa_gate.py`, `qa_tune.py`), exports (`bake_asset.py`, `game_export.py`), `tilesculpt/` (ZBrush), `substance/` (Substance Designer), `hgui/` (Houdini GUI captures) |
| `repo_tools/` | repository checks: `audit_paths.py`, `sync_design_docs.py` |
| `diagnostics/` | batch and diagnostic scripts for the generator: `full_round.sh`, `gr_pipeline.sh`, `blocking_dump.py`, `try_grid.py`, ... |
| `skills/` | `design-hda-building` skill |

## Running the asset pipeline

Every tool takes the 3D workspace as its project root. Run from `Assets/`:

```bash
cd Assets
hython ../AIAssistent/tools/hb.py generator --hda hda/bldg_building_generator.hda --presets-dir presets
hython ../AIAssistent/tools/hb.py asset --hda hda/bldg_building_generator.hda --preset presets/med_tavern.json --hip hip/med_tavern.hip --renders renders/med_tavern
hython ../AIAssistent/tools/qa_report.py . med_tavern
python ../AIAssistent/tools/qa_gate.py .
hython ../AIAssistent/tools/game_export.py . med_tavern
```

Results land in the workspace (`Assets/hip`, `hda`, `renders`, `sculpt`,
`substance`) and in `TDGAssets/SourceAssets`; reports for the assistant land in
`AIAssistent/docs`. Scratch files and logs go to `Assets/temp` (git-ignored).

A full round after a generator change (HDA, 17 hips, QA, previews, gate; about
40 minutes): `bash AIAssistent/diagnostics/full_round.sh`.

The review log and older sections of MEMORY.md keep the paths of their day
(`Assets/tools`, `Assets/docs`, `Assets/_render`, `temp/scale_audit`): read them
as `AIAssistent/tools`, `AIAssistent/docs`, `TDGAssets`, `AIAssistent/diagnostics`.
