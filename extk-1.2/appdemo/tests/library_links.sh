#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Verify the Linux build graph from a fresh OUTDIR without compiling the apps.
set -euo pipefail
cd -- "$(dirname -- "$0")/../.."
work=$(mktemp -d)
trap 'rmdir -- "$work"' EXIT

plan() {
    make --no-print-directory -n -j1 OUTDIR="$work" CONF_X11=y APPCAI_MEDIA=n "$@"
}

# The app drawing option must not change the library build or affect the console.
libraries=$(plan -C libex2)
[[ $libraries == "$(plan -C libex2 CONF_CAIRO=y)" ]]
[[ $(grep -c ' rcs .*libec2_linux_.*\.a\.tmp ' <<<"$libraries") == 1 ]]
grep -Eq ' rcs .*libex2_x11_[^_.]+\.a\.tmp ' <<<"$libraries"
grep -Eq ' -o .*libex2_x11_[^_.]+\.so$' <<<"$libraries"
[[ $libraries != *'_exgl.a'* && $libraries != *'_exgl.so'* && $libraries != *'/exhanshape.o'* ]]
[[ $(plan libec2) == "$(plan libec2 CONF_CAIRO=invalid)" ]]

# GIF and TIFF are built in and individually optional in both renderers.
[[ $libraries != *-lgif* && $libraries != *-ltiff* ]]
for codec in GIF TIFF; do
    [[ $libraries == *"exim-io-${codec,,}.cpp"* && $libraries != *"-DEX_NO_$codec"* ]]
    if plan -C libex2/target-ar "CONF_IMM_$codec=invalid" >/dev/null 2>&1; then
        echo "Unexpectedly accepted invalid CONF_IMM_$codec" >&2
        exit 1
    fi
    other=GIF
    if [[ $codec == GIF ]]; then other=TIFF; fi
    for mode in n y; do
        kodi=$(plan -C appkodi test CONF_CAIRO="$mode" "CONF_IMM_$codec=n" "CONF_IMM_$other=y")
        [[ $kodi != *"-DEX_NO_$other"* ]]
        for source in ../extk/exim-io-{gif,tiff}.cpp src/library.cpp test/selftest.cpp; do
            [[ $(grep -F " -c $source " <<<"$kodi") == *"-DEX_NO_$codec"* ]]
        done
    done
done
# Both decoders remain available to the host pack writer.
demo=$(plan -C appdemo CONF_CAIRO=n CONF_IMM_PACK=y CONF_IMM_GIF=n CONF_IMM_TIFF=n)
bake=$(grep ' -DEX_BAKE_IMAGES ' <<<"$demo")
[[ $bake == *exim-io-gif.cpp* && $bake == *exim-io-tiff.cpp* ]]
[[ $bake != *-DEX_NO_GIF* && $bake != *-DEX_NO_TIFF* && $bake != *-ltiff* ]]

# The widget library uses its own objects and links the matching GUI core.
widgets=$(plan libexux)
for object in exbutton exhanshape; do
    grep -Eq " rcs .*/libexux(_x11_[^/.]+)\\.a\\.tmp .*/libexux\\1/$object\\.o " <<<"$widgets"
    grep -Eq "/libexux(_x11_[^/ ]+)/$object\\.o .* -lex2\\1 .* -o .*/libexux\\1\\.so$" <<<"$widgets"
done
[[ $widgets != *'/tests/'* && $widgets != *libec2_* ]]

# GUI builds include EXGL in both modes. Only applications link native Cairo.
default=$(plan -C libex2/exux all)
[[ $default == "$(plan -C libex2/exux CONF_CAIRO=n all)" ]]
for mode in n y; do
    gui=$(plan -C libex2/exux CONF_CAIRO="$mode" all)
    for source in exgl/{exgl,exglctx,exglpath,exglpattern,exglraster,exglsurface}.cpp exbasic.cpp extextfield.cpp exsurface.cpp; do
        [[ $gui == *"$source"* ]]
    done
    [[ $gui != *-lcairo* && $gui != */include/cairo* && $gui != *-DCONF_CAIRO* && $gui != *appcommon/appgl.cpp* ]]
    for link in n y; do
        demo=$(plan -C appdemo CONF_CAIRO="$mode" LINK_LIBEX2_AR="$link")
        if [[ $mode == n ]]; then
            [[ $gui == "$default" && $demo != *-DCONF_CAIRO* && $demo != *-lcairo* && $demo != *appcommon/appgl.cpp* ]]
        else
            [[ $gui == "$default" && $demo == *-DCONF_CAIRO=1* && $demo == *-lcairo* && $demo == *appcommon/appgl.cpp* ]]
        fi
    done
done

# The local both target builds each variant once in its own object directory.
for link in n y; do
    suffix=
    if [[ $link == y ]]; then suffix=_a; fi
    both=$(plan -C appdemo both LINK_LIBEX2_AR="$link")
    apps=$(grep -E ' -o .*/appdemo_x11_[^/]+\.bin$' <<<"$both")
    [[ $(wc -l <<<"$apps") == 2 && $both != *libec2_* && $both != *appdemo2_* ]]
    cairo=$(grep -E "/appdemo_x11_[^/_]+${suffix}\\.bin$" <<<"$apps")
    exgl=$(grep -E "/appdemo_x11_[^/_]+_exgl${suffix}\\.bin$" <<<"$apps")
    [[ $cairo == *appcommon/appgl.o* && $cairo == *-lcairo* ]]
    [[ $exgl != *appcommon/appgl.o* && $exgl != *-lcairo* ]]
done
clean=$(plan clean)
[[ $clean == *'_exgl_a.bin'* && $clean == *appdemo2_x11_* && $clean == *apptetris_x11_* ]]
grep -Eq '/appdemo_x11_[^/_]+_a\.bin ' <<<"$clean"
rebuild=$(plan clean install CONF_CAIRO=n)
[[ $rebuild == *'_exgl_a.bin'* && $rebuild != *-lcairo* && $rebuild != *appdemo2_x11_* ]]
[[ $rebuild == *'/pkg/bin_x11_'* && $rebuild != *core_sdk.py* ]]

# The platform-independent source SDK is packaged only on request.
sdk=$(make --no-print-directory -n sdk-core OUTDIR=)
[[ $sdk == *'pkg/sdk/libec2.zip'* ]]
[[ $(plan sdk-core) == *"$work/libec2.zip"* ]]

# A standalone Cairo install needs all six files even when appdemo2 is absent.
cairo=$(plan -C appdemo install CONF_CAIRO=y PKGDIR="$work/pkg")
for file in font/{NanumGothic,NanumGothicBold,NanumSquareB,NanumSquareEB}.ttf img/{S01090.bmp,S01051.PNG}; do
    [[ $cairo == *"res/$file"* ]]
done
[[ $cairo == *"$work/pkg/res/font/"* && $cairo == *"$work/pkg/res/img/"* ]]
exgl=$(plan -C appdemo install CONF_CAIRO=n CONF_IMM_PACK=y PKGDIR="$work/pkg")
[[ $exgl == *'_exgl.fonts '*'_exgl.images '* && $exgl != *"$work/pkg/res/"* ]]

for decoder in CONF_IMM_BMP=n CONF_IMM_PNG=n; do
    plan -C appdemo CONF_CAIRO=n CONF_IMM_PACK=y "$decoder" >/dev/null
    if plan -C appdemo CONF_CAIRO=y CONF_IMM_PACK=y "$decoder" >/dev/null 2>&1 ||
        plan -C appdemo CONF_CAIRO=n CONF_IMM_PACK=n "$decoder" >/dev/null 2>&1; then
        echo "Unexpectedly accepted $decoder with unpacked images" >&2
        exit 1
    fi
done

for option in CONF_CAIRO= CONF_CAIRO=Y CONF_CAIRO=1 CONF_CAIRO=both; do
    if commands=$(plan clean "$option" 2>/dev/null) || [[ -n $commands ]] ||
        plan -C appdemo "$option" >/dev/null 2>&1; then
        echo "Unexpectedly accepted $option" >&2
        exit 1
    fi
done

check_link() {
    local app=$1 expected=$2 excluded=$3
    shift 3
    local output link
    output=$(plan "$@")
    link=$(grep -E " -o .*/$app"'_[^/]*\.bin$' <<<"$output")
    # Check explicit flags even when the host linker drops unused libraries.
    excluded+='|-lharfbuzz|/include/harfbuzz'
    if [[ $app == appdemo2 ]]; then
        excluded+='|-l(gtk|gdk|pango)'
    fi
    case $app in
        appcore|appdemo|apptetris)
            [[ $link != *-lcairo* && $link != *appcommon/appgl.o* ]] ;;
        *)
            [[ $link == *-lcairo* && $link == *appcommon/appgl.o* ]] ;;
    esac
    if ! grep -Eq -- "$expected" <<<"$link" || grep -Eq -- "$excluded" <<<"$output"; then
        printf 'Unexpected library selection for %s\n%s\n' "$app" "$link" >&2
        exit 1
    fi
}

check_link appcore libec2_linux_ 'libex2_x11_|libexux_x11_' appcore
exclude_demo='libec2_|libexux_x11_|-lexux_x11_'
check_link appdemo libex2_x11_ "$exclude_demo" appdemo
check_link appdemo -lex2_x11_ "$exclude_demo" -C appdemo LINK_LIBEX2_AR=n
for app in appdemo2 apptetris appcai appkodi extkbldr; do
    check_link "$app" '/libexux(_x11_[^/ ]+)\.a [^ ]+/libex2\1\.a ' libec2_ "$app"
done
check_link appdemo2 ' -lexux(_x11_[^ ]+) -lex2\1 ' libec2_ -C appdemo2 LINK_LIBEX2_AR=n

# One setting controls all five widget applications, including recursive builds.
# Emulate an SDK shell that exports CXXFLAGS to its children.
widget_apps=(appdemo2 appcai appkodi apptetris extkbldr)
for mode in n y; do
    output=$(CXXFLAGS=-DSDK_TEST plan CONF_CAIRO="$mode" "${widget_apps[@]}")
    widgets=$(grep ' -c exbasic.cpp ' <<<"$output")
    [[ $widgets == *-DSDK_TEST* && $widgets != *-DCONF_CAIRO* && $widgets != */include/cairo* ]]
    if [[ $mode == n ]]; then
        [[ $output != *appcommon/appgl.* && $output != *-lcairo* && $output != */include/cairo* ]]
        [[ $output != *-lpixman* && $output != *-lfontconfig* ]]
    fi
    for app in "${widget_apps[@]}"; do
        link=$(grep -E " -o .*/$app"'_x11_[^/]+_a\.bin$' <<<"$output")
        compile=$(grep -E " -c src/.* -o .*/$app"'_x11_[^/]+/src/' <<<"$output")
        [[ $link == *-lfreetype* && $link == *'-Wl,--push-state,--as-needed -licui18n -Wl,--pop-state -licuuc'* ]]
        if [[ $mode == y ]]; then
            [[ $compile == *-DCONF_CAIRO=1* && $link == *appcommon/appgl.o* && $link == *-lcairo* ]]
        else
            [[ $compile == *-DCONF_CAIRO=0* ]]
        fi
    done
done
for app in "${widget_apps[@]}"; do
    if commands=$(plan "$app" CONF_CAIRO=invalid 2>/dev/null) || [[ -n $commands ]] ||
        plan -C "$app" CONF_CAIRO=invalid >/dev/null 2>&1; then
        echo "Unexpectedly accepted invalid CONF_CAIRO for $app" >&2
        exit 1
    fi
done

# A shared app needs both libraries beside its executable.
shared=$(plan -C appdemo2 install LINK_LIBEX2_AR=n)
grep -Eq '^install .*/libexux(_x11_[^/ ]+)\.so [^ ]+/libex2\1\.so ' <<<"$shared"
echo 'Console and UX library selection passed'
