# AIAssistent

What the AI assistant writes and reads. Nothing here is opened by an artist; the 3D workspace is `../Assets`, the
Unreal project is `../TDGAssets`.

| Folder / file | Content |
| --- | --- |
| [MEMORY.md](MEMORY.md) | project memory: current layout, entry points, state of each workstream. Read first. |
| `design/` | the owner's design exports (`Dev.md`, `Overview.md`: they win over `ThreeDreamGolems/Docs`), art / tech briefs, and `QUY_CHUAN_PIPELINE_BUILDING.md`, the building pipeline standard |
| `docs/` | [kt_pipeline.md](docs/kt_pipeline.md) (the buildings), [fortification_generator.md](docs/fortification_generator.md), [topology_rules.md](docs/topology_rules.md) (rules for every mesh, from `Topology.pdf`), `changelog/` (one line per change of an HDA, a hip or the kit) |
| `tools/kt/` | the kit chain outside Houdini: `maya/` (mayapy: cleanup, finish, validation), `blender/` (stone sculpt, previews of a sculpt), `ktpaths.py` (the folders), `env.json` (the programs) |
| `repo_tools/` | `sync_design_docs.py` (the owner's design exports into `ThreeDreamGolems/Docs`) |
| `skills/dist/` | `houdini-procedural-builder.skill`, `houdini-gameready-building.skill`: the two Houdini skills as packages |

## How Houdini files are changed

Only in the Houdini GUI (since 2026-12-14; the owner removed the Python tools that built, edited, checked or exported
Houdini files). Open the file, read the network, change it in place, save, add a line to `docs/changelog/<asset>.md`,
check by eye, then in Unreal. The rules are in `../AGENTS.md` (Asset pipeline).

The older sections of MEMORY.md name tools and folders that no longer exist (`tools/hbuild`, `master_hip.py`,
`diagnostics/`, the master hip): git history keeps them.
