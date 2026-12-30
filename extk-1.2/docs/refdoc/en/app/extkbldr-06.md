# extkbldr 06 · Generating, building, and launching code

[extkbldr](extkbldr.md) · [App index](README.md) · [한국어](../../ko/app/extkbldr-06.md)

## Overview

In the [project from chapter 05](extkbldr-05.md), an XML link handles **설정 열기** (Open settings). Add a handler to the generated app so that clicking **일반 콜백 예제** (Callback example) prints a message in the terminal. Regenerate the project and check that the handler remains intact.

**Key points**

- When `generateProject()` runs again, it updates the code containing the project XML. By default it preserves the user-editable entry point and Makefile.
- Binding a function with `ExDoc::bind()` in the entry point’s `onModule` callback reconnects the function to the new document whenever the dialog reopens.
- When you choose **빌드 및 실행** (Build and Run), the editor checks `ProjectBuildJob` every 100 ms. Successful `Build` and `Run` stages lead to `Done`. An error in either stage leads to `Failed`.

## Generate a project in a work directory

Prepare the X11 builder and libraries, GNU Make, and a C++17 compiler on Linux x86-64. Run the examples in sequence from `extk-1.2/` in the same shell.

```sh
bin=./out/dbg/extkbldr_x11_x64_a.bin
project=extkbldr/ui/settings-project/settings-demo.xml
work=$(mktemp -d)
"$bin" gen "$project" --main -o "$work"
ls "$work"
echo "$work"
```

[generateProject()](../../../../extkbldr/src/projectgen.cpp) resolves the output location and names using `ExCodegenOptions`. Each `ExCodegenFile` records a path, contents, and whether the file belongs to the user. Without `--name`, the builder preserves Korean characters, internal spaces, and periods in the project file name after removing its extension. Compare the roles of the four files below.

| File | Role | On regeneration |
| --- | --- | --- |
| `settings-demo_project.h` | Declares `SettingsDemoProject::load()` and `resourceDir()`. | Updated |
| `settings-demo_project.cpp` | Embeds project and screen XML strings and supplies them to `ExProject::parse()`. | Updated |
| `settings-demo_main.cpp` | On the GUI thread started by [`ExHost::runGui()`](../api/ExHost.md#rungui), `runWindow()` opens the window, binds module callbacks, and runs the event loop. | Existing file retained |
| `settings-demo.mk` | Defines sources, libraries, and compiler options for the executable. | Existing file retained |

Fonts and images remain separate files. By default, the generated app resolves resources from the project directory recorded during generation. If you move it, preserve the relative directory structure and pass the new base directory as the executable’s first argument.

## Bind a handler to the ordinary button

In `settings-demo_main.cpp`, replace the `Use doc.bind` comment inside the `app.onModule` lambda with this code and save the file. [ExDoc::bind()](../../../../libex2/exux/exdoc.h) connects the function to widgets that use this handler name in the current document. Each newly built module invokes `onModule`, so a reopened dialog can receive bindings for its new document.

```cpp
doc.bind("showMessage", [](ExBasic&, int32) {
    std::fputs("showMessage clicked\n", stderr);
});
```

Keep a copy of the edited entry point, regenerate into the same directory, and compare the two files. Even with `--force`, `checkInputPaths()` checks whether generated files or build outputs would overwrite the project or module XML files. `checkBuildPaths()` checks the executable path and build records to protect files from other projects. By default, `checkProjectOutputs()` checks the path of the project XML that produced the existing files. If a name collision with another project causes an `output conflict`, specify a separate output directory with `-o`.

```sh
cp "$work/settings-demo_main.cpp" "$work/saved.cpp"
"$bin" build-run "$project" --build-only -o "$work"
cmp "$work/saved.cpp" "$work/settings-demo_main.cpp"
test -x "$work/settings-demo"
```

If `cmp` exits successfully without printing anything, the user code is unchanged. Avoid `gen --force` in this exercise because it also overwrites user files. Everything up to this point works without an X server.

## Observe clicks and build status

Launch the executable directly in an X11 session. Click **일반 콜백 예제** (Callback example). The terminal prints `showMessage clicked` once per click. **설정 열기** (Open settings) and **닫기** (Close) still work.

```sh
"$work/settings-demo"
```

In the editor, **빌드 → 빌드 및 실행** (Build → Build and Run) calls [cmdBuildRun()](../../../../extkbldr/src/editwin.cpp). The command commits the active field, saves a changed project, and starts the build. A timer registered with `exWatchDisp` on the GUI thread calls `pollProjectBuild()` every 100 ms to check progress.

1. [ProjectBuildJob::start()](../../../../extkbldr/src/projectbuild.cpp) validates the file again and locks the output directory. It creates a separate log, generates code, and enters `Build` after starting `make`.
2. `poll()` calls `waitpid()` with `WNOHANG` to return immediately while the child is running. After successful compilation it checks for an executable regular file. With `--build-only`, the job finishes here in `Done`.
3. When a launch is requested, `spawnApp()` starts the application and the job enters `Run`. A normal successful exit leads to `Done`. Build or execution errors lead to `Failed`. The [command-line driver](../../../../extkbldr/src/main.cpp) returns the launched application’s exit status.

## Locate the failing step

For validation errors, run `check` first to identify the file and line. If the output directory is busy, wait for the earlier job or choose another directory. Compiler diagnostics and output from an automatically launched application go to the `build-run.log.*` named for that run. The editor’s default output directory is `build/settings-demo/` under the project. Keep using the same `-o` argument to test the code in the temporary directory from this exercise.

## Wrapping up

After creating the project with `gen`, regenerate it with `build-run --build-only`. Compare the entry point files with `cmp` to verify that your callback is intact. Since `gen --force` also overwrites user files, use the default options to preserve your edits.

The code walkthrough series ends here with extkbldr. See the [app index](README.md) for instructions on using each app and the [API reference](../api/README.md) for individual functions. Thank you for reading to the end.

[Previous · 05](extkbldr-05.md) · [App contents](extkbldr.md) · [App index](README.md)
