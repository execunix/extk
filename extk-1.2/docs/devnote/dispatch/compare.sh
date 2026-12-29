#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Linux x86-64. Run from extk-1.2/ with bash docs/devnote/dispatch/compare.sh
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
test -f libex2/excu/excallback.cpp || { echo 'Run from extk-1.2/' >&2; exit 1; }
pkg-config --atleast-version=1.20 wayland-server
pkg-config --exists glib-2.0
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
make -s -C libex2/target-ar CONF_X11=n CONF_IMAGE_PACK=y \
    CONF_IMAGE_PNG=n CONF_IMAGE_JPEG=n RELEASE_BUILD=y OUTDIR="$work/out" -j4 all >&2
g++ -std=c++17 -O2 -Wall -Wextra -fno-exceptions -fno-rtti \
    -DEX_IMAGE_PACK -DEX_NO_PNG -DEX_NO_JPEG \
    -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk $(pkg-config --cflags glib-2.0 wayland-server) \
    "$here/compare.cpp" "$work/out/libex2_fb0_x64.a" \
    $(pkg-config --libs glib-2.0 wayland-server) -pthread -lm -lz -o "$work/compare"
"$work/compare"
