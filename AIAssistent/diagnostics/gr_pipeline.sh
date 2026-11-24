#!/usr/bin/env bash
# Game-ready rebuild of all presets, one process per preset, under the memory cap and 70 % of the threads.
# Usage: bash AIAssistent/diagnostics/gr_pipeline.sh build|qa|capture|sheets   (from any directory).
# Works in <repo>/Assets (the 3D workspace). Logs: Assets/temp/hbuild/gr_<step>.log
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
AI="$(dirname "$HERE")"
cd "$(dirname "$AI")/Assets" || exit 1
ROOT="$(pwd -W 2>/dev/null || pwd)"           # Windows form for hython
TOOLS="$AI/tools"
export HB_MEM_GB=16 HB_CPU_SHARE=0.7 HOUDINI_MAXTHREADS=88
PY="/e/SideFX/Houdini 22.0.368/python313/python.exe"
H="/e/SideFX/Houdini 22.0.368/bin/hython.exe"
STEP="$1"
mkdir -p temp/hbuild
LOG="temp/hbuild/gr_${STEP}.log"
: > "$LOG"
NAMES=""
for f in presets/med_*.json presets/goth_*.json; do NAMES="$NAMES $(basename "$f" .json)"; done
case "$STEP" in
  build)
    for a in $NAMES; do
      "$H" "$TOOLS/hb.py" asset --hda hda/bldg_building_generator.hda --preset presets/$a.json --hip hip/$a.hip \
           --renders temp/hbuild/$a --no-render > temp/hbuild/asset_$a.log 2>&1
      echo "$a exit=$? $(tail -1 temp/hbuild/asset_$a.log | "$PY" -c "import sys,json
try:
    d=json.loads(sys.stdin.read()); s=d['mesh_qa']['stats']
    print('cook_ok', d['cook_ok'], 'errors', [e[:80] for e in d['errors'][:2]], 'runaway', s.get('qa_runaway'), 'tris', s.get('tris_unpacked'), 'tiles', s.get('packed_instances'))
except Exception as e:
    print('NO JSON', e)")" >> "$LOG"
    done ;;
  qa)
    for a in $NAMES; do
      "$H" "$TOOLS/qa_report.py" "$ROOT" $a 2>&1 | grep -E "^(med_|goth_)|Traceback|Error" | cut -c1-460 >> "$LOG"
    done ;;
  capture)
    for a in $NAMES; do
      "$PY" -X utf8 "$HERE/run_capture.py" --gameready $a 2>&1 | grep -E "'ok'" | cut -c1-260 | sed "s/^/$a /" >> "$LOG"
    done ;;
  sheets)
    "$H" "$TOOLS/gameready_sheet.py" "$ROOT" >> "$LOG" 2>&1 ;;
esac
echo "STEP_DONE $STEP" >> "$LOG"
