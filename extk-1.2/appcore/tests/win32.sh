#!/usr/bin/env bash
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MIT
# Windows, from extk-1.2: bash appcore/tests/win32.sh out/dbg/appcore_win32_x64_a.exe
# For MSVC, pass build-vs2026/appcore/x64/Release/appcore.exe instead.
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
    rm -f -- "$tmp/server.log" "$tmp/client.log" "$tmp/commands.txt" "$tmp/console.log"
    rmdir -- "$tmp"
}
trap cleanup EXIT

# Count dispatch only after every worker has reported readiness. Static
# MinGW observes CRT startup allocations that DLL builds can miss.
for kind in post batch; do
    "$binary" --selftest "$kind" --workers 8 --count 1024 --window 64 >"$tmp/client.log" 2>&1
    grep -Eq "^PASS $kind tx=1024 rx=1024 .* alloc=(0 free=0|unmeasured) " "$tmp/client.log"
done
echo "PASS Windows worker startup and message delivery"

# An unlimited server must accept console commands before returning to idle.
printf '%s\r\n' '--server --test tcp --port 0 --deadline 3000' status stop \
    'timer start 1 5' stats 'tcp listen 0' 'set 10000 65536 64' 'set 0 65536 64' \
    'set 10000 65537 64' 'set 10 256 65' stats 'set 50 800' 'set 50 0' status halt >"$tmp/commands.txt"
for source in file pipe; do
    if [[ $source == file ]]; then
        "$binary" <"$tmp/commands.txt" >"$tmp/console.log" 2>&1
    else
        cat "$tmp/commands.txt" | "$binary" >"$tmp/console.log" 2>&1
    fi
    grep -q '^RUNNING tcp ' "$tmp/console.log"
    grep -q '^STOP tcp .* timeout=0 errors=0 ' "$tmp/console.log"
    [[ $(grep -c '^PASS timer tx=5 rx=5 ' "$tmp/console.log") == 2 ]]
    grep -q '^SET tcp 10000 65536 64' "$tmp/console.log"
    grep -q '^SET tcp 0 65536 64' "$tmp/console.log"
    grep -q '^RUNNING tcp .* pps=0 size=65536 window=64' "$tmp/console.log"
    grep -q '^SET tcp 50 800' "$tmp/console.log"
    [[ $(grep -c '^ERROR ' "$tmp/console.log") == 3 ]]
    grep -q '^RUNNING tcp .* pps=50 size=800' "$tmp/console.log"
    grep -q '^STOP tcp .* pps=50 size=800' "$tmp/console.log"
    echo "PASS Windows console commands from $source"
done

python3 -B "$(dirname "$0")/tcp_peers.py" "$binary"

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
