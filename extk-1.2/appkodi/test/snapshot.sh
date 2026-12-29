#!/bin/sh
#
# Copyleft 2026 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MIT
#
# Renders every appkodi window without a display, using generated sample media.
# usage: sh test/snapshot.sh <appkodi binary> <output dir>
#
#   <output dir>/media      sample library (WAV tones, PNG pictures, cover art, dummy videos)
#   <output dir>/appkodi.ini settings pointing at the sample library
#   <output dir>/*.png      one image per window
#
set -e
BIN=$1
OUT=$2
[ -n "$BIN" ] && [ -n "$OUT" ] || { echo "usage: $0 <appkodi binary> <output dir>"; exit 2; }
HERE=$(cd "$(dirname "$0")" && pwd)

rm -rf "$OUT"
mkdir -p "$OUT"
OUT=$(cd "$OUT" && pwd)
python3 "$HERE/mkmedia.py" "$OUT/media"

cat > "$OUT/appkodi.ini" <<EOF
player=auto
volume=80
slideshow=5
source.video=$OUT/media/Videos
source.music=$OUT/media/Music
source.pictures=$OUT/media/Pictures
EOF

# HOME=OUT: paths show as ~/media/... in the images
HOME="$OUT" "$BIN" --skin "$HERE/../skin" --config "$OUT/appkodi.ini" --snapshot "$OUT"
echo "snapshot: OK ($OUT)"
