#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# From extk-1.2/appdemo after make both CONF_X11=n, run bash tests/menu_setup.sh ../out/dbg
set -euo pipefail
out=$(cd -- "$1" && pwd)
cd -- "$(dirname -- "$0")/.."
temp=$(mktemp -d)
trap 'rm -rf -- "$temp"' EXIT
key=fb0_${MACH:-x64}
export EXGL_FONTS="$out/appdemo_${key}_exgl.fonts" EXGL_IMAGES="$out/appdemo_${key}_exgl.images"
flags=(-std=c++17 -O2 -Wall -D_DEBUG -DDPRINT -DEX2DEMO -I../libex2/excu -I../libex2/exgl -I../libex2/extk -Isrc)
read -r rtti exceptions _ < "$out/libex2/target-ar_$key/_/.cxx-profile"
if [[ $rtti == n ]]; then flags+=(-fno-rtti); fi
if [[ $exceptions == n ]]; then flags+=(-fno-exceptions); fi
for suffix in _exgl ""; do
    obj="$out/appdemo_$key$suffix"
    extra=()
    if [[ -z $suffix ]]; then extra=(-DCONF_CAIRO=1 "$obj/appcommon/appgl.o" -lcairo -lfreetype); fi
    objcopy --redefine-sym main=appdemo_original_main "$obj/src/appdemo.o" "$temp/main.o"
    objects=()
    for f in "$obj"/src/{,view/}*.o; do
        if [[ $f != "$obj/src/appdemo.o" ]]; then objects+=("$f"); fi
    done
    g++ "${flags[@]}" tests/menu_setup.cpp "$temp/main.o" "${objects[@]}" "$out/libex2_$key.a" \
        "${extra[@]}" -rdynamic -lpng16 -ljpeg -lz -lpthread -lm -o "$temp/menu_setup"
    "$temp/menu_setup"
done
