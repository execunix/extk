#!/bin/sh
# SPDX-License-Identifier: MIT
# Run from extk-1.2/:  sh docs/devnote/gate/run.sh [OUTDIR]
# Builds the probe and libec2 with -O2; OUTDIR defaults to /tmp.
set -e
here=$(cd -- "$(dirname -- "$0")" && pwd)
src="$here/../../.."
OUT=${1:-/tmp}
mkdir -p "$OUT"
OUT=$(cd -- "$OUT" && pwd)
make -s -C "$src/libex2" -f core.mk RELEASE_BUILD=y OUTDIR="$OUT/gate-core" all
g++ -std=c++17 -O2 -DEX_CORE_ONLY -I"$src/libex2/excu" \
    "$here/probe.cpp" "$OUT"/gate-core/libec2_linux_*.a -pthread -o "$OUT/gate_probe"
"$OUT/gate_probe"
