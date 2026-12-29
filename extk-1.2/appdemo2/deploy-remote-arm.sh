#!/bin/sh
# SPDX-License-Identifier: MIT
#
# Stage the ARM build and resources, then start its debugger on the target.
# Usage: deploy-remote-arm.sh <target ip> <program file name in ../out/dbg or ../out/rel> [port]
# The port (default 2345) lets several debug sessions share the target.
#
set -eu

readonly TARGET_IP="${1:-}"
readonly PROGRAM="${2:-}"
readonly PORT="${3:-2345}"
readonly TARGET_DIR="/tmp/appdemo2"
readonly REMOTE="root@${TARGET_IP}"

if [ -z "${TARGET_IP}" ] || [ -z "${PROGRAM}" ]; then
    echo "usage: $0 <target ip> <program>" >&2
    exit 1
fi
case "${PORT}" in
    ''|*[!0-9]*)
        echo "Invalid port: ${PORT}" >&2
        exit 1
        ;;
esac
case "${PROGRAM}" in
    .*|-*|*[!A-Za-z0-9._-]*)
        echo "Invalid program file name: ${PROGRAM}" >&2
        exit 1
        ;;
esac

app_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd -P)
outdir=$(sh "$app_dir/../mkcore/outdir.sh")
binary="$outdir/$PROGRAM"
resources="${app_dir}/../appdemo/res"
if [ ! -f "$binary" ] || [ ! -d "$resources" ]; then
    echo "Build ${PROGRAM} and make appdemo/res available before deploying." >&2
    exit 1
fi

# Must match beginsPattern in tasks.json.
echo "Deploying to target"

stage=$(ssh "$REMOTE" "umask 077; [ ! -L ${TARGET_DIR} ] &&
    mkdir -p ${TARGET_DIR} && [ -O ${TARGET_DIR} ] &&
    mktemp -d ${TARGET_DIR}/.deploy.XXXXXX")
case "$stage" in
    "$TARGET_DIR"/.deploy.[A-Za-z0-9][A-Za-z0-9][A-Za-z0-9][A-Za-z0-9][A-Za-z0-9][A-Za-z0-9]) ;;
    *)
        echo "Could not stage the deployment in ${TARGET_DIR}." >&2
        exit 1
        ;;
esac
trap 'ssh "$REMOTE" "rm -rf -- $stage" >/dev/null 2>&1 || :' EXIT

# Complete the transfer before stopping the current instance.
scp -r "$binary" "$resources" "$REMOTE:$stage/"

ssh "$REMOTE" sh -s -- "$TARGET_DIR" "$stage" "$PROGRAM" "$PORT" <<'REMOTE_SCRIPT'
set -eu
target_dir=$1
stage=$2
program=$3
port=$4
fifo=/tmp/appdemo2.fifo
lock="$target_dir/.deploy-lock"

if [ ! -f "$stage/$program" ] || [ ! -d "$stage/res" ]; then
    echo "Staged binary or resources are missing." >&2
    exit 1
fi
if ! mkdir "$lock"; then
    echo "Another appdemo2 installation holds $lock." >&2
    exit 1
fi
lock_held=true
release_lock() {
    if [ "$lock_held" = true ]; then
        rmdir "$lock"
        lock_held=false
    fi
}
trap release_lock EXIT
trap 'exit 1' HUP INT TERM

is_program() {
    case "${1% (deleted)}" in
        "$target_dir/$program"|"$target_dir/appdemo2_fb0_a64_a.bin"|"$target_dir/appdemo2_fb0_a64.bin")
            return 0
            ;;
        *) return 1 ;;
    esac
}

is_app() {
    executable=$(readlink "$1/exe" 2>/dev/null) || return 1
    is_program "$executable"
}

is_debugger() {
    executable=$(readlink "$1/exe" 2>/dev/null) || return 1
    [ "${executable##*/}" = gdbserver ] || return 1
    [ "$(readlink "$1/cwd" 2>/dev/null)" = "$target_dir" ] || return 1

    arguments=$(tr '\000' '\n' < "$1/cmdline" 2>/dev/null) || return 1
    [ "$(printf '%s\n' "$arguments" | sed -n '2p')" = "localhost:$port" ] || return 1
    debuggee=$(printf '%s\n' "$arguments" | sed -n '3p')
    case "$debuggee" in
        /*) is_program "$debuggee" ;;
        *) is_program "$target_dir/${debuggee#./}" ;;
    esac
}

stop_managed() {
    match_process=$1
    pids=
    for process in /proc/[0-9]*; do
        if "$match_process" "$process"; then
            pid=${process##*/}
            if ! kill -TERM "$pid" 2>/dev/null && "$match_process" "$process"; then
                echo "Could not stop managed process $pid." >&2
                return 1
            fi
            if [ "$match_process" = is_app ] && "$match_process" "$process"; then
                kill -CONT "$pid" 2>/dev/null || :
            fi
            pids="$pids $pid"
        fi
    done

    remaining=10
    while [ "$remaining" -gt 0 ]; do
        pending=
        for pid in $pids; do
            if "$match_process" "/proc/$pid"; then
                pending="$pending $pid"
            fi
        done
        [ -n "$pending" ] || return 0
        pids=$pending
        remaining=$((remaining - 1))
        sleep 1
    done
    echo "Timed out waiting for managed processes:$pids" >&2
    return 1
}

stop_managed is_debugger
stop_managed is_app

if [ -e "$fifo" ] || [ -L "$fifo" ]; then
    if [ -L "$fifo" ] || [ ! -p "$fifo" ]; then
        echo "Unexpected file at $fifo." >&2
        exit 1
    fi
    for fd in /proc/[0-9]*/fd/*; do
        if [ "$fd" -ef "$fifo" ]; then
            echo "$fifo is still held by another process." >&2
            exit 1
        fi
    done
    rm -f "$fifo"
fi

if [ -d "$target_dir/res" ]; then
    cp -R "$stage/res/." "$target_dir/res/"
else
    mv "$stage/res" "$target_dir/res"
fi
mv -f "$stage/$program" "$target_dir/$program"
rm -rf -- "$stage"

cd "$target_dir"
gdbserver "localhost:$port" "./$program" &
server_pid=$!
remaining=10
while ! is_debugger "/proc/$server_pid"; do
    if ! kill -0 "$server_pid" 2>/dev/null; then
        wait "$server_pid"
        exit 1
    fi
    if [ "$remaining" -eq 0 ]; then
        echo "Timed out starting gdbserver." >&2
        kill -TERM "$server_pid" 2>/dev/null || :
        exit 1
    fi
    remaining=$((remaining - 1))
    sleep 1
done
release_lock

# Must match endsPattern in tasks.json.
echo "Starting GDB Server on Target"
wait "$server_pid"
REMOTE_SCRIPT
