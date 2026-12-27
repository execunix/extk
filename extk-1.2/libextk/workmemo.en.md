# libextk implementation notes

[한국어](workmemo.md)

[Change log](../docs/refdoc/libextk.en.md) · [API index](../docs/refdoc/en/api/README.md) ·
[Application index](../docs/refdoc/en/app/README.md) ·
[Build and test](README.en.md#building-and-testing)

**Start of development** 2026-12-19 · **Path** `extk-1.2/`

## Source layout

- The base API uses the prefixes `Ex` and `ex`. The toolkit uses `Et` and `et`.
  Keep the sources and headers for [connections and lifetimes](../libex2/exlink.h),
  [focus](../libex2/exfocus.h), and [screen transforms](../libex2/exscreen.h) in `libex2/`.
- GUI applications that include [ex2.h](../libex2/ex2.h) should need only `libex2/` on the project
  include path.
  Widget extensions such as [EtButton](etbutton.h) and [EtButtonGroup](etbuttongroup.h) belong in
  `libextk/`.
- In the default Cairo configuration, use [extk.h](extk.h) for shared widgets and
  [etbuilder.h](etbuilder.h) for XML screens and projects.
  The [EXGL configuration](README.en.md#choosing-a-renderer-for-buttons-and-list-views) excludes the
  XML runtime.
  For static linking, specify `libextk`, `libex2`, and system libraries in that order.
- The builder runtime is in [libextk](./), the editor and examples are in [extkbldr](../extkbldr/).
  Build the editor from [Top-level Makefile](../Makefile) to `make extkbldr`.

## Screens and projects

- Check out [widget Gallery](../extkbldr/ui/widgets.xml)'s properties and events in
  [20 standard widgets](../extkbldr/WIDGETS.md).
  XML's `<Button>` corresponds to `EtXmlButton`.
  [EtTextField](ettextfield.h) handles one-line UTF-8 input.
- When you register a widget for [etRegisterBuiltins()](etwidget.cpp), the editor selects the target
  to be placed in [UiEditor::canPlace()](../extkbldr/src/editor.cpp).
  `Screen` is used only for new documents.
  Set the initial size and attributes to `kDefaults` of the same file, and update the list from
  `extk-1.2/` to `out/dbg/extkbldr_x11_x64_a.bin classes --md > extkbldr/WIDGETS.md` of the x86-64
  host.
- [EtXmlListView](etxmllistview.cpp) keeps row strings in the inner model.
  [EtXmlSurface](etxmlsurface.cpp) clears the prompt when displaying the first frame.
  [EtXmlDialog](etxmldialog.cpp) moves below the `EtDialog` background with only the children during
  `open()`.
  [etDocumentChild()](etwidget_p.h) also uses the same document tree as the ID search, callback
  binding, and anchor placement.
- [EtProjectView](etprojectview.cpp) separates images from screen-specific fonts with
  [EtDoc::buildIsolated()](etdoc.h).
  [EtRes::ensureDefaultFont()](etcore.cpp) looks for `ET_FONT`, `font/NanumGothic.ttf`, and system
  font in the absence of the default font.
- Open [Configuration Project](../extkbldr/ui/settings-project/settings-demo.xml) and close the
  dialog on the Start screen with `Ctrl+T`.
  When you close the dialog, focus returns to the Start screen.
- If a file replacement fails during [Save Project](etproject.cpp), it attempts to restore from the
  backup.
  When the process is forced to end, it does not guarantee batch recovery of multiple files.
- [Create code](../extkbldr/src/projectgen.cpp) City `gen` preserves user files.
  `--force` also overwrites user files.
  Specify `--build-only` in [build-run](../docs/refdoc/en/app/extkbldr.md#options) to see only the
  build of the app you create in Linux X11.

## Editor and file saving

- [ExTk Icon](../extkbldr/src/editoricon.cpp) draws on the Cairo path so as not to rely on font.
  [X11 Host](ethost_x11.cpp) will also write the UTF-8 title to `_NET_WM_NAME` and update it with
  `WM_NAME` for existing window managers.
- Except for the design canvas from [Resize Text](../extkbldr/src/workbench.cpp).
  When you create a new property panel and menu, it reflects the existing resizing value, and the
  source body updates the letter width and line height together with
  [TextEditor::setEditorFontSize()](../extkbldr/src/texteditor.cpp).
- [Left Toolbar and Two Edit Tabs](../extkbldr/src/workbench.cpp) keeps design documents and text
  buffers separate.
  The builder color is placed on the [editorstyle.h](../extkbldr/src/editorstyle.h) and does not
  change the theme applied to the screen.
- [File Dialog](../extkbldr/src/filedlg_posix.cpp) on Linux uses `EtDialog`.
  When open, forward the key and wheel to the dialog first, except for the letter size keyboard
  shortcut.
  Unhandled keys are handled by the `EtHost` in the modal focus range.
- [Save a single file](etproject.cpp) replaces the original after creating the temporary file and
  copying the permissions.
  [Text Editor](../extkbldr/src/texteditor.cpp) compares disk files with what you have read before
  saving to the same file.
  When editing XML from the Designs tab as a source, examine document and project connections before
  saving.
- Run `make -C extkbldr CONF_X11=y test` from `extk-1.2/` on x86-64 host.
  In [Integrated Test](../extkbldr/test/editor_main.cpp), check the location of the search results
  in the Hangul column, cancel the file dialog, protect the unsaved content and update the design
  screen after saving.

## Hangul input and display

- [EtInputMethod](ettextinput.cpp) opens one for each window.
  In X11, set the event mask, open it, and turn it off before closing the display.
  Setting `XNSpotLocation` while combining letters in the XIM callback scheme allows spaces in IBus
  to arrive earlier than the previous syllable, so only the position method is set.
- Windows consumes messages that handle `GCS_RESULTSTR`.
  Use the `WM_CHAR` delivered by the default window procedure when the results are not read.
  The UTF-16 position is replaced by the UTF-8 bytes position in the combination string.
- [Editor](../extkbldr/src/texteditor.cpp) displays the combination separately.
  [Search](../extkbldr/src/workfiles.cpp) compares to NFC and returns to the same line and letter
  order of the original text.
  Do not apply the byte position of the string converted to NFC to the original text.
- [EtTextLayout](ettextlayout.cpp) takes the boundaries of the ICU expansion and places a line from
  left to right.
  Two-way paragraph typesetting and automatic font replacement by glyphs are not included in the
  support range.
- Visual Studio [Common Settings](../mkcore/extk-text.props) defines `EXTK_USE_HARFBUZZ=0` by
  default.
  Windows built-in ICU's C API handles NFC normalization and uses `shapeNative()` for FreeType
  fonts.
  When `/p:ExtkUseHarfBuzz=true` is specified, switch to `EXTK_USE_HARFBUZZ=1` to use HarfBuzz for
  FreeType fonts.
- Visual Studio 2022 and 2026 both have x64 Debug/Release settings.
  When you turn on HarfBuzz, make sure you find the x64 library in the `EXTK_TEXT_ROOT` or `extk`
  directory in the solution.
  In the default configuration, check `appdemo2.exe` and `extkbldr.exe` with `dumpbin /dependents`
  at the developer command prompt to see if `icu.dll` is present and HarfBuzz DLL is missing.
- If you have the IBus Hangul engine, Xvfb, X authentication and information tools, D-Bus, and
  xdotool on Linux, run the test below.
  In the temporary home and separate sessions, check the Korean and English transition, consecutive
  Hangul, Backspace and focus off.

```sh
make -C extkbldr CONF_X11=y
extkbldr/test/x11_ibus.sh out/dbg/extkbldr_x11_x64_a.bin
```

- Run `make -C appdemo2 -f win32.mk test` and `make -C extkbldr -f win32.mk test` on the MSYS2
  MINGW64 shell on Windows.
  The appdemo2 test examines [Reentry in message lookup](tests/win32/message.cpp) and dialog life.
  To update the screen during movement and resizing, exit another appdemo2 and check with
  `make -C appdemo2 -f win32.mk test WIN32_TEST_ARGS=--move-size`.
  check the actual Korean IME for Korean translation, Chinese characters candidate window location,
  tab transition among combinations, and change the font size.
  Wine simulates messages and candidate area values.
- I have checked the static and shared link in i.MX8 SDK 3.3.
  Statically linked apps also use HarfBuzz and the ICU shared library.
  contrast `readelf -d out/dbg/appdemo2_fb0_a64_a.bin`'s `NEEDED` entry with the target image's
  library before deployment.
  The input delay and memory usage of the actual board must be measured separately.
- The AArch64 QEMU in the SDK confirmed that the source screen could not be saved when there was no
  system fixed width font.
  [The Builder](../extkbldr/src/editwin.cpp) registers `appdemo/res/font/NanumGothicCoding.ttf`
  first.
  If there is no file, the editor uses the toolkit's default font.
  After the change, we passed the XML·PNG and source editor screen saving, character conversion,
  keyboard combination, character placement and editing test in the same environment.

## Partial updates and worker threads

- [Renderer](../libex2/exrender.cpp) manages the clip with window coordinates.
  The background of `OwnGC` is drawn without the child's hiding area.
  Draw up children and copy the pixel in `copyRgn` to the parent canvas.
  Reuse the image if only the location changes and you can cover a new area with the existing pixel.
- `damage(clip)` determines duplicates for each canvas.
  If you have one update square, keep the quick path of `combine()`.
  [The Pixel Test](tests/render.cpp) also compares display results by copying only the parts
  returned by `render(painted)`.
- [EtSurface](etsurface.cpp)'s write, air and display buffers are up to three sheets.
  Do not pass widget or Cairo context to worker.
  The drawing callback does not save the borrowed image after it is returned.
  Closes and joins the worker owned by the app when the window is closed.
- [Selective Test](tests/gles/composite.cpp) checks Little Endian's Cairo ARGB32, line spacing,
  Y-axis orientation, axes and partial uploads.
  The actual EGL window, buffer reuse history, display delays, and board-specific hardware layers
  are subject to separate validation.

## Timer scheduling and verification

- [ExWatch::TimerSet](../libex2/exwatch.h) stores the root and both end nodes of the red-black tree.
  Both end nodes have the earliest timer and the latest timer.
  [ExTimer](../libex2/extimer.h) stores the pointer, unregistered, red, and black status of the
  parents and their two children.
  When inserting or deleting timer, do not assign tree nodes separately.
- [Cookie Notice](../libex2/extimer.cpp) directly compares the two expiration times.
  If the expiry time is equal, insert it after the existing reservation.
  The latency is calculated based on the current time and the expiration is determined by the time
  that the timer process begins.
  The memory layout of `ExTimer` and `ExWatch` has changed, so rebuild your library and apps
  together.
- Run `bash appdemo/tests/watch_test.sh` on `extk-1.2/` on a Linux x86-64 host.
  [Timer Test](../appdemo/tests/watch_timer.cpp) will check the execution order and rebooking by
  specifying the expiration time directly.
  Performance comparison conditions and results can be found in
  [Development Note 18](../docs/devnote/en/18_ExTimer_Intrusive_Red_Black_Tree.md).

## Build paths

[Common Settings](../mkcore/config.mk) puts the debug output to `out/dbg/`, the release output to
`out/rel/`.
`clean` is not required to switch configurations.
The default `make clean` cleans up the debug configuration, and `make RELEASE_BUILD=y clean` cleans
up its release configuration.
The backend and SDK also specify the same as when building.

In both configurations, executable files and libraries are named the same.
If you specify `OUTDIR` yourself, it uses the same path, so it specifies different directories for
debug and release.

Cross-build is checked with `make CONF_SDK=MX8 CONF_X11=n appdemo2`.
The default executable is `out/dbg/appdemo2_fb0_a64_a.bin`.
To check the shared link, add `LINK_LIBEX2_AR=n` to the same command and make sure that both
`libextk_fb0_a64.so` and `libex2_fb0_a64.so` are in `NEEDED` in
`readelf -d out/dbg/appdemo2_fb0_a64.bin`.

The builder does not overwrite `.mk` files from existing apps that you can edit.
If you reference `$(EXTK)/out` directly from an existing file, specify the library path to `OUTDIR`
in line with the build configuration.
Files with the release-only suffix are modified with `SUFFIX = $(CONF)$(MACH)`.

## Verification

In `extk-1.2/`, check two configurations of fb0·X11 with the following command:

```sh
for mode in n y; do
    make -C libextk CONF_X11="$mode" test
    make -C extkbldr CONF_X11="$mode" test
    make -C apptetris CONF_X11="$mode" test test-ui
done
xvfb-run -a -s '-screen 0 480x320x24' make -C libextk CONF_X11=y test-x11
xvfb-run -a -s '-screen 0 1600x1200x24' make -C extkbldr CONF_X11=y test-x11
```

[Library regression test](CHANGELOG.en.md#regression-tests) checks input, focus, callback and object
life.
[The Builder Test](../extkbldr/test/run.sh) checks for XML validation, editing, rendering and build
of the generated code.
[Game Model](../apptetris/tests/tetris_test.cpp) and [Screen Test](../apptetris/tests/view_test.cpp)
check the position of the lander, delete the line, change the size and enter and update the part.
The fb0 test on the host uses memory canvas.
The display and touch input of the actual board are checked separately on the device.
