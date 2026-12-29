#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# From extk-1.2, run: bash appdemo/tests/watch_test.sh [epoll|timerfd|ppoll|sanitize]
set -euo pipefail
kit=$(cd -- "$(dirname -- "$0")" && pwd)
src=$(cd -- "$kit/../.." && pwd)
out=$(mktemp -d)
echo "Build and result directory: $out"
defs=()
flags=(-std=c++17 -Wall -Wextra -Werror -O2 -I"$src/libex2/excu" -I"$src/libex2/exgl" -I"$src/libex2/extk")
if [[ ${CONF_RTTI:-y} == n ]]; then flags+=(-fno-rtti); fi
if [[ ${CONF_EXCEPTIONS:-y} == n ]]; then flags+=(-fno-exceptions); fi
case ${1:-epoll} in
    epoll) ;;
    timerfd) defs+=(-DIOMUX_TIMERFD); flags+=(-DIOMUX_TIMERFD) ;;
    ppoll) defs+=(-DIOMUX_PPOLL); flags+=(-DIOMUX_PPOLL) ;;
    sanitize)
        san=(-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer)
        defs+=("${san[@]}")
        flags+=("${san[@]}")
        export UBSAN_OPTIONS=halt_on_error=1
        ;;
    *) echo "Expected epoll, timerfd, ppoll or sanitize" >&2; exit 2 ;;
esac
make -s -C "$src/libex2/target-ar" -j"${JOBS:-4}" CONF_X11=n RELEASE_BUILD=y \
    CPPFLAGS="${defs[*]}" OUTDIR="$out" all
read -ra libs <<< "$(pkg-config --libs libpng libjpeg)"
for name in thread_runtime watch_runtime watch_timer watch_lambda watch_gui gui_storage; do
    extra=()
    if [[ ${1:-epoll} != sanitize ]]; then
        case $name in
            thread_runtime) extra=(-DEX_THREAD_FAULTS -Wl,--wrap=pthread_create,--wrap=pthread_join) ;;
            watch_runtime|gui_storage) extra=(-DCOUNT_ALLOC -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free) ;;
            watch_lambda) extra=(-DEX_MEASURE_ALLOCATIONS) ;;
        esac
    fi
    g++ "${flags[@]}" "${extra[@]}" "$kit/$name.cpp" "$out"/libex2_fb0_*.a \
        "${libs[@]}" -lpthread -lm -lz -o "$out/$name"
    timeout 20s "$out/$name"
done

# Exercise the appdemo fb0 reader with synthetic reports and a memory canvas.
g++ "${flags[@]}" -Wno-unused-parameter -DEX2DEMO -I"$src/appdemo/src" \
    "$kit/touch_gui.cpp" "$src/appdemo/src/"{watch,message,tools,env,wdmgr}.cpp \
    "$out"/libex2_fb0_*.a "${libs[@]}" -lpthread -lm -lz -Wl,--wrap=ioctl -o "$out/touch_gui"
timeout 20s "$out/touch_gui" "$out/touch.txt"
