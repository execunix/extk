# extkbldr screen and text editor

[한국어](README.md)

[Commands and examples](../docs/refdoc/en/app/extkbldr.md) · [Widget reference](WIDGETS.md) ·
[Implementation notes](../libex2/exux/workmemo.en.md) ·
[Widget hierarchy](../docs/devnote/en/img/22-01-widget-hierarchy.svg)

![The extkbldr icon with red, green, and blue letters](img/extk.png)

Use extkbldr to design screens in XML and edit source files.
The editor uses a dark theme similar to VS Code.
Select **Files**, **Search**, **Widgets**, **Settings**, or **Preview** on the left toolbar to open
the corresponding view next to the toolbar.
Place widgets on the screen, connect callbacks, and generate C++ code.
The command-line tools can validate the same XML and save the screen as a PNG.
Edit the start screen and the dialogs it opens in the same project.
On Linux with X11, build the generated application and run it in a separate window.
[libexux](../libex2/exux/README.en.md) provides widget and property reflection.

![Left vertical toolbar and widget palette, center design canvas, right property editing panel](img/editor.png)

The [widget gallery](ui/widgets.xml) shows the root `Screen` and
[20 palette widgets](#standard-widgets) on an 800×680 screen.
See the [camera selection example](#camera-selection-example) to connect the list view, video area,
and dialog to the application.

## Build

For Windows, see [Visual Studio and MSYS2 builds](#windows).

### Linux

The editor draws the logo and window icons with Cairo by default (`CONF_CAIRO=y`).
From `extk-1.2/`, run `make CONF_CAIRO=n extkbldr` to draw them with EXGL.
Common widgets, XML screens, and generated apps use EXGL in both builds.
On Linux, install the FreeType and ICU development packages and add Cairo for `y`.
The source editor first looks for [NanumGothicCoding](../appdemo/res/font/NanumGothicCoding.ttf).
If the file is missing, the editor uses the registered default font.

Run these commands from the repository root.
On Linux desktops, the editor uses X11 by default.
Running `make extkbldr` in `extk-1.2/` builds the static libraries `libex2` and `libexux` with
the same settings as the editor.
`make -C extkbldr` and `make -C libex2/exux extkbldr` use the same [editor Makefile](Makefile).
The default device build and installation omit the editor executable.

```sh
cd extk-1.2
make -j4 extkbldr
bin=out/dbg/extkbldr_x11_x64_a.bin
ui=extkbldr/ui
"$bin" check "$ui/widgets.xml"
"$bin" edit "$ui/widgets.xml" --snapshot out/editor.png --select btnOk
"$bin" edit "$ui/widgets.xml"
```

In the file name, `_x64` denotes x86-64 and `_a` before `.bin` denotes static linking.
The default build writes its output to `out/dbg/`.
Either `make -C extkbldr CONF_X11=y release` or
`make CONF_X11=y RELEASE_BUILD=y extkbldr` builds `out/rel/extkbldr_x11_x64_a.bin`.
Use `make OUTDIR=path extkbldr` to place the executable and libraries directly in the
specified directory.
Choose separate paths for debug and release builds because both use the same file names.
The build configuration does not affect the output paths you specify with `-o` and
`--snapshot`.
Run all subsequent commands from `extk-1.2/`.

```sh
make -C extkbldr CONF_X11=n test
make -C extkbldr CONF_X11=y test
xvfb-run -a -s '-screen 0 1600x1200x24' make -C extkbldr test-x11
```

`test` checks XML validation, editing, rendering, compilation of generated code, and preservation
of user files without a physical display.
On a separate X server, `test-x11` checks Korean window titles, resizing, and shortcuts that use
modifier keys and the numeric keypad.
The tests also cover transfers of disjoint screen regions and input left in the Xlib queue.
With `CONF_X11=n`, `out/dbg/extkbldr_fb0_x64_a.bin` supports `check`, `render`, `gen`, and
`edit --snapshot`.
In this configuration, `ExHost` leaves the display device closed.
The app handles framebuffer output and connects the input devices.

### Windows

Press `F5` in Visual Studio to open the [sample screen](ui/demo.xml) in the editor.

1. Open the [Visual Studio 2022](../build-vs2022/extk-1.2-vs2022.sln) or
   [Visual Studio 2026](../build-vs2026/extk-1.2-vs2026.sln) solution.
2. Specify `extkbldr` as your startup project and select `Debug | x64` or `Release | x64`.
   When running with `F5`, the working directory is `extk-1.2/`, and the argument is
   `edit extkbldr/ui/demo.xml`.

The default configuration uses Cairo and the ICU library included with Windows 10 version 1903 and
later.
For EXGL, pass `/p:CONF_CAIRO=n` to MSBuild or run
`make -C extkbldr -f win32.mk CONF_CAIRO=n` from `extk-1.2/` in MSYS2.
If you set `ExtkUseExternalIcu=true` in the [shared build settings](../mkcore/msvc/extk-text.props),
specify the x64 installation directory for ICU as described for
[appdemo2](../appdemo2/README.en.md#building-on-windows).
The [editor](src/texteditor.cpp) uses `ExTextLayout` in both configurations.

The debug executable for Visual Studio 2022 is `build-vs2022/extkbldr/x64/Debug/extkbldr.exe`.
Visual Studio 2026 uses the `build-vs2026` folder and the release configuration uses the `Release`
folder.
The [Windows command examples](../docs/refdoc/en/app/extkbldr.md#build-and-run-on-windows)
show how to validate XML from the console and build with MSYS2 MINGW64.
Generated projects support `build-run` only on Linux with X11.

## Runtime API

[exux2.h](../libex2/exux/exux2.h) includes [excore.h](../libex2/exux/excore.h) and
[exbasic.h](../libex2/exux/exbasic.h) in `libex2/exux/`.
In C++, include `<exux2.h>` to create `ExBasic` subclasses such as `ExLabel` and `ExSlider`.
The builder generates an `ExLabel` for both `<Image>` and `<Label>`.
Both tags use `src` to select an image resource and `fit` to position it.
`<Image>` displays a placeholder if the image is missing.
`<Label>` displays text over the image.
Omit `src` to display only the text.
Register `<Image id="logo" file="logo.gif"/>` in `<Resources>` and set `src="logo"` on the widget
to display the first frame as a still image in the preview and the generated app.
Both use [ExRes::loadImage()](../docs/refdoc/en/api/ExRes.md#loadimage), so each build of
`libex2` needs the GIF decoder (`CONF_IMM_GIF=y` by default).
Use `file="logo.tiff"` to display the first page of a Classic TIFF file.
Both the preview and the generated app need `libex2` built with `CONF_IMM_TIFF=y` (the default).
The builder generates an `ExXmlButton`, a direct subclass of `ExBasic`, for `<Button>`.
To display an image and text together on a button in C++, use
[ExButton](../libex2/exux/exbutton.h), which derives from `ExLabel`.

[exbuilder.h](../libex2/exux/exbuilder.h) includes `exux2.h` and provides the
[XML document model](../libex2/exux/exdoc.h), [screen projects](../libex2/exux/exproject.h),
[code generation](../libex2/exux/excodegen.h), and [window management](../libex2/exux/exhost.h)
from `libex2/exux/`.
Console and GUI apps share the path, file, and environment functions declared in
[explat.h](../libex2/excu/explat.h).
`ExHost(argc, argv)` calls [ExHost::init()](../libex2/exux/exhost.h) and then initializes
the Main Watch.
Use [exWriteTextFile()](../libex2/exux/exproject.h) to save a single file.
The editor and preview open their windows on the GUI thread that
[ExHost::runGui()](../docs/refdoc/en/api/ExHost.md#rungui) starts.
For screens and projects, `render` draws on the main thread, as does `--snapshot` in the editor.
Both use the headless canvas in [ExHost](../libex2/exux/exhost.h).
The document loader and generated apps use
[ExRes::ensureDefaultFont()](../libex2/exux/excore.h) to check the declared fonts
before looking for a fallback.
The [widget reference](WIDGETS.md) lists properties and events for each XML tag.
To keep several screens open, use `ExDoc::buildIsolated()` to give each screen its own
resources.

## The GUI builder

```sh
bin=out/dbg/extkbldr_x11_x64_a.bin
"$bin"                                              # New screen
"$bin" edit extkbldr/ui/demo.xml --view widgets      # Screen design
"$bin" edit extkbldr/src/builder.h --view files      # Source editing
"$bin" edit extkbldr/ui/demo.xml --text              # Raw XML editing
```

### Window layout

Click the active view’s icon again to collapse the view and expand the editing area.
Use `--view` to choose the initial view.
[EditorView](src/editwin.h) manages one design tab and multiple text tabs.
Each tab has a separate document and undo history.
The [editor colors](src/editorstyle.h) do not affect the theme of the screen you design.
The [ExTk icon](src/editoricon.cpp) displays the name on one line to the left of the menu bar and
on two lines in the window icon.
On X11, the editor passes Korean file names and project titles as UTF-8.

| Toolbar button | `--view` value | Available actions |
| --- | --- | --- |
| Files | `files` | Click a folder to enter it or a file to open it. **Up** moves up one level, **Refresh** updates the list, and **New File** opens a blank Text tab. |
| Search | `search` | Search the current folder and its subfolders. Click a result to jump to the match in the Text tab. |
| Widgets | `widgets` | Choose a placement tool from the palette or select a widget in the tree. On X11, hold `Shift` or `Ctrl` while clicking to select multiple widgets. |
| Settings | `settings` | Edit the title and the width and height of the current screen. The title applies to the entire project. Select a module to edit from the list below. |
| Preview | `preview` | Try the widgets on the screen. Switch between 100%, 75%, and 50% to check the anchor layout. Press `Ctrl+T` to resume editing. |

| Area | Role |
|---|---|
| Menu and Top Tabs | Select a command or switch between design and text editing. |
| Canvas | Move or resize the selected widgets together. Drop them onto another visible container to change their parent. The canvas also shows anchor lines. |
| Properties tab | Edit the selected widget’s properties. When you select multiple widgets, the tab shows only properties with the same name and type on every selected widget. Toggle each flag separately and set anchors with the edge buttons. |
| Callbacks tab | Enter handler names for events such as `onClick`. Press + for a suggested name such as `btnOkClicked`. This tab also lists the document’s callbacks and provides a code generation button. |
| Resources tab | Add or remove fonts and images and set the default font. Choose a registered resource from the combo box in the widget properties. |
| Status line | Shows command results and errors, the position and size of a widget during a drag, events in test mode, and the cursor position in the text editor. |

### Opening files and searching folders

1. Open a folder in **Files** and click a file name.
   `<Screen>` and `<Project>` XML open on the Design tab, while other text files open on the Text
   tab.
   After saving the screen, choose **File → Edit XML Source** to open the XML as text.
2. To open a file, you can also press `Ctrl+O`.
   In the [Linux file dialog](src/filedlg_posix.cpp), press `Ctrl+L` and enter a path.
   Press `Enter` to go to that location.
   Use `Alt+↑` to move up one level or `Esc` to close the dialog.
   If you select an existing file when using **Save As**, the dialog asks you to confirm
   before overwriting it.
   [Windows](src/filedlg_w32.cpp) uses the system file dialog.
   After selecting an existing file, click **Yes** to replace it.
   Click **No** to choose another name.
3. Press `Ctrl+Shift+F`, type the search term, and then press `Enter` or **Search**.
   For example, search for `struct PropOverride` in `extkbldr/src` and click the result in
   `builder.h` to jump to the declaration.
   To use the keyboard, select a result with the arrow keys and press `Enter`.

The file browser and Linux file dialog list folders first in [WorkList](src/worklist.h).
Each reads up to 4,096 entries per folder.
[Folder search](src/workfiles.cpp) ignores ASCII case when searching files on disk.
It shows the first match on each line.
It skips symbolic links and the `.git`, `.svn`, `.hg`, `build`, `out`, and `node_modules`
subfolders.
Each search covers up to 4,096 entries, reads up to 8 MiB, and returns up to 500 lines.
To narrow the search, open a subfolder in **Files** and search again.

### Editing text

In **Text** (텍스트), choose wrapping, line numbers, whitespace marks, syntax highlighting,
and read-only mode.
Tabs occupy four cells, or two when **Two-cell tabs** is on.
Wrapping preserves the source and its line numbers.
With highlighting on, place the caret beside a bracket to see the matching pair of its kind.
Open a UTF-8 list with one word per line and choose **Next unknown word**.
The lookup compares NFC forms and ignores ASCII case.
It selects words missing from the list and does not check grammar or inflections.

On a Text tab, `Ctrl+F` searches the current document including unsaved edits.
Press `Ctrl+H`, enter a replacement, and choose **Replace** or **Replace all**.
Combine case sensitivity, whole words, and regular expressions as needed.
Literal searches compare NFC forms.
Regular expressions match the original text.
Use `$1` in a replacement to refer to a captured group.
Press `Ctrl+Z` once to undo a batch replacement.
`Ctrl+Shift+F` searches UTF-8 files of up to 2 MiB each on disk.

Use **Encoding** (인코딩) to open CP949 files or save as UTF-8, UTF-8 with a BOM, UTF-16LE,
UTF-16BE, or CP949.
The default open command detects UTF-8 and UTF-16 by their BOM and assumes UTF-8 without one.
Save XML used by the designer as UTF-8.
`Ctrl+P` exports the current buffer to grayscale A4 page images in a PDF file.
Text in the PDF cannot be selected or searched.

In an interactive session, the builder checks file sizes and modification times every five seconds.
It reloads changed files in clean tabs and reports conflicts with unsaved edits in the status bar.
Before saving, the editor compares the entire file with the original bytes.
**Recent** (최근) keeps up to ten paths with their encodings.
**Text → Restore session** first checks for an interrupted session.
Otherwise it reopens files from the last normal exit.
The builder saves unsaved text separately in plain text every five seconds.
Recovered drafts open in unnamed tabs.
Linux uses `$XDG_STATE_HOME/extkbldr/sessions` or `$HOME/.local/state/extkbldr/sessions` by default.
Windows uses `%LOCALAPPDATA%\extkbldr\sessions`.

The builder subclasses [ExTextEditor](../docs/refdoc/en/api/ExTextEditor.md).
[TextEditor](src/texteditor.h) shows line numbers and highlights the current line.
It distinguishes C++ keywords, XML tags, strings, and comments on each line.
The [shared text input component](../docs/refdoc/en/api/ExTextInput.md) uses XIM on X11 and IME
on Windows.
The editor underlines the text as you compose it and replaces the selection once when you
commit the text.
Canceling composition preserves the original text and selection.
Only committed text counts toward saved content, searches, and undo history.

Search for precomposed `한` in a file that contains the decomposed form `한`.
The editor compares both forms using
[NFC normalization in ICU](../docs/refdoc/en/api/ExTextLayout.md#exnormalizenfc).
It then jumps to the match in the original text.
The file name and contents retain their original forms.
The compatibility jamo `ㅎㅏㄴ` are distinct.

The [document](../libex2/exux/extextdocument.h) limits the original file and its decoded UTF-8
contents to 8 MiB each.
It rejects invalid input for the encoding and control characters other than tabs and line breaks.
The size limit does not apply to other modules’ XML files read to validate project links.
The editor preserves the BOM and line endings.
New lines match the first line ending in the file.
Line and column numbers start at 1.
Each tab or Korean character counts as one column.
Save the current tab before switching between the Design and Text tabs for the same XML file.
When you save the XML source, the editor validates the document before updating the screen
in the Design tab.
If the file changes on disk while you edit it, the editor stops the save operation.
If the project XML changes externally, the editor also blocks saving the module source.
To keep your edits, press `Ctrl+Shift+S` and choose another name.
When you reopen the same XML or save it on the Design tab, the editor compares the source
on the Text tab with the file on disk.
The editor skips this comparison if the Text tab has unsaved edits.
The editor reloads changed content and keeps the text undo history when the contents match.

| Input | Action in the Text tab |
| --- | --- |
| `Ctrl+Tab`, `Ctrl+Shift+Tab` | Switch to the next or previous text tab. Tabs keep their selections and scroll positions. |
| `Ctrl+F`, `Ctrl+H` | Find or replace in a text tab. On the Design tab, `Ctrl+F` opens folder search. |
| `Ctrl+G`, `Ctrl+Shift+G` | Select the next or previous match on a text tab. |
| `Ctrl+P` | Print the current text to PDF. |
| `Ctrl+Shift+N`, `Ctrl+W` | Create a new text file or close the Text tab. |
| `Ctrl+U` in the Linux file dialog | Clear the path or file name you are entering. When saving a new file, clear the default name, `untitled.txt`, and enter a name. |
| Drag the mouse, `Shift`+arrow key, `Ctrl+A` | Select a range or the entire document. |
| `Ctrl+X`, `Ctrl+C`, `Ctrl+V` | Cut or copy the selected text and paste it from the system clipboard. |
| `Tab`, `Shift+Tab`, `Enter` | Indent, outdent, or start a new line with the previous line’s indentation. |
| `Home`, `End`, `Ctrl+Home`, `Ctrl+End` | Move to the start or end of the current line or document. |
| `Ctrl+Z`, `Ctrl+Y` | Undo or redo. |

### Text size

Choose **Large Text**, **Small Text**, or **Default Text Size** from the **View** menu, or hold
`Ctrl` and press `+`, `-`, or `0`.
You can also use `Ctrl+=` or the numeric keypad’s `+` and `-` keys.
The default size is 13px and each step changes it by 1px.

| Active area | Effect | Range |
| --- | --- | --- |
| Design tab, Linux file dialog | Resize text in menus, panels, lists, and fields. The widgets you design keep their text size. | 10–16px |
| Text tab | Resize text and line numbers. Line spacing, the cursor, and the selection adjust to match. | 9–32px |

The editor remembers the two sizes independently until you close it.
`Ctrl+0` resets only the text size in the active area.

### Controls

With a menu open, move the pointer over another heading to switch menus.
Clicking outside closes the menu without activating a tool or clicking the canvas underneath.

| Input | Behavior |
|---|---|
| `↑` `↓` `←` `→` / `Enter` / `Esc` with menu open | Move between items or menus / Run the selected command / Close menu |
| `+ Screen` or `Ctrl+N` | Create a new screen. If you have not saved any changes, check the status line for instructions. Run the same command again to discard the change. |
| Unsaved edits when opening a search result | Press `Esc` to cancel or `Enter` to open. Other tabs keep their edits. |
| Palette `<` and `>` buttons or mouse wheel over the palette | Page numbers and navigation buttons appear when the window is too short to show all the tools. Scroll up for the previous page or down for the next. |
| Select a widget and drag on the canvas | Place the widget in the innermost visible container (`Screen`, `Panel`, `Group`, or `Dialog`) at the starting point. Drag to set the size or click to use the default size. |
| Click a widget or hold Shift or Ctrl while clicking (X11) | Click another widget to select it alone. Hold Shift or Ctrl to add a sibling to the selection or remove it. |
| Drag selected widgets | Move the widgets together. Drop them onto another container to change their parent. |
| Drag a resize handle | Resize the selection and scale its widgets proportionally. |
| Arrow keys (10px with Shift) | Move the selected widgets. |
| Widget → Match Width / Match Height | Select at least two siblings to apply the first widget’s width or height to the others. Positions and the other dimension stay the same. Undo the entire change in one step. |
| `Ctrl+Shift+L/R/T/B` | Align the left, right, top, or bottom edges. |
| `Ctrl+Shift+E/M` | Horizontal/vertical center alignment |
| `Ctrl+Shift+H/V` | Distribute three or more selected widgets horizontally or vertically. |
| Preview `100%/75%/50%` | Resize the live preview to check anchors without changing the document size. Below 100%, you can select widgets and inspect or edit properties, but you cannot drag to create, move, or resize widgets. |
| `격자/스냅` | Toggle the canvas grid and 4px snapping together. |
| `Delete` | Delete |
| Design tab `PageUp`/`PageDown` | Send the selected widget forward or backward. |
| `Esc` | Cancel placement, a move, or a resize. If there is nothing to cancel, select the parent widget. |
| `Tab`, `Shift+Tab`, `↑` `↓` | Move between editable property fields. Press `Enter` to apply a change or `Esc` to cancel it. |
| `↑` `↓`, `Esc` in a combo box list | Browse items or close the list. The widget selection on the canvas stays the same. |
| `Ctrl+Z` / `Ctrl+Y` | Undo / Redo |
| `Ctrl+S` / `Ctrl+Shift+S` | Save the active tab or save it under another name. For a screen in a project, use `Ctrl+S` to save it at the specified path. |
| `Ctrl+O` / `Ctrl+Shift+F` | Open the file dialog or folder search view. |
| `Ctrl+D` | Duplicate |
| `Ctrl+G` | Generate code on the Design tab. |
| `Ctrl+T` | Start a preview of the design screen or return to editing. |
| Mouse wheel over property panel or widget tree | Scroll the area with the pointer. |

- **Input validation** rejects out-of-range integers, invalid color formats or anchor names,
  reserved or duplicate IDs, and unsupported events.
  The status line explains the error and the document stays valid.
- You can select hidden widgets and their children in the widget tree.
  The canvas skips them when selecting widgets or finding a parent for a new widget.
  When a selection includes hidden widgets, only the visible widgets have outlines.
  Release `Shift` and drag to move just the widget under the pointer.
  Changing the selection during a drag cancels the move or resize.
- **Anchors for multiple widgets** have a blue background when all selected widgets use the
  anchor and a blue border when only some do.
  Click an edge to enable or disable that anchor for the selection and leave the others unchanged.
  Press `Ctrl+Z` once to undo the change.
- **Raw input on X11** reaches the virtual handler `ExHost::onX11Event(const void*)` as a
  `const XEvent*` for key and button presses and releases, pointer motion, and pointer entry
  and exit.
  Return `false` to continue with XIM and default input processing or `true` to consume
  the event.
  The pointer is valid only during the callback.
  For multiple selection, the builder checks the Shift and Ctrl states on each click,
  independently of the last raw event.
- **Korean input** supports Hangul composition when an XIM input method is running, such as
  ibus or fcitx in XIM mode.
- **Test mode** lets you interact with widgets on the canvas.
  The status line shows each event as it occurs, for example
  `[테스트] btnOk.onClick value=0 → btnOkClicked()`.
  Returning to edit mode restores the state stored in the document.
- New screens without a specified path start as `untitled.xml`.
  If the name is in use, the editor adds a number, as in `untitled2.xml`.
  Choose a name in the file dialog the first time you save.
  If you generate code first, the editor prompts for a name and saves the XML.
- With a new path such as `edit new.xml`, the editor creates the XML file the first time you
  save or generate code.
  If a file appears at that path in the meantime, the editor asks before overwriting it.
- A `●` on the document tab and an `*` in the window title indicate unsaved changes.
  When switching to a new document or closing the window, check the status line for
  instructions on discarding changes.
- Saving XML in the Design tab puts attributes in a consistent order and removes
  comments.
  To preserve comments, edit the XML in the Text tab.

### Generating code

On the Design tab, choose **Build → Generate Code** or press `Ctrl+G` to create the following
files in the same directory as the document.
The editor saves unsaved documents first.
The command generates code without building or running the app.

| File | Contents | What happens on regeneration |
|---|---|---|
| `<name>_ui.h/.cpp` | Widget members, `build()`, and empty virtual handlers | Update matching generated files only |
| `<name>.h/.cpp` | Handler overrides in user code | Preserve implementations, add new callbacks, and update `override` in generated declarations |
| `<name>_main.cpp` | `main()` calls `ExHost::runGui()`. On the GUI thread, `runWindow()` creates the window and its widgets. | Create only when missing |
| `<name>.mk` | Build rules | Create only when missing |

For projects generated with an earlier version, run `gen` again with the same XML.
In the preserved `<name>_main.cpp` file and user code, replace `EtHost` with `ExHost` and
`<etbuilder.h>` with [`<exbuilder.h>`](../libex2/exux/exbuilder.h).
Update other toolkit types and free functions to use the `Ex` and `ex` prefixes.
For custom widgets, update the [declaration macros](../libex2/exux/exbasic.h) to
`EX_DECLARE_CLASS`, `EX_DECLARE_CLASS_BASE`, and `EX_DECLARE_CONTAINER_CLASS`, then rebuild.

`gen -o` creates the output directory and any missing parent directories.
If a regular file blocks the path, the builder reports an error and leaves the file intact.
By default, if the builder cannot verify that an existing callback file belongs to this screen,
it stops before writing any files.
For older unmarked files, the builder checks class definitions or related headers.
If there is a conflict, choose another base name with `--name` or change the output directory.
`--force` skips this check and overwrites user code.
The builder writes and closes all temporary files before replacing the originals.

```sh
out/dbg/extkbldr_x11_x64_a.bin gen extkbldr/ui/demo.xml --main -o out/demo-ui
make -C out/demo-ui -f demo.mk
out/demo-ui/demo
```

For a single screen, the builder appends `Form` to default user class names that conflict
with X11, such as `Screen`, `Window`, and `Status`.
For example, `screen.xml` generates the user class `ScreenForm`.
Regenerating only the UI with `--no-stub` keeps the UI class name `ScreenFormUi`.
If the previous generated header declared `ScreenUi`, the new header also provides `ScreenUi`
for the existing entry point.
When generating a user class, the builder rejects `--class` names that conflict with X11.
Generation also stops if a handler name matches a generated class name.

Write callback bodies in `<name>.cpp`.
The builder preserves your code when you add callbacks and regenerate the files.
The builder also preserves handlers whose parameters have the `[[maybe_unused]]` attribute.
Handler names that appear only in comments or strings do not count as function definitions.
When you rename or disconnect a callback, the builder keeps the original function body and removes
only `override` from the generated declaration.
Reconnecting the same name restores `override`.

## Projects and dialogs

In a `<Project>`, `<Dialog file="…">` identifies a module that references a separate screen file.
The [Dialog widget in the palette](#camera-selection-example) contains children within the current
`<Screen>`.
It becomes modal when you call `open()`.

Existing `<Screen>` files do not change format.
List the start screen and dialogs in a separate project XML file and declare their links as
shown in the [settings example](ui/settings-project/settings-demo.xml).

```xml
<Project startup="main" title="설정 예제">
  <Window id="main" file="main.xml"/>
  <Dialog id="settings" file="settings.xml"/>
  <Link module="main" widget="btnSettings" event="onClick" action="open" target="settings"/>
  <Link module="settings" widget="btnClose" event="onClick" action="close"/>
</Project>
```

- A project has one startup `Window` and at least one `Dialog`.
  The builder resolves each module’s `file` relative to the project XML and each resource
  relative to the corresponding `<Screen>` file.
  Modules can reuse resource IDs without overwriting each other’s resources.
- `open` opens the dialog on the Start screen, and `close` closes the current dialog.
  The linked widget must have an explicit `id` and support `onClick`.
  Assign either a project link or a C++ handler to the widget’s `onClick`.
- Select a module in the **Settings** view on the left or in the **Project** menu.
  If you change the title or screen size in **Settings**, press `Ctrl+S` before switching
  modules.
  Select a widget and choose Open or Close under **Callbacks → Project Link**.
  `Ctrl+S` saves the current screen and link.
  The editor tracks link changes separately from the screen’s undo history.
  Remove the link before undoing or redoing any change that would remove the linked widget.
- `Ctrl+T` tests from the start screen regardless of the module you are currently editing.
  You can open the dialog with the Settings button and close it with the Close button or `Esc`.
  Only one dialog opens at a time.
  While it is open, the start screen receives no pointer input.

```sh
proj=extkbldr/ui/settings-project/settings-demo.xml
out/dbg/extkbldr_x11_x64_a.bin check "$proj"
out/dbg/extkbldr_x11_x64_a.bin edit "$proj"
```

Each time you run `gen` on a project, it rewrites `<name>_project.h/.cpp` with the embedded
project and screen XML.
The generated `load()` uses [ExPath::join()](../libex2/excu/explat.h) to join the resource
directory and the project file name.
To update an existing project loader, rerun `gen` on the same project XML.
Without `--name`, the builder preserves Korean characters, internal spaces, and periods in the
project file name after removing its extension.
For unsupported file names, the builder derives a distinct output name from the original name.
For projects, `--name` accepts ASCII letters, digits, underscores, and hyphens.
For output names containing Korean characters, the builder encodes the UTF-8 bytes in hexadecimal
to distinguish the generated C++ class names.
Use `--class` to specify a class name.
`--main` creates `<name>_main.cpp` for user code and `<name>.mk` for the Linux build.
By default, the builder checks the original project XML path and preserves the same project’s
`<name>_main.cpp` and `<name>.mk`.
When possible, the builder records the project path relative to the output folder so both
folders can move together.
`--force` skips the project ownership check and overwrites both files.
Even with `--force`, generation stops before writing if a generated file, Linux executable,
or intermediate build file would overwrite an input XML file.
For example, if the project `main.xml.xml` uses a module named `main.xml`, the executable
would have the same name as the module.
Choose a separate output directory with `-o`.
Generation also stops if the executable path contains another project XML file or user source.
The generated app needs the font and image files at runtime but can run without the XML files.
If you move the files, preserve their relative paths and pass the new project base directory
as an argument to the app.
For paths containing `..`, keep any module directories that the path traverses.
Resources with absolute paths are unaffected by this argument.
To connect C++ callbacks, call `doc.bind()` in `onModule` in the generated `main`.
For the files generated from a single `<Screen>`, see [Generating code](#generating-code).

### Build and run on Linux with X11

Open a project and choose **Build → Build and Run**.
The builder saves your changes, validates the project, generates code, builds it with `make`,
and starts the app in a separate window.
The builder remains responsive during the build and while the app runs.
If a step fails, the status line identifies it.
The terminal shows the path to the log file containing compiler and app output.
If compilation fails, the builder leaves any previous executable unused.

For command-line use, follow the [build instructions](#build) for X11, then run the commands below.

```sh
proj=extkbldr/ui/settings-project/settings-demo.xml
out/dbg/extkbldr_x11_x64_a.bin build-run "$proj" -o out/settings-demo
# Check compilation only in a headless environment
out/dbg/extkbldr_x11_x64_a.bin build-run "$proj" -o out/settings-demo --build-only
```

Without `-o`, the output goes to `build/<name>/` under the directory containing the project XML.
The builder updates `<name>_project.h/.cpp` and preserves `<name>_main.cpp` and `<name>.mk`.
Each run writes a separate `build-run.log.*` in the output directory.

Use `-o` to reuse a directory created with `gen --main`.
If you specified `--name` or `--class` with `gen`, pass the same values to `build-run`.
`build-run` starts a separate build without inheriting control settings such as `MAKEFLAGS`
from the parent Make process.
A dry run in the parent Make process therefore does not skip compilation in this build.

The app runs in the output directory.
By default, resource paths remain relative to the original project.
Builds and app runs are noninteractive, so standard input immediately returns EOF.
For apps that read terminal input, build with `--build-only` and run the executable directly
from a terminal.
On the command line, `build-run` waits for the app to finish and returns its exit code.
Closing the builder or stopping the command while running also terminates the task.

Build and Run supports `<Project>` on Linux with X11.
You can still generate code for a single `<Screen>` and use **test mode** (`Ctrl+T`) in the
project editor.

## Commands

In this table, `extkbldr` denotes `out/dbg/extkbldr_x11_x64_a.bin` in the default x86-64 X11 build.

| Command | Description |
|---|---|
| `extkbldr [edit] [file] [--text] [--view view]` | `--text` opens XML as text. `--view` selects the [view on the left](#window-layout). Save the editor screen as a PNG with `--snapshot out.png`. On the Design tab, set the selected widget, panel tab, and active tool with `--select id`, `--tab props\|callbacks\|resources`, and `--arm Widget`. |
| `extkbldr check <file>` | Validate the screen or project and its links. Write diagnostics to standard error and exit with status `1` on error. If loading a `<Project>` or validating its links fails, the command prints no summary to standard output. |
| `extkbldr preview <file> [--outline]` | Open a preview window. On X11, saving a single screen reloads it automatically. A project opens its initial screen and follows dialog links without automatic reloads. |
| `extkbldr render <file> -o out.png [--outline]` | Render a PNG without a display. For a project, render its initial screen. |
| `extkbldr gen <file> [-o dir] [--name base] [--class Name] [--no-stub] [--main] [--force]` | Generate C++ code. `--main` also creates an entry point for execution. For a single screen, preserve user implementations, update declarations, and add new handlers (`updated`). |
| `extkbldr build-run <project.xml> [-o dir] [--name base] [--class Name] [--build-only]` | Validate, generate, compile, and run a project on Linux with X11. Use `--build-only` to stop after compilation. |
| `extkbldr classes [--md]` | List widgets and properties. The builder uses this output to generate [WIDGETS.md](WIDGETS.md). |

Using another command’s options, such as `--main` with `render`, causes an error.
Option values must be nonempty and cannot start with `-`.
For a file name starting with `-`, use a path such as `-o ./-out.png`.

You can omit `edit` for existing files and new `.xml` paths.
For a new `.XML` path, specify `edit` explicitly as in `extkbldr edit fresh.XML`.

`edit --text` opens an empty Text tab by default.
If you supply a path, the editor opens that file.
For text files, use `--view files` or `--view search`.
When using `--arm` and `--view` together, specify `--view widgets`.

Use `--set id.prop=value` with `preview` or `render` to inspect a specific state
without running application code.
Repeat the option to set multiple properties.
For example, use `--set btnStop.enabled=true --set chkBt.checked=true`.

The following controls apply to `preview` for a single screen.

| Input | Behavior |
|---|---|
| `Esc` | Cancel the current edit or close an open combo box list. If neither applies, exit the preview. |
| `o` | Toggle display of widget borders |
| `r` | Force a reload. |
| Right-click | Print the properties and handlers of the widget under the pointer. |

When a text field has focus, `o` and `r` enter characters in that field.
The log records events in the form `[event] btnApply.onClick value=0 -> applyClicked`.

In a project `preview`, click a linked widget to open or close a dialog.
Each press of `Esc` cancels input, closes the dialog, or exits the preview, in that order.

## Document types

```xml
<Screen id="mainScreen" w="800" h="480" bg="#1E1F24">
  <Resources>
    <Font id="body" file="font/NanumGothic.ttf" default="true"/>
    <Image id="logo" file="img/logo.png"/>
  </Resources>
  <Panel id="header" x="0" y="0" w="800" h="56" anchor="left,right,top" bg="#2B2D35">
    <Label id="title" x="20" y="0" w="460" h="56" text="제목" fontSize="22"/>
  </Panel>
  <Button id="btnApply" x="620" y="400" w="160" h="48" anchor="right,bottom" text="적용" onClick="applyClicked"/>
</Screen>
```

- **Root element** — Use `<Screen w h>` as the root.
- **Coordinates and anchors** — Specify `x y w h` in the parent’s coordinate system.
  Use `anchor` to attach a widget to its parent’s edges (`left`, `right`, `top`, `bottom`).
  The default `left,top` keeps the same absolute position.
  Anchoring both edges on an axis resizes the widget along that axis.
  Anchoring only `right` or `bottom` moves the widget to preserve the gap to that edge.
  Both `anchor="none"` and `anchor=""` leave all edges free.
  Clearing all anchors in the Properties tab saves `none`.
  Press × to remove the attribute and restore the default.
  In an `ExHost` window that supports resizing, the root `Screen` follows the host canvas size when
  the window size changes.
- **Resources** — Place `<Resources>` directly under `<Screen>`.
  Resolve file paths relative to the document.
  When you save to another folder, the design and preview resolve relative paths from that folder.
  The Properties combo box displays `|` as `&#124;` and `&` as `&amp;` in resource IDs.
  The editor saves the original ID of the selected resource.
  - If no declared font is usable, the search order is `EX_FONT`,
    `<document-dir>/font/NanumGothic.ttf`, then system fonts.
    The generated code searches in the same order.
- **Colors** — Use `#RGB`, `#RRGGBB`, `#RRGGBBAA`, or a name such as `white` or `transparent`.
- **Widget id** — Use a valid C++ identifier that is not a reserved word.
  The ID becomes a member name in the generated code.
  A widget without an ID gets a local variable such as `label1`.
- **Events** — Assign C++ handler names to `onClick`, `onChange`, `onPress`, and
  `onRelease` using valid C++ identifiers.
  [WIDGETS.md](WIDGETS.md) lists the events each widget supports.
- In `ListBox`, `ListView`, `ComboBox`, and `TabBar`, separate entries in `items` with vertical
  bars, as in `items="자동|수동|예약"`.

## Standard widgets

| Category | Widgets |
|---|---|
| Document Root | Screen (create a new document with `+ Screen`) |
| Container | Panel, Group, Dialog |
| Display | Label, Image, ProgressBar, Gauge, Surface |
| Buttons and selection | Button, CheckBox, RadioButton, Switch, TabBar |
| Value input | TextField, TextEditor, Slider, SpinBox |
| List | ListBox, ListView, ComboBox |

Of the [21 registered types](WIDGETS.md), `Screen` serves as the root of each document.
The [palette](src/editwin.cpp) offers placement tools for the other 20 types.
For example, `edit --arm ListView` opens the palette page containing ListView and activates
its placement tool.
The editor rejects `--arm Screen`.
Use `+ Screen` to create a screen.
The [palette regression test](test/editor_main.cpp) checks that every placement tool remains
accessible after you shrink the window.

Resizing the preview in the [gallery](ui/widgets.xml) changes the width of the top `Panel`.
The `Group` containing the tabs keeps its right margin.
The [class hierarchy](../docs/refdoc/en/api/ClassHierarchy.md#libexux) relates each XML tag’s
generated class to the C++ widgets.

After modifying the widget's properties or events, rebuild the editor and update the reference.

```sh
make -j4 extkbldr
out/dbg/extkbldr_x11_x64_a.bin classes --md > extkbldr/WIDGETS.md
```

- **RadioButton** allows one selection among buttons with the same parent and `group`.
  The newly selected button emits `onChange` with the value 1.
- **SpinBox** repeats the adjustment while you hold down the − or + button.
  The value stays between `min` and `max`.
- **ListBox** supports dragging to scroll and tapping to select.
  Each tap triggers `onClick`, while `onChange` fires only when the selection changes.
- **ComboBox** opens a drop-down list above the other widgets when you tap it.
  If there is too little space below the control, the list opens upward.
  Tap outside the list to close it without selection.
- **Gauge:** 270° arc gauge (read only).
  Specify the arc color with `fg`.

### Camera selection example

Open the [gallery](ui/widgets.xml) and press `Ctrl+T` to enter test mode.
Select `Camera 03` in the list view at the bottom.
The status line shows the value 2 for `selectionChanged`.
Test mode displays event and handler names.
Connect the frame source and the action that opens the modal dialog in your app.

Changing `font`, `fontSize`, or `fg` on `viewFiles` applies only the specified settings to row text.
Clearing the settings restores the default font, 14 px size, and white text.
The scroll buttons and track keep their appearance.

| Widget and ID | XML properties and behavior | Application API |
| --- | --- | --- |
| `ListView viewFiles` | In `items`, vertical bars separate nine camera names. `selected="1"` selects the second camera, and `-1` clears the selection. When the user changes the selection, `onChange` receives a zero-based index. | Read the selected index with `getSelected()` on [ExXmlListView](../libex2/exux/exxmllistview.h). Use `view()` to access the underlying [ExListView](../libex2/exux/exlistview.h). |
| `Surface previewSurface` | The `placeholder` text **프레임 대기 중** (Waiting for a frame) appears until the first frame arrives. | On the GUI thread, call `producer()` on [ExXmlSurface](../libex2/exux/exxmlsurface.h). The worker calls `publish()` on a copy of the handle to fill the ARGB32 image. The GUI calls `present()` to display the latest completed frame. See the [frame delivery example](../docs/refdoc/en/api/ExSurface.md#examples). |
| `TextEditor txtNotes` | `wrap="true"` wraps long lines. Each edit calls `notesChanged`. | Read the current document with [ExTextEditor::text()](../docs/refdoc/en/api/ExTextEditor.md#setdocument). |
| `Dialog sampleDialog` | The dialog displays its `title`, **카메라 설정** (Camera Settings), and its child widgets. The `onClick` handler for `btnApply` is `applyClicked`. | Call `open()` on [ExXmlDialog](../libex2/exux/exxmldialog.h) to start a modal session. The `onChange` handler `dialogFinished` receives 1 from `accept()` or 0 from `reject()`. |

Run the following code once on the GUI thread after a successful call to
`ExDoc::load("extkbldr/ui/widgets.xml", parent)`.
Click **확인** (OK) in the left column to open the hidden dialog and move focus to `btnApply`.
Click **적용** (Apply) to display the selected camera name in the area reserved for the
first frame.
Keep the connected widgets alive until you unload the document.

```cpp
#include <exbuilder.h>

bool connectGallery(ExDoc& doc) {
    auto* list = doc.get<ExXmlListView>("viewFiles");
    auto* preview = doc.get<ExXmlSurface>("previewSurface");
    auto* dialog = doc.get<ExXmlDialog>("sampleDialog");
    auto* apply = doc.get<ExXmlButton>("btnApply");
    if (!list || !preview || !dialog || !apply) return false;

    dialog->setVisible(false);
    const int show = doc.bind("okClicked", [dialog, apply](ExBasic&, int32) {
        dialog->open(apply);
    });
    const int accept = doc.bind("applyClicked", [dialog](ExBasic&, int32) {
        dialog->accept();
    });
    const int done = doc.bind("dialogFinished", [list, preview](ExBasic&, int32 accepted) {
        if (!accepted) return;
        const char* name = list->view().getItemText(list->getSelected());
        if (name) preview->setPlaceholder(name);
    });
    return show == 1 && accept == 1 && done == 1;
}
```

## Input and focus

Test mode, preview, and generated apps all use the same widgets.
If a receiver connected to `ExHost::onKey` sets `consumed`, key processing stops.
Otherwise, `ExFocusScope` passes the key from the focused widget up the parent chain.

| Controls | Behavior |
|---|---|
| `Tab`, `Shift+Tab` | Cycle through visible widgets that accept input. While a dialog is open, focus stays inside it. |
| `Enter`, `Space` | Activate the focused button or selection control. |
| Arrow keys, `Home`, `End` | Change values in sliders, spin boxes, tabs, and lists. Lists also support `PageUp` and `PageDown`. |
| `Enter`, `Esc` from the combo list | Confirm or cancel your choice. |
| `Esc` in a dialog | Close the dialog and restore the previous focus unless a widget handles the key first. |

[ExTextField](../libex2/exux/extextfield.h) edits one line by default.
Use `<TextField multiline="true">` to edit multiple lines.
Use `<Label wrap="true">` to wrap a message to the available width.

```xml
<TextField id="txtName" x="20" y="60" w="208" h="36" placeholder="이름 입력" onChange="nameChanged"/>
```

In a single-line field, press `Enter` or move focus to commit the text.
In a multiline field, `Enter` inserts a line break and moving focus commits the text.
Press `Esc` to restore the last committed value.
In C++, returning `false` from `onCommit` rejects the change.
After a commit, `onChange` receives 0 as its integer argument.
Read the text with `txtName->getText()`.

## Using generated code

The builder and runtime libraries use [MPL-2.0](../../LICENSE).
New C++ files and makefiles include the [MIT notice](../../LICENSE-MIT) for ExTk templates.
User code, XML, and resources retain their own terms.
The builder does not insert notices into existing user files.

To insert a single screen into an existing app, omit `--main`.

```sh
out/dbg/extkbldr_x11_x64_a.bin gen extkbldr/ui/demo.xml -o out/demo-code
```

| File | Description | When regenerating |
|---|---|---|
| `demo_ui.h/.cpp` | Widget members, `build()`, and empty virtual handlers in `class DemoUi` | The builder updates matching generated files only. Leave these files unchanged. |
| `demo.h/.cpp` | Handler implementations in `class Demo : public DemoUi` | Preserve existing implementations, update declarations, and add new handlers |

When migrating an existing project, change the first parameter of the event handler declarations
and definitions in `demo.h` and `demo.cpp` to `ExBasic&`.
Use `doc.get<ExLabel>("preview")` to look up a widget whose `src` and `fit` you need to access.
Use names such as `ExEvent::Click` for widget events in user code.
Keep XML event attributes such as `onClick` unchanged and run `gen` again.
Use `<exbasic.h>` wherever you include the base class header directly.

Headers in `libex2/exux/` and generated headers use include guards of the form `__filename_h__`.
`demo_ui.h` uses `__demo_ui_h__` and `demo.h` uses `__demo_h__`.
For file names containing hyphens, such as `settings-demo_project.h`, replace each hyphen
with an underscore in the guard.

Keep the `Demo` object alive while the screen is in use.
Pass the original directory of the XML document as `resDir`.
If a declared resource fails to load, the generated `build()` keeps the widgets and returns `false`.
If it cannot create a widget or set an ID, it destroys the partial tree, resets the widget members
to `nullptr`, and returns `false`.

```cpp
#include "demo.h"

bool setupDemo(Demo& ui, ExWidget* parent, const std::string& resDir) {
    if (!ui.build(parent, resDir)) return false;
    ui.sldBright->setValue(50);
    return true;
}

// Fill in the handler body generated in demo.cpp.
void Demo::applyClicked(ExBasic&, int32) {
    prgDownload->setValue(0);
}
```

Specifying `--main` also creates an entry point and a Makefile for Linux.
The builder searches the parent directories of the executable for a source tree containing
both `libex2/exux/exbuilder.h` and `libex2/extk/extk2.h`.
With an external `OUTDIR`, the builder uses the source tree specified at compile time.
If you use the generated Makefile elsewhere, set `EXTK` to the absolute path of
`extk-1.2/`.
Select the build configuration with `CONF`, `MACH`, and `RELEASE_BUILD`.
The standard library paths are `$(EXTK)/out/dbg/` for debug and `$(EXTK)/out/rel/` for release.
For libraries in another directory, set `OUTDIR` to that directory.
The generated Makefile places the executable in the directory where you run it, such as
`out/demo-ui/` in this example.

New Makefiles store objects, dependencies, build settings, and the `cksum` result for the
executable in `.<name>.build/`.
Both the build and `clean` stop if the file at the executable path differs from the build record.
If you modified the executable, move it elsewhere before rebuilding.

Switching between X11 and fb0 in the same directory rebuilds the executable under its original name.
Each `.cpp.o.d` file records the headers a source file includes directly or indirectly.
Changing a header recompiles only affected sources.
Changing only the linker options relinks the executable.
With unchanged settings and inputs, `make -q -f demo.mk` returns exit status `0`.

The generated Makefile sets `EXTK_LIB` to `$(OUTDIR)/libexux$(SUFFIX).a`
and `EX2_LIB` to `$(OUTDIR)/libex2$(SUFFIX).a`.
With GNU Make 4.2 or later, it reads the `.a.abi` files beside the archives.
It compares the display backend, architecture, debug or release mode, PPOLL, and RTTI settings.
The app inherits PPOLL and RTTI settings from the libraries unless explicitly specified.
Conflicting settings or a missing file in a pair stop the build.
For older archives with neither file, specify matching settings manually.

The builder preserves existing `.mk` files because they may contain custom settings.
To adopt the new rules, run `gen --main` in another directory and merge the changes.

To compile the generated C++17 code directly on Linux from `extk-1.2/`, specify
`-Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -Ilibex2/exux`.
Add `-DCONF_X11` for X11 builds.
Follow the [generated Makefile](src/projectgen.cpp) and link the matching static archives
`libexux` and `libex2` in that order, followed by the system libraries.
See [test/gen_main.cpp](test/gen_main.cpp) for a complete example.
For examples of loading screens at runtime and handling widget input, see
[test/widgets_main.cpp](test/widgets_main.cpp).

## Loading XML at runtime without generating code

Keep the document alive while the screen is in use.
The `ExDoc` destructor releases the widget tree.
`unload()` destroys the tree even after the parent leaves its window.
`buildIsolated()` requires a parent attached to a window.
`load()` and `build()` also accept detached parents and replace shared resources once the screen
is complete.

If the model or parent is invalid or a widget factory fails, the previous screen stays in place.
`report()` shows the document path and diagnostics from the latest attempt.
If a callback requests another build or unload on the same document during replacement, the
later request takes precedence.
The interrupted build returns `false`.

`find()` and `get<T>()` include automatic IDs and children added at runtime.
They skip empty IDs and detached or destroyed children.
XML loading and runtime renames reject duplicate IDs within the same screen.
If reattaching a widget introduces a duplicate, a depth-first search starts at the root and
returns the first match in child order.
If `ExBasic::setId()` fails, it preserves the name and ID and returns `false`.
When chaining `--set` options, use the new ID in the next argument after a rename.

The XML loader and generated C++ code set all ordinary properties before the first layout.
The `ListBox` in the [selection example](test/selection.xml) shows `seven` regardless of the order
of `selected` and `fontSize`.
Run `gen` again to apply the new initialization order to existing generated screens.

```cpp
#include <exbuilder.h>

bool loadDemo(ExDoc& doc, ExWidget* parent) {
    if (!doc.load("extkbldr/ui/demo.xml", parent)) return false;
    auto* slider = doc.get<ExSlider>("sldBright");
    auto* progress = doc.get<ExProgressBar>("prgDownload");
    if (!slider || !progress) return false;
    slider->setValue(50);
    return doc.bind("applyClicked", [progress](ExBasic&, int32) {
        progress->setValue(0);
    }) > 0;
}
```

## Adding widgets

1. Include `<exux2.h>`, derive the widget from [ExBasic](../libex2/exux/exbasic.h), and declare
   `EX_DECLARE_CLASS(MyWidget)` in the class.
2. Read widget state and draw only inside the supplied region in `paint()`.
   Update widgets in `onInput()` or a timer.
3. Define an `ExProp` table using the `EX_P_*` macros in [exbasic.cpp](../libex2/exux/exbasic.cpp).
4. Define `const ExClass MyWidget::klass`.
   Implement `MyWidget::create()` and register its factory in the `create` field.
   If the generated code needs a different factory name, set `cppFactory` to match.
   The default is `"create"`.
5. Call `ExRegistry::add(&MyWidget::klass)` in `main()`.

The `check`, `preview`, `render`, `gen`, and `classes` commands now recognize the new widget.

## Current limitations

- **Layout** supports absolute coordinates and anchors with fixed offsets.
  Automatic row, column, grid, and flex layouts are unavailable.
  A group is a container for child widgets.
  It does not arrange them automatically.
- **Styling** supports per-widget colors and themes (`ExTheme`) only.
  Style classes and state-specific styles are unavailable.
- **Input inheritance** blocks input to child widgets when you set `enabled="false"` on their
  container.
  The children retain their normal brightness.
- **The GUI builder** supports multiple selection among siblings on X11.
  Select a single widget to edit its callbacks.
  The editor saves each resource path as selected.
  It has no control for replacing the path of an existing resource.
- **Projects** require XML edits to add or remove modules or choose the startup module.
  Native multi-window support and Menu modules in generated apps are unavailable.
  Build and Run supports host Linux X11 only, without cross-build or debugger integration.
- **Generated apps** have been tested with the Linux X11 window backend.
  For a framebuffer target, supply your own `main()`.
- **Image** keeps the original corners of the image when you set `radius`
  on the widget.
