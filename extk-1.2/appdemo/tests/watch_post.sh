#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Linux x86-64. Optional PREV_SRC points to an extk-1.2 tree with the original post().
# CORE and PREV_CORE may specify prebuilt archives matching the corresponding headers.
set -euo pipefail
kit=$(cd -- "$(dirname -- "$0")" && pwd)
src=$(cd -- "$kit/../.." && pwd)
out=$(mktemp -d)
echo "Results: $out"
if (( $# != 0 && $# != 2 )); then echo "Pass sender and receiver CPUs or neither." >&2; exit 2; fi
rounds=${ROUNDS:-12}
[[ $rounds =~ ^[1-9][0-9]*$ ]] || exit 2
(cd "$kit" && sha256sum watch_post.cpp watch_alloc.h watch_binding.h) > "$out/conditions.txt"
echo 'variant,round,scope,method,n,bursts,caller_cpu_ns_per_item,worker_cpu_ns_per_item,burst_p50_ns,burst_p99_ns' > "$out/times.csv"
echo 'variant,scope,method,n,bursts,writes,reads,mutex_locks,alloc_calls,free_calls' > "$out/counts.csv"
variants=(candidate)
if [[ -n ${PREV_SRC:-} ]]; then variants+=(pilot); fi
for variant in "${variants[@]}"; do
    tree=$src
    core=${CORE:-}
    # Both versions use the original ExHookProc copy assignment.
    flags=(-std=c++17 -Wall -Wextra -Werror -Wno-deprecated-copy -O2)
    if [[ $variant == pilot ]]; then
        tree=$PREV_SRC
        core=${PREV_CORE:-}
        flags+=(-DPREVIOUS)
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
    for kind in time count; do
        extra=()
        if [[ $kind == count ]]; then
            extra=(-DCOUNT_ALLOC -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free
                   -Wl,--wrap=write,--wrap=read,--wrap=pthread_mutex_lock)
        fi
        g++ "${flags[@]}" "${extra[@]}" "${includes[@]}" "$kit/watch_post.cpp" "$core" \
            "${libs[@]}" -lpthread -lm -lz -o "$out/$variant-$kind"
    done
    timeout 40s "$out/$variant-count" 0 "$@" | sed "s/^/$variant,/" >> "$out/counts.csv"
done
for ((r=1; r<=rounds; ++r)); do
    order=("${variants[@]}")
    if (( r % 2 == 0 && ${#order[@]} == 2 )); then order=(pilot candidate); fi
    for v in "${order[@]}"; do
        timeout 40s "$out/$v-time" "$r" "$@" | sed "s/^/$v,$r,/" >> "$out/times.csv"
    done
done
echo "Finished: $out"
