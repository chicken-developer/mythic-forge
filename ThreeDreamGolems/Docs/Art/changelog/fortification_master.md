| date | what | old -> new | why |
| --- | --- | --- | --- |
| 2026-12-14 | session module `fort_dir()` | `$HIP/../presets/fortification` -> `$HIP/presets` | the hip and its presets moved into `TDGAssets/Houdini/fortification/` (one-off hython run with the owner's OK, not opened in the GUI) |
| 2026-12-14 | session module `fort_save()`, docstring | `"generator": "hip/fortification_master.hip"` -> `"fortification_master.hip"` | same move |
| 2026-12-14 | `/out/export_fortification_game` Output File | `$HIP/../../../TDGAssets/SourceAssets/Fortification/...` -> `$HIP/../../UnrealEngine_Render/SourceAssets/Fortification/...` | the Unreal project moved into `TDGAssets/UnrealEngine_Render/` |
| 2026-12-14 | `/obj/fortification/generator` parm `piece` help | `$HIP/../presets/fortification` -> `$HIP/presets` | same move |
