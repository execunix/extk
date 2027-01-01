#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Linux x86-64, from extk-1.2: bash appdemo/tests/watch_bench.sh <baseline-revision> [main-cpu worker0-cpu worker1-cpu]
# Optional: ROUNDS=9 JOBS=4. OLD_CORE and NEW_CORE must match their respective headers.
set -euo pipefail
kit=$(cd -- "$(dirname -- "$0")" && pwd)
src=$(cd -- "$kit/../.." && pwd)
ref=${1:?Give a baseline revision}
shift
if (( $# != 0 && $# != 3 )); then
    echo "Supply three CPU numbers or omit all three." >&2
    exit 2
fi
for id in "$@"; do [[ $id =~ ^[0-9]+$ ]] || exit 2; done
rounds=${ROUNDS:-9}
[[ $rounds =~ ^[1-9][0-9]*$ ]] || exit 2
out=$(mktemp -d)
out=$(cd -- "$out" && pwd)
echo "Build and result directory: $out"
base=$(git -C "$src/.." rev-parse --verify --end-of-options "$ref^{commit}")
git -C "$src/.." archive "$base" extk-1.2/libex2 extk-1.2/mkcore | tar -x -C "$out"
if git -C "$src/.." cat-file -e "$base:extk-1.2/appcommon" 2>/dev/null; then
    git -C "$src/.." archive "$base" extk-1.2/appcommon | tar -x -C "$out"
fi
mkdir -p "$out/current"
cp -R "$src/libex2" "$src/mkcore" "$out/current/"
{
    echo "baseline=$base"
    echo "candidate=$(git -C "$src/.." rev-parse HEAD) (working tree)"
    echo "rounds=$rounds"
    echo "cpus=$*"
    uname -srmo
    g++ -dumpfullversion
    (cd "$out/current/libex2/excu" && sha256sum exwatch.{h,cpp} extimer.{h,cpp})
    (cd "$kit" && sha256sum watch_bench.cpp watch_alloc.h watch_binding.h)
} >"$out/conditions.txt"
ulimit -c 0
echo 'variant,test,n,operations,alloc_calls,free_calls,requested_bytes' >"$out/alloc.csv"
echo 'variant,round,test,n,operations,ns_per_op,event_p99_us' >"$out/times.csv"
for v in old new; do
    flags=()
    if [[ $v == old ]]; then
        tree="$out/extk-1.2"
        watch="$tree/libex2/excu/exwatch.h"
        [[ -f $watch ]] || watch="$tree/libex2/exwatch.h"
        # Select the historical I/O API independently of the queue being tested.
        if ! grep -q '^class ExWatchGroup {' "$watch"; then
            flags=(-DBASELINE)
        elif ! grep -q 'bool ioAdd(ExCallback&' "$watch"; then
            flags=(-DPREVIOUS)
        fi
        core=${OLD_CORE:-}
    else
        tree="$out/current"
        core=${NEW_CORE:-}
    fi
    # Benchmark archived trees with their original layout and renderer.
    includes=(-I"$tree/libex2")
    headers="$tree/libex2"
    if [[ -d $tree/libex2/excu ]]; then
        headers="$tree/libex2/excu"
        includes=(-I"$headers" -I"$tree/libex2/exgl" -I"$tree/libex2/extk")
        libs=$(pkg-config --libs libpng libjpeg)
    else
        libs=$(pkg-config --libs gtk+-3.0 cairo freetype2 pixman-1 libpng libjpeg fontconfig)
    fi
    if [[ -z $core ]]; then
        make -s -C "$tree/libex2/target-ar" -j"${JOBS:-4}" CONF_X11=n RELEASE_BUILD=y OUTDIR="$out/$v" all
        core="$out/$v/libex2_fb0_x64.a"
    fi
    test -f "$core"
    compile() {
        local name=$1
        shift
        g++ -std=c++17 -Wall -O2 "${includes[@]}" "${flags[@]}" "$@" \
            "$kit/watch_bench.cpp" "$core" $libs -lpthread -lm -lz -o "$out/$v-$name"
    }
    compile time &
    timing=$!
    compile count -DCOUNT_ALLOC -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free
    wait "$timing"
    if ! timeout -k 5s 45s "$out/$v-count" "$@" 2>"$out/$v-layout.txt" | sed "s/^/$v,/" >>"$out/alloc.csv"; then
        cat "$out/$v-layout.txt" >&2
        exit 1
    fi
done
for ((r=1; r<=rounds; ++r)); do
    order=(old new)
    if (( r % 2 == 0 )); then order=(new old); fi
    for v in "${order[@]}"; do
        timeout -k 5s 45s "$out/$v-time" "$@" | sed "s/^/$v,$r,/" >>"$out/times.csv"
    done
done
cat "$out/conditions.txt" "$out/alloc.csv"
python3 - "$out" "$rounds" <<'PY' | tee "$out/summary.csv"
import csv
from collections import defaultdict
from statistics import median
import sys

out, rounds = sys.argv[1], int(sys.argv[2])
samples = defaultdict(lambda: defaultdict(dict))
with open(out + '/times.csv') as f:
    for row in csv.DictReader(f):
        case = samples[row['test'], row['n']][row['variant']]
        r = int(row['round'])
        assert r not in case
        case[r] = (float(row['ns_per_op']), float(row['event_p99_us']))
table = csv.writer(sys.stdout, lineterminator='\n')
table.writerow(['test', 'n', 'old_ns', 'new_ns', 'paired_time_saved_pct',
                'old_event_p99_us', 'new_event_p99_us', 'wins'])
for (name, n), data in samples.items():
    a, b = data['old'], data['new']
    assert len(b) == rounds and (name == 'post' or a.keys() == b.keys())
    def field(values, index):
        if not values:
            return ''
        m = median(pair[index] for pair in values.values())
        return round(m, 3) if m else ''
    savings = [100 * (1 - b[r][0] / a[r][0]) for r in a]
    table.writerow([name, n, field(a, 0), field(b, 0),
                    round(median(savings), 2) if a else '',
                    field(a, 1), field(b, 1), sum(x > 0 for x in savings) if a else ''])

with open(out + '/transfer.csv', 'w', newline='') as f:
    table = csv.writer(f, lineterminator='\n')
    table.writerow(['from', 'to', 'paired_time_saved_pct', 'wins'])
    for source, target in [('cluster', 'spread'), ('eventfd', 'post')]:
        b = samples[target, '8']['new']
        for variant in ['old', 'new']:
            a = samples[source, '8'][variant]
            assert a.keys() == b.keys()
            savings = [100 * (1 - b[r][0] / a[r][0]) for r in a]
            table.writerow([variant + '_' + source, 'new_' + target,
                            round(median(savings), 2), sum(x > 0 for x in savings)])
PY
echo "Done: $out"
