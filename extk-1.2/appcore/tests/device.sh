#!/usr/bin/env bash
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MIT
# Linux, from extk-1.2: bash appcore/tests/device.sh out/dbg/appcore_linux_x64_a.bin
set -euo pipefail

binary=$(realpath -- "${1:?supply the appcore executable}")
[[ -x "$binary" ]]
tmp=$(mktemp -d /tmp/appcore-device.XXXXXXXX)
fifo=$tmp/fifo
server=
bridge=

cleanup() {
    local status=$? pid
    for pid in "$server" "$bridge"; do
        [[ -n "$pid" ]] || continue
        kill "$pid" 2>/dev/null || true
        wait "$pid" 2>/dev/null || true
    done
    if ((status)); then cat "$tmp"/*.log >&2 2>/dev/null || true; fi
    rm -f -- "$tmp"/*.log "$fifo.req" "$fifo.rsp" "$tmp/a" "$tmp/b"
    rmdir -- "$tmp"
}
trap cleanup EXIT

expect() {
    local wanted=$1 status=0
    shift
    timeout -k 2s 8s "$binary" "$@" </dev/null >"$tmp/client.log" 2>&1 || status=$?
    [[ $status == "$wanted" ]]
}

rejectServer() {
    expect 1 --server --test fifo --path "$fifo" --count 1 --deadline 1000
    grep -q '^FAIL fifo .*reserve FIFO' "$tmp/client.log"
}

pair() {
    local kind=$1 path=$2 peer=$3 i n
    timeout -k 2s 12s "$binary" --server --test "$kind" --path "$path" --count 17 \
        </dev/null >"$tmp/server.log" 2>&1 &
    server=$!
    for ((i = 0; i < 300; ++i)); do
        if grep -q "^READY $kind " "$tmp/server.log"; then break; fi
        kill -0 "$server" 2>/dev/null || break
        sleep 0.01
    done
    grep -Fxq "READY $kind $path" "$tmp/server.log"
    if [[ $kind == fifo ]]; then
        rejectServer
        [[ -p "$fifo.req" && -p "$fifo.rsp" ]]
    fi
    # Use fresh processes and fill the input ring exactly on every request.
    for n in 1 16; do
        expect 0 --client --test "$kind" --path "$peer" --count "$n" --size 4096
        grep -q "^PASS $kind tx=$n rx=$n .* samples=$n " "$tmp/client.log"
    done
    wait "$server"
    server=
    grep -q "^PASS $kind tx=17 rx=17 .* reconnects=1 " "$tmp/server.log"
    echo "PASS $kind server and two successive clients"
}

for kind in fifo serial; do
    expect 0 --selftest "$kind" --workers 1 --size 4096 --count 32
    grep -q "^PASS $kind tx=32 rx=32 " "$tmp/client.log"
    echo "PASS $kind self-test"
done

pair fifo "$fifo" "$fifo"
[[ ! -e "$fifo.req" && ! -e "$fifo.rsp" ]]
printf 'keep' >"$fifo.req"
rejectServer
[[ -f "$fifo.req" && $(<"$fifo.req") == keep && ! -e "$fifo.rsp" ]]

if ! command -v socat >/dev/null; then
    echo "SKIP serial server/client PTY pair (socat unavailable)"
    exit 0
fi
socat "pty,raw,echo=0,link=$tmp/a" "pty,raw,echo=0,link=$tmp/b" 2>"$tmp/socat.log" &
bridge=$!
for ((i = 0; i < 300; ++i)); do
    if [[ -c "$tmp/a" && -c "$tmp/b" ]]; then break; fi
    kill -0 "$bridge" 2>/dev/null || break
    sleep 0.01
done
[[ -c "$tmp/a" && -c "$tmp/b" ]]
pair serial "$tmp/a" "$tmp/b"
