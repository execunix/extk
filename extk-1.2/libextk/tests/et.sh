#!/bin/bash
#
# Copyright (C) 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier:     GPL-2.0+
#

# Run under an X server, for example xvfb-run -a make test CONF_X11=y.
set -eu
binary=$(realpath "$1")
resources=$(realpath "$(dirname "$0")/../../appdemo/res")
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
echo 'appdemo2 widget tests passed'
