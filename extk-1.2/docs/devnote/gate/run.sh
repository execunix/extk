#!/bin/sh
# Run from extk-1.2/:  sh docs/devnote/gate/run.sh [OUTDIR]
# Builds the probe and libex2/exlink.cpp with -O2; OUTDIR defaults to /tmp.
set -e
here=$(cd -- "$(dirname -- "$0")" && pwd)
src="$here/../../.."
OUT=${1:-/tmp}
g++ -std=c++17 -O2 -I"$src/libex2" "$here/probe.cpp" "$src/libex2/exlink.cpp" -pthread -o "$OUT/gate_probe"
"$OUT/gate_probe"
