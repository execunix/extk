#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Linux host, from extk-1.2: bash appdemo/tests/core_build.sh
set -euo pipefail
src=$(cd -- "$(dirname -- "$0")/../.." && pwd)
work=$(mktemp -d)
work=$(cd -- "$work" && pwd)
trap 'rm -rf -- "$work"' EXIT
mkdir "$work/appdemo"
cp -R "$src/Makefile" "$src/libex2" "$src/mkcore" "$work/"
cp -R "$src/appdemo/tests" "$work/appdemo/"
cd "$work"
unset OUTDIR BUILD_VARIANT VARIANT CPPFLAGS CXXFLAGS

# Exercise both recursive release builds without building the GUI subdirs.
build() {
    make -s -j"${JOBS:-4}" SUBDIRS= CONF_X11=n RELEASE_BUILD=n CHECK_ALLOC=y release test-core "$@"
}
check_backend() {
    nm -u out/rel/libec2_linux_*.a > symbols
    grep -Eq " U (__)?$1(_chk)?$" symbols || { echo "Missing $1 in core archive" >&2; exit 1; }
}

build
[[ ! -d out/dbg ]]
check_backend epoll_wait
touch before
build
for file in out/rel/libec2_linux_*.a out/rel/libex2/target-core_linux_*/*-count; do
    [[ -f $file && ! $file -nt before ]] || { echo "Unexpected rebuild of $file" >&2; exit 1; }
done

# Only the consumers of the public umbrella header need to be rebuilt.
touch libex2/excu/excu2.h
build
for name in core_runtime stream_fixed stream_storage; do
    for file in out/rel/libex2/target-core_linux_*/"$name-count"; do
        [[ $file -nt libex2/excu/excu2.h ]] || { echo "Stale $name after excu2.h changed" >&2; exit 1; }
    done
done

# Reuse exactly the same output directory, including on the return trip.
build CPPFLAGS=-DIOMUX_PPOLL
check_backend ppoll
build
check_backend epoll_wait
echo "Core release, incremental build, header dependencies and I/O switch passed"
