#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Linux x86-64, from extk-1.2/ run bash docs/devnote/callback/run.sh [CPU].
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
cd -- "$here/../../.."
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT

make -s -C libex2/target-ar CONF_X11=n RELEASE_BUILD=y OUTDIR="$work/out" -j4 all
for src in lifetime probe; do
    g++ -std=c++17 -O2 -Wall -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -DCONF_CAIRO=1 $(pkg-config --cflags cairo freetype2) \
        "$here/$src.cpp" appcommon/appgl.cpp "$work/out/libex2_fb0_x64.a" \
        $(pkg-config --libs gtk+-3.0 cairo freetype2 pixman-1 libpng libjpeg fontconfig) \
        -lpthread -lm -lz -o "$work/$src"
done
"$work/lifetime"

runner=()
if [[ $# -gt 0 ]]; then
    runner=(taskset -c "$1")
fi
for batch in {1..5}; do
    echo "batch $batch"
    "${runner[@]}" "$work/probe"
done | tee "$work/results.txt"

python3 - "$work/results.txt" <<'PY'
import statistics
import sys

groups = {}
with open(sys.argv[1]) as log:
    for line in log:
        if line.startswith('n='):
            n, managed, _, _, _, value, *_ = line.split()
            groups.setdefault((n, managed), []).append(float(value))

for (n, managed), values in groups.items():
    print(n, managed, 'median of medians', f'{statistics.median(values):.2f}', 'ns/dispatch')
PY
