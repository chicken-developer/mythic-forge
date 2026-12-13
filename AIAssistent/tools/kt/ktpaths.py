"""Where the files of the kt pipeline (the buildings on the pipeline standard) live in this repository.

    Assets/data/            standards, palettes, kit manifest, presets (paths inside the manifest are relative to Assets/)
    Assets/kit/             kit sources and exports
    Assets/Houdini/otls/    the expanded HDAs (kt::<component>, kt::med_house)
    Assets/Houdini/tests/   QA reports, kit gallery, Houdini viewport captures
    Assets/Houdini/hip/     med_house_samples.hip, a working scene written by the QA (not a source)
    AIAssistent/tools/kt/   these tools and env.json (where the programs are)
    TDGAssets/Tools/KT/     the Unreal side (Houdini Engine cook and bake into TDKProps)

Every tool imports this module; nothing else spells a folder of the pipeline.
"""
import json
import os

TOOLS = os.path.dirname(os.path.abspath(__file__)).replace(os.sep, "/")
REPO = os.path.normpath(os.path.join(TOOLS, "..", "..", "..")).replace(os.sep, "/")
ASSETS = REPO + "/Assets"
DATA = ASSETS + "/data"
KIT = ASSETS + "/kit"
HOUDINI = ASSETS + "/Houdini"
OTLS = HOUDINI + "/otls"
TESTS = HOUDINI + "/tests"
HIP = HOUDINI + "/hip"
TDG = REPO + "/TDGAssets"
REPO_TOOLS = REPO + "/AIAssistent/tools"
with open(TOOLS + "/env.json", encoding="utf-8") as _f:
    ENV = json.load(_f)
