#!/usr/bin/env bash
# Copyleft 2007 C.H Park <execunix@gmail.com>
# Windows, from extk-1.2: bash appcore/tests/win32.sh out/dbg/appcore_win32_x64_a.exe
set -euo pipefail

binary=$(realpath -- "$1")
[[ -x "$binary" ]]
tmp=$(mktemp -d)
pid=
cleanup() {
    local status=$?
    if [[ -n "$pid" ]]; then
        kill "$pid" 2>/dev/null || true
        wait "$pid" 2>/dev/null || true
    fi
    if ((status)); then cat "$tmp"/*.log >&2 2>/dev/null || true; fi
    rm -f -- "$tmp/server.log" "$tmp/client.log"
    rmdir -- "$tmp"
}
trap cleanup EXIT

# A new named pipe instance must accept the next client after the first closes.
# The second client fills the input ring exactly, once for every frame.
for kind in tcp udp fifo; do
    args=(--test "$kind" --workers 1 --deadline 15000)
    bind=(--port 0)
    if [[ "$kind" == fifo ]]; then bind=(--path "appcore-test-$$"); fi
    "$binary" --server "${args[@]}" "${bind[@]}" --count 513 >"$tmp/server.log" 2>&1 &
    pid=$!
    for ((i = 0; i < 300; ++i)); do
        if grep -q "^READY $kind " "$tmp/server.log"; then break; fi
        kill -0 "$pid" 2>/dev/null || break
        sleep 0.02
    done
    name=$(awk '/^READY / {sub(/\r$/, "", $3); print $3; exit}' "$tmp/server.log")
    [[ -n "$name" ]]
    peer=(--port "$name")
    if [[ "$kind" == fifo ]]; then peer=(--path "$name"); fi
    for n in 1 512; do
        "$binary" --client "${args[@]}" "${peer[@]}" --size 4096 --count "$n" >"$tmp/client.log" 2>&1
        grep -q "^PASS $kind tx=$n rx=$n .* samples=$n " "$tmp/client.log"
    done
    wait "$pid"
    pid=
    grep -q "^PASS $kind tx=513 rx=513 " "$tmp/server.log"
    echo "PASS $kind server and two successive Windows clients"
done
