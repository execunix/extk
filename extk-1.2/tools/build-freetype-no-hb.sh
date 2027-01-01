#!/usr/bin/env bash
#
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MPL-2.0
#
# Build a private FreeType prefix from a release source tree. Use a release
# matching the other libraries in the deployment, especially Cairo.
set -euo pipefail

if [[ $# != 2 ]]; then
    echo "usage: bash $0 FREETYPE_SOURCE NEW_PREFIX" >&2
    exit 2
fi
src=$(cd -- "$1" && pwd -P)
if [[ ! -f "$src/builds/unix/configure" ]]; then
    echo "FreeType release sources with configure required" >&2
    exit 2
fi
# Never replace a system package or overlay an existing SDK.
mkdir -- "$2"
prefix=$(cd -- "$2" && pwd -P)
build=$(mktemp -d "$prefix/build.XXXXXXXX")
trap 'rm -rf -- "$build"' EXIT
cd "$build"

host=$("${CC:-gcc}" -dumpmachine)
args=()
case "$host" in
    *mingw*)
        case "$(uname -s)" in
            MINGW*|MSYS*) args+=(--build="$host") ;;
            *) # Cross build: avoid probing host compression libraries.
                args+=(--build="$(sh "$src/builds/unix/config.guess")"
                       --without-png --without-bzip2 --without-zlib)
                export PKG_CONFIG=false ;;
        esac
        ;;
esac
sh "$src/configure" --prefix="$prefix" --libdir="$prefix/lib" --host="$host" "${args[@]}" \
    --enable-shared --disable-static --without-harfbuzz
make -j"${JOBS:-4}"
make install
cd "$prefix"

case "$host" in
    *mingw*) library=bin/libfreetype-6.dll
             test -s lib/libfreetype.dll.a ;;
    *) library=lib/libfreetype.so.6 ;;
esac
test -s lib/pkgconfig/freetype2.pc
imports=$("${OBJDUMP:-objdump}" -p "$library")
if grep -qi harfbuzz <<<"$imports" || grep -Eq '^[[:space:]]*#[[:space:]]*define[[:space:]]+FT_CONFIG_OPTION_USE_HARFBUZZ' \
        include/freetype2/freetype/config/ftoption.h; then
    echo "FreeType still enables HarfBuzz" >&2
    exit 1
fi
printf 'FreeType built in %s\n' "$prefix"
