#!/usr/bin/env bash
# Verify the Linux build graph from a fresh OUTDIR without compiling the apps.
set -euo pipefail
cd -- "$(dirname -- "$0")/../.."
work=$(mktemp -d)
trap 'rmdir -- "$work"' EXIT

plan() {
    make --no-print-directory -n -j1 OUTDIR="$work" CONF_X11=y APPCAI_MEDIA=n "$@"
}

# RENDERER=both must not cause a second build of the console archive.
both=$(plan -C libex2 RENDERER=both)
[[ $(grep -c ' rcs .*libec2_linux_.*\.a\.tmp ' <<<"$both") == 1 ]]
for suffix in '' _exgl; do
    grep -Eq " rcs .*libex2_x11_[^_.]+$suffix\.a\.tmp " <<<"$both"
    grep -Eq " -o .*libex2_x11_[^_.]+$suffix\.so$" <<<"$both"
done

check_link() {
    local app=$1 expected=$2 excluded=$3
    shift 3
    local output link
    output=$(plan "$@")
    link=$(grep -E " -o .*/$app"'_[^/]*\.bin$' <<<"$output")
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
