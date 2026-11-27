#!/usr/bin/env bash
# Runs every offline test and writes the reports. usage: tests/run_all.sh [buildDir]
set -euo pipefail
B="${1:-build-linux}"
cd "$(dirname "$0")/.."
mkdir -p tests/results
A="$PWD/$B/XoxicoaPrismAudit_artefacts/Release/XoxicoaPrismAudit"
cd tests/results
"$A" knobs knob_audit.txt > /dev/null && k=ok || k=FAIL
"$A" safety safety.txt > /dev/null && s=ok || s=FAIL
"$A" generate generate.txt > /dev/null && g=ok || g=FAIL
"$A" stftdbg > pitch_check.txt && p=ok || p=FAIL
{
  echo "Xoxicoa Prism test summary ($(date '+%Y-%m-%d %H:%M %Z'))"
  echo "knob test:     $k  ($(tail -1 knob_audit.txt))"
  echo "safety:        $s  ($(tail -1 safety.txt))"
  echo "generate:      $g  ($(tail -1 generate.txt))"
  echo "pitch check:   $p"
  cat pitch_check.txt
} | tee summary.txt
[ "$k$s$g$p" = "okokokok" ]
