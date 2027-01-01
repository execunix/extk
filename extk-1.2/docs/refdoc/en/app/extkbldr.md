# extkbldr

[App index](README.md) · [API index](../api/README.md) · [Examples](#examples) · [Implementation walkthrough](#implementation-walkthrough) · [한국어](../../ko/app/extkbldr.md)

Design screens and dialogs in XML and validate the result. Save a screen as a PNG or generate C++ code from the XML. You can also search folders for UTF-8 source files and edit them.

## Implementation walkthrough

| Chapter | Key functions |
| --- | --- |
| [01 · From XML to the first editor frame](extkbldr-01.md) | `cmdEdit()` · `rebuildDesign()` |
| [02 · Hit testing and drag placement](extkbldr-02.md) | `hitTest()` · `canvasRelease()` |
| [03 · Property validation and undo](extkbldr-03.md) | `setAttr()` · `commitOrRevert()` |
| [04 · Text editing and Hangul search](extkbldr-04.md) | `findLines()` · `goTo()` |
| [05 · Project links and modal dialogs](extkbldr-05.md) | `bindLinks()` · `openDialog()` |
| [06 · Generating, building, and launching code](extkbldr-06.md) | `generateProject()` · `pollProjectBuild()` |

## Synopsis

```text
extkbldr [edit] [file] [--text] [--view files|search|widgets|settings|preview]
         [--snapshot image.png] [--select id]
         [--tab props|callbacks|resources] [--arm Widget]
extkbldr check file.xml
extkbldr render file.xml -o image.png [--outline] [--set id.prop=value]...
extkbldr preview file.xml [--outline] [--set id.prop=value]...
extkbldr gen file.xml [-o dir] [--name base] [--class Name]
         [--no-stub] [--main] [--force]
extkbldr build-run project.xml [-o dir] [--name base] [--class Name] [--build-only]
extkbldr classes [--md]
extkbldr --help
```

In the synopsis, `extkbldr` stands for `./out/dbg/extkbldr_x11_x64_a.bin` in an X11 development build on x86-64 Linux.
The `file.xml` argument accepts a single `<Screen>` or a `<Project>` document. The `build-run` command requires a project.

## Options

Each command accepts the options shown above. A required value cannot be empty or start with another option. Prefix a path starting with `-` with `./`, as in `-o ./-out`.

| Command | Action |
| --- | --- |
| `edit` | Start with a new screen if no file is specified. Read `.xml` and `.XML` files as screens or projects. You can omit `edit` for existing files and new `.xml` paths. For a new `.XML` path, use `extkbldr edit fresh.XML`. The editor creates the file on first save. The editor opens existing UTF-8 files with other extensions in the text tab. |
| `check` | Validate screen structure, properties, project modules, and links. Write diagnostics with filenames and line numbers to standard error and a summary to standard output. If loading a `<Project>` or validating its links fails, the command exits with status `1` without printing a summary. Use the [exit status](#exit-status) to determine success in scripts. |
| `render` | Save a single screen or the startup screen of a project as a PNG image. Requires `-o`. |
| `preview` | Show the screen in a separate window. For a single screen, reload the file on save. For a project, run the startup screen and its dialog links without automatic reloading. |
| `gen` | Generate C++ code. If you omit `-o`, the command saves the generated files in the current working directory. |
| `build-run` | Validate the project, generate code, build it with `make`, and run it in a separate process. The default output directory is `build/<name>/` under the directory containing the project XML file. |
| `classes` | List the properties and events of registered widgets. Use `--md` to print the same information in Markdown. |
| `--help`, `-h`, `help` | Print usage information and exit. |

| Option | Applicable commands and effect |
| --- | --- |
| `--text` | With `edit`, open XML source in the text editor. Omit the file to start a blank text document. |
| `--view` | Choose the [sidebar view](#description) to show when `edit` starts. For text files, use `files` or `search`. When combined with `--arm`, use `widgets`. |
| `--snapshot image.png` | Save the entire editor, including the current view and active tab, as a PNG image and exit. |
| `--select id`, `--tab tab`, `--arm Widget` | With `edit`, select a widget by ID, open a tab (`props`, `callbacks`, or `resources`), or choose the widget type to place on the canvas. `--arm ListView` opens the palette page containing the list view. `--arm Screen` fails because `Screen` can only be the root. |
| `--outline` | Show widget boundaries in `render` or `preview`. |
| `--set id.prop=value` | Override a widget property for the current `render` or `preview` operation. Repeat for additional properties. For a project, use widget IDs from the startup module. |
| `-o path` | Specify the PNG file for `render` or the output directory for `gen` and `build-run`. Both code generation commands create directories as needed. |
| `--name base`, `--class Name` | Set the output file base name and the C++ class name for `gen` and `build-run`. |
| `--no-stub` | With `gen` for a single screen, skip generation of the header and source files for user handlers. |
| `--main` | With `gen`, also generate the application entry point and a Linux makefile. |
| `--force` | Allow `gen` to overwrite existing user files. Back up any custom handlers or entry points first. |
| `--build-only` | Stop `build-run` after compiling and verifying the executable. This option works without an X server. |

## Description

The [editor](../../../../extkbldr/src/workbench.cpp) uses a dark theme inspired by VS Code. Select an icon on the vertical toolbar on the left to open the adjacent view. Select it again to collapse the view.
The builder supports one Design tab and multiple Text tabs. Each tab retains its document and undo history.
The [ExTk logo](../../../../extkbldr/src/editoricon.cpp) to the left of the menu and in the window icon uses overlapping letters in red, green, blue, and red. On X11, the editor sends Korean filenames and project titles to the window title in UTF-8.

| Tool | `--view` value | Sidebar actions |
| --- | --- | --- |
| Files (파일) | `files` | Click a folder to enter it or a file to open it. The designer opens `<Screen>` and `<Project>` XML documents. Other text files open in the text editor. |
| Search (검색) | `search` | Search the current folder and its subfolders. [Click a result](#open-and-search-text-files) to jump to its line and column in the text editor. |
| Widgets (위젯) | `widgets` | Choose a widget from the palette or select an existing widget in the tree. |
| Settings (설정) | `settings` | Edit the screen or project title and set the width and height of the current screen. In a project, select a module to edit. |
| Preview (미리보기) | `preview` | Start testing the design. Change the screen size to 100%, 75%, or 50% to check anchor layout. |

The [widget gallery](../../../../extkbldr/ui/widgets.xml) shows all [21 standard widget types](../../../../extkbldr/WIDGETS.md) on an 800 × 680 screen.
The root `Screen` contains the 20 types you can place from the palette.
Choose a widget on the left and drag on the canvas to size it. Click once to use its default size.
Set properties and callback names in the right panel. An application can load the saved document directly with [ExDoc](../../../../libex2/exux/exdoc.h) or use code generated by `gen`.

The XML loader and generated C++ code apply properties before the first layout. In the [selection example](../../../../extkbldr/test/selection.xml), the `ListBox` keeps the selected `seven` row visible in either order of `selected` and `fontSize`. If a `--set` option changes an ID, use the new ID in the next `--set` option.

![Editor showing btnOk selected in the widget gallery and its onClick handler okClicked on the callbacks tab](img/extkbldr-editor.png)

Select `Button btnOk` in the widget tree on the left. Resize handles appear around the OK button (**확인**) on the canvas. In the callbacks tab (**콜백**) on the right, the `onClick` row gives the handler name `okClicked`.

The gallery uses `ExLabel` for both `Image imgThumb` and the `<Label>` widgets. Both tags use `src` and `fit` to select and position an image. `<Label>` can [display text over an image](extkbldr-03.md#follow-a-property-row-into-the-xml). The `Button btnOk` widget is an `ExXmlButton`, a direct subclass of `ExBasic`. In C++, use [ExButton](../api/ExButton.md#setsrc) to display an image and text together on a button.

### Bottom row of the gallery

Press `Ctrl+T` to enter test mode and select `Camera 03` in the list view. The status bar shows `viewFiles.onChange` with value 2 and the handler `selectionChanged`. The [XML widget hierarchy](../api/ClassHierarchy.md#libexux) identifies the class for each tag.

| Tag and ID | Properties and usage |
| --- | --- |
| `ListView viewFiles` | Separate `items` with vertical bars. `selected="1"` selects the second item and `-1` clears the selection. When the user changes the selection, `onChange` receives the zero-based index. Call `view()` on [ExXmlListView](../../../../libex2/exux/exxmllistview.h) to access the internal [ExListView](../api/ExListView.md). |
| `Surface previewSurface` | The `placeholder` caption remains visible until the first frame is displayed. Obtain a handle with [ExXmlSurface](../../../../libex2/exux/exxmlsurface.h) `producer()` on the GUI thread. The worker fills an image with `publish()` and the GUI displays the latest frame with `present()`. See the [frame handoff example](../api/ExSurface.md#examples). |
| `TextEditor txtNotes` | Edit the two lines below the frame display. [ExTextEditor](../api/ExTextEditor.md) wraps long lines and calls `notesChanged` on each edit. |
| `Dialog sampleDialog` | The `title` and child widgets initially appear inline. Calling `open()` on [ExXmlDialog](../../../../libex2/exux/exxmldialog.h) starts a modal session. Call `accept()` in the `applyClicked` handler for `btnApply` to pass 1 to the `onChange` handler `dialogFinished`. Calling `reject()` passes 0. |

The [camera selection example](../../../../extkbldr/README.en.md#camera-selection-example) connects the list view, frame display, and dialog in C++.
In a `<Project>`, `<Dialog file="…">` defines a module that references a separate screen file.
The [settings project](../../../../extkbldr/ui/settings-project/settings-demo.xml) links the startup module `main` to the `settings` dialog module.
The `onClick` event of `btnSettings` opens the dialog, and the `onClick` event of `btnClose` closes it. Both screens share one window. While open, the dialog handles keyboard and pointer input.

The canvas ignores clicks on hidden widgets and their children. Select them in the tree to edit their properties. When a selection includes hidden widgets, only the visible widgets have outlines. Release `Shift` and drag to move just the widget under the pointer. For multiple selections, the inspector shows only properties with matching names and types across all selected widgets, regardless of selection order.

## Controls

With a menu open, move the pointer over another heading to switch menus. Clicking outside closes the menu without activating a tool or clicking the canvas underneath. You can also press `Esc` to close it.

The [menu bar](../../../../extkbldr/src/editwin.cpp) stays 30px high. While a menu is open, [setSelect()](../api/ExWidget.md#setselect) extends the input area to the bottom of the window. The focus outline stays on the menu bar. A separate widget draws the list and redraws the previous and new rows when the highlight moves between commands.

Use **View** (보기) to adjust the base font size for the designer controls and Linux file picker (10–16 px) or the text and line numbers in the source tab (9–32 px).
The two settings are independent and last until the editor exits. They leave the widgets on the canvas unchanged.

| Input | Action |
| --- | --- |
| `Ctrl++`, `Ctrl+-` | Increase or decrease the font size by 1 px. Pressing `Ctrl+=` also increases the size. The editor accepts `+` and `-` on the numeric keypad. |
| `Ctrl+0` | Reset the current font size to 13 px. |
| `Ctrl+O` | Open the file picker. If you changed the path in the designer, open that file directly. On Linux, press `Ctrl+L` to enter a path and `Enter` to follow it. Use `Alt+↑` to go to the parent folder or `Esc` to close the dialog. |
| `Ctrl+U` in the Linux file picker | Clear the current path or filename field. When saving a new text file, clear the default `untitled.txt` before typing a new name. |
| `Ctrl+Shift+F` | Open folder search. Enter a string and press `Enter` or click **Search** (검색). |
| Unsaved edits when opening a search result | Press `Esc` to cancel or `Enter` to open. Other tabs keep their edits. |
| `Ctrl+Tab`, `Ctrl+Shift+Tab` | Switch to the next or previous text tab. Tabs keep their selections and scroll positions. |
| `Ctrl+F`, `Ctrl+H` | Find or replace in a text tab. On the Design tab, `Ctrl+F` opens folder search. |
| `Ctrl+G`, `Ctrl+Shift+G` | Select the next or previous match on a text tab. |
| `Ctrl+P` | Print the current text to PDF. |
| `Ctrl+Shift+N`, `Ctrl+W` | Create a text file or close the text tab. |
| `+ Screen` or `Ctrl+N` | Start a new screen. To discard unsaved changes, repeat the command when prompted in the status bar. |
| Drag, `Shift`+arrow keys, `Ctrl+A` in the text editor | Select a range or all text. |
| `Ctrl+X`, `Ctrl+C`, `Ctrl+V` | Cut, copy, and paste using the system clipboard. |
| `Tab`, `Shift+Tab`, `Enter` in the text editor | Indent, unindent, or start a new line with the previous line's indentation. |
| Palette `<` and `>` buttons or mouse wheel | When the window is too short to show all widgets, the palette splits into pages. Scroll up over the palette for the previous page or down for the next page. |
| `Esc` while moving or resizing widgets | Cancel the drag and restore the original layout. |
| `PageUp` and `PageDown` in the designer | Raise or lower the selected widget. |
| Click the same palette button again or press `Esc` | Cancel placement. Placing one widget also clears the active tool. |
| `Ctrl+S`, `Ctrl+Shift+S` | Save the active tab or save it under another name. For a project module, use `Ctrl+S` to save to its assigned path. |
| `Ctrl+Z`, `Ctrl+Y` | Undo or redo an edit in the active tab. |
| Hold `Shift` or `Ctrl` and click | On X11, add a widget to the selection or remove it. Selected widgets must share a parent. |
| `Tab`, `Shift+Tab`, `Enter`, `Esc` | Move between property fields, accept an edit, or cancel it. An open combo box list handles arrow keys and `Esc` first. |
| `Ctrl+T` | Switch between testing and editing within the editor. A project test begins on the startup screen. |
| `Ctrl+G` | Generate C++ code on the Design tab. To compile and run a project in a separate window, choose **Build → Build and Run**. In the Korean interface, this is the second item in the sixth menu. |
| `o`, `r`, right-click | In a single-screen preview, toggle outlines, reload the document, or print widget information, respectively. A focused text field accepts `o` and `r` as text. |

### Save conflicts and code generation

When you open a new screen with a path, `Ctrl+G` saves the XML before generating code. If another file appears at that path before the first save, the editor asks before replacing it. After saving to a different folder, the designer and preview resolve relative image and font paths from the new folder.

If the project manifest changes on disk, the designer and XML source editor both stop the save. Keep a copy of your edits and reopen the project to check its links.

If another program changes or deletes an open standalone screen XML or text file, the editor stops the save. Press `Ctrl+Shift+S` to keep your edits under a different name.

## Environment

The editor draws the logo and window icons with Cairo by default (`CONF_CAIRO=y`) and with EXGL for `CONF_CAIRO=n`. To select EXGL, run `make CONF_CAIRO=n extkbldr` from `extk-1.2/` on Linux or `make -C extkbldr -f win32.mk CONF_CAIRO=n` in MSYS2. In Visual Studio, pass `/p:CONF_CAIRO=n` to MSBuild. Common widgets, XML screens, and generated apps use EXGL in both builds.

- The editor, preview, and newly generated applications use [`ExHost::runGui()`](../api/ExHost.md#rungui) to open windows on a separate GUI thread. `DISPLAY` specifies the X server to use. The commands `check`, `classes`, `render`, `gen`, and `edit --snapshot` run without a display or a separate GUI thread.
- `EX_FONT` specifies the first font file to try when no document font is usable. The next choices are `font/NanumGothic.ttf` relative to the document and then system fonts.
- The [Linux file picker](../../../../extkbldr/src/filedlg_posix.cpp) opens inside the builder window. The [Windows implementation](../../../../extkbldr/src/filedlg_w32.cpp) uses the system's Open and Save dialogs. Selecting an existing file for saving opens a confirmation prompt. Click **Yes** to replace the file or **No** to choose another name. On Linux X11, `build-run` requires GNU Make and a C++17 compiler.

## Files

| File | Generation and update rules |
| --- | --- |
| `<name>_ui.h`, `<name>_ui.cpp` | Each run regenerates the widgets and setup code for a single screen. |
| `<name>.h`, `<name>.cpp` | These files contain user handlers for a single screen. Regeneration preserves existing implementations and adds new handlers. |
| `<name>_project.h`, `<name>_project.cpp` | Each run regenerates these files with the embedded project and module XML. Distribute font and image files separately. |
| `<name>_main.cpp`, `<name>.mk` | The `gen --main` and `build-run` commands create these files and preserve existing files by default. |
| `build-run.log.*` | Logs in the output directory record compiler and application output. |

In `<name>_project.cpp`, `load()` calls [`ExPath::join()`](../api/ExPath.md#join) to join the resource directory and the project file name, then passes the result to [`ExProject::parse()`](../api/ExProject.md#parse). To update an existing loader, rerun `gen` on the same project XML.

By default, the builder stops before writing any files if a user file occupies a generated file path. For example, the user file `panel_ui.cpp` for `panel_ui.xml` has the same name as a generated file for `panel.xml`. Choose a different base name with `--name` or change the output directory. The builder replaces the originals only after it successfully writes and closes all temporary files.

Even with `--force`, generation stops before writing if a generated file, Linux executable, or intermediate build file would overwrite an input XML file. For example, if the project `main.xml.xml` uses a module named `main.xml`, the executable would have the same name as the module. Choose a separate output directory with `-o` or change the executable name with `--name`.

Generation stops if the executable path contains another project XML file or user source. New Makefiles store intermediate files and the `cksum` result for the executable in `.<name>.build/`. Both the build and `clean` stop if the file at the executable path differs from the build record. The builder preserves existing Makefiles by default. To adopt the new rules, generate into a separate directory, compare the files, and merge the changes.

The default project output name preserves Hangul, internal spaces, and periods in the filename stem. For example, `첫째.xml` and `둘째.xml` build in `build/첫째/` and `build/둘째/`, respectively, even with the same startup module. Generation stops if the outputs belong to a different project or the builder cannot identify the project for an existing launcher.

For a single screen, the builder appends `Form` to a default user class name that conflicts with an X11 name such as `Screen`, `Window`, or `Status`. For example, `screen.xml` generates `ScreenForm`. Regenerating only the UI with `--no-stub` keeps the name `ScreenFormUi`. If the previous generated header declared `ScreenUi`, the builder also provides that class for the existing entry point. When generating a user class, the builder rejects `--class` names that conflict with X11. A handler named after a generated class also causes an error. If the existing header declares a different class, generate into a new directory and transfer your code. See [ExCodegen](../api/ExCodegen.md) for how the builder identifies existing files and handlers.

When you rename or disconnect a handler on a single screen, the builder keeps the existing implementation and removes only `override` from the generated declaration. Reconnecting the same name restores `override`.

For a single screen from an earlier version, rerun `gen` on the same XML, then update the user handler declarations and definitions to `void name(ExBasic& sender, int32 value)`. The [code generator](../../../../libex2/exux/excodegen.cpp) preserves parameter types in existing user functions. [Image and label](../api/ClassHierarchy.md#palette-and-xml-tags) members both have type `ExLabel*`. The generator calls `ExLabel::createImage()` for `<Image>` and `ExLabel::create()` for `<Label>`.

## Exit status

- `0` indicates success. The `check` command succeeds if it reports only warnings.
- `1` indicates an argument, validation, output, build, or window initialization error. After a failed compilation, the tool does not run any executable left from an earlier build.
- When `build-run` starts an application, it waits for the application to exit and returns its exit status. If `SIGINT` or `SIGTERM` interrupts the command itself, it returns 128 plus the signal number.

## Examples

Start each example in `extk-1.2/`. Build the editor first.

```sh
make -j4 extkbldr
```

### Open and search text files

```sh
bin=./out/dbg/extkbldr_x11_x64_a.bin
"$bin" edit extkbldr/src/builder.h --view files --snapshot out/source.png
"$bin" edit extkbldr/ui/widgets.xml --text --snapshot out/xml-source.png
```

The first command captures the file list on the left and the contents of `builder.h` in the text editor. The second captures the XML source of the widget gallery.

![File explorer beside the text editor showing builder.h with line numbers](img/extkbldr-source.png)

For interactive search on X11, run the first command without `--snapshot out/source.png`.
Press `Ctrl+Shift+F`, type `struct PropOverride`, and press `Enter`. Click the `builder.h` result or select it with the arrow keys and press `Enter` to jump to the declaration.

[Text input](../api/ExTextInput.md) uses XIM on X11 and IME on Windows. If the input method supplies preedit text, the editor underlines it. A commit replaces the selection in one step. Cancellation keeps the original bytes and selection. Only committed text participates in saves, searches, and undo history.

When the text editor loses focus, the [focus handler](../../../../libex2/exux/extexteditor.cpp) clears any uncommitted preedit and scrolls the caret into view. In the editor grid, [halfwidth Hangul also occupies two cells](../api/ExTextLayout.md#exgraphemeboundaries). A search result’s column number can therefore differ from its grid position.

The source editor uses [NanumGothicCoding](../../../../appdemo/res/font/NanumGothicCoding.ttf) for ASCII when available and falls back to the toolkit default font. Try searching for precomposed `한` in a file containing decomposed `한`. Search compares text after [NFC normalization](../api/ExTextLayout.md#exnormalizenfc) and navigates to the matching grapheme in the original text. Filenames and contents retain their original encoding. Compatibility letters such as `ㅎㅏㄴ` remain separate.

In the [text editor](../api/ExTextEditor.md), under **Text** (텍스트), choose wrapping, line numbers, whitespace marks, syntax highlighting,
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

- The [text editor](../../../../extkbldr/src/texteditor.h) limits both the original file and the decoded UTF-8 to 8 MiB. It accepts only tabs and line endings as control characters and preserves the original BOM and line endings. If the file changes on disk before you save, the editor prompts you to save under a different name.
- Save the design, then choose **File → Edit XML source** (파일 → XML 소스 편집). Saving the source validates the document and refreshes the design. Save pending edits to the same file before switching tabs.
- Reopening a source file reloads external changes if there are no unsaved edits. If the contents match, the editor keeps the cursor and undo history. Project link validation can read other modules larger than the text tab’s 8 MiB limit.
- [Folder search](../../../../extkbldr/src/workfiles.cpp) reads files on disk, ignores ASCII case, and lists the first match on each line. Lines and columns start at 1. A tab or a grapheme cluster counts as one column.
- Search skips symbolic links and subfolders named `.git`, `.svn`, `.hg`, `build`, `out`, or `node_modules`. Each search examines up to 4,096 entries, reads up to 8 MiB in total, and displays up to 500 matching lines. To narrow the search, select a subfolder and try again.

### Save images of the screen and editor

```sh
bin=./out/dbg/extkbldr_x11_x64_a.bin
ui=extkbldr/ui/widgets.xml
"$bin" check "$ui"
"$bin" render "$ui" -o out/gallery.png --set chkAuto.checked=false
"$bin" edit "$ui" --select btnOk --tab callbacks --snapshot out/editor.png
```

The `gallery.png` image shows an 800 × 680 screen with the automatic start check box cleared. The `editor.png` image shows the editor with the callbacks tab open for the OK button. The XML file remains unchanged.

### Check the camera selection and placement tool

Override the three widgets for one render and capture the editor with the `Dialog` placement tool selected.

```sh
bin=./out/dbg/extkbldr_x11_x64_a.bin
ui=extkbldr/ui/widgets.xml
"$bin" render "$ui" -o out/camera.png --set viewFiles.selected=2 \
    --set 'previewSurface.placeholder=Camera 03' --set 'sampleDialog.title=Camera 03'
"$bin" edit "$ui" --arm Dialog --snapshot out/palette.png
"$bin" edit "$ui" --view preview --snapshot out/preview.png
```

In `camera.png`, the lower-left list view highlights the third row, `Camera 03`, in blue. Both the frame placeholder and the dialog title read `Camera 03`.
In `palette.png`, the `Dialog` tool is selected. The `--arm` option leaves placement on the canvas to the user.

In both `camera.png` and the editor snapshot `preview.png`, the [list view](../api/ExListView.md) shows `Camera 01` through `Camera 07` and the `^` and `v` labels on the up and down buttons. The earlier `--set` options apply only to that `render` command, so the preview highlights `Camera 02` as selected in the XML.

### Preview a different temperature without editing the XML

The gauge and spin box each have a `value` property. Override both values from 24 to 28 for one render, then compare the XML file with its original contents.

```sh
bin=./out/dbg/extkbldr_x11_x64_a.bin
ui=extkbldr/ui/widgets.xml
work=$(mktemp -d)
cp "$ui" "$work/original.xml"
"$bin" render "$ui" -o "$work/temperature.png" \
    --set gaugeTemp.value=28 --set spnTemp.value=28
test -s "$work/temperature.png" && cmp "$ui" "$work/original.xml" && printf 'OK\n'
```

Both widgets show `28°C` in the saved PNG. The last command prints `OK` if the PNG is nonempty and the original XML is unchanged. Render again without `--set` and both widgets return to `24°C`.

![Rendered widget gallery with the gauge and temperature spin box in the middle column both showing 28°C](img/extkbldr-temperature.png)

### Trace the OK button to its generated handler

Generate C++ for a single screen and use the [handler name in the editor](#description) to find the event binding and its implementation.

```sh
work=$(mktemp -d)
./out/dbg/extkbldr_x11_x64_a.bin gen extkbldr/ui/widgets.xml \
    -o "$work" --name gallery --class Gallery
grep -F 'this->okClicked(' "$work/gallery_ui.cpp"
grep -F 'void Gallery::okClicked(' "$work/gallery.cpp"
```

The generator uses [`exEventCpp()`](../../../../libex2/exux/excore.cpp) to write `ExEvent::Click` for the XML attribute `onClick`. The first match binds this event on `btnOk`. The second locates the definition of `Gallery::okClicked`. Edit the button behavior in `gallery.cpp`. The generator rewrites `gallery_ui.cpp` on each run.

### Build an executable from a single screen

```sh
./out/dbg/extkbldr_x11_x64_a.bin gen extkbldr/ui/demo.xml --main -o out/demo-ui
make -C out/demo-ui -f demo.mk
./out/demo-ui/demo
```

The `-o out/demo-ui` option selects the directory for the generated code and application. In the generated `demo.mk`, `OUTDIR` points to the libraries to link. The [generated Makefile](../../../../extkbldr/src/projectgen.cpp) links `libexux` before `libex2`.

The generated Makefile updates the same executable when switching between X11 and fb0. Changing a header recompiles only sources that include it directly or indirectly. Changing only the linker options relinks the executable.
GNU Make 4.2 or later checks the display backend, architecture, debug or release mode, PPOLL, and RTTI settings in the `.a.abi` files beside the archives. See the [builder guide](../../../../extkbldr/README.en.md) for how to adopt the new rules while keeping your existing `.mk` file.

### Check and build a project

```sh
bin=./out/dbg/extkbldr_x11_x64_a.bin
project=extkbldr/ui/settings-project/settings-demo.xml
"$bin" check "$project"
"$bin" build-run "$project" --build-only -o out/settings-test
```

The check reports two modules and two links. In an X11 session, omit `--build-only` from the last command to run the generated application.

### Build and run on Windows

#### Visual Studio 2022 and 2026

Open the [Visual Studio 2022](../../../../build-vs2022/extk-1.2-vs2022.sln) or [Visual Studio 2026](../../../../build-vs2026/extk-1.2-vs2026.sln) solution. The default build uses Cairo and the ICU library included in Windows 10 version 1903 and later. If you select `ExtkUseExternalIcu=true` in the shared build settings, specify the x64 installation directory for external ICU as described for [appdemo2](appdemo2.md#build-and-run-on-windows). The editor uses [ExTextLayout](../api/ExTextLayout.md#shape) in both configurations.

Set `extkbldr` as the startup project and select `Debug | x64` or `Release | x64`. Press `F5` to open the [sample screen](../../../../extkbldr/ui/demo.xml). The debugger runs the editor from `extk-1.2/` with the arguments `edit extkbldr/ui/demo.xml`.

After a Visual Studio 2022 debug build, run this XML check in PowerShell from `extk-1.2/`. For Visual Studio 2026, change `build-vs2022` to `build-vs2026`. For a release build, change `Debug` to `Release`.

```powershell
.\build-vs2022\extkbldr\x64\Debug\extkbldr.exe check extkbldr/ui/demo.xml
```

The sample screen should report `0 error(s), 0 warning(s)`.

#### MSYS2 MINGW64

In an MSYS2 MINGW64 shell, change to `extk-1.2/`. Use GNU Make and a C++17 compiler with POSIX threads. Install the libraries and DLLs for the [shared build rules](../../../../mkcore/extk-win32.mk) in that environment.

The commands below use the default configuration.
For EXGL, omit `cairo` from the `pkg-config` command and add `CONF_CAIRO=n` to the `make`
commands for both builds and tests.

```sh
pkg-config --modversion cairo freetype2 libjpeg libpng icu-uc icu-i18n
make -C extkbldr -f win32.mk test
./out/dbg/extkbldr_win32_x64_a.exe edit extkbldr/src/builder.h --text
```

## Classification

XML screen editor and command-line tool for Linux and Windows. Uses `libexux` and `libex2`.
Only Linux X11 builds support `build-run` for generated projects. The `out/dbg/extkbldr_fb0_x64_a.bin` executable built with `CONF_X11=n` supports headless commands and does not open the framebuffer device directly.

## See also

[Editor guide](../../../../extkbldr/README.en.md) · [Command handling](../../../../extkbldr/src/main.cpp) · [Project build](../../../../extkbldr/src/projectbuild.cpp) · [PNG export API example](../../../../libex2/exux/README.en.md#saving-a-png-without-a-display) · [ExFocusScope](../api/ExFocusScope.md) · [ExDialog](../api/ExDialog.md) · [Development notes](../../../../libex2/exux/workmemo.en.md)
