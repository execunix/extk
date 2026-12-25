#!/bin/bash
#
# Copyright (C) 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier:     GPL-2.0+
#
# Optional integration test. Pass the X11 extkbldr binary built for this host.
set -eu
binary=$(realpath "${1:?usage: x11_ibus.sh <extkbldr binary>}")
test -x "$binary"
for tool in Xvfb xvfb-run xauth xprop xwininfo dbus-run-session ibus-daemon ibus xdotool; do
    command -v "$tool" >/dev/null || { echo "Missing dependency: $tool" >&2; exit 1; }
done

work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
export HOME="$work" XDG_CONFIG_HOME="$work/config" XDG_CACHE_HOME="$work/cache"
export XDG_RUNTIME_DIR="$work/run" XDG_DATA_HOME="$work/data" GSETTINGS_BACKEND=memory
export IBUS_ADDRESS="unix:path=$work/run/ibus" XMODIFIERS=@im=ibus LC_ALL=C.UTF-8
unset DBUS_SESSION_BUS_ADDRESS WAYLAND_DISPLAY SESSION_MANAGER
mkdir -m 700 "$XDG_RUNTIME_DIR"
if ! timeout 45s xvfb-run -a -s '-screen 0 1680x1050x24' dbus-run-session -- bash -eu -s "$binary" \
        > "$work/test.log" 2>&1 <<'RUN'
config=()
for path in /usr/libexec/ibus-memconf /usr/lib/ibus/ibus-memconf /usr/lib/ibus-memconf; do
    if [ -x "$path" ]; then config=(--config "$path"); break; fi
done
ibus-daemon --xim --address="$IBUS_ADDRESS" --panel disable --emoji-extension disable "${config[@]}" &
daemon=$!
cleanup() {
    if [ -n "${editor:-}" ]; then kill "$editor" 2>/dev/null || :; fi
    kill "$daemon" 2>/dev/null || :
}
trap cleanup EXIT
for attempt in {1..60}; do
    if xprop -root XIM_SERVERS | grep -q '@server=ibus'; then break; fi
    sleep .1
done
xprop -root XIM_SERVERS | grep -q '@server=ibus'
ibus engine hangul || { echo "Install the IBus Hangul engine" >&2; exit 1; }

file="$HOME/문서.txt"
: > "$file"
"$1" edit "$file" --text &
editor=$!
window=
for attempt in {1..80}; do
    window=$(xdotool search --onlyvisible --name '^extkbldr' 2>/dev/null | head -1)
    if [ -n "$window" ]; then break; fi
    sleep .1
done
xdotool windowfocus --sync "$window"
sleep .4
xdotool key --delay 100 shift+space

check_save() {
    printf '%s' "$1" > "$HOME/expected"
    sleep .3
    xdotool key --delay 90 ctrl+s
    for attempt in {1..30}; do
        if cmp -s "$HOME/expected" "$file"; then return 0; fi
        sleep .1
    done
    diff -u "$HOME/expected" "$file"
}

# A pending syllable must reach the buffer before the forwarded space or Return.
xdotool key --delay 20 g k r r y space g k s r m f Return g k r r y space g k s r m f space
expected=$'학교 한글\n학교 한글 '
check_save "$expected"

# Delete all three strokes of a preedit. Insert a marker so that a missed
# Ctrl+S cannot leave the previous file looking like a passing result.
xdotool key --delay 60 g k r BackSpace BackSpace BackSpace 1
check_save "${expected}1"

# IBus may send a final XIM commit after the native window loses focus.
xdotool key --delay 60 g k r
sleep .3
root=$(xwininfo -root -int | awk '/Window id:/ {print $4}')
xdotool windowfocus "$root"
sleep .3
xdotool windowfocus --sync "$window"
sleep .3
xdotool key 2
check_save "${expected}12"
RUN
then
    cat "$work/test.log" >&2
    exit 1
fi
echo "x11_ibus: Hangul commit order, backspace and focus cancellation passed"
