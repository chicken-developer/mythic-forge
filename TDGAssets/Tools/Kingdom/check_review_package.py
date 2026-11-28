"""Run inside the review project (commandlet) to prove it opens without TDKProps code or plugins:
  UnrealEditor-Cmd.exe <KingdomReview.uproject> -run=pythonscript -script=<this file> -unattended -nullrhi
Loads every asset of the package and the map, lists script modules the assets need.
Output: <review project>/../KingdomReview_check.json"""
import json
import traceback
from pathlib import Path

import unreal as u

proj = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
rep = {"project": str(proj), "engine": u.SystemLibrary.get_engine_version(), "status": "running"}
try:
    ar = u.AssetRegistryHelpers.get_asset_registry()
    ar.search_all_assets(True)
    eal = u.EditorAssetLibrary
    assets = [a.split(".")[0] for a in eal.list_assets("/Game", recursive=True, include_folder=False)]
    failed, classes, scripts = [], {}, set()
    opts = u.AssetRegistryDependencyOptions(include_soft_package_references=True, include_hard_package_references=True,
                                            include_searchable_names=False, include_soft_management_references=False,
                                            include_hard_management_references=False)
    missing_refs = set()
    for a in assets:
        obj = u.load_asset(a)
        if obj is None:
            failed.append(a)
            continue
        c = obj.get_class().get_name()
        classes[c] = classes.get(c, 0) + 1
        for d in (ar.get_dependencies(a, opts) or []):
            d = str(d)
            if d.startswith("/Script/"):
                scripts.add(d)
            elif d.startswith("/Game/") and not eal.does_asset_exist(d):
                missing_refs.add(d)
    world = u.load_asset("/Game/Kingdom/Maps/L_Kingdom_Main")
    rep.update({"assets": len(assets), "failed_to_load": failed, "classes": classes, "script_modules": sorted(scripts),
                "missing_game_references": sorted(missing_refs), "map_loaded": world is not None,
                "has_tdkprops_module": any("TDKProps" in s for s in scripts)})
    rep["status"] = "pass" if (world is not None and not failed and not missing_refs) else "fail"
except Exception:
    rep["status"] = "fail"
    rep["error"] = traceback.format_exc()
(proj.parent / "KingdomReview_check.json").write_text(json.dumps(rep, indent=1), encoding="utf-8")
