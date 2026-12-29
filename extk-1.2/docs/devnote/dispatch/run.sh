#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Linux x86-64, run from extk-1.2/ with bash docs/devnote/dispatch/run.sh CPU OUTPUT
set -euo pipefail
src=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
cpu=${1:?CPU number required}
dest=${2:?new output directory required}
test -f libex2/excu/excallback.cpp
mkdir "$dest"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
bash "$src/build.sh" "$work" >"$dest/build.log" 2>&1 || { cat "$dest/build.log"; exit 1; }
cp "$work"/{sizes.txt,*.asm} "$dest/"
taskset -c "$cpu" "$work/bench" >"$dest/raw.csv" 2>"$dest/layout.txt"
taskset -c "$cpu" "$work/buckets" >"$dest/buckets.csv"
python3 "$src/summary.py" "$dest/raw.csv"
