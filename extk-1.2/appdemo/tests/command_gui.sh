#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# From extk-1.2, run: bash appdemo/tests/command_gui.sh
set -euo pipefail
src=$(cd -- "$(dirname -- "$0")/../.." && pwd)
out=$(mktemp -d)
echo "Build and result directory: $out"
make -s -C "$src/libex2/target-ar" -j"${JOBS:-4}" CONF_X11=n OUTDIR="$out" all
read -ra cairo_flags <<< "-DCONF_CAIRO=1 $(pkg-config --cflags cairo freetype2)"
read -ra libs <<< "$(pkg-config --libs gtk+-3.0 cairo freetype2 pixman-1 libpng libjpeg fontconfig)"
flags=(-std=c++17 -Wall -Werror -O2 -D_DEBUG -DDPRINT -DEX2DEMO -I"$src/libex2/excu" -I"$src/libex2/exgl" -I"$src/libex2/extk" -I"$src/appdemo/src")
if [[ ${CONF_RTTI:-y} == n ]]; then flags+=(-fno-rtti); fi
if [[ ${CONF_EXCEPTIONS:-y} == n ]]; then flags+=(-fno-exceptions); fi
g++ "${flags[@]}" "$src/appdemo/tests/command_gui.cpp" \
    "$src/appdemo/src/"{watch,wdmgr,env,message,tools}.cpp "${cairo_flags[@]}" "$src/appcommon/appcr.cpp" "$out"/libex2_fb0_*.a \
    "${libs[@]}" -lpthread -lm -lz -o "$out/command_gui"
timeout 12s "$out/command_gui"
