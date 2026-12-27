#!/usr/bin/env bash
# From extk-1.2, run: bash appdemo/tests/watch_test.sh [epoll|timerfd|ppoll|sanitize]
set -euo pipefail
kit=$(cd -- "$(dirname -- "$0")" && pwd)
src=$(cd -- "$kit/../.." && pwd)
out=$(mktemp -d)
echo "Build and result directory: $out"
defs=(-Wall -O2 -D_FORTIFY_SOURCE=2 -D_DEBUG -DDPRINT -DLIBEX2 -DGTK3_CFLAGS -DLINUX -DWL_EGL_PLATFORM)
flags=(-std=c++17 -Wall -Wextra -Werror -O2 -I"$src/libex2")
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
make -s -C "$src/libex2/target-ar" RENDERER=cairo -j"${JOBS:-4}" CONF_X11=n RELEASE_BUILD=y \
    DFLAG="${defs[*]}" OUTDIR="$out" all
read -ra libs <<< "$(pkg-config --libs gtk+-3.0 cairo freetype2 pixman-1 libpng libjpeg fontconfig)"
for name in thread_runtime watch_runtime watch_timer watch_lambda watch_gui; do
    extra=()
    if [[ ${1:-epoll} != sanitize ]]; then
        case $name in
            thread_runtime) extra=(-DEX_THREAD_FAULTS -Wl,--wrap=pthread_create,--wrap=pthread_join) ;;
            watch_runtime) extra=(-DCOUNT_ALLOC -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free) ;;
            watch_lambda) extra=(-DEX_MEASURE_ALLOCATIONS) ;;
        esac
    fi
    g++ "${flags[@]}" "${extra[@]}" "$kit/$name.cpp" "$out"/libex2_fb0_*.a \
        "${libs[@]}" -lpthread -lm -lz -o "$out/$name"
    timeout 20s "$out/$name"
done
