#!/usr/bin/env bash
# SPDX-License-Identifier: MPL-2.0
# Native Linux regression checks. Run from extk-1.2 with bash mkcore/test-build.sh.
set -euo pipefail
cd -- "$(dirname -- "$0")/.."
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
out=$work/out
jobs=${JOBS:-4}
unset MAKEFLAGS GNUMAKEFLAGS MFLAGS MAKEOVERRIDES MAKEFILES CONF_SDK
unset CPPFLAGS CXXFLAGS RELEASE_BUILD BUILD_VARIANT VARIANT
export LC_ALL=C

# Check the actual recursive commands, including the application-owned Cairo object.
make -n -C appdemo2 CONF_X11=y CPPFLAGS=-DIOMUX_PPOLL OUTDIR="$out" >"$work/app"
for source in src/watch.cpp ../excu/exwatch.cpp exbasic.cpp ../appcommon/appgl.cpp; do
    grep -F " -c $source " "$work/app" | grep -qF -- '-DIOMUX_PPOLL'
done
if make -n -C appdemo2 CPPFLAGS=-DEX_CORE_ONLY OUTDIR="$out" >/dev/null 2>&1; then
    echo 'The GUI accepted the console-only profile' >&2
    exit 1
fi

# Use private copies so the deletion never touches a checkout or its outputs.
cp -R libex2 mkcore "$work/"
cd "$work"
for module in extk exux; do
    echo "void removed_${module}() {}" >"libex2/$module/removed_$module.cpp"
done
build=(make -s -j"$jobs" CONF_X11=y OUTDIR="$out")
"${build[@]}" -C libex2/exux all
check_symbols() {
    local expected=$1 library=$2 module=$3
    ar t "$out"/"${library}_x11_"*.a > archive
    nm -DC "$out"/"${library}_x11_"*.so > shared
    for listing in archive shared; do
        [[ $(grep -c "removed_$module" "$listing") == "$expected" ]]
    done
}
check_symbols 1 libex2 extk
check_symbols 1 libexux exux
rm libex2/{extk/removed_extk,exux/removed_exux}.cpp
make -j"$jobs" -C libex2/exux CONF_X11=y OUTDIR="$out" all >removal.log
if grep -q ' -c ' removal.log; then
    echo 'Unrelated translation units were recompiled after source deletion' >&2
    exit 1
fi
check_symbols 0 libex2 extk
check_symbols 0 libexux exux

# After strip, appdemo and libexux may check the same core archive in parallel.
# Only a missing or incorrect ABI record should need repair.
archive=("${build[@]}" -C libex2/target-ar)
"${archive[@]}" strip
"${archive[@]}" -q
abi=("$out"/libex2_x11_*.a.abi)
cp "${abi[0]}" expected.abi
rm "${abi[0]}"
for state in missing incorrect; do
    if [[ $state == incorrect ]]; then echo stale > "${abi[0]}"; fi
    if "${archive[@]}" -q; then exit 1; else [[ $? == 1 ]]; fi
    "${archive[@]}"
    cmp expected.abi "${abi[0]}"
done

# Preserve the same output tree across option changes, including a return
# to the original profile. A dry check must not update a stamp.
"${archive[@]}" -q
if "${archive[@]}" CPPFLAGS=-DIOMUX_PPOLL -q; then exit 1; else [[ $? == 1 ]]; fi
"${archive[@]}" CPPFLAGS=-DIOMUX_PPOLL
grep -q ' ppoll ' "$out"/libex2_x11_*.a.abi
"${archive[@]}" CPPFLAGS=-DIOMUX_PPOLL -q
"${archive[@]}"
grep -q ' epoll ' "$out"/libex2_x11_*.a.abi
"${archive[@]}" -q
echo 'GUI build settings and input list checks passed'
