@echo off
rem Kingdom blockout: 1) export the medieval buildings (master hip, one preset each) with hython, 2) build the level in TDKProps.
rem Optional overrides:  set HYTHON=...\hython.exe   set UE_EDITOR=...\UnrealEditor.exe
setlocal
set "HERE=%~dp0"
for %%I in ("%HERE%..\..") do set "RENDER=%%~fI"
for %%I in ("%RENDER%\..\Assets\Houdini") do set "ASSETS=%%~fI"
if "%HYTHON%"=="" set "HYTHON=E:\SideFX\Houdini 22.0.368\bin\hython.exe"
if "%UE_EDITOR%"=="" for %%D in ("C:\Program Files\Epic Games\UE_5.8" "D:\Program Files\Epic Games\UE_5.8" "E:\Program Files\Epic Games\UE_5.8" "D:\Epic Games\UE_5.8" "E:\Epic Games\UE_5.8" "C:\UE_5.8" "D:\UE_5.8" "E:\UE_5.8") do if exist "%%~D\Engine\Binaries\Win64\UnrealEditor.exe" set "UE_EDITOR=%%~D\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%HYTHON%" (echo hython not found: "%HYTHON%"  - set HYTHON and run again & exit /b 1)
if "%UE_EDITOR%"=="" (echo UnrealEditor.exe 5.8 not found - set UE_EDITOR and run again & exit /b 1)
echo [1/2] exporting buildings from "%ASSETS%\hip\building_master.hip" (presets med_*)
for %%F in ("%ASSETS%\presets\med_*.json") do "%HYTHON%" "%HERE%export_hip_buildings.py" "%ASSETS%" --assets %%~nF
echo [2/2] building /Game/Kingdom/Maps/L_Kingdom_Main
"%UE_EDITOR%" "%RENDER%\TDKProps.uproject" -ExecutePythonScript="%HERE%build_kingdom_map.py"
echo done - see "%RENDER%\RenderTests\Kingdom\report.json"
endlocal
