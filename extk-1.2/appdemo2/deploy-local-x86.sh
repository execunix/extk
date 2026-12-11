#!/bin/bash
#
# Clear the leftovers of the former run on this host.
# Called by the "deploy" task of .vscode/tasks.json before a local launch.
#
set -u

killall -q gdbserver appdemo2_x11_x64.bin appdemo2_fb0_x64.bin
rm -f /tmp/appdemo2.fifo

echo "Local deploy done"
exit 0
