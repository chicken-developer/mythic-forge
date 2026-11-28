#!/bin/bash
# full bakery round: build -> bake -> export -> render (sequential, 70 % of the threads)
cd /e/Repos/mythic-forge
export HB_CPU_SHARE=0.7
B=/e/Blender/blender.exe
R=AIAssistent/tools/blender/bakery/run.py
for stage in "build" "bake" "export" "render"; do
  echo "=== $stage $(date +%T)"
  "$B" -b --factory-startup --python "$R" -- $stage 2>&1 | grep -E "^\[bak|Error|Traceback|^  File|rror:" | cut -c1-400
done
echo "=== done $(date +%T)"
