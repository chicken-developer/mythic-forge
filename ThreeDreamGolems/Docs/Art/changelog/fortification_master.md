| date | what | old -> new | why |
| --- | --- | --- | --- |
| 2026-12-14 | session module `fort_dir()` | `$HIP/../presets/fortification` -> `$HIP/presets` | the hip and its presets moved into `TDGAssets/Houdini/fortification/` (one-off hython run with the owner's OK, not opened in the GUI) |
| 2026-12-14 | session module `fort_save()`, docstring | `"generator": "hip/fortification_master.hip"` -> `"fortification_master.hip"` | same move |
| 2026-12-14 | `/out/export_fortification_game` Output File | `$HIP/../../../TDGAssets/SourceAssets/Fortification/...` -> `$HIP/../../UnrealEngine_Render/SourceAssets/Fortification/...` | the Unreal project moved into `TDGAssets/UnrealEngine_Render/` |
| 2026-12-14 | `/obj/fortification/generator` parm `piece` help | `$HIP/../presets/fortification` -> `$HIP/presets` | same move |
| 2026-12-15 | `presets/fort_ring_kingdom.json` concept | `img_refs/Map.jpg` -> `TDGAssets/Refs/Map.jpg` | the city map reference moved into `TDGAssets/Refs/` (text edit of the preset, the hip unchanged) |
| 2026-12-15 | `/obj/fortification/generator` README sticky | "A piece = a file of presets/fortification" -> "A piece = a file of presets/ next to this hip" | the presets moved next to the hip on 2026-12-14 (Houdini GUI, Python Shell, saved; the 12 pieces cook with `qa_*` = 0 and the triangle counts of `fortification_generator.md`) |
| 2026-12-15 | Houdini preference "Save Operator Definitions to Hip File" (`hopmanager.pref` `SaveToHipFile`), the hip re-saved | on -> off, 369 embedded copies of SideFX definitions dropped, 19.5 MB -> 0.9 MB | the owner chose to stop embedding: the hip uses only built-in nodes; the 12 pieces cook with `qa_*` = 0 and the documented triangle counts after the reload |
