#!/bin/bash
#
# Copyright (C) 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier:     MPL-2.0
#

# Run under an X server, for example xvfb-run -a make test CONF_X11=y.
set -eu
binary=$(realpath "$1")
# The release binary omits dprint traces. Keep the input and capture checks in both builds.
debug_traces=${2:-y}
resources=$(realpath "$(dirname "$0")/../../../appdemo/res")
work=$(mktemp -d)
trap 'rm -r -- "$work"' EXIT
export LD_LIBRARY_PATH="$(dirname "$binary")${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
cp "$binary" "$work/demo.bin"
ln -s "$resources" "$work/res"
cd "$work"

run_demo() {
    printf 'user.name=John\n' > appdemo2.ini
    printf '%s\n' "$@" quit > commands
    if ! timeout 15s ./demo.bin < commands > demo.log 2>&1; then
        tail -60 demo.log >&2
        exit 1
    fi
}

expect_setting() {
    if ! grep -Fxq "$1" appdemo2.ini; then
        echo "Expected $1" >&2
        cat appdemo2.ini >&2
        tail -40 demo.log >&2
        exit 1
    fi
}

# Space opens the editor. Its trailing WM_CHAR belongs to the list button.
run_demo user 'key space' 'widget user_key_a' 'widget user_save' 'widget user_profiles_save' \
    settings 'widget settings_day' 'widget settings_korean' 'widget settings_save' \
    settings 'widget settings_night' 'widget settings_english' 'key esc' \
    list 'key end' 'key enter'
expect_setting users.0.name=Johna
expect_setting ui.theme=day
expect_setting ui.language=ko

# Enter on a keyboard button must activate the button and keep the editor open.
run_demo user 'key enter' 'widget focus user_key_a' 'key enter' \
    'widget user_save' 'widget user_profiles_save'
expect_setting users.0.name=Johna

# The same Space key in the text field must insert a space.
run_demo user 'key enter' 'key space' 'widget user_key_a' \
    'widget user_save' 'widget user_profiles_save'
expect_setting 'users.0.name=John a'

# Repeated keys start a new syllable. Shift supplies one tense consonant.
run_demo user 'key enter' 'widget user_mode_dubeolsik' 'widget user_key_g' 'widget user_key_k' \
    'widget user_key_r' 'widget user_key_r' 'widget user_key_y' 'widget user_save' 'widget user_profiles_save'
expect_setting 'users.0.name=John학교'
run_demo user 'key enter' 'widget user_mode_dubeolsik' 'widget user_key_g' 'widget user_key_k' \
    'widget user_key_shift' 'widget user_key_r' 'widget user_key_y' 'widget user_save' 'widget user_profiles_save'
expect_setting 'users.0.name=John하꾜'

# Command payloads survive the GUI queue intact, including paths longer than 63 bytes.
path255=$(printf '%0255d' 0)
run_demo 'dp msg 0' 'dp cbtrk 0' 'dp' "widget $path255" "widget ${path255}0" \
    'widget PageWidgets/btn_inc'
expect_setting dp_msg=0
expect_setting dp_cbtrk=0
grep -Fq "widget: target $path255 not found" demo.log
grep -Fq 'widget: expected a path of 1 to 255 bytes' demo.log
grep -Fq 'message: WM_APP_WIDGET_COMMAND' demo.log
grep -Eq 'cbtrk: .*widget=btn_inc type=Ex_CbActivate' demo.log
# Pipe input pauses until the GUI finishes each read. Check the exact order
# across multiple reads, including a command terminated only by EOF.
printf 'widget probe_%03d\n' {1..96} > commands
printf 'quit' >> commands
printf 'widget: target probe_%03d not found\n' {1..96} > expected
if ! cat commands | timeout 15s ./demo.bin > demo.log 2>&1; then
    tail -60 demo.log >&2
    exit 1
fi
grep -oE 'widget: target probe_[0-9]+ not found' demo.log > actual
diff -u expected actual
# Escape removes the filter during its own callback. Reuse more than a full
# filter pool to detect leaked slots or stale registrations.
cycles=('dp cbtrk 0')
for ((i = 0; i < 24; ++i)); do
    cycles+=('widget input_filter' 'key esc')
done
run_demo "${cycles[@]}" 'widget btn_inc'
test "$(grep -c 'cbtrk: WgtPageWidgets::onInputFilter .*WM_KEYDOWN' demo.log)" -eq 24
grep -Eq 'cbtrk: .*widget=btn_inc type=Ex_CbActivate' demo.log
# Stop the worker-driven animation, return to its page and resume it before exit.
run_demo 'page 1' 'widget PageAnim/btn_faster' 'widget PageAnim/btn_run' \
    'capture paused robot.png' 'page 2' 'page 1' 'capture restored robot.png' \
    'widget PageAnim/btn_run' 'widget PageAnim/btn_slower'
test -s 'paused robot.png'
test -s 'restored robot.png'
if grep -Fq 'widget: target' demo.log; then
    tail -40 demo.log >&2
    exit 1
fi
# Named, decimal, and hexadecimal keys agree. Invalid keys must not post WM_KEYDOWN.
printf '%s\n' 'key down' 'key 40' 'key 0x28' 'key 0X28' 'key 0x' 'key 40x' \
    'key 4294967296' 'key -1' 'key bogus' quit > commands
timeout 15s ./demo.bin --record keys.log < commands > demo.log 2>&1
test "$(awk '$2 == "key_down" { print $3 }' keys.log)" = "$(printf '%s\n' 40 40 40 40)"

# Opening a recording fails after the window starts its main-thread timer.
# The early exit must tear the window down and return the normal error code.
status=0
timeout 15s ./demo.bin --record missing/events </dev/null > demo.log 2>&1 || status=$?
test "$status" -eq 1
grep -Fq 'missing/events' demo.log
if [[ $debug_traces == y ]]; then
    grep -Fq 'onDestroyed(appdemo2)' demo.log
fi
# Wait for a real frame before measuring. Move the marker again before it
# fades, pause the robot, then let the clock and marker run independently.
printf 'user.name=John\n' > appdemo2.ini
if ! {
    printf '%s\n' 'dp fps 0' 'page 1' 'click 300 200' 'capture ready.png'
    for ((i = 0; i < 300; ++i)); do
        [[ -s ready.png ]] && break
        sleep 0.02
    done
    sleep 0.55
    printf '%s\n' enum 'widget PageAnim/btn_faster' 'click 330 200'
    sleep 0.25
    printf '%s\n' 'widget PageAnim/btn_run'
    sleep 0.35
    printf '%s\n' enum
    sleep 0.65
    printf '%s\n' enum quit
} | timeout 15s ./demo.bin > demo.log 2>&1; then
    tail -60 demo.log >&2
    exit 1
fi
test -s ready.png
grep -Fq '[*] cursor_feedback 284,184-32x32' demo.log
grep -Fq '[*] cursor_feedback 314,184-32x32' demo.log
grep -Fq '[ ] cursor_feedback 314,184-32x32' demo.log
if [[ $debug_traces == y ]]; then
    grep -Eq 'onFlush: clip [0-9]+,0-200x44' demo.log
fi
awk '/^enum:.* robot / { if (++n == 2) paused = $0; if (n == 3 && $0 == paused) same = 1 }
     END { exit !same }' demo.log
echo 'appdemo2 widget tests passed'
