#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Linux x86-64, after an EXGL Release build. Pass the output directory.
set -euo pipefail
out=$(cd -- "$1" && pwd)
cd -- "$(dirname -- "$0")/../.."
tmp=$(mktemp -d)
cxx=(g++ -O2 -std=c++17 -Wall -Wextra -Werror -Wno-deprecated-copy -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk)
read -r rtti exceptions bmp png jpeg packed < "$out/appdemo_fb0_x64_exgl/.cxx-profile"
if [[ $rtti == n ]]; then cxx+=(-fno-rtti); fi
if [[ $exceptions == n ]]; then cxx+=(-fno-exceptions); fi
flags=(-lm -lpthread)
if [[ $png == y ]]; then flags+=(-lpng16 -lz); else cxx+=(-DEX_NO_PNG); fi
if [[ $jpeg == y ]]; then flags+=(-ljpeg); fi
core="$out/libex2_fb0_x64.a"
fonts="$out/appdemo_fb0_x64_exgl.fonts"
"${cxx[@]}" -Iappdemo/src appdemo/tests/animation.cpp -o "$tmp/animation"
"$tmp/animation"
if [[ $bmp$png$jpeg == yyy ]]; then
    CONF_RTTI=$rtti CONF_EXCEPTIONS=$exceptions bash appdemo/tests/image_test.sh "$out" exgl
else
    "${cxx[@]}" -DCOUNT_ALLOC appdemo/tests/image_bitmap.cpp "$core" "${flags[@]}" -o "$tmp/bitmap"
    "$tmp/bitmap"
fi
if [[ $packed == y ]]; then
    images="$out/appdemo_fb0_x64_exgl.images"
    "${cxx[@]}" appdemo/tests/image_pack.cpp "$core" "${flags[@]}" -o "$tmp/pack"
    mode=load
    if [[ $bmp$png == yy ]]; then mode=compare; fi
    "$tmp/pack" "$tmp/unused.png" "$images" "$mode"
    for kind in header size short checksum trailing; do
        cp "$images" "$tmp/bad"
        case $kind in
            header) printf '?' | dd of="$tmp/bad" conv=notrunc status=none ;;
            size) printf '\\377\\377\\377\\377' | dd of="$tmp/bad" bs=1 seek=8 conv=notrunc status=none ;;
            short) truncate -s -1 "$tmp/bad" ;;
            checksum) printf '\\0' | dd of="$tmp/bad" bs=1 seek=27 conv=notrunc status=none ;;
            trailing) printf '?' >> "$tmp/bad" ;;
        esac
        "$tmp/pack" "$tmp/bad" "$images" reject
    done
    echo "Image pack validation passed ($mode)"
fi
"${cxx[@]}" appdemo/tests/render_exgl.cpp "$core" "${flags[@]}" -o "$tmp/draw"
"$tmp/draw" "$fonts"
"${cxx[@]}" -DCOUNT_ALLOC appdemo/tests/render_font.cpp "$core" "${flags[@]}" \
    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free -o "$tmp/font"
"$tmp/font" "$fonts"
for mode in auto scalar packed; do
    extra=()
    if [[ $mode != auto ]]; then extra+=(-DEXGL_SCALAR); fi
    if [[ $mode == packed ]]; then extra+=(-DEXGL_PACKED -fno-tree-vectorize); fi
    "${cxx[@]}" "${extra[@]}" appdemo/tests/render_blend.cpp -o "$tmp/blend"
    "$tmp/blend"
done
# Also exercise the portable pixel fallback.
"${cxx[@]}" -DEXGL_SCALAR appdemo/tests/render_exgl.cpp libex2/exgl/{exglraster,exglbitmap}.cpp "$core" "${flags[@]}" -o "$tmp/scalar"
"$tmp/scalar" "$fonts"
"${cxx[@]}" appdemo/tests/render_present.cpp libex2/exgl/exglpresent.cpp libex2/extk/{exscreen,exgeomet}.cpp \
    $(pkg-config --cflags --libs cairo) -o "$tmp/present"
"$tmp/present"
# Replace only main to check the real fb0 path, including Cairo after a both build.
for mode in exgl cairo; do
    obj="$out/appdemo_fb0_x64"
    extra=()
    if [[ $mode == exgl ]]; then
        obj+="_exgl"
    else
        [[ -f $obj/src/lcdout.o && -f $obj/.cxx-profile ]] || continue
        read -r rt ex bm pn jp _ < "$obj/.cxx-profile"
        [[ $rt$ex$bm$pn$jp == "$rtti$exceptions$bmp$png$jpeg" ]] || continue
        extra=("$obj/appcommon/appcr.o" -DCONF_CAIRO=1 -lcairo -lfreetype)
    fi
    "${cxx[@]}" -Iappdemo/src -D_DEBUG -DDPRINT -DEX2DEMO -Wl,--wrap=main \
        appdemo/tests/render_fb0.cpp "$obj"/src/{,view/}*.o "${extra[@]}" "$core" "${flags[@]}" -o "$tmp/flush-$mode"
    "$tmp/flush-$mode" "$tmp/fb0.ini"
done
"${cxx[@]}" -DCOUNT_ALLOC -pthread appdemo/tests/render_region.cpp libex2/extk/{exregion,exgeomet}.cpp \
    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free -o "$tmp/region"
"$tmp/region"
# These two negative tests should each report one capacity diagnostic.
"$tmp/region" overflow
"$tmp/region" exhaust
"${cxx[@]}" -DCOUNT_ALLOC appdemo/tests/gui_storage.cpp "$core" "${flags[@]}" \
    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free -o "$tmp/gui_storage"
"$tmp/gui_storage"
echo "Renderer tests passed. Test executables in $tmp"
