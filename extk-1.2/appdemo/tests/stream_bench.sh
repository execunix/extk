#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Linux x86-64 from extk-1.2: bash appdemo/tests/stream_bench.sh 8f6c6bb [cpu]
# HEADLESS=y compares the old EXGL library to the new headless build.
# OWNER_BUFFERS=y supplies tuned storage from the test fixture on the new side.
# Optional OLD_CORE and NEW_CORE must match the selected configurations.
set -euo pipefail
kit=$(cd -- "$(dirname -- "$0")" && pwd)
src=$(cd -- "$kit/../.." && pwd)
base=$(git -C "$src/.." rev-parse --verify --end-of-options "${1:?Supply a baseline revision}^{commit}")
rounds=${ROUNDS:-7}
cpu=${2:-}
headless=${HEADLESS:-n}
owned=${OWNER_BUFFERS:-n}
[[ $owned == y || $owned == n ]] || exit 2
[[ $headless == y || $headless == n ]] || exit 2
[[ $rounds =~ ^[1-9][0-9]*$ && ( -z $cpu || $cpu =~ ^[0-9]+$ ) ]] || exit 2
pin=()
if [[ -n $cpu ]]; then pin=(taskset -c "$cpu"); fi
work=$(mktemp -d)
echo "Build and result directory: $work"
git -C "$src/.." archive "$base" extk-1.2/libex2 extk-1.2/mkcore | tar -x -C "$work"
mkdir "$work/current"
cp -R "$src/libex2" "$src/mkcore" "$work/current/"
{
    echo "baseline=$base"
    echo "candidate=$(git -C "$src/.." rev-parse HEAD) (working tree)"
    echo "cpu=${cpu:-unbound} rounds=$rounds clock=CLOCK_THREAD_CPUTIME_ID frame=96 burst=64"
    echo "tuned input=4096 output=8192 record_limit_new=64 warmup=512 owner_buffers=$owned"
    echo "udp_default/udp_tuned measure socket lifecycle, warmup=32. udp_untuned measures traffic with defaults."
    echo "release -O2 C++17 -fno-rtti -fno-exceptions baseline=fb0_EXGL headless_candidate=$headless"
    uname -srmo
    g++ -dumpfullversion
    (cd "$work/current/libex2/excu" && sha256sum ex{stream,socket,watch}.{cpp,h})
    (cd "$kit" && sha256sum stream_bench.cpp watch_alloc.h watch_binding.h)
} >"$work/conditions.txt"
echo 'variant,test,phase,operations,allocations,releases,requested_bytes' >"$work/alloc.csv"
echo 'variant,round,test,operations,cpu_ns_per_op' >"$work/times.csv"
for v in old new; do
    flags=(-O2 -Wall -Wextra -Werror -std=c++17 -fno-rtti -fno-exceptions)
    if [[ $v == old ]]; then
        tree="$work/extk-1.2"
        archive=${OLD_CORE:-}
        flags+=(-DBASELINE)
    else
        tree="$work/current"
        archive=${NEW_CORE:-}
        if [[ $owned == y ]]; then flags+=(-DOWNER_BUFFERS); fi
    fi
    if [[ $v == new && $headless == y ]]; then
        flags+=(-DEX_CORE_ONLY)
        if [[ -z $archive ]]; then
            make -s -C "$tree/libex2" -f core.mk -j"${JOBS:-4}" RELEASE_BUILD=y \
                CONF_RTTI=n CONF_EXCEPTIONS=n CPPFLAGS='-D_DEBUG -DDPRINT' OUTDIR="$work/$v" all
            archive="$work/$v/libec2_linux_x64.a"
        fi
    else
        flags+=(-DEX_IMAGE_PACK -DEX_NO_PNG -DEX_NO_JPEG)
        if [[ -z $archive ]]; then
            make -s -C "$tree/libex2/target-ar" -j"${JOBS:-4}" CONF_X11=n RELEASE_BUILD=y \
                CONF_RTTI=n CONF_EXCEPTIONS=n CONF_IMM_PNG=n CONF_IMM_JPEG=n OUTDIR="$work/$v" all
            archive="$work/$v/libex2_fb0_x64.a"
            # Older EXGL baselines, including 8f6c6bb, used a separate archive.
            if [[ $v == old && -f $work/$v/libex2_fb0_x64_exgl.a ]]; then
                archive="$work/$v/libex2_fb0_x64_exgl.a"
            fi
        fi
    fi
    sha256sum "$archive" >>"$work/conditions.txt"
    for mode in time count; do
        if [[ $mode == count ]]; then
            flags+=(-DCOUNT_ALLOC -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free)
        fi
        g++ "${flags[@]}" -I"$tree/libex2" -I"$tree/libex2/"{excu,exgl,extk} "$kit/stream_bench.cpp" "$archive" -pthread -o "$work/$v-$mode"
    done
    timeout 15s "${pin[@]}" "$work/$v-count" | sed "s/^/$v,/" >>"$work/alloc.csv"
done
for ((r=1; r<=rounds; ++r)); do
    order=(old new)
    if (( r % 2 == 0 )); then order=(new old); fi
    for v in "${order[@]}"; do
        timeout 15s "${pin[@]}" "$work/$v-time" | sed "s/^/$v,$r,/" >>"$work/times.csv"
    done
done
cat "$work/conditions.txt" "$work/alloc.csv"
python3 - "$work" "$rounds" <<'PY' | tee "$work/summary.csv"
from collections import defaultdict
import csv
from statistics import median
import sys
root, rounds = sys.argv[1], int(sys.argv[2])
samples = defaultdict(lambda: defaultdict(dict))
with open(root + '/times.csv') as fp:
    for row in csv.DictReader(fp):
        table = samples[row['test'], row['operations']][row['variant']]
        r = int(row['round'])
        assert r not in table
        table[r] = float(row['cpu_ns_per_op'])
assert len(samples) == 11
writer = csv.writer(sys.stdout, lineterminator='\n')
writer.writerow(['test', 'operations', 'old_cpu_ns', 'new_cpu_ns', 'paired_time_saved_pct', 'wins'])
for (test, n), values in samples.items():
    old, new = values['old'], values['new']
    assert len(old) == rounds and old.keys() == new.keys()
    saved = [100 * (1 - new[r] / old[r]) for r in old]
    writer.writerow([test, n, round(median(old.values()), 3), round(median(new.values()), 3),
                     round(median(saved), 2), sum(x > 0 for x in saved)])
PY
echo "Done: $work"
