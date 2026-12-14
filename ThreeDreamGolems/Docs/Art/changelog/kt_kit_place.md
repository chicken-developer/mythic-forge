# Changelog: kt_kit_place

One line per change: date | target | old -> new | why | ops file. Written by hb.py; the snapshots before / after are in the snapshots folder.

- 2026-12-14 00:51 | kt_kit_place | type: kt::kit_place::1.1 -> kt::kit_place::1.2 (new version, old replaced) | review 2026-12-13: shutters ran into timber posts; the plan now says which variants fit a bay | ../../AIAssistent/edits/20261214_kt_kit_place.json
- 2026-12-14 00:51 | kt_kit_place | place_rule.snippet: 50 lines -> 54 lines (+5 -1) (code replaced from snippets/kt_kit_place_1.2_place_rule.vfl) | honour i@variant_max of a socket: variant = 1 + hash % min(variant_max, variants); unlimited sockets keep their variant | ../../AIAssistent/edits/20261214_kt_kit_place.json
- 2026-12-14 00:51 | kt_kit_place | sticky readme: kt::kit_place 1.1  -  component (L1): puts kit modules on... -> kt::kit_place 1.2  -  component (L1): puts kit modules on... | README of 1.2 | ../../AIAssistent/edits/20261214_kt_kit_place.json
- 2026-12-14 03:45 | kt_kit_place | section PythonModule data_root(): <otls>/../../data -> <otls>/../data | the HDAs moved to TDGAssets/Houdini/fortification/otls, data is now beside otls | text edit of the expanded HDA, not opened in Houdini
- 2026-12-14 03:55 | kt_kit_place | folder: TDGAssets/Houdini/fortification/otls -> TDGAssets/Houdini/medieval_building/otls | the buildings split from the fortification; data_root() (<otls>/../data) unchanged | moved, not opened in Houdini
- 2026-12-15 02:52 | kt_kit_place | README sticky: "tools/houdini/kit_preview.py writes them" -> "kit/export/<kit_id>/preview_<nn>.bgeo.sc" | the preview tool is gone, the previews are files of kit/export | in the Houdini GUI (Python Shell): a fresh instance, Allow Editing of Contents, sticky text replaced, definition updated from the node and saved to the expanded otls/ folder; the 14 buildings of medieval_building_master.hip cook the same (prims, points, no errors)
