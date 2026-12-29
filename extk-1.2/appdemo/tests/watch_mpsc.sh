#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Linux x86-64. Build the current tree and optionally a pre-change tree.
# PREV_SRC points to the extk-1.2 directory of the sender-mutex version.
# CORE and PREV_CORE may name matching prebuilt static archives.
set -euo pipefail
kit=$(cd -- "$(dirname -- "$0")" && pwd)
src=$(cd -- "$kit/../.." && pwd)
out=$(mktemp -d)
echo "Results: $out"
if (( $# != 0 && $# != 9 )); then
    echo "Pass the receiver and eight sender CPU numbers, or none." >&2
    exit 2
fi
rounds=${ROUNDS:-12}
[[ $rounds =~ ^[1-9][0-9]*$ ]] || exit 2
for cpu in "$@"; do [[ $cpu =~ ^[0-9]+$ ]] || exit 2; done
echo 'variant,round,method,load,senders,window,items,wall_ns_per_item,items_per_sec,send_cpu_ns_per_item,recv_cpu_ns_per_item,p50_us,p99_us,retries' > "$out/times.csv"
echo 'variant,method,load,senders,window,items,producer_mutex_calls,producer_writes,alloc_calls,free_calls' > "$out/alloc.csv"
{
    echo "cpus=$*"
    echo "rounds=$rounds"
    uname -srmo
    g++ -dumpfullversion
    (cd "$kit" && sha256sum watch_mpsc.cpp watch_mpsc.sh watch_alloc.h watch_binding.h)
} > "$out/conditions.txt"
variants=(candidate)
if [[ -n ${PREV_SRC:-} ]]; then variants+=(mutex); fi
ulimit -c 0
for variant in "${variants[@]}"; do
    tree=$src
    core=${CORE:-}
    if [[ $variant == mutex ]]; then
        tree=$PREV_SRC
        core=${PREV_CORE:-}
    fi
    # Benchmark archived trees with their original layout and renderer.
    includes=(-I"$tree/libex2")
    headers="$tree/libex2"
    if [[ -d $tree/libex2/excu ]]; then
        headers="$tree/libex2/excu"
        includes=(-I"$headers" -I"$tree/libex2/exgl" -I"$tree/libex2/extk")
        read -ra libs <<< "$(pkg-config --libs libpng libjpeg)"
    else
        read -ra libs <<< "$(pkg-config --libs gtk+-3.0 cairo freetype2 pixman-1 libpng libjpeg fontconfig)"
    fi
    if [[ -z $core ]]; then
        make -s -C "$tree/libex2/target-ar" -j"${JOBS:-4}" CONF_X11=n RELEASE_BUILD=y OUTDIR="$out/$variant" all
        core="$out/$variant/libex2_fb0_x64.a"
    fi
    test -f "$core"
    {
        echo "[$variant]"
        (cd "$headers" && sha256sum exwatch.h exwatch.cpp)
        sha256sum "$core" | sed 's/  .*/  libex2_fb0_x64.a/'
    } >> "$out/conditions.txt"
    for kind in time count; do
        extra=()
        if [[ $kind == count ]]; then
            extra=(-DCOUNT_ALLOC -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free
                   -Wl,--wrap=write,--wrap=eventfd_write,--wrap=pthread_mutex_lock)
        fi
        if [[ $variant == mutex ]]; then extra+=(-DPREVIOUS); fi
        g++ -std=c++17 -Wall -Wextra -Werror -Wno-deprecated-copy -O2 "${extra[@]}" "${includes[@]}" \
            "$kit/watch_mpsc.cpp" "$core" "${libs[@]}" -lpthread -lm -lz -o "$out/$variant-$kind"
    done
    timeout 60s "$out/$variant-count" 0 "$@" | sed "s/^/$variant,/" >> "$out/alloc.csv"
done
for ((r=0; r<rounds; ++r)); do
    order=("${variants[@]}")
    if (( r % 2 && ${#order[@]} == 2 )); then order=(mutex candidate); fi
    for v in "${order[@]}"; do
        timeout 60s "$out/$v-time" "$r" "$@" | sed "s/^/$v,$((r+1)),/" >> "$out/times.csv"
    done
done
python3 - "$out" "$rounds" <<'PY'
import csv, sys
from collections import defaultdict
from pathlib import Path
from statistics import median

root, count = Path(sys.argv[1]), int(sys.argv[2])
cases = defaultdict(dict)
with (root / 'alloc.csv').open() as f:
    audit = list(csv.DictReader(f))
    assert all(r['alloc_calls'] == r['free_calls'] == '0' for r in audit)
with (root / 'times.csv').open() as f:
    for r in csv.DictReader(f):
        tag = (r['load'], int(r['senders']), r['variant'] + '_' + r['method'])
        r['cpu_ns_per_item'] = float(r['send_cpu_ns_per_item']) + float(r['recv_cpu_ns_per_item'])
        assert int(r['round']) not in cases[tag]
        cases[tag][int(r['round'])] = r
assert len(cases) == len(audit) == 16 * len(set(r['variant'] for r in audit))
assert all(len(rows) == count for rows in cases.values())
metrics = ['wall_ns_per_item','items_per_sec','send_cpu_ns_per_item','recv_cpu_ns_per_item',
           'cpu_ns_per_item','p50_us','p99_us','retries']
with (root / 'summary.csv').open('w', newline='') as f, (root / 'paired.csv').open('w', newline='') as g:
    a, b = csv.writer(f), csv.writer(g)
    a.writerow(['load','senders','path','items',*metrics])
    b.writerow(['load','senders','reference','target','metric','paired_gain_pct','wins','rounds'])
    for (load, n, method), runs in sorted(cases.items()):
        a.writerow([load,n,method,runs[1]['items'],
                    *[round(median(float(r[m]) for r in runs.values()), 3) for m in metrics]])
        if method != 'candidate_post':
            continue
        for ref in ('mutex_post', 'candidate_eventfd', 'mutex_eventfd'):
            if (load,n,ref) not in cases:
                continue
            old = cases[load,n,ref]
            for m in ('wall_ns_per_item','items_per_sec','cpu_ns_per_item','p50_us','p99_us'):
                sign = 1 if m == 'items_per_sec' else -1
                change = [100 * sign * (float(runs[i][m]) / float(old[i][m]) - 1) for i in runs]
                b.writerow([load,n,ref,method,m,round(median(change),2),sum(x>0 for x in change),count])
print('Verified', len(cases)*count, 'timing rows and', len(audit), 'allocation rows.')
PY
echo "Finished: $out"
