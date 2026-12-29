#!/usr/bin/env bash
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MIT
# Linux, from extk-1.2: bash appcore/tests/stress.sh out/dbg/appcore_linux_x64_a.bin
set -euo pipefail
binary=$(realpath -- "$1")
[[ -x "$binary" ]]
tmp=$(mktemp -d)
trap 'rm -f -- "$tmp/cases" "$tmp/result" "$tmp/params"; rmdir -- "$tmp"' EXIT

cat >"$tmp/cases" <<'END'
watch start 10000
callback start 10000
--selftest timer --timers 4096 --count 10 --interval 2
--selftest post --count 200000 --workers 8 --window 32
--selftest batch --count 200000 --workers 0 --window 64
--selftest batch --count 200000 --workers 8 --window 64
--selftest stream --size 4096 --count 1000
--selftest memory --size 4096 --count 1000
--selftest tcp --size 4096 --count 1000 --window 64 --reconnect 3
--selftest udp --size 256 --count 1000 --window 8
--selftest fifo --size 4096 --count 512 --workers 1
--selftest serial --size 4096 --count 512 --workers 1
END
timeout 90s "$binary" --batch "$tmp/cases" >"$tmp/result" || { cat "$tmp/result"; exit 1; }
[[ $(grep -c '^PASS ' "$tmp/result") == 12 ]]
grep -q '^PASS timer tx=40960 rx=40960 ' "$tmp/result"
grep -q '^PASS tcp tx=4000 rx=4000 .* reconnects=3 ' "$tmp/result"
cat "$tmp/result"

# Control input during a server run must not wait for the first peer.
printf 'tcp listen 0\nstatus\nstop\ntimer start 1 5\npost batch 64 129\nhalt\n' |
    timeout 10s "$binary" >"$tmp/result"
grep -q '^RUNNING tcp ' "$tmp/result"
grep -q '^STOP tcp ' "$tmp/result"
grep -q '^PASS timer tx=5 rx=5 ' "$tmp/result"
grep -q '^PASS batch tx=129 rx=129 ' "$tmp/result"

printf 'count=7\nsize=20\n' >"$tmp/params"
"$binary" --config "$tmp/params" --selftest tcp --count 3 >"$tmp/result"
grep -q '^PASS tcp tx=3 rx=3 tx_bytes=132 ' "$tmp/result"

status=0
timeout 5s "$binary" --selftest timer --count 1 --interval 3000 --deadline 25 >"$tmp/result" || status=$?
[[ $status == 1 ]]
grep -Eq '^FAIL timer .*timeout=1 .*alloc=(0 free=0|unmeasured) .*deadline' "$tmp/result"

# The second request falls after the test deadline but before the next
# 20 ms console poll. Even a late timer dispatch must not issue it.
for kind in tcp udp stream fifo serial; do
    status=0
    timeout 5s "$binary" --selftest "$kind" --count 2 --interval 12 --deadline 5 \
        >"$tmp/result" || status=$?
    [[ $status == 1 ]]
    grep -Eq "^FAIL $kind tx=[01] .* timeout=1 errors=1 .* alloc=(0 free=0|unmeasured) .*deadline" "$tmp/result"
done

# Keep the queue busy across expiration on both the Main Watch and workers.
for kind in post batch; do
    for workers in 0 2; do
        status=0
        timeout 5s "$binary" --selftest "$kind" --count 1000000000 --workers "$workers" \
            --window 64 --deadline 20 >"$tmp/result" || status=$?
        [[ $status == 1 ]]
        grep -Eq "^FAIL $kind .* timeout=1 errors=1 .* alloc=(0 free=0|unmeasured) .*deadline" "$tmp/result"
    done
done
echo "PASS: stress, batch, console, config override and deadline"
