#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Relink both X11 Release apps with the allocation audit enabled (Linux glibc).
# Run each binary with appdemo as the working directory and quit with 'halt'.
set -euo pipefail
out=$(cd -- "$1" && pwd)
cd -- "$(dirname -- "$0")/../.."
for v in exgl cairo; do
    adapter=(); extra=(); suffix=_exgl
    if [[ $v == cairo ]]; then
        adapter=("$out/appdemo_x11_x64/appcommon/appcr.o")
        extra=(-DCONF_CAIRO=1 -lcairo -lfreetype)
        suffix=
    fi
    key=x11_x64$suffix
    read -r rtti exceptions _ < "$out/libex2/target-ar_x11_x64/_/.cxx-profile"
    if [[ $rtti == n ]]; then extra+=(-fno-rtti); fi
    if [[ $exceptions == n ]]; then extra+=(-fno-exceptions); fi
    g++ -std=c++17 -O2 -Wall -Wextra -Werror appdemo/tests/render_audit.cpp "$out/appdemo_$key"/src/{,view/}*.o "${adapter[@]}" "$out/libex2_x11_x64.a" -lX11 -lpthread -lm -lpng16 -ljpeg -lz "${extra[@]}" -rdynamic \
        -Wl,--wrap=_ZN8ExRender6renderEP8ExCanvasP8ExWidget,--wrap=_ZN8ExRender6renderEP8ExCanvasP8ExWidgetP8ExRegion \
        -o "$out/audit-$v"
done

echo "Run $out/audit-cairo or EXGL_IMAGES=$out/appdemo_x11_x64_exgl.images EXGL_FONTS=$out/appdemo_x11_x64_exgl.fonts $out/audit-exgl"
