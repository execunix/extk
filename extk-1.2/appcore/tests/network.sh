#!/usr/bin/env bash
# Copyleft 2007 C.H Park <execunix@gmail.com>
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
    rm -f -- "$server" "$client" "$socket"
    rmdir -- "$tmp"
}
trap cleanup EXIT

serve() {
    local kind=$1
    shift
    local bind=(--port 0)
    if [[ $kind == local ]]; then bind=(--path "$socket"); fi
    : >"$client"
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
echo "PASS: appcore network roles, framing, reconnect, delay, loss, close and local path"
