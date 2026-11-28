"""Make a stand-alone review copy of the Kingdom map for the art team.

Run inside the Unreal editor (TDKProps):  py "<this file>"
Output: <Assets>/_review/KingdomReview/  (+ KingdomReview.zip beside it)
  KingdomReview.uproject   content-only project for UE 5.8: no C++ module, no extra plugin
  Config/                  same renderer settings as TDKProps, the map as startup map, engine default game mode
  Content/                 the map and every /Game asset it depends on (asset registry, hard + soft references),
                           at the same paths, so nothing is re-saved and no reference breaks
  README.txt               how to open and move around
Report: RenderTests/Kingdom/review_package.json
"""
import json
import shutil
import time
import traceback
from pathlib import Path

import unreal as u

HERE = Path(__file__).resolve().parent
P = HERE.parents[1]
OUT = P / "RenderTests/Kingdom"
CFG = json.loads((HERE / "kingdom_config.json").read_text(encoding="utf-8"))
MAP = CFG.get("map", "/Game/Kingdom/Maps/L_Kingdom_Main")
NAME = "KingdomReview"
DEST = P.parent / "Assets" / "_review" / NAME
rep = {"status": "running", "map": MAP, "dest": str(DEST)}

UPROJECT = {"FileVersion": 3, "EngineAssociation": "5.8", "Category": "",
            "Description": "Three Dream Knights - Kingdom map review (content only)"}
ENGINE_INI = """[/Script/EngineSettings.GameMapsSettings]
GameDefaultMap=%(map)s
EditorStartupMap=%(map)s
GlobalDefaultGameMode=/Script/Engine.GameModeBase

[/Script/Engine.RendererSettings]
r.AllowStaticLighting=False
r.Shadow.Virtual.Enable=1
r.GenerateMeshDistanceFields=True
r.DynamicGlobalIlluminationMethod=1
r.ReflectionMethod=1
r.SkinCache.CompileShaders=True
r.RayTracing=True
r.RayTracing.RayTracingProxies.ProjectEnabled=True
r.Substrate=True
r.Substrate.ProjectGBufferFormat=0
r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange=True
r.DefaultFeature.LocalExposure.HighlightContrastScale=0.8
r.DefaultFeature.LocalExposure.ShadowContrastScale=0.8

[/Script/WindowsTargetPlatform.WindowsTargetSettings]
DefaultGraphicsRHI=DefaultGraphicsRHI_DX12
-D3D12TargetedShaderFormats=PCD3D_SM5
+D3D12TargetedShaderFormats=PCD3D_SM6

[/Script/HardwareTargeting.HardwareTargetingSettings]
TargetedHardwareClass=Desktop
AppliedTargetedHardwareClass=Desktop
DefaultGraphicsPerformance=Maximum
AppliedDefaultGraphicsPerformance=Maximum
"""
GAME_INI = """[/Script/EngineSettings.GeneralProjectSettings]
ProjectName=Kingdom Review
Description=Three Dream Knights - Kingdom map review
"""
README = """THREE DREAM KNIGHTS - KINGDOM MAP REVIEW
========================================

Can: Unreal Engine 5.8 (ban tu Epic Games Launcher). Khong can plugin, khong can build code.

Mo map
  1. Giai nen ca thu muc KingdomReview.
  2. Nhap doi KingdomReview.uproject. Lan dau mo se mat vai phut de bien dich shader va mesh.
  3. Map L_Kingdom_Main tu mo (Content/Kingdom/Maps).

Xem map
  - Trong viewport: giu chuot phai + W A S D de bay, lan chuot de doi toc do.
  - Bam Play: camera bay tu do (W A S D + chuot), bat dau trong cong bac.
  - Outliner > Kingdom > Cameras: 6 goc nhin co san (chuot phai > Pilot).
  - Outliner > Kingdom > Labels: nhan so quan (dang an, bat con mat de hien).

Noi dung
  - Dia hinh theo Map.jpg, thanh rong khoang 480 m, ba tang 0 / +2 / +4 m.
  - Nha: 17 mau tu bo sinh nha Houdini, ban HIGH, moi vat lieu mot mau base color (chua co texture).
  - Tuong thanh, thap, cong, dai phun nuoc, hai dang, cau cang: khoi co ban (blockout).
  - Cay, nuoc, texture dat: tu hai goi Stylized Forest / Stylized Village.

Day la ban blockout de review bo cuc va ti le, chua phai ban final.
Goi nay duoc tao luc %(when)s, %(files)d file, %(mb).0f MB.
"""


def main():
    ar = u.AssetRegistryHelpers.get_asset_registry()
    opts = u.AssetRegistryDependencyOptions(include_soft_package_references=True, include_hard_package_references=True,
                                            include_searchable_names=False, include_soft_management_references=False,
                                            include_hard_management_references=False)
    todo, seen, other = [MAP], set(), set()
    while todo:
        p = todo.pop()
        if p in seen:
            continue
        if not p.startswith("/Game/"):
            other.add("/" + p.split("/")[1])
            continue
        seen.add(p)
        for d in (ar.get_dependencies(p, opts) or []):
            todo.append(str(d))
    content = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))
    if DEST.exists():
        shutil.rmtree(DEST)
    (DEST / "Config").mkdir(parents=True)
    files, missing, total = 0, [], 0
    by_root = {}
    for p in sorted(seen):
        rel = p[len("/Game/"):]
        src = None
        for ext in (".umap", ".uasset"):
            if (content / (rel + ext)).exists():
                src = content / (rel + ext)
                break
        if src is None:
            missing.append(p)
            continue
        extra = [src] + [q for q in (content / (rel + "_BuiltData.uasset"),) if q.exists()]
        for s in extra:
            dst = DEST / "Content" / s.relative_to(content)
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(s, dst)
            files += 1
            total += s.stat().st_size
            root = rel.split("/")[0]
            by_root[root] = by_root.get(root, 0) + s.stat().st_size
    (DEST / (NAME + ".uproject")).write_text(json.dumps(UPROJECT, indent=1), encoding="utf-8")
    (DEST / "Config/DefaultEngine.ini").write_text(ENGINE_INI % {"map": MAP}, encoding="utf-8")
    (DEST / "Config/DefaultGame.ini").write_text(GAME_INI, encoding="utf-8")
    (DEST / "README.txt").write_text(README % {"when": time.strftime("%Y-%m-%d %H:%M"), "files": files,
                                                "mb": total / 1e6}, encoding="utf-8")
    rep.update({"packages": len(seen), "files": files, "content_mb": round(total / 1e6, 1), "missing": missing,
                "content_mb_by_folder": {k: round(v / 1e6, 1) for k, v in sorted(by_root.items())},
                "dependencies_outside_game": sorted(other)})
    rep["status"] = "copied"
    (OUT / "review_package.json").write_text(json.dumps(rep, indent=1), encoding="utf-8")
    zip_base = DEST.parent / NAME
    if (DEST.parent / (NAME + ".zip")).exists():
        (DEST.parent / (NAME + ".zip")).unlink()
    shutil.make_archive(str(zip_base), "zip", root_dir=str(DEST.parent), base_dir=NAME)
    z = DEST.parent / (NAME + ".zip")
    rep.update({"zip": str(z), "zip_mb": round(z.stat().st_size / 1e6, 1), "status": "pass"})


try:
    main()
except Exception:
    rep["status"] = "fail"
    rep["error"] = traceback.format_exc()
(OUT / "review_package.json").write_text(json.dumps(rep, indent=1), encoding="utf-8")
print("KINGDOM review package:", rep["status"])
