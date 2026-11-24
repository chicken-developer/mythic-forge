#!/usr/bin/env bash
# Full round after a generator change: HDA, 17 hips, QA, captures, sheets, gate (~40 min).
# Usage: bash AIAssistent/diagnostics/full_round.sh   (from any directory; run it in the background).
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
AI="$(dirname "$HERE")"
cd "$(dirname "$AI")/Assets" || exit 1
ROOT="$(pwd -W 2>/dev/null || pwd)"
export HB_MEM_GB=16 HB_CPU_SHARE=0.7 HOUDINI_MAXTHREADS=88
mkdir -p temp/hbuild
"/e/SideFX/Houdini 22.0.368/bin/hython.exe" "$AI/tools/hb.py" generator --hda hda/bldg_building_generator.hda --presets-dir presets > temp/hbuild/generator.log 2>&1
echo "gen exit=$?"
for st in build qa capture sheets; do bash "$HERE/gr_pipeline.sh" $st; echo "step $st done"; done
cut -c1-200 temp/hbuild/gr_build.log
"/e/SideFX/Houdini 22.0.368/python313/python.exe" -X utf8 "$AI/tools/qa_gate.py" "$ROOT" | cut -c1-260
tail -3 temp/hbuild/gr_capture.log | cut -c1-200
