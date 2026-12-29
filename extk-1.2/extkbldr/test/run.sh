#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
#
# extkbldr regression test.
# usage: run.sh <extkbldr binary> <work dir>
# env:   CXX, CXXFLAGS, LINK (compiler, flags and libraries for the generated code; set by make test)
#        TEST_BUILD_RUN=y to exercise the Linux X11 project build-and-run command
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

check_template_notice() {
    for file do
        # Compare the complete grant, including its copyright notice.
        sed -n '/MIT License$/,/SOFTWARE[.]$/p' "$file" | sed -E 's@^(//|#) ?@@' |
            cmp -s - "$HERE/../../../LICENSE-MIT" || fail "MIT notice mismatch in $file"
    done
}

check_guard() {
    guard="__${2}_h__"
    grep -Fxq "#ifndef $guard" "$1" && grep -Fxq "#define $guard" "$1" &&
        grep -Fxq "#endif//$guard" "$1" || fail "missing include guard $guard in $1"
}

# Exercise what a user gets by running make in the generated directory.
# In particular, don't let the builder test's -I paths or OUTDIR mask missing defaults.
app_make() (
    unset MAKEFLAGS GNUMAKEFLAGS MFLAGS MAKEOVERRIDES MAKEFILES MAKELEVEL
    unset EXTK OUTDIR CONF MACH RELEASE_BUILD CXXFLAGS CPPFLAGS
    make "$@"
)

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
"$BIN" render "$DEMO" -o "$WORK/label.png" --set title.src=photo --set title.fit=stretch >/dev/null 2>&1 &&
    [ -s "$WORK/label.png" ] || fail "render inherited Label image properties"
cmp -s "$WORK/demo.png" "$WORK/label.png" && fail "Label image has no effect"
"$BIN" render "$DEMO" -o "$WORK/x.png" --set nosuch.text=x >/dev/null 2>&1 && fail "--set accepted an unknown id"

# 4. code generation; a second run must keep the user stub
"$BIN" gen "$DEMO" -o "$WORK" >/dev/null 2>&1 || fail "gen"
check_guard "$WORK/demo_ui.h" demo_ui
check_guard "$WORK/demo.h" demo
check_template_notice "$WORK/demo_ui.h" "$WORK/demo_ui.cpp" "$WORK/demo.h" "$WORK/demo.cpp"
echo "// user edit" >> "$WORK/demo.cpp"
"$BIN" gen "$DEMO" -o "$WORK" 2>&1 | grep -q "kept.*demo.cpp" || fail "second gen did not keep demo.cpp"
grep -q "// user edit" "$WORK/demo.cpp" || fail "user edit lost"

# A screen's stub files can have the exact names of another screen's generated files.
collision="$WORK/collision"
"$BIN" gen "$DEMO" --name panel_ui -o "$collision" >/dev/null || fail "generate panel_ui"
printf '%s\n' '// keep my code' >> "$collision/panel_ui.cpp"
cp "$collision/panel_ui.cpp" "$collision/original.cpp"
if "$BIN" gen "$DEMO" --name panel -o "$collision" > "$collision/conflict.log" 2>&1; then
    fail "generated files replaced another screen's user files"
fi
grep -q "output conflict" "$collision/conflict.log" &&
    cmp -s "$collision/original.cpp" "$collision/panel_ui.cpp" && [ ! -e "$collision/panel.h" ] ||
    fail "generation conflict did not preserve all files"

# Renaming and removing events keeps their implementations and updates the
# generated declarations. Adding an old name again must not duplicate a method.
events="$WORK/events"
mkdir -p "$events"
for handler in onRun onStart '' onRun; do
    click=
    if [ -n "$handler" ]; then click="onClick=\"$handler\""; fi
    echo "<Screen w=\"80\" h=\"60\"><Button w=\"60\" h=\"30\" $click/></Screen>" > "$events/form.xml"
    "$BIN" gen "$events/form.xml" -o "$events" >/dev/null || fail "sync handler $handler"
    if [ -n "${CXX:-}" ]; then
        # shellcheck disable=SC2086
        $CXX $CXXFLAGS -fsyntax-only "$events/form.cpp" || fail "invalid override after changing to $handler"
    fi
    if [ -e "$events/edited" ]; then
        grep -q '// custom' "$events/form.cpp" || fail "lost user handler code"
    else
        echo '// custom' >> "$events/form.cpp"
        touch "$events/edited"
    fi
done
[ "$(grep -c 'Form::onRun(' "$events/form.cpp")" = 1 ] &&
    grep -q 'void onRun(.*) override;' "$events/form.h" &&
    grep -q 'void onStart(.*);' "$events/form.h" &&
    grep -q 'Form::onStart(' "$events/form.cpp" || fail "event history was lost"

# A copied tool should use its adjacent public headers, even with the original tree present.
copy_root="$(cd "$WORK" && pwd)/copy tree"
mkdir -p "$copy_root/out/dbg" "$copy_root/out/rel" "$copy_root/libex2/extk" "$copy_root/libex2/exux"
touch "$copy_root/libex2/extk/extk2.h" "$copy_root/libex2/exux/exbuilder.h"
for variant in dbg rel; do
    tool="$copy_root/out/$variant/extkbldr"
    cp "$BIN" "$tool"
    "$tool" gen "$DEMO" --main -o "$copy_root/generated/$variant" >/dev/null &&
        grep -Fxq "EXTK ?= $copy_root" "$copy_root/generated/$variant/demo.mk" ||
        fail "relocated builder in out/$variant did not discover its own toolkit"
done
if "$BIN" gen "$DEMO" -o "$WORK/demo.cpp" >"$WORK/invalid-dir.log" 2>&1; then
    fail "gen accepted an existing file as its output directory"
fi
grep -q "// user edit" "$WORK/demo.cpp" || fail "gen damaged an existing file"

# 5. the generated code compiles, builds the tree and routes events
if [ -n "${CXX:-}" ]; then
    "$BIN" gen "$HERE/selection.xml" -o "$WORK" >/dev/null || fail "generate ListBox selection fixture"
    "$BIN" render "$HERE/selection.xml" --set list.id=renamed --set renamed.selected=5 \
        -o "$WORK/renamed.png" >/dev/null 2>&1 || fail "use the updated id in the next --set"
    # shellcheck disable=SC2086
    if $CXX $CXXFLAGS -I"$WORK" "$WORK/demo_ui.cpp" "$WORK/demo.cpp" "$WORK/selection_ui.cpp" \
        "$HERE/gen_main.cpp" $LINK -o "$WORK/gen_test"; then
        "$WORK/gen_test" "$(dirname "$DEMO")" "$WORK/gen.png" "$HERE/selection.xml" || fail "gen_test"
    else
        fail "generated code does not compile"
    fi
    # A valid user class can have the same name as the generated GUI entry.
    # shellcheck disable=SC2086
    "$BIN" gen "$DEMO" --main --class runWindow -o "$WORK/entry" >/dev/null &&
        $CXX $CXXFLAGS -fsyntax-only "$WORK/entry/demo_main.cpp" ||
        fail "generated GUI entry hides the requested class"
    check_template_notice "$WORK/entry/demo_main.cpp" "$WORK/entry/demo.mk"
else
    echo "skip: CXX not set, generated code not compiled (use make test)"
fi

# 6. the widget gallery: check, render, generate + compile, and drive the widget input paths
GALLERY=$HERE/../ui/widgets.xml
"$BIN" check "$GALLERY" >/dev/null 2>&1 || fail "check $GALLERY"
"$BIN" render "$GALLERY" -o "$WORK/widgets.png" >/dev/null 2>&1 && [ -s "$WORK/widgets.png" ] || fail "render gallery"
"$BIN" gen "$GALLERY" -o "$WORK/gallery" >/dev/null 2>&1 || fail "gen gallery"
if [ -n "${CXX:-}" ]; then
    # shellcheck disable=SC2086
    if $CXX $CXXFLAGS -I"$WORK/gallery" "$WORK/gallery/widgets_ui.cpp" "$HERE/widgets_main.cpp" $LINK -o "$WORK/widgets_test"; then
        "$WORK/widgets_test" "$GALLERY" "$WORK/widgets_input.png" || fail "widgets_test"
        cmp -s "$WORK/widgets.png" "$WORK/widgets_input.png.generated.png" ||
            fail "generated gallery differs from the XML rendering"
    else
        fail "widgets_main.cpp does not compile"
    fi
fi

# 7. GUI builder: snapshot without a display, scripted editing session, generated app links
"$BIN" edit "$GALLERY" --snapshot "$WORK/editor_snapshot.png" --select btnOk >/dev/null 2>&1 &&
    [ -s "$WORK/editor_snapshot.png" ] || fail "edit --snapshot"
(
    tool="$(cd "$(dirname "$BIN")" && pwd)/$(basename "$BIN")"
    cd "$WORK" || exit 1
    echo 'int main() {}' > check
    "$tool" check "$DEMO" >/dev/null &&
        "$tool" ./check --view files --snapshot source.png >/dev/null && [ -s source.png ]
) || fail "command precedence and direct text file editing"
if [ -n "${CXX:-}" ]; then
    mkdir -p "$WORK/editor"
    for test in workfiles texteditor filedlg; do
        extra=
        case "$test" in
            texteditor) extra="$HERE/../src/texteditor.cpp" ;;
            filedlg) extra="$HERE/../src/filedlg_posix.cpp" ;;
        esac
        # shellcheck disable=SC2086
        if $CXX $CXXFLAGS "$HERE/${test}_test.cpp" "$HERE/../src/workfiles.cpp" ${extra:+"$extra"} $LINK -o "$WORK/${test}_test"; then
            "$WORK/${test}_test" "$WORK/$test" || fail "${test}_test"
        else
            fail "${test}_test.cpp does not compile"
        fi
    done
    # shellcheck disable=SC2086
    if $CXX $CXXFLAGS "$HERE/editor_main.cpp" "$HERE/../src/editor.cpp" "$HERE/../src/editwin.cpp" \
        "$HERE/../src/filedlg_posix.cpp" "$HERE/../src/filedlg_w32.cpp" "$HERE/../src/projectgen.cpp" \
        "$HERE/../src/editoricon.cpp" "$HERE/../src/workbench.cpp" "$HERE/../src/workfiles.cpp" "$HERE/../src/texteditor.cpp" \
        "$HERE/../src/projectbuild.cpp" $LINK \
        -o "$WORK/editor_test"; then
        "$WORK/editor_test" "$WORK/editor" || fail "editor_test"
        # the generated makefile builds the generated app
        app_make -s -C "$WORK/editor" -f panel.mk >/dev/null && [ -x "$WORK/editor/panel" ] ||
            fail "generated app does not build with panel.mk"
    else
        fail "editor_main.cpp does not compile"
    fi
fi

# A CLI-generated screen also gets a standalone makefile. With --no-stub it
# must build without either user stub file, and re-generation must preserve edits.
screen_out="$WORK/generated/screen app"
screen_name="simple 화면"
"$BIN" gen "$DEMO" -o "$screen_out" --main --no-stub --name "$screen_name" >/dev/null &&
    [ -s "$screen_out/$screen_name.mk" ] && [ ! -e "$screen_out/$screen_name.cpp" ] ||
    fail "screen --main --no-stub did not create its makefile"
printf '%s\n' '# user make rules' >>"$screen_out/$screen_name.mk"
"$BIN" gen "$DEMO" -o "$screen_out" --main --no-stub --name "$screen_name" >/dev/null &&
    grep -qF '# user make rules' "$screen_out/$screen_name.mk" || fail "screen makefile was replaced"
if [ -n "${CXX:-}" ]; then
    app_make -s -C "$screen_out" -f "$screen_name.mk" >/dev/null && [ -x "$screen_out/$screen_name" ] ||
        fail "CLI-generated app does not build with $screen_name.mk"
    screen_make() {
        app_make -C "$screen_out" -f "$screen_name.mk" "$@"
    }
    screen_make -q || fail "an unchanged generated app is stale"
    printf '\n#include "indirect.h"\n' >>"$screen_out/${screen_name}_main.cpp"
    echo '#include "leaf.h"' >"$screen_out/indirect.h"
    echo '// original' >"$screen_out/leaf.h"
    screen_make -s > /dev/null || fail "generated app with a local header"
    echo '// modified' >>"$screen_out/leaf.h"
    screen_make -q
    [ "$?" -eq 1 ] || fail "generated app missed an indirect header change"
    screen_make >"$WORK/header.log" &&
        [ "$(grep -c ' -c ' "$WORK/header.log")" = 1 ] &&
        grep -Fq "${screen_name}_main.cpp" "$WORK/header.log" ||
        fail "indirect header change did not recompile just the main file"
    screen_make -q || fail "an unchanged header still triggers a build"
    screen_make -n LDFLAGS=-Wl,--as-needed >"$WORK/relink.log" &&
        grep -Fq -- '-Wl,--as-needed' "$WORK/relink.log" &&
        ! grep -q ' -c ' "$WORK/relink.log" || fail "link options recompiled the generated app"
    screen_make -q CPPFLAGS=-DEX_GENERATED_TEST
    [ "$?" -eq 1 ] || fail "generated app missed a compiler option change"
    # User settings can follow the generated rules. The recorded command,
    # rebuild decision and ABI check must see the same values as the recipe.
    echo 'CPPFLAGS += -DEX_LATE_OPTION' >>"$screen_out/$screen_name.mk"
    screen_make >"$WORK/late-compile.log" &&
        [ "$(grep -c -- '-DEX_LATE_OPTION .* -c ' "$WORK/late-compile.log")" = 2 ] &&
        grep -Fq -- '-DEX_LATE_OPTION' "$screen_out/.$screen_name.compile" &&
        screen_make -q || fail "appended compiler option missing from build or stamp"
    echo 'LDFLAGS += -Wl,--as-needed' >>"$screen_out/$screen_name.mk"
    screen_make >"$WORK/late-link.log" &&
        grep -Fq -- '-Wl,--as-needed' "$WORK/late-link.log" &&
        ! grep -q ' -c ' "$WORK/late-link.log" &&
        screen_make -q || fail "appended linker option did not relink exactly once"
    screen_make -s clean && [ ! -e "$screen_out/$screen_name" ] &&
        [ ! -e "$screen_out/${screen_name}_main.cpp.o" ] &&
        [ ! -e "$screen_out/${screen_name}_main.cpp.o.d" ] &&
        [ -f "$screen_out/${screen_name}_main.cpp" ] || fail "generated clean did not preserve sources"

fi

# 8. project manifest, editor snapshot, and a compiled app with declarative modal links.
PROJECT=$HERE/../ui/settings-project/settings-demo.xml
mkdir -p "$WORK/project"
"$BIN" check "$PROJECT" >/dev/null || fail "check project"
"$BIN" render "$PROJECT" -o "$WORK/project/startup.png" >/dev/null &&
    [ -s "$WORK/project/startup.png" ] || fail "render project startup"
mkdir -p "$WORK/project/diagnostics"
cat > "$WORK/project/diagnostics/project.xml" <<'XML'
<Project startup="main">
  <Window id="main" file="main.xml"/>
  <Dialog id="optional" file="dialog.xml"/>
</Project>
XML
cat > "$WORK/project/diagnostics/main.xml" <<'XML'
<Screen w="100" h="80">
  <Resources><Image id="invalid" file="invalid.png"/></Resources>
  <Image x="0" y="0" w="20" h="20" src="invalid"/>
</Screen>
XML
printf '%s\n' '<Screen w="80" h="60"/>' > "$WORK/project/diagnostics/dialog.xml"
printf '%s\n' 'not an image' > "$WORK/project/diagnostics/invalid.png"
if "$BIN" render "$WORK/project/diagnostics/project.xml" -o "$WORK/project/diagnostics.png" \
    > "$WORK/project/render-diagnostics.log" 2>&1; then
    [ -s "$WORK/project/diagnostics.png" ] &&
        grep -Eq "main.xml:[0-9]+: warning: cannot load image '.*invalid.png'" "$WORK/project/render-diagnostics.log" ||
        fail "project render did not preserve the resource path in its diagnostics"
else
    fail "optional broken project image unexpectedly stopped rendering"
fi
"$BIN" edit "$PROJECT" --snapshot "$WORK/project/editor.png" --select btnSettings >/dev/null &&
    [ -s "$WORK/project/editor.png" ] || fail "edit project snapshot"
"$BIN" gen "$PROJECT" -o "$WORK/project" --name settings_demo --main >/dev/null || fail "gen project"
check_guard "$WORK/project/settings_demo_project.h" settings_demo_project
check_template_notice "$WORK/project/settings_demo_project.h" "$WORK/project/settings_demo_project.cpp" \
    "$WORK/project/settings_demo_main.cpp" "$WORK/project/settings_demo.mk"
if [ -n "${CXX:-}" ]; then
    echo "// user project logic" >> "$WORK/project/settings_demo_main.cpp"
    "$BIN" gen "$PROJECT" -o "$WORK/project" --name settings_demo --main >/dev/null || fail "regenerate project"
    grep -q "// user project logic" "$WORK/project/settings_demo_main.cpp" || fail "project user main overwritten"
    app_make -s -C "$WORK/project" -f settings_demo.mk >/dev/null && [ -x "$WORK/project/settings_demo" ] ||
        fail "generated project launcher does not build"
    # shellcheck disable=SC2086
    if $CXX $CXXFLAGS -I"$WORK/project" "$HERE/project_main.cpp" "$WORK/project/settings_demo_project.cpp" \
        $LINK -o "$WORK/project/project_test"; then
        "$WORK/project/project_test" "$WORK/project/dialog.png" || fail "project runtime links"
    else
        fail "generated project data does not compile"
    fi
fi

# 9. The shared project build workflow. Keep the output path with spaces to
# exercise the real C++/make invocation with no native window or DISPLAY.
if [ "${TEST_BUILD_RUN:-n}" = y ]; then
    build_run_out="$WORK/build run output"
    build_run_base="$build_run_out/settings-demo"
    build_run_main="${build_run_base}_main.cpp"
    build_run_mk="$build_run_base.mk"
    build_run_stage() {
        case "$1" in
            validate) pattern='validat(e|ing|ion)' ;;
            generate) pattern='(validate and )?generat(e|ing|ion)' ;;
            build) pattern='build(ing)?' ;;
            run) pattern='run(ning)?' ;;
        esac
        grep -Eiq "^build-run: (stage )?$pattern([^[:alnum:]_]|$)" "$2"
    }
    build_run_log() {
        sed -n 's/^build-run: log //p' "$1" | tail -n 1
    }

    DISPLAY= "$BIN" build-run "$PROJECT" -o "$build_run_out" --build-only >"$WORK/build-run-first.log" 2>&1
    rc=$?
    if [ "$rc" -ne 0 ] || [ ! -x "$build_run_base" ]; then
        fail "build-run --build-only returned $rc or did not create an executable (see $WORK/build-run-first.log)"
    else
        for stage in validate generate build; do
            build_run_stage "$stage" "$WORK/build-run-first.log" || fail "build-run did not report $stage"
        done
        if build_run_stage run "$WORK/build-run-first.log"; then
            fail "build-run --build-only entered the run stage"
        fi
        first_job_log=$(build_run_log "$WORK/build-run-first.log")
        [ -n "$first_job_log" ] && [ -f "$first_job_log" ] || fail "build-run did not report a written job log"
        printf '%s\n' '// extkbldr user project logic' >>"$build_run_main"
        printf '%s\n' '# extkbldr user make rules' >>"$build_run_mk"
        cp "$build_run_main" "$WORK/build-run-user.cpp"
        cp "$build_run_mk" "$WORK/build-run-user.mk"
        DISPLAY= "$BIN" build-run "$PROJECT" -o "$build_run_out" --build-only >"$WORK/build-run-repeat.log" 2>&1 ||
            fail "repeat build-run --build-only (see $WORK/build-run-repeat.log)"
        second_job_log=$(build_run_log "$WORK/build-run-repeat.log")
        [ -n "$second_job_log" ] && [ "$second_job_log" != "$first_job_log" ] && [ -f "$second_job_log" ] ||
            fail "repeated build-run did not write a distinct job log"
        cmp -s "$build_run_main" "$WORK/build-run-user.cpp" || fail "build-run overwrote the user entry point"
        cmp -s "$build_run_mk" "$WORK/build-run-user.mk" || fail "build-run overwrote the user makefile"

        # Replace user code with a real executable that records a launch, then
        # exits with a distinctive nonzero code. No GUI process needs to start.
        cat >"$build_run_main" <<'CPP'
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>

int main(int argc, char* argv[]) {
    if (std::getchar() != EOF || std::ferror(stdin)) return 35;
    const char* marker = std::getenv("EXTK_TEST_LAUNCH_MARKER");
    if (marker == nullptr) return 36;
    std::ofstream observed(marker);
    observed << std::filesystem::current_path().u8string() << '\n';
    for (int i = 0; i < argc; ++i) observed << argv[i] << '\n';
    observed.close();
    return observed ? 37 : 36;
}
CPP
        work_absolute=$(cd "$WORK" && pwd -P)
        launched="$work_absolute/build-run-launched.txt"
        DISPLAY= EXTK_TEST_LAUNCH_MARKER="$launched" "$BIN" build-run "$PROJECT" -o "$build_run_out" \
            <"$WORK/build-run-user.cpp" >"$WORK/build-run-launch.log" 2>&1
        rc=$?
        if [ "$rc" -ne 37 ] || [ ! -s "$launched" ]; then
            fail "build-run did not launch the saved main or pass through its exit status (returned $rc)"
        else
            build_run_stage run "$WORK/build-run-launch.log" || fail "build-run did not report the run stage"
            [ "$(sed -n '1p' "$launched")" = "$work_absolute/build run output" ] &&
                [ "$(realpath "$(sed -n '2p' "$launched")")" = "$work_absolute/build run output/settings-demo" ] &&
                [ "$(wc -l <"$launched")" -eq 2 ] ||
                fail "build-run did not set the executable path, argv or working directory"
        fi

        printf '%s\n' '#error extkbldr regression intentional compile failure' >>"$build_run_main"
        stale="$work_absolute/build-run-stale-launched.txt"
        DISPLAY= MAKEFLAGS=-n GNUMAKEFLAGS=-i EXTK_TEST_LAUNCH_MARKER="$stale" \
            "$BIN" build-run "$PROJECT" -o "$build_run_out" \
            >"$WORK/build-run-bad-build.log" 2>&1
        rc=$?
        [ "$rc" -eq 1 ] && build_run_stage build "$WORK/build-run-bad-build.log" ||
            fail "malformed user main did not fail at build with inherited make flags (returned $rc)"
        grep -qF 'extkbldr regression intentional compile failure' "$WORK/build-run-bad-build.log" ||
            fail "build-run did not show the compiler diagnostic"
        [ ! -e "$stale" ] || fail "build-run launched the previous executable after compilation failed"
        grep -qF '#error extkbldr regression intentional compile failure' "$build_run_main" ||
            fail "build-run replaced the malformed user main"
    fi

    named_out="$WORK/build-run-named"
    "$BIN" gen "$PROJECT" -o "$named_out" --main --name preferred --class CustomApp >/dev/null ||
        fail "could not generate a named project"
    printf '%s\n' '// custom entry point' >>"$named_out/preferred_main.cpp"
    printf '%s\n' '# custom rules' >>"$named_out/preferred.mk"
    DISPLAY= "$BIN" build-run "$PROJECT" --name preferred --class CustomApp -o "$named_out" --build-only \
        >"$WORK/build-run-named.log" 2>&1 &&
        [ -x "$named_out/preferred" ] && [ ! -e "$named_out/settings-demo" ] &&
        grep -qF 'struct CustomApp' "$named_out/preferred_project.h" &&
        grep -qF '// custom entry point' "$named_out/preferred_main.cpp" &&
        grep -qF '# custom rules' "$named_out/preferred.mk" ||
        fail "build-run did not reuse the named app (see $WORK/build-run-named.log)"

    # Standalone make should treat newer toolkit archives as dependencies. Use
    # synthetic timestamps and fake archives so the test never modifies the real libraries.
    dependency_out="$WORK/build-run-dependencies"
    dependency_extk="$(cd "$WORK" && pwd)/toolkit archives"
    mkdir -p "$dependency_out" "$dependency_extk/appcommon" "$dependency_extk/out/dbg" "$dependency_extk/out/rel"
    cp "$named_out/preferred.mk" "$dependency_out"
    touch -t 202001010000 "$dependency_extk/appcommon/appcr.cpp" "$dependency_out/preferred_project.cpp" "$dependency_out/preferred_project.h" \
        "$dependency_out/preferred_main.cpp"
    touch -t 202001020000 "$dependency_out/preferred"
    touch -t 202001030000 "$dependency_extk/out/dbg/libextk_x11_x64.a" "$dependency_extk/out/dbg/libex2_x11_x64.a"
    app_make -q -C "$dependency_out" -f preferred.mk EXTK="$dependency_extk" CONF=_x11 MACH=_x64 RELEASE_BUILD=n preferred \
        >"$WORK/build-run-dependencies.log" 2>&1
    [ "$?" -eq 1 ] || fail "generated makefile did not rebuild for newer toolkit archives"
    touch "$dependency_extk/out/rel/libextk_x11_x64.a" "$dependency_extk/out/rel/libex2_x11_x64.a"
    app_make -n -C "$dependency_out" -f preferred.mk EXTK="$dependency_extk" CONF=_x11 MACH=_x64 RELEASE_BUILD=y preferred \
        >"$WORK/generated-release.log" 2>&1 &&
        grep -Fq -- '-O2' "$WORK/generated-release.log" &&
        grep -Fq "$dependency_extk/out/rel/libextk_x11_x64.a" "$WORK/generated-release.log" &&
        grep -Fq "$dependency_extk/out/rel/libex2_x11_x64.a" "$WORK/generated-release.log" ||
        fail "generated makefile did not select the release archives under out/rel"
    custom_archives="$dependency_extk/custom out"
    mkdir -p "$custom_archives"
    touch "$custom_archives/libextk_fb0_a64.a" "$custom_archives/libex2_fb0_a64.a"
    app_make -n -C "$dependency_out" -f preferred.mk EXTK="$dependency_extk" OUTDIR="$custom_archives" \
        CONF=_fb0 MACH=_a64 RELEASE_BUILD=y preferred >"$WORK/generated-fb0.log" 2>&1 &&
        grep -Fq "$custom_archives/libextk_fb0_a64.a" "$WORK/generated-fb0.log" &&
        grep -Fq "$custom_archives/libex2_fb0_a64.a" "$WORK/generated-fb0.log" &&
        grep -Fq -- '-DSTDCPP_EABI' "$WORK/generated-fb0.log" &&
        ! grep -Eq -- '-DCONF_X11|-lX11' "$WORK/generated-fb0.log" ||
        fail "generated makefile did not use the fb0 MX8 release archives"

    build_run_bin="$(cd "$(dirname "$BIN")" && pwd)/$(basename "$BIN")"
    # New archives supply public options, even if build-run clears MAKEFLAGS.
    for archive in "$custom_archives"/*.a; do
        echo '_fb0_a64 release ppoll rtti' >"$archive.abi"
    done
    custom_make() {
        app_make -n -C "$dependency_out" -f preferred.mk EXTK="$dependency_extk" OUTDIR="$custom_archives" \
            CONF=_fb0 MACH=_a64 RELEASE_BUILD=y preferred "$@"
    }
    custom_make >"$WORK/generated-ppoll.log" 2>&1 &&
        grep -Fq -- '-DIOMUX_PPOLL' "$WORK/generated-ppoll.log" ||
        fail "generated makefile missed the archive's PPOLL setting"
    if custom_make CPPFLAGS=-UIOMUX_PPOLL >/dev/null 2>&1 ||
        custom_make RELEASE_BUILD=n >/dev/null 2>&1; then
        fail "generated makefile accepted conflicting archive options"
    fi
    echo 'CPPFLAGS += -UIOMUX_PPOLL' >>"$dependency_out/preferred.mk"
    if custom_make >/dev/null 2>&1; then
        fail "generated makefile missed a conflicting option appended after its rules"
    fi
    cp "$named_out/preferred.mk" "$dependency_out"
    echo '_fb0_a64 release epoll rtti' >"$custom_archives/libextk_fb0_a64.a.abi"
    if custom_make >/dev/null 2>&1; then
        fail "generated makefile accepted inconsistent EXTK archives"
    fi

    parse_out="$WORK/build-run-missing-value"
    mkdir -p "$parse_out"
    (cd "$parse_out" && DISPLAY= "$build_run_bin" build-run "$PROJECT" -o --build-only) \
        >"$WORK/build-run-missing-value.log" 2>&1
    [ "$?" -eq 1 ] && [ ! -d "$parse_out/--build-only" ] &&
        grep -qF -- '-o requires a value' "$WORK/build-run-missing-value.log" ||
        fail "build-run took --build-only as the value of -o"

    DISPLAY= "$BIN" build-run "$DEMO" -o "$WORK/build-run-single" --build-only >"$WORK/build-run-single.log" 2>&1
    rc=$?
    [ "$rc" -eq 1 ] && build_run_stage validate "$WORK/build-run-single.log" &&
        grep -qF '<Screen>' "$WORK/build-run-single.log" ||
        fail "build-run did not reject a Screen document at validate (returned $rc)"

    invalid_project="$WORK/build-run-invalid-project"
    mkdir -p "$invalid_project"
    cp "$(dirname "$PROJECT")/main.xml" "$(dirname "$PROJECT")/settings.xml" "$invalid_project"
    sed 's/target="settings"/target="missing_dialog"/' "$PROJECT" >"$invalid_project/settings-demo.xml"
    DISPLAY= "$BIN" build-run "$invalid_project/settings-demo.xml" -o "$WORK/build-run-invalid" --build-only \
        >"$WORK/build-run-invalid.log" 2>&1
    rc=$?
    [ "$rc" -eq 1 ] && build_run_stage validate "$WORK/build-run-invalid.log" &&
        grep -qF 'missing_dialog' "$WORK/build-run-invalid.log" ||
        fail "build-run did not report the unknown Dialog at validate (returned $rc)"
fi

if [ "$FAILS" -eq 0 ]; then
    echo "extkbldr test: PASS"
    exit 0
fi
echo "extkbldr test: $FAILS failure(s)"
exit 1
