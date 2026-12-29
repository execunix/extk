#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyleft
#
# Copy a program to a local or remote directory and start gdbserver for it.
# Several debug sessions can run at once when each uses its own port.
#
# Usage: deploy.sh <target> <program> [port]
#   target   localhost, or the address of the board reached with ssh and scp
#   program  file name in the build directory that mkcore/outdir.sh selects
#   port     gdbserver port (default 2345)
#
# Optional environment:
#   DEPLOY_DIR    directory that receives the files (default /mnt/work/tmp/pdu)
#   DEPLOY_USER   ssh user (default root for _a64 programs, otherwise $USER)
#   DEPLOY_FILES  extra files to copy, relative to the current directory
#   DEPLOY_ARGS   arguments passed to the program
#   DEPLOY_FIFO   command FIFO to remove when no process holds it
#                 (default /tmp/<application>.fifo)
#   GDB_HOST      host part of the gdbserver address (default localhost)
#
# The two echo lines below are matched by VS Code tasks and launch settings.
set -eu

if [ $# -lt 2 ]; then
    echo "usage: $0 <target> <program> [port]" >&2
    exit 1
fi
readonly target=$1
readonly program=$2
readonly port=${3:-2345}

case $program in
    .*|-*|*[!A-Za-z0-9._-]*) echo "Invalid program file name: $program" >&2; exit 1 ;;
esac
case $port in
    ''|*[!0-9]*) echo "Invalid port: $port" >&2; exit 1 ;;
esac

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
outdir=$(sh "$root/mkcore/outdir.sh")

# The _a suffix denotes a static link to libec2 (appcore) or libex2 (GUI).
case $program in
    *_a64*) arch=a64; user=${DEPLOY_USER:-root} ;;
    *) arch=x64; user=${DEPLOY_USER:-${USER:-root}} ;;
esac
files="$outdir/$program"
# Run appcore and Connect 4 look next to appdemo for the optional console app.
case $program in
    appdemo_*)
        core="$outdir/appcore_linux_${arch}_a.bin"
        if [ -f "$core" ]; then files="$files $core"; fi
        ;;
esac
case $program in
    appdemo_*_exgl_a.bin|appdemo_*_exgl.bin)
        base=${program%.bin}
        base=$outdir/${base%_a}
        files="$files $base.fonts"
        if [ -f "$base.images" ]; then files="$files $base.images"; fi
        ;;
esac
case $program in
    *_a.bin) ;;
    *_x11_*) files="$files $outdir/libex2_x11_${arch}.so" ;;
    *_fb0_*) files="$files $outdir/libex2_fb0_${arch}.so" ;;
esac
files="$files ${DEPLOY_FILES:-}"
for file in $files; do
    if [ ! -f "$file" ]; then
        echo "Missing $file. Build the program before deploying." >&2
        exit 1
    fi
done

readonly dir=${DEPLOY_DIR:-/mnt/work/tmp/pdu}
readonly fifo=${DEPLOY_FIFO:-/tmp/${program%%_*}.fifo}
readonly address=${GDB_HOST:-localhost}:$port
readonly pidfile=".gdbserver-$port.pid"
readonly tag=".deploy.$$"

# Shell commands run in $dir on the target: stop the gdbserver started for
# this port and its program, install the staged files, then drop a stale FIFO.
prepare="
if [ -f $pidfile ]; then
    pid=\$(cat $pidfile)
    exe=\$(readlink /proc/\$pid/exe 2>/dev/null || :)
    if [ \"\${exe##*/}\" = gdbserver ]; then
        pkill -TERM -P \"\$pid\" 2>/dev/null || :
        kill -TERM \"\$pid\" 2>/dev/null || :
    fi
    rm -f $pidfile
fi
for staged in $tag.*; do
    [ -e \"\$staged\" ] && mv -f \"\$staged\" \"\${staged#$tag.}\"
done
if [ -p $fifo ] && command -v fuser >/dev/null 2>&1 && ! fuser -s $fifo 2>/dev/null; then
    rm -f $fifo
fi
exit 0"
start="echo \$\$ > $pidfile; LD_LIBRARY_PATH=\${LD_LIBRARY_PATH:+\$LD_LIBRARY_PATH:}.; export LD_LIBRARY_PATH; exec gdbserver $address ./$program ${DEPLOY_ARGS:-}"

echo "Deploying to target"
if [ "$target" = localhost ]; then
    mkdir -p "$dir"
    for file in $files; do
        cp "$file" "$dir/$tag.$(basename "$file")"
    done
    cd "$dir"
    sh -c "$prepare"
    echo "Starting GDB Server on Target"
    exec sh -c "$start"
else
    remote=$user@$target
    ssh "$remote" "mkdir -p $dir"
    for file in $files; do
        scp -q "$file" "$remote:$dir/$tag.$(basename "$file")"
    done
    ssh "$remote" "cd $dir && sh -c '$(printf '%s' "$prepare" | sed "s/'/'\\\\''/g")'"
    echo "Starting GDB Server on Target"
    exec ssh -tt "$remote" "cd $dir && $start"
fi
