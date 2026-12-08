#!/bin/sh
#
# extkbldr regression test.
# usage: run.sh <extkbldr binary> <work dir>
# env:   CXX, CXXFLAGS, LINK (compiler, flags and libraries for the generated code; set by make test)
#
set -u

BIN=$1
WORK=$2
HERE=$(cd "$(dirname "$0")" && pwd)
DEMO=$HERE/../ui/demo.xml
FAILS=0

fail() {
    echo "FAIL: $*"
    FAILS=$((FAILS + 1))
}

rm -rf "$WORK"
mkdir -p "$WORK"

# 1. the sample document is clean
"$BIN" check "$DEMO" >/dev/null 2>&1 || fail "check $DEMO"

# 2. broken documents are rejected with the expected message and line
for f in "$HERE"/bad/*.xml; do
    expect=$(sed -n 's/.*expect: \(.*\) -->.*/\1/p' "$f" | head -n 1)
    if out=$("$BIN" check "$f" 2>&1); then
        fail "$(basename "$f") was accepted"
    elif ! printf '%s\n' "$out" | grep -qF -- "$expect"; then
        fail "$(basename "$f"): expected '$expect', got: $out"
    fi
done

# 3. headless render
"$BIN" render "$DEMO" -o "$WORK/demo.png" >/dev/null 2>&1 && [ -s "$WORK/demo.png" ] || fail "render"
"$BIN" render "$DEMO" -o "$WORK/x.png" --set nosuch.text=x >/dev/null 2>&1 && fail "--set accepted an unknown id"

# 4. code generation; a second run must keep the user stub
"$BIN" gen "$DEMO" -o "$WORK" >/dev/null 2>&1 || fail "gen"
echo "// user edit" >> "$WORK/demo.cpp"
"$BIN" gen "$DEMO" -o "$WORK" 2>&1 | grep -q "kept.*demo.cpp" || fail "second gen did not keep demo.cpp"
grep -q "// user edit" "$WORK/demo.cpp" || fail "user edit lost"

# 5. the generated code compiles, builds the tree and routes events
if [ -n "${CXX:-}" ]; then
    # shellcheck disable=SC2086
    if $CXX $CXXFLAGS -I"$WORK" "$WORK/demo_ui.cpp" "$WORK/demo.cpp" "$HERE/gen_main.cpp" $LINK -o "$WORK/gen_test"; then
        "$WORK/gen_test" "$(dirname "$DEMO")" "$WORK/gen.png" || fail "gen_test"
    else
        fail "generated code does not compile"
    fi
else
    echo "skip: CXX not set, generated code not compiled (use make test)"
fi

# 6. the widget gallery: check, render, generate + compile, and drive the widget input paths
GALLERY=$HERE/../ui/widgets.xml
"$BIN" check "$GALLERY" >/dev/null 2>&1 || fail "check $GALLERY"
"$BIN" render "$GALLERY" -o "$WORK/widgets.png" >/dev/null 2>&1 && [ -s "$WORK/widgets.png" ] || fail "render gallery"
mkdir -p "$WORK/gallery"
"$BIN" gen "$GALLERY" -o "$WORK/gallery" >/dev/null 2>&1 || fail "gen gallery"
if [ -n "${CXX:-}" ]; then
    # shellcheck disable=SC2086
    $CXX $CXXFLAGS -I"$WORK/gallery" -c "$WORK/gallery/widgets_ui.cpp" -o "$WORK/gallery/widgets_ui.o" ||
        fail "generated gallery code does not compile"
    # shellcheck disable=SC2086
    if $CXX $CXXFLAGS "$HERE/widgets_main.cpp" $LINK -o "$WORK/widgets_test"; then
        "$WORK/widgets_test" "$GALLERY" "$WORK/widgets_input.png" || fail "widgets_test"
    else
        fail "widgets_main.cpp does not compile"
    fi
fi

# 7. GUI builder: snapshot without a display, scripted editing session, generated app links
"$BIN" edit "$GALLERY" --snapshot "$WORK/editor_snapshot.png" --select btnOk >/dev/null 2>&1 &&
    [ -s "$WORK/editor_snapshot.png" ] || fail "edit --snapshot"
if [ -n "${CXX:-}" ]; then
    mkdir -p "$WORK/editor"
    # shellcheck disable=SC2086
    if $CXX $CXXFLAGS "$HERE/editor_main.cpp" "$HERE/../src/editor.cpp" "$HERE/../src/editwin.cpp" \
        "$HERE/../src/filedlg_posix.cpp" "$HERE/../src/filedlg_w32.cpp" $LINK \
        -o "$WORK/editor_test"; then
        "$WORK/editor_test" "$WORK/editor" || fail "editor_test"
        # the generated makefile builds the generated app
        make -s -C "$WORK/editor" -f panel.mk >/dev/null && [ -x "$WORK/editor/panel" ] ||
            fail "generated app does not build with panel.mk"
    else
        fail "editor_main.cpp does not compile"
    fi
fi

if [ "$FAILS" -eq 0 ]; then
    echo "extkbldr test: PASS"
    exit 0
fi
echo "extkbldr test: $FAILS failure(s)"
exit 1
