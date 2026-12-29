#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Linux x86-64, run from extk-1.2/. Called by run.sh with a temporary directory.
set -euo pipefail
src=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
dest=${1:?build directory required}
mkdir -p "$dest"
dest=$(cd -- "$dest" && pwd)
seq 0 4999 | sed 's/.*/EACH(&)/' >"$dest/ids.inc"
flags=(-std=c++17 -O2 -Wall -Wextra -fno-rtti -fno-exceptions
    -D_DEBUG -DDPRINT -D_FORTIFY_SOURCE=2 -DLINUX -DEX_IMAGE_PACK
    -DEX_NO_PNG -DEX_NO_JPEG -Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -I"$dest")
make -s -C libex2/target-ar OUTDIR="$dest/out" RELEASE_BUILD=y CONF_X11=n \
    CONF_IMAGE_PACK=y CONF_IMAGE_PNG=n CONF_IMAGE_JPEG=n -j4 all &
pids=("$!")
for pair in dense:1 skew:4 sparse:257 bound:1; do
    route=${pair%:*}
    extra=()
    if [[ $route == bound ]]; then extra=(-DBOUND); fi
    g++ "${flags[@]}" "-DROUTE=$route" "-DSTEP=${pair#*:}" "${extra[@]}" \
        -c "$src/switch.cpp" -o "$dest/$route.o" &
    pids+=("$!")
done
g++ "${flags[@]}" -c "$src/handlers.cpp" -o "$dest/handlers.o" &
pids+=("$!")
status=0
for pid in "${pids[@]}"; do wait "$pid" || status=$?; done
if ((status)); then exit "$status"; fi
size -A "$dest"/{dense,skew,sparse,bound}.o >"$dest/sizes.txt"
for route in dense skew sparse bound; do
    objdump -drC "$dest/$route.o" | sed -n '1,36p' >"$dest/$route.asm"
done
g++ "${flags[@]}" "$src/bench.cpp" "$dest"/{dense,skew,sparse,bound,handlers}.o \
    "$dest/out/libex2_fb0_x64.a" -pthread -lm -lz -o "$dest/bench"
g++ "${flags[@]}" "$src/buckets.cpp" "$dest/handlers.o" \
    "$dest/out/libex2_fb0_x64.a" -pthread -lm -lz -o "$dest/buckets"
