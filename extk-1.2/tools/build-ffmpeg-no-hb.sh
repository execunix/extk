#!/usr/bin/env bash
#
# Copyleft 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MPL-2.0
#
# Linux local-file playback for appcai. Keep the distribution's FFmpeg intact.
set -euo pipefail

if [[ $# -lt 2 || $# -gt 3 || ( $# == 3 && $3 != --disable-x86asm ) ]]; then
    echo "usage: bash $0 FFMPEG_SOURCE NEW_PREFIX [--disable-x86asm]" >&2
    exit 2
fi
src=$(cd -- "$1" && pwd -P)
here=$(cd -- "$(dirname -- "$0")" && pwd -P)
if [[ ! -x "$src/configure" || ! -f "$src/libavformat/avformat.h" ]]; then
    echo "FFmpeg release sources with configure required" >&2
    exit 2
fi
mkdir -- "$2"
prefix=$(cd -- "$2" && pwd -P)
build=$(mktemp -d "$prefix/build.XXXXXXXX")
trap 'rm -rf -- "$build"' EXIT
cd "$build"

# Some older releases predate the libharfbuzz configure option.
args=()
if grep -q -- '--enable-libharfbuzz' "$src/configure"; then
    args+=(--disable-libharfbuzz)
fi
if [[ $# == 3 ]]; then args+=("$3"); fi
# Include the Y4M and PPM files used by the appcai regression tests.
"$src/configure" --prefix="$prefix" --libdir="$prefix/lib" --enable-shared --disable-static \
    --disable-autodetect --disable-doc --disable-programs --disable-debug \
    --disable-avdevice --disable-avfilter --disable-postproc --disable-network \
    --disable-librsvg --disable-libfontconfig --disable-libfreetype --disable-everything \
    --enable-protocol=file \
    --enable-demuxer=mov,matroska,avi,mpegts,mpegps,h264,hevc,mjpeg,image2,image_ppm_pipe,image_jpeg_pipe,yuv4mpegpipe \
    --enable-parser=h264,hevc,mpeg4video,mpegvideo,vp8,vp9,mjpeg,pnm,aac,aac_latm,ac3,mpegaudio,opus,vorbis \
    --enable-decoder=h264,hevc,mpeg4,mpeg2video,mpeg1video,vp8,vp9,mjpeg,rawvideo,ppm \
    --enable-decoder=aac,aac_latm,ac3,mp2,mp3,opus,vorbis,pcm_s16le,pcm_s16be,pcm_u8 \
    "${args[@]}"
make -j"${JOBS:-4}"
make install
cd "$prefix"

libs=(lib/lib{avformat,avcodec,avutil,swscale,swresample}.so)
for lib in "${libs[@]}"; do
    test -s "$lib"
    test -s "lib/pkgconfig/$(basename "$lib" .so).pc"
done
python3 -B "$here/check-text-deps.py" -L "$prefix/lib" "${libs[@]}"
printf 'FFmpeg built in %s\n' "$prefix"
