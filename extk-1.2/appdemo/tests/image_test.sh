#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Linux fb0 Release build. Pass the output directory and cairo or exgl.
set -euo pipefail
out=$(cd -- "$1" && pwd)
cd -- "$(dirname -- "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
cxx=(g++ -std=c++17 -O2 -Wall -Wextra -Werror -Wno-deprecated-copy -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk)
if [[ ${CONF_RTTI:-y} == n ]]; then cxx+=(-fno-rtti); fi
if [[ ${CONF_EXCEPTIONS:-y} == n ]]; then cxx+=(-fno-exceptions); fi
profile="$out/libex2/target-ar_fb0_x64/_/.cxx-profile"
if [[ -f $profile ]]; then read -r _ _ _ _ _ gif tiff _ < "$profile"; fi
if [[ ${CONF_IMM_GIF:-${gif:-y}} == n ]]; then cxx+=(-DEX_NO_GIF); fi
if [[ ${CONF_IMM_TIFF:-${tiff:-y}} == n ]]; then cxx+=(-DEX_NO_TIFF); fi
libs=(-lpng16 -ljpeg -lz -pthread)
core="$out/libex2_fb0_x64.a"
case "$2" in
    cairo) cxx+=(-DCONF_CAIRO=1 $(pkg-config --cflags cairo freetype2) appcommon/appgl.cpp); libs+=(-lcairo -lfreetype) ;;
    exgl) ;;
    *) echo "Expected cairo or exgl" >&2; exit 2 ;;
esac
"${cxx[@]}" appdemo/tests/image_decode.cpp "$core" "${libs[@]}" -o "$tmp/image"
assets="$PWD/appdemo/res/img"
(cd -- "$tmp" && ./image "$assets")
"${cxx[@]}" -DCOUNT_ALLOC appdemo/tests/image_bitmap.cpp "$core" "${libs[@]}" -o "$tmp/bitmap"
"$tmp/bitmap"
