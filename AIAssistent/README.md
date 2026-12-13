# AIAssistent

What the AI assistant writes and reads. Nothing here is opened by an artist; the 3D workspace is `../Assets`, the
Unreal project is `../TDGAssets`.

| Folder / file | Content |
| --- | --- |
| [MEMORY.md](MEMORY.md) | project memory: current layout, entry points, state of each workstream. Read first. |
| `design/` | the owner's design exports (`Dev.md`, `Overview.md`: they win over `ThreeDreamGolems/Docs`), art / tech briefs, and `QUY_CHUAN_PIPELINE_BUILDING.md`, the building pipeline standard |
| `docs/` | [kt_pipeline.md](docs/kt_pipeline.md) (the buildings), [fortification_generator.md](docs/fortification_generator.md), [topology_rules.md](docs/topology_rules.md) (rules for every mesh, from `Topology.pdf`), `changelog/` (one line per change of an HDA, a hip or the kit) |
| `repo_tools/` | `sync_design_docs.py` (the owner's design exports into `ThreeDreamGolems/Docs`) |
| `skills/dist/` | `houdini-procedural-builder.skill`, `houdini-gameready-building.skill`: the two Houdini skills as packages |

## How the art is made

By hand, in Houdini, Maya, Blender, ZBrush, Substance and Unreal (the owner's decision of 2026-12-14); the assistant helps
through the desktop-control MCP with the owner's go for each program. Every script that built, edited, checked,
exported or imported assets was removed (git history keeps them). One line per change in `docs/changelog/<asset>.md`.
The rules are in `../AGENTS.md` (Asset pipeline).

The older sections of MEMORY.md name tools and folders that no longer exist: git history keeps them.
