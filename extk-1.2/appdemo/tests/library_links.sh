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
[[ $libraries != *'_exgl.a'* && $libraries != *'_exgl.so'* ]]
[[ $(plan libec2) == "$(plan libec2 CONF_CAIRO=invalid)" ]]

# The workspace target keeps its library and object names when built from exux.
widgets=$(plan libextk)
grep -Eq ' rcs .*/libextk_x11_[^/.]+\.a\.tmp .*/libextk_x11_[^/]+/exbutton\.o ' <<<"$widgets"
grep -Eq ' -o .*/libextk_x11_[^/.]+\.so$' <<<"$widgets"
[[ $widgets != *'/tests/'* && $widgets != *libec2_* ]]

# GUI builds include EXGL in both modes. Only applications link native Cairo.
default=$(plan -C libex2/exux all)
[[ $default == "$(plan -C libex2/exux CONF_CAIRO=n all)" ]]
for mode in n y; do
    gui=$(plan -C libex2/exux CONF_CAIRO="$mode" all)
    for source in exgl/{exglapi,exglctx,exglpath,exglraster}.cpp exbasic.cpp extextfield.cpp exsurface.cpp; do
        [[ $gui == *"$source"* ]]
    done
    [[ $gui != *cairo* && $gui != *-DCONF_CAIRO* && $gui != *appcommon/appgl.cpp* ]]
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

for decoder in CONF_IMAGE_BMP=n CONF_IMAGE_PNG=n; do
    plan -C appdemo CONF_CAIRO=n CONF_IMAGE_PACK=y "$decoder" >/dev/null
    if plan -C appdemo CONF_CAIRO=y CONF_IMAGE_PACK=y "$decoder" >/dev/null 2>&1 ||
        plan -C appdemo CONF_CAIRO=n CONF_IMAGE_PACK=n "$decoder" >/dev/null 2>&1; then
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
    case $app in
        appcore|appdemo|apptetris)
            [[ $link != *-lcairo* && $link != *appcommon/appgl.o* ]] ;;
        *)
            [[ $link == *-lcairo* && $link == *appcommon/appgl.o* ]] ;;
    esac
    if [[ $link != *"$expected"* || $output == *"$excluded"* ]]; then
        printf 'Unexpected library selection for %s\n%s\n' "$app" "$link" >&2
        exit 1
    fi
}

check_link appcore libec2_linux_ libex2_x11_ appcore
for app in appdemo appdemo2 apptetris appcai appkodi extkbldr; do
    check_link "$app" libex2_x11_ libec2_ "$app"
done
for app in appdemo appdemo2; do
    check_link "$app" -lex2_x11_ libec2_ -C "$app" LINK_LIBEX2_AR=n
done
echo 'Console and UX library selection passed'
