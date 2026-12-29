#!/usr/bin/env bash
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MIT
# Linux, from extk-1.2: bash appcore/tests/network.sh out/dbg/appcore_linux_x64_a.bin
set -euo pipefail

binary=$(realpath -- "${1:?supply the appcore executable}")
[[ -x "$binary" ]]
tmp=$(mktemp -d /tmp/appcore-check.XXXXXXXX)
server=$tmp/server.log
client=$tmp/client.log
socket=$tmp/local.sock
pid=

cleanup() {
    local status=$?
    if [[ -n "$pid" ]]; then
        kill "$pid" 2>/dev/null || true
        wait "$pid" 2>/dev/null || true
    fi
    if ((status)); then
        cat "$server" "$client" >&2 2>/dev/null || true
    fi
    rm -f -- "$server" "$client" "$socket" "$tmp/control"
    rmdir -- "$tmp"
}
trap cleanup EXIT

serve() {
    local kind=$1
    shift
    local bind=(--port 0)
    if [[ $kind == local ]]; then bind=(--path "$socket"); fi
    : >"$client"
    : >"$server"
    timeout -k 2s 12s "$binary" --server --test "$kind" "${bind[@]}" "$@" \
        </dev/null >"$server" 2>&1 &
    pid=$!
    for ((i = 0; i < 300; ++i)); do
        if grep -q "^READY $kind " "$server"; then
            local endpoint
            endpoint=$(awk '/^READY / {print $3; exit}' "$server")
            if [[ $kind == local ]]; then
                [[ $endpoint == "$socket" && -S "$socket" ]]
                peer=(--test local --path "$socket")
            else
                [[ $endpoint =~ ^[1-9][0-9]*$ ]]
                port=$endpoint
                peer=(--test "$kind" --port "$port")
            fi
            return 0
        fi
        kill -0 "$pid" 2>/dev/null || break
        sleep 0.01
    done
    echo "No READY line from $kind server" >&2
    return 1
}

finish() {
    local status=0
    wait "$pid" || status=$?
    pid=
    [[ $status == "$1" ]]
}

expect() {
    local wanted=$1 status=0
    shift
    timeout -k 2s 8s "$binary" "$@" </dev/null >"$client" 2>&1 || status=$?
    [[ $status == "$wanted" ]]
}

# A controller waits for the flushed acknowledgement before sending a frame.
# Keep stdin open across requests and check that rejected edits do not apply.
waitForLine() {
    for ((i = 0; i < 300; ++i)); do
        if grep -q "$1" "$server"; then return 0; fi
        kill -0 "$pid" 2>/dev/null || break
        sleep 0.01
    done
    echo "Missing console response: $1" >&2
    return 1
}

mkfifo "$tmp/control"
timeout -k 2s 12s "$binary" <"$tmp/control" >"$server" 2>&1 &
pid=$!
exec 3>"$tmp/control"
printf '%s\n' 'tcp listen 0' 'set 1 1' 'set 1000 4096' \
    'set 0 8' 'set 1001 8' 'set 20 0' 'set 20 4097' 'set 20 1x' 'set 20 1 2 4' stats >&3
waitForLine '^RUNNING tcp .* pps=1000 size=4096$'
grep -q '^SET tcp 1 1$' "$server"
grep -q '^SET tcp 1000 4096$' "$server"
[[ $(grep -c '^ERROR ' "$server") == 6 ]]
port=$(awk '/^READY tcp / {print $3; exit}' "$server")
expect 0 --client --port "$port" --count 1 --size 4096
# A third value opts into stress limits. Invalid fields leave all three
# values intact, including the unlimited rate. A two-field set restores
# the normal limits and removes the stress window from statistics.
printf '%s\n' 'set 1 1 1' 'set 10000 65536 64' 'set 0 65536 64' \
    'set 10001 10 1' 'set -1 1 1' 'set 10 65537 1' 'set 10 0 1' \
    'set 1 1 0' 'set 1 1 65' 'set 1 1 1x' status >&3
waitForLine '^RUNNING tcp .* pps=0 size=65536 window=64$'
grep -q '^SET tcp 1 1 1$' "$server"
grep -q '^SET tcp 10000 65536 64$' "$server"
grep -q '^SET tcp 0 65536 64$' "$server"
[[ $(grep -c '^ERROR ' "$server") == 13 ]]
printf 'set 10000 4096 64\n' >&3
waitForLine '^SET tcp 10000 4096 64$'
expect 0 --client --port "$port" --count 128 --size 4096 --window 64
printf 'set 20 64\nstatus\n' >&3
waitForLine '^RUNNING tcp .* pps=20 size=64$'
waitForLine '^SET tcp 20 64$'
# A bad size drops just this peer. The listener must still serve the next one.
expect 1 --client --port "$port" --count 1 --size 4096
expect 0 --client --port "$port" --count 1 --size 64
exec 3>&-
finish 0
grep -q '^STOP tcp .* errors=1 .* pps=20 size=64$' "$server"

python3 -B "$(dirname "$0")/tcp_peers.py" "$binary"

# A parent can disappear without a final halt. Process its last command at EOF.
printf 'tcp listen 0\nset 7 43\nstatus' | timeout -k 2s 5s "$binary" >"$server" 2>&1
grep -q '^RUNNING tcp .* pps=7 size=43$' "$server"
grep -q '^STOP tcp .* pps=7 size=43$' "$server"

for kind in tcp local; do
    expect 0 --selftest "$kind" --window 4 --count 31 --size 4096 --reconnect 1
    grep -q "^PASS $kind tx=62 rx=62 .* reconnects=1 " "$client"
    serve "$kind" --count 102 --workers 1
    expect 0 --client "${peer[@]}" --count 34 --window 17 --reconnect 2 --size 4096
    finish 0
    grep -q "^PASS $kind tx=102 rx=102 .* samples=102 .* reconnects=2 " "$client"
    grep -q "^PASS $kind tx=102 rx=102 " "$server"
    [[ ! -e "$socket" ]]
done

serve udp --count 12 --delay 10
expect 0 --client "${peer[@]}" --count 12 --window 4 --size 257 --workers 1
finish 0
grep -q '^PASS udp tx=12 rx=12 tx_bytes=3372 rx_bytes=3372 ' "$client"
awk '/^PASS / {for (i=1; i<=NF; i++) if ($i ~ /^min_us=/) ok=substr($i,8)+0 >= 10000}
     END {exit !ok}' "$client"

# Two clients share the delayed UDP responder. Its destination array must
# wrap together with the 64 reply tickets and keep the original addresses.
serve udp --count 160 --delay 15
timeout 8s "$binary" --client "${peer[@]}" --count 80 --window 8 --size 33 >>"$client" &
first=$!
timeout 8s "$binary" --client "${peer[@]}" --count 80 --window 8 --size 333 >>"$client"
wait "$first"
finish 0
grep -q '^PASS udp tx=160 rx=160 .* errors=0 .* overflows=0 ' "$server"

# The last datagram has no reply. The per-request timer must expire first.
serve udp --count 3 --skip-every 3
expect 1 --client "${peer[@]}" --count 3 --timeout 400
finish 0
grep -q '^FAIL udp tx=3 rx=2 .* timeout=1 .*reply timeout' "$client"
grep -q '^PASS udp tx=2 rx=3 ' "$server"

serve tcp --count 2 --disconnect 2
expect 1 --client "${peer[@]}" --count 3
finish 0
grep -q '^FAIL tcp tx=2 rx=1 .*peer disconnected' "$client"

# A timed-out client must not stop an unbounded server or leave a stale reply.
serve tcp --delay 250
expect 1 --client "${peer[@]}" --count 1 --timeout 40
grep -q '^FAIL tcp tx=1 rx=0 .* timeout=1 .*reply timeout' "$client"
awk '/^FAIL / {for (i=1; i<=NF; i++) if ($i ~ /^elapsed_us=/) ok=substr($i,12)+0 >= 40000}
     END {exit !ok}' "$client"
expect 0 --client "${peer[@]}" --count 1
kill -TERM "$pid"
finish 130
grep -q '^STOP tcp tx=1 rx=2 .* errors=1 .* reconnects=1 ' "$server"

# A finite exchange must still report its missing reply.
serve tcp --count 1 --delay 250
expect 1 --client "${peer[@]}" --count 1 --timeout 40
finish 1
grep -q '^FAIL tcp .*peer left unfinished frames' "$server"

# Send a complete but invalid header, then a datagram shorter than the header.
serve tcp --count 1
printf '%024d' 0 >"/dev/tcp/127.0.0.1/$port"
finish 1
grep -q '^FAIL tcp .*invalid frame header' "$server"
# The magic and version are valid, but the payload length must be positive.
serve tcp --count 1
printf 'EX\x01\x01%020d' 0 | tr '0' '\000' >"/dev/tcp/127.0.0.1/$port"
finish 1
grep -q '^FAIL tcp .*invalid frame header' "$server"
serve udp --count 1
printf 'EX' >"/dev/udp/127.0.0.1/$port"
finish 1
grep -q '^FAIL udp .*timeout=0 ' "$server"

printf 'keep' >"$socket"
expect 1 --server --test local --path "$socket" --count 1
[[ -f "$socket" && $(<"$socket") == keep ]]
expect 2 --selftest tcp --window 65
expect 2 --selftest tcp --size 65536
expect 2 --selftest udp --size 65536
echo "PASS: appcore network roles, framing, reconnect, delay, loss, close and local path"
