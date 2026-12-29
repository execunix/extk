#!/bin/bash
# SPDX-License-Identifier: MIT
#
# Clear the leftovers of the former run on this host.
# Called by the "deploy" task of .vscode/tasks.json before a local launch.
#
set -u

# gdbserver is left alone: other VS Code windows may be debugging with it.
killall -q appdemo2_x11_x64_a.bin appdemo2_x11_x64.bin \
    appdemo2_fb0_x64_a.bin appdemo2_fb0_x64.bin
rm -f /tmp/appdemo2.fifo

echo "Local deploy done"
exit 0
