# libexux implementation notes

[한국어](workmemo.md)

[Change log](../../docs/refdoc/libexux.en.md) · [API index](../../docs/refdoc/en/api/README.md) ·
[Application index](../../docs/refdoc/en/app/README.md) ·
[Build and test](README.en.md#building-and-testing)

**Start of development** 2026-12-19 · **Path** `extk-1.2/`

## Source layout

- The base API and toolkit use `Ex` for classes and types and `ex` for source and header filenames.
  [ExBasic and ExLabel](exbasic.h) use [exbasic.cpp](exbasic.cpp) and the internal header
  [exbasic_p.h](exbasic_p.h).
  Keep the widget event enum `ExEvent` and `ExEventBit()` in [excore.h](excore.h).
  Keep the sources and headers for [connections and lifetimes](../excu/exlink.h),
  [focus](../extk/exfocus.h), and [screen transforms](../extk/exscreen.h) in `libex2/`.
- GUI apps that include [extk2.h](../extk/extk2.h) use `EXTK_INCS` from
  [config.mk](../../mkcore/config.mk) to search `libex2/excu/`, `libex2/exgl/`, and `libex2/extk/`.
  Widget extensions such as [ExButton](exbutton.h) and
  [ExButtonGroup](exbuttongroup.h) belong in `libex2/exux/`.
- Include [exux2.h](exux2.h) for common widgets and
  [exbuilder.h](exbuilder.h) for XML screens and projects.
  Use `EXUX_INCS` for both headers to add `libex2/exux/` to the search path.
  Common widgets and XML screens draw with
  [EXGL](README.en.md#choosing-a-renderer-for-buttons-and-list-views).
  For static linking, specify `libexux`, `libex2`, and system libraries in that order.
- The [Makefile](Makefile) in [`extk-1.2/libex2/exux/`](./) builds the extended widgets and the
  builder runtime into `libexux`.
  The same directory contains the [tests](tests/) and guides.
  [`extk-1.2/extkbldr/`](../../extkbldr/) contains the editor and examples.
  Run `make extkbldr` with the [top-level Makefile](../../Makefile) to build the editor.

## Screens and projects

- In the [widget gallery](../../extkbldr/ui/widgets.xml), check the properties and events
  of the [21 standard widgets](../../extkbldr/WIDGETS.md).
  The builder uses `ExLabel::createImage()` for `<Image>` and `ExLabel::create()` for `<Label>`.
  Check both the XML loader and [code generator](excodegen.cpp) when changing
  [ExClass](excore.h). The `create` function and `cppFactory` name must select the same factory.
  Both tags support `src` and `fit`.
  Only `<Label>` supports `text`, `align`, and `valign`.
  XML's `<Button>` corresponds to `ExXmlButton`.
  [ExTextField](extextfield.h) handles single-line and multiline input.
  [ExTextEditor](extexteditor.h) edits documents.
- After you register a widget in [exRegisterBuiltins()](exbasic.cpp), the editor
  uses [UiEditor::canPlace()](../../extkbldr/src/editor.cpp) to decide
  whether the widget can go on the canvas.
  The editor reserves `Screen` for new documents.
  Set the initial size and properties in `kDefaults` in the same file.
  To update the list, run the following command from `extk-1.2/` on an x86-64 host.
  `out/dbg/extkbldr_x11_x64_a.bin classes --md > extkbldr/WIDGETS.md`
  Leave the tables intact and start each sentence of the widget descriptions on a new line.
- [ExXmlListView](exxmllistview.cpp) stores row strings in its internal model.
  During initialization, [ExListView](exlistview.cpp) and its scroll buttons call
  [ExBasic::inheritedResources()](exbasic.cpp) to share the nearest `ExBasic` ancestor’s resources.
  Each row looks up the current default font when it draws, so a font change leaves no stale
  font pointer in the list view.
  [ExXmlSurface](exxmlsurface.cpp) clears the prompt when displaying the first frame.
  [ExXmlDialog](exxmldialog.cpp) and its children move under the `ExDialog`
  background only during `open()`.
  [exDocumentChild()](exbasic_p.h) keeps ID lookup, callback binding, and anchor
  placement on the same document tree throughout the move.
- [ExProjectView](exprojectview.cpp) isolates fonts and images for each screen
  with [ExDoc::buildIsolated()](exdoc.h).
  If no default font is available, [ExRes::ensureDefaultFont()](excore.cpp) checks `EX_FONT`,
  `font/NanumGothic.ttf` in the resource directory, and system fonts in that order.
- Open the [settings project](../../extkbldr/ui/settings-project/settings-demo.xml)
  and use `Ctrl+T` to open and close the dialog on the start screen.
  When the dialog closes, focus returns to the start screen.
- If file replacement fails during a [project save](exproject.cpp), the builder
  tries to restore the backup.
  Forcibly terminating the process can prevent recovery of the complete set of files.
- During [code generation](../../extkbldr/src/projectgen.cpp), `gen` preserves user files.
  Adding `--force` overwrites them.
  To build the generated app without running it on Linux X11, pass `--build-only`
  to [build-run](../../docs/refdoc/en/app/extkbldr.md#options).

## Editor and file saving

- The [ExTk icon](../../extkbldr/src/editoricon.cpp) works independently of installed fonts.
  The editor draws it with Cairo for `CONF_CAIRO=y` and EXGL for `n`.
  The [X11 host](exhost_x11.cpp) writes the UTF-8 title to `_NET_WM_NAME` and also
  updates `WM_NAME` for older window managers.
- [Text size changes](../../extkbldr/src/workbench.cpp) exclude the design canvas.
  New property panels and menus use the current text size.
  In the source editor, [TextEditor::setEditorFontSize()](../../extkbldr/src/texteditor.cpp)
  updates character widths and line height together.
- The [toolbar and two editing tabs](../../extkbldr/src/workbench.cpp) keep
  design documents and text buffers separate.
  The builder defines its colors in [editorstyle.h](../../extkbldr/src/editorstyle.h)
  and leaves the screen theme unchanged.
- The [Linux file dialog](../../extkbldr/src/filedlg_posix.cpp) uses `ExDialog`.
  While the dialog is open, it receives key and wheel events first, except for text size shortcuts.
  `ExHost` handles any remaining keys within the modal focus scope.
- When [saving a single file](exproject.cpp), the builder writes a temporary file
  and copies the permissions before replacing the original.
  Before saving to the same path, the [text editor](../../extkbldr/src/texteditor.cpp)
  compares the file on disk with the contents it read earlier.
  When editing a design tab’s XML as source text, check the document
  and project links before saving.
- Run `make -C extkbldr CONF_X11=y test` from `extk-1.2/` on an x86-64 host.
  The [integration test](../../extkbldr/test/editor_main.cpp) checks column positions
  in search results containing Hangul, cancellation of the file dialog, protection
  of unsaved edits, and design updates after saving.

## Hangul input and display

- Open one [ExInputMethod](extextinput.cpp) per window.
  On X11, open it after setting the event mask and release it before closing the display.
  With XIM callbacks, setting `XNSpotLocation` during composition can cause IBus to deliver a space
  before the preceding syllable.
  Set the spot only in position mode.
- On Windows, consume the message after handling `GCS_RESULTSTR`.
  If the result cannot be read, use the `WM_CHAR` message from the default window procedure.
  Convert UTF-16 positions to UTF-8 byte offsets in the composition string.
- The [editor](../../extkbldr/src/texteditor.cpp) displays the composition separately.
  [Search](../../extkbldr/src/workfiles.cpp) compares text in NFC and maps matches back
  to the same line and character positions in the original text.
  Do not use byte offsets from the normalized string directly in the original text.
- [ExTextLayout](extextlayout.cpp) and appdemo2’s
  [AppTextLayout](../../appdemo2/src/view/drawing.cpp) use ICU to find grapheme boundaries
  in the original text and map each grapheme
  in the NFC display string to its original UTF-8 byte offset.
  [HanShape](exhanshape.cpp) lays out a single line of modern Hangul, Latin letters, and digits
  from left to right for supported FreeType fonts.
  It disables contextual alternates (`calt`) by default in Hangul runs and splits each legacy
  `kern` adjustment between adjacent glyphs.
  Verify that the caret can stop at the original grapheme boundaries inside ligatures.
- Draw FreeType glyphs by index in the same font and look up EXGL font pack entries by code point.
  Check whether the default FreeType font in the same `ExRes` can supply a missing character.
  Each renderer uses its native layout path for fonts that HanShape does not support.
- The [shared Visual Studio settings](../../mkcore/msvc/extk-text.props) default to
  `EXTK_USE_EXTERNAL_ICU=0`.
  Pass `/p:ExtkUseExternalIcu=true` to MSBuild to set `EXTK_USE_EXTERNAL_ICU=1`.
  Build both configurations in x64 Debug and Release with Visual Studio 2022 and 2026.
  For external ICU, verify that the build finds the x64 libraries under `EXTK_TEXT_ROOT` or
  in the solution’s `extk` directory.
  For the default build, run `dumpbin /dependents` on `appdemo2.exe` and `extkbldr.exe`
  at the developer command prompt and check for `icu.dll`.
- On Linux, run the optional test below if the IBus Hangul engine, Xvfb, X authentication
  and information tools, D-Bus, and xdotool are installed.
  With a temporary home directory and a separate session, the test checks Korean/English mode
  switching, consecutive Hangul input, Backspace, and loss of focus.

```sh
make -C extkbldr CONF_X11=y
extkbldr/test/x11_ibus.sh out/dbg/extkbldr_x11_x64_a.bin
```

- On Windows, run `make -C appdemo2 -f win32.mk test` and `make -C extkbldr -f win32.mk test`
  in the MSYS2 MINGW64 shell.
  The appdemo2 test checks [reentry during message lookup](tests/win32/message.cpp)
  and dialog lifetime.
  To check screen updates while moving and resizing the window, close other appdemo2 instances
  and run `make -C appdemo2 -f win32.mk test WIN32_TEST_ARGS=--move-size`.
  With an actual Korean IME, check Korean/English mode switching, the Hanja candidate window
  position, tab switching during composition, and text size changes.
  The Wine tests simulate messages and check candidate area values.
- Tests with i.MX8 SDK 3.3 covered static and shared linking.
  Apps that link `libexux` and `libex2` statically still use the ICU shared libraries.
  Before deployment, run `readelf -d out/dbg/appdemo2_fb0_a64_a.bin` and compare its `NEEDED`
  entries with the libraries on the target image.
  Measure input latency and memory use separately on the board.
- Under the SDK’s AArch64 QEMU, saving an image of the source editor failed when the system
  lacked a monospaced font.
  The [builder](../../extkbldr/src/editwin.cpp) now registers
  `appdemo/res/font/NanumGothicCoding.ttf` first.
  If the file is missing, the editor uses the toolkit’s default font.
  After this change, tests in the same environment passed for XML and PNG files on paths
  containing Hangul, source editor screenshots, character conversion, keyboard composition,
  text layout, and editing.

## Partial updates and worker threads

- The [renderer](../extk/exrender.cpp) maintains clips in window coordinates.
  When painting the `OwnGC` background, it skips areas obscured by children.
  After drawing the children, it copies the pixels in `copyRgn` to the parent canvas.
  If only the position changes, it reuses the image when existing pixels cover the new area.
- `damage(clip)` checks each canvas separately for duplicate damage.
  A single update rectangle keeps `combine()` on its fast path.
  The [pixel test](tests/render.cpp) also compares the displayed result after
  copying only the regions returned by `render(painted)`.
- [ExSurface](exsurface.cpp) uses up to three buffers for writing, pending frames, and display.
  Keep widgets and the window’s Cairo context on the GUI thread.
  The draw callback must not retain the borrowed image after it returns.
  When closing the window, stop and join the worker the app owns.
- The [optional test](tests/gles/composite.cpp) checks little-endian Cairo ARGB32, row
  stride, Y-axis orientation, premultiplied alpha, and partial uploads.
  Test the actual EGL window, buffer reuse history, display latency, and board-specific
  hardware layers separately.

## Timer scheduling and verification

- [ExWatch::TimerSet](../excu/exwatch.h) stores the root and both ends of the red-black tree.
  The end nodes hold the timers with the earliest and latest deadlines.
  [ExTimer](../excu/extimer.h) stores pointers to its parent and both children
  and tracks whether the node is unregistered, red, or black.
  Timer insertion and removal require no separate tree node allocation.
- [Timer scheduling](../excu/extimer.cpp) compares expiration times directly.
  A new timer follows existing timers with the same expiration time.
  The wait interval uses the current time.
  The expiration check uses the time at which timer processing began.
  The memory layout of `ExTimer` and `ExWatch` has changed, so rebuild your library and apps
  together.
- Run `bash appdemo/tests/watch_test.sh` from `extk-1.2/` on a Linux x86-64 host.
  The [timer test](../../appdemo/tests/watch_timer.cpp) sets deadlines directly
  to verify execution order and rescheduling.
  See [development note 18](../../docs/devnote/en/18_ExTimer_Intrusive_Red_Black_Tree.md)
  for the benchmark conditions and results.

## Build paths

The [shared settings](../../mkcore/config.mk) place debug output in `out/dbg/`
and release output in `out/rel/`.
You can switch configurations without running `clean`.
By default, `make clean` removes debug output and `make RELEASE_BUILD=y clean` removes release
output.
Specify the same backend and SDK you used for the build.

Executables and libraries have the same names in both configurations.
If you set `OUTDIR`, the build uses that path unchanged.
Use different directories for debug and release builds.

Check the cross-build with `make CONF_SDK=MX8 CONF_X11=n appdemo2`.
The default executable is `out/dbg/appdemo2_fb0_a64_a.bin`.
To check shared linking, add `LINK_LIBEX2_AR=n` to the same command.
Both `libexux_fb0_a64.so` and `libex2_fb0_a64.so` should appear in the `NEEDED` entries
reported by `readelf -d out/dbg/appdemo2_fb0_a64.bin`.

The builder preserves existing user-editable `.mk` files.
Check that the [generated Makefile](../../extkbldr/README.en.md#using-generated-code) selects
`libexux` and `libex2` with matching settings from the same `OUTDIR`.
If an existing file refers to `$(EXTK)/out` directly, set `OUTDIR` to the library directory
for the selected build configuration.
In files that append a release-only suffix, use `SUFFIX = $(CONF)$(MACH)`.

## Verification

Run these commands from `extk-1.2/` to check both fb0 and X11 builds.

```sh
for mode in n y; do
    make -C libex2/exux CONF_X11="$mode" test
    make -C extkbldr CONF_X11="$mode" test
    make -C apptetris CONF_X11="$mode" test test-ui
done
xvfb-run -a -s '-screen 0 480x320x24' make -C libex2/exux CONF_X11=y test-x11
xvfb-run -a -s '-screen 0 1600x1200x24' make -C extkbldr CONF_X11=y test-x11
```

The [library regression tests](CHANGELOG.en.md#regression-tests) cover input,
focus, callbacks, and object lifetimes.
The [builder tests](../../extkbldr/test/run.sh) check XML validation, editing,
rendering, and compilation of generated code.
The [game model tests](../../apptetris/tests/tetris_test.cpp)
and [display tests](../../apptetris/tests/view_test.cpp) check where pieces land, how
lines clear, and how input and partial updates work after a resize.
The fb0 tests on the host use a memory canvas.
Check display output and touch input separately on the board.
