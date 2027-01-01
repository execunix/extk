#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Linux x86-64, run from extk-1.2/. Pass a dedicated build directory.
set -euo pipefail
dest="${1:?build directory required}"
mkdir -p "$dest"
dest=$(cd "$dest" && pwd)
export TMPDIR="$dest"
opts=(CONF_X11=y RELEASE_BUILD=y LINK_LIBEX2_AR=y OUTDIR="$dest")
make -s -j4 -C appdemo "${opts[@]}" CONF_CAIRO=n all >&2
make -s -j4 -C libex2/exux "${opts[@]}" target-ar >&2
flags=(-std=c++17 -O2 -Wall -ffunction-sections -fdata-sections -D_FORTIFY_SOURCE=2
    -DCONF_X11 -DEX2DEMO2 -DLOG_BACKTRACE=1 -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk
    -Ilibex2/exux -Iappdemo2/src)
for mode in 0 1; do
    extra=()
    if [[ $mode == 1 ]]; then extra=(appcommon/appgl.cpp); fi
    g++ "${flags[@]}" -DCONF_CAIRO="$mode" $(pkg-config --cflags cairo freetype2) \
        docs/devnote/text/bench.cpp appdemo2/src/view/drawing.cpp "${extra[@]}" \
        "$dest/libexux_x11_x64.a" "$dest/libex2_x11_x64.a" -Wl,--gc-sections \
        -lX11 -lpthread -lm -lz -lpng16 -ljpeg -licui18n -licuuc -licudata \
        $(pkg-config --libs cairo freetype2) -o "$dest/text-bench-$mode"
done
runner=()
if [[ -n "${CPU:-}" ]]; then runner=(taskset -c "$CPU"); fi
echo 'backend,input,rect_us,point_us,fresh_us,reused_us,ink_x_px,shaped_x_px'
for pass in 1 2 3 4 5; do
    "${runner[@]}" "$dest/text-bench-0" "$dest/appdemo_x11_x64_exgl.fonts"
    "${runner[@]}" "$dest/text-bench-1"
done
