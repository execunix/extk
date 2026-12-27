#!/usr/bin/env bash
# Linux fb0 Release build. Pass the output directory and cairo or exgl.
set -euo pipefail
out=$(cd -- "$1" && pwd)
cd -- "$(dirname -- "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
cxx=(g++ -std=c++17 -O2 -Wall -Wextra -Werror -Wno-deprecated-copy -Ilibex2)
if [[ ${CONF_RTTI:-y} == n ]]; then cxx+=(-fno-rtti); fi
if [[ ${CONF_EXCEPTIONS:-y} == n ]]; then cxx+=(-fno-exceptions); fi
libs=(-lpng16 -ljpeg -lz -pthread)
case "$2" in
    cairo) core="$out/libex2_fb0_x64.a"; libs+=(-lcairo -lfreetype) ;;
    exgl) core="$out/libex2_fb0_x64_exgl.a"; cxx+=(-DEX_RENDER_EXGL) ;;
    *) echo "Expected cairo or exgl" >&2; exit 2 ;;
esac
"${cxx[@]}" appdemo/tests/image_decode.cpp "$core" "${libs[@]}" -o "$tmp/image"
assets="$PWD/appdemo/res/img"
(cd -- "$tmp" && ./image "$assets")
"${cxx[@]}" -DCOUNT_ALLOC appdemo/tests/image_bitmap.cpp "$core" "${libs[@]}" -o "$tmp/bitmap"
"$tmp/bitmap"
