# extkbldr 06 · Generating, building, and launching code

[extkbldr](extkbldr.md) · [App index](README.md) · [한국어](../../ko/app/extkbldr-06.md)

## Overview

In the [previous project](extkbldr-05.md), Open settings runs from its XML link. Now add a handler to the generated application so that **일반 콜백 예제** (Callback example) prints a message in the terminal. Verify that regenerating the project preserves the handler.

**Key points**

- `generateProject()` records each file's path, content, and whether the user edits it, then generates the code.
- The entry point's `onModule` connects functions with `EtDoc::bind()`, and regeneration preserves user files.
- Choosing **빌드 및 실행** (Build and Run) moves `ProjectBuildJob` through the `Build`, `Run`, `Done`, and `Failed` states while the editor polls every 100 ms.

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

[generateProject()](../../../../extkbldr/src/projectgen.cpp) resolves the output location and names using `EtCodegenOptions`. Each `EtCodegenFile` records a path, contents, and whether the file belongs to the user. Identify the four files below.

| File | Role | On regeneration |
| --- | --- | --- |
| `settings-demo_project.h` | Declares `SettingsDemoProject::load()` and `resourceDir()`. | Updated |
| `settings-demo_project.cpp` | Embeds project and screen XML strings and supplies them to `EtProject::parse()`. | Updated |
| `settings-demo_main.cpp` | Opens the host, binds module callbacks, and runs the event loop. | Existing file retained |
| `settings-demo.mk` | Defines sources, libraries, and compiler options for the executable. | Existing file retained |

Fonts and images remain separate files. By default, the generated app resolves resources from the project directory recorded during generation. If you move it, preserve the relative directory structure and pass the new base directory as the executable’s first argument.

## Bind a handler to the ordinary button

In `settings-demo_main.cpp`, replace the `Use doc.bind` comment inside the `app.onModule` lambda with this code and save the file. [EtDoc::bind()](../../../../libextk/etdoc.h) connects the function to widgets that use this handler name in the current document. Each newly built module invokes `onModule`, so a reopened dialog can receive bindings for its new document.

```cpp
doc.bind("showMessage", [](EtWidget&, int32) {
    std::fputs("showMessage clicked\n", stderr);
});
```

Keep a copy of the edited entry point, regenerate into the same directory, and compare the two files.

```sh
cp "$work/settings-demo_main.cpp" "$work/saved.cpp"
"$bin" build-run "$project" --build-only -o "$work"
cmp "$work/saved.cpp" "$work/settings-demo_main.cpp"
test -x "$work/settings-demo"
```

A silent, successful `cmp` confirms that the user code survived. Avoid `gen --force` during this exercise because it overwrites user files too. Everything up to this point works without an X server.

## Observe clicks and build status

Launch the executable directly in an X11 session. Each click on Callback example prints one `showMessage clicked` line in the terminal. Open settings and Close still work.

```sh
"$work/settings-demo"
```

In the editor, **빌드 → 빌드 및 실행** (Build → Build and Run) calls [cmdBuildRun()](../../../../extkbldr/src/editwin.cpp). It commits the active field, saves a changed project, and starts the build. `pollProjectBuild()` checks progress every 100 ms.

1. [ProjectBuildJob::start()](../../../../extkbldr/src/projectbuild.cpp) validates the file again and locks the output directory. It creates a separate log, generates code, and enters `Build` after starting `make`.
2. `poll()` calls `waitpid()` with `WNOHANG` to return immediately while the child is running. After successful compilation it checks for an executable regular file. With `--build-only`, the job finishes here in `Done`.
3. When a launch is requested, `spawnApp()` starts the application and the job enters `Run`. A normal successful exit leads to `Done`. Build or execution errors lead to `Failed`. The [command-line driver](../../../../extkbldr/src/main.cpp) returns the launched application’s exit status.

## Locate the failing step

For validation errors, run `check` first to identify the file and line. If the output directory is busy, wait for the earlier job or choose another directory. Compiler diagnostics and output from an automatically launched application go to the `build-run.log.*` named for that run. The editor’s default output directory is `build/settings-demo/` under the project. Keep using the same `-o` argument to test the code in the temporary directory from this exercise.

## Wrapping up

Regeneration preserves user code, so you can freely repeat the cycle of editing screens and generating code. Building and running from the editor immediately confirms that the XML screens work as a real application.

This concludes the extkbldr commentary and the whole commentary series. See the [app index](README.md) for usage of each application and the [API reference](../api/README.md) for individual functions. Thank you for reading to the end.

[Previous · 05](extkbldr-05.md) · [App contents](extkbldr.md) · [App index](README.md)
