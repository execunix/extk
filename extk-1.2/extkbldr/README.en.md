# extkbldr screen and text editor

[한국어](README.md)

[Commands and examples](../docs/refdoc/en/app/extkbldr.md) · [Widget reference](WIDGETS.md) ·
[Implementation notes](../libex2/exux/workmemo.en.md) ·
[Widget hierarchy](../docs/devnote/en/img/22-01-widget-hierarchy.svg)

![The extkbldr icon with red, green, and blue letters](img/extk.png)

Use extkbldr to design screens in XML and edit source files.
The editor uses a dark theme similar to VS Code.
Select **Files**, **Search**, **Widgets**, **Settings**, or **Preview** on the left toolbar to open
the corresponding view.
Place widgets on the screen, connect callbacks, and generate C++ code.
The command-line tools can validate the same XML and render a PNG.
Edit the start screen and the dialogs it opens in the same project.
On Linux with X11, build the generated application and run it in a separate window.
[libextk](../libex2/exux/README.en.md) provides widget and property reflection.

![Left vertical toolbar and widget palette, center design canvas, right property editing panel](img/editor.png)

The [widget gallery](ui/widgets.xml) shows the root `Screen` and
[19 palette widgets](#standard-widgets) on an 800×680 screen.
See the [camera selection example](#camera-selection-example) to connect the list view, video area,
and dialog to the application.

## Build

You can check the Windows build method in [Visual Studio and MSYS2 Build](#windows).

### Linux

The editor links Cairo. Shared widgets and XML screens draw with EXGL.
On Linux, install the ICU and HarfBuzz development packages in addition to Cairo and FreeType.
The source editor uses [ShareGothic Coding](../appdemo/res/font/NanumGothicCoding.ttf) first.
If this file does not exist, it will be marked as a registered default font.

Run the command below in the storage root.
On Linux desktops, the editor uses X11 as the default.
When you run `make extkbldr` in `extk-1.2/`, you build static libraries in `libex2` and `libextk`
with the same configuration as the editor.
`make -C extkbldr` and `make -C libex2/exux extkbldr` use the same [Editor Makefile](Makefile).
The default device build and installation do not include editor executables.

```sh
cd extk-1.2
make -j4 extkbldr
bin=out/dbg/extkbldr_x11_x64_a.bin
ui=extkbldr/ui
"$bin" check "$ui/widgets.xml"
"$bin" edit "$ui/widgets.xml" --snapshot out/editor.png --select btnOk
"$bin" edit "$ui/widgets.xml"
```

`_x64` stands for x86-64 architecture and `_a` stands for static link in front of `.bin`.
The basic build uses `out/dbg/`.
If you build with `make -C extkbldr CONF_X11=y release` or
`make CONF_X11=y RELEASE_BUILD=y extkbldr`, `out/rel/extkbldr_x11_x64_a.bin` is created.
When you build with `make OUTDIR=경로 extkbldr`, you create executable files and libraries directly
into that directory.
Since the two configurations have the same file name, specify different paths for debug and release.
The output paths specified by `-o` and `--snapshot` do not change depending on the build
configuration.
All subsequent commands are executed in `extk-1.2/`.

```sh
make -C extkbldr CONF_X11=n test
make -C extkbldr CONF_X11=y test
xvfb-run -a -s '-screen 0 1600x1200x24' make -C extkbldr test-x11
```

`test` checks XML validation, editing, rendering, creating code build and user file retention
without any physical display.
`test-x11` checks the title of the Hangul window, resizing the window, keyboard shortcut with
auxiliary key and numberpad, transfer of separate screen area, and input left in Xlib queue on a
separate X server.
`out/dbg/extkbldr_fb0_x64_a.bin`, made of `CONF_X11=n`, supports `check`, `render`, `gen` and
`edit --snapshot`.
In this setting, `ExHost` does not open the screen device.
The actual framebuffer output and input connection are handled by the app.

### Windows

Press `F5` in Visual Studio to open [Sample Screen](ui/demo.xml) in the editor.

1. Open the [Visual Studio 2022](../build-vs2022/extk-1.2-x64.sln) or
   [Visual Studio 2026](../build-vs2026/extk-1.2-vs2026.sln) solution.
2. Specify `extkbldr` as your startup project and select `Debug | x64` or `Release | x64`.
   When running with `F5`, the working directory is `extk-1.2/`, and the argument is
   `edit extkbldr/ui/demo.xml`.

The default configuration uses Cairo and the ICU library included with Windows 10 version 1903 and
later.
If you set `ExtkUseHarfBuzz=true` in the [shared build settings](../mkcore/extk-text.props),
specify the x64 paths for HarfBuzz and ICU as described for
[appdemo2](../appdemo2/README.en.md#building-on-windows).
The [editor](src/texteditor.cpp) uses `ExTextLayout` in both configurations.

The debug executable for Visual Studio 2022 is `build-vs2022/extkbldr/x64/Debug/extkbldr.exe`.
Visual Studio 2026 uses the `build-vs2026` folder and the release configuration uses the `Release`
folder.
In [Windows Command Example](../docs/refdoc/en/app/extkbldr.md#build-and-run-on-windows), you can
check the console's XML check and the MSYS2 MINGW64 build method.
`build-run` for the project you create is only supported by Linux X11.

## Runtime API

[exux2.h](../libex2/exux/exux2.h) includes [excore.h](../libex2/exux/excore.h) and
[exbasic.h](../libex2/exux/exbasic.h) in `libex2/exux/`.
In C++, include `<exux2.h>` to create `ExBasic` subclasses such as `ExLabel` and `ExSlider`.
The builder generates an `ExLabel` for both `<Image>` and `<Label>`.
Both tags use `src` to select an image resource and `fit` to position it.
`<Image>` displays a placeholder if the image is missing.
`<Label>` displays text over the image.
Omit `src` to display only the text.
The builder generates an `ExXmlButton`, a direct subclass of `ExBasic`, for `<Button>`.
To display an image and text together on a button in C++, use
[ExButton](../libex2/exux/exbutton.h), which derives from `ExLabel`.

[exbuilder.h](../libex2/exux/exbuilder.h) includes `exux2.h` and provides the
[XML document model](../libex2/exux/exdoc.h), [screen projects](../libex2/exux/exproject.h),
[code generation](../libex2/exux/excodegen.h), and [window management](../libex2/exux/exhost.h)
from `libex2/exux/`.
The path, file, and process functions either contain [explat.h](../libex2/exux/explat.h) directly or use
it through `<exbuilder.h>`.
Editors and previews open a window in a GUI thread launched by
[ExHost::runGui()](../docs/refdoc/en/api/ExHost.md#rungui).
`render` in a single screen and project, `--snapshot` in the editor draws from the main thread to
the headless canvas in [ExHost](../libex2/exux/exhost.h).
The document loading and creation app first applies the font declared using
[ExRes::ensureDefaultFont()](../libex2/exux/excore.h), and then looks for an alternative font if there
are no fonts available.
XML tag-specific properties and events can be viewed in [widget reference](WIDGETS.md).
To keep multiple screens together, use `ExDoc::buildIsolated()` to separate screen-specific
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

Pressing the icon again on the open view will fold the view to expand the editing space.
The view to be displayed at startup can be selected as `--view`.
[EditorView](src/editwin.h) manages one design tab and one text tab.
Each tab has a separate document and undo history.
[Editor Color](src/editorstyle.h) does not affect the theme of the screen you are designing.
[ExTk Icon](src/editoricon.cpp) is displayed in one line on the left of the top menu and two lines
on the window icon.
X11 forwards the name of the Hangul file and the project title to UTF-8.

| Left tool | `--view` Value | What you can do in the view next to it |
| --- | --- | --- |
| File | `files` | Click the folder to move and click to open the file. Press **Top** to step up and **Refresh** to update the list. **New File** opens an empty text tab. |
| Search | `search` | Find strings in the current folder and subfolders. When you click the result, it moves to the match position of the line in the Text tab. |
| The widget | `widgets` | Select a placement tool from the palette, or select a child widget from the widget tree. In X11, you can select multiple widgets by clicking `Shift` or `Ctrl`. |
| Settings | `settings` | Edit the title and the width and height of the current screen. The title applies to the entire project. select a module to edit from the list below. |
| Preview | `preview` | Test the designed widget. Change the screen size to 100%, 75%, 50% to check anchor placement and return to editing with `Ctrl+T`. |

| Area | Role |
|---|---|
| Menu and Top Tabs | Select a command or switch between design and text editing. |
| Canvas | Move multiple selection widgets together. Place the drag in a different visible container, change the parent, and display the anchor link |
| Properties tab | Properties of a single widget or common attributes of multiple selections. flags, toggles by item, anchors edit by edge button |
| Callback Tab | Write the handler name to the event (onClick, etc.) supported by widget. Press + to suggest a name like `btnOkClicked`. Here's the list of callback functions and the code generation buttons in the document. |
| Resource Tab | Register/remove the font/image file and specify the default font. The selected resource appears in the widget attribute combo |
| Status Line | Displays the command result and error, the coordinates and size of the widget being dragged, the event in test mode, and the text editing location. |

### Opening files and searching folders

1. Open the folder in **File** and click on the file name.
   `<Screen>` and `<Project>` XML open on the Design tab, while other UTF-8 files open on the Text
   tab.
   After saving the designed screen, select **File → XML Source Edit** to open the original text.
2. `Ctrl+O` can also open files.
   In [The Linux file dialog](src/filedlg_posix.cpp), type the path into `Ctrl+L` and move to
   `Enter`.
   You can go to the top folder with `Alt+↑` or close the dialog with `Esc`.
   If you select an existing file when you save it as a different name, check again to make sure it
   is overwritten.
   [Windows](src/filedlg_w32.cpp) uses the system file dialog.
3. Press `Ctrl+F`, type the search term, and then press `Enter` or **Search**.
   For example, if you look for `struct PropOverride` in `extkbldr/src` and click `builder.h`
   results, you go to the declaration.
   In keyboard, select a row with the direction key in the results list and press `Enter`.

The File Explorer and Linux file dialog first show the folder in [WorkList](src/worklist.h).
Read up to 4,096 items in one folder.
[_Other Organiser](src/workfiles.cpp) does not distinguish ASCII case from files stored on disk, and
displays the first match per line.
Skip symbolic links and subfolders `.git`, `.svn`, `.hg`, `build`, `out`, and `node_modules`.
Up to 4,096 files and folders combined at a time, 8 MiB total for read data, and 500 lines total.
To reduce the range, enter the subfolder in **File** and search again.

### Editing text

[TextEditor](src/texteditor.h) displays the line number and the current line, and separates C++
keywords, XML tags, strings, and annotations by line.
[Common input methods](../docs/refdoc/en/api/ExTextInput.md) uses XIM in X11 and IME in Windows.
When the input method passes the combination content, it is underlined and the selection is replaced
once when confirmed.
If you cancel the combination, the original text and selection are retained.
Save, search, and undo records reflect only the definitive characters.

You can search for the finished `한` in the file containing the disassembled `한`.
Compare [NFC Normalization with ICU](../docs/refdoc/en/api/ExTextLayout.md#exnormalizenfc) and move
to the text found in the original.
The file name and body are normalized and not overwritten.
The compatible `ㅎㅏㄴ` bristles are treated separately.

[Read File](src/workfiles.h) supports UTF-8 files up to 2 MiB.
Do not open a control character other than the wrong UTF-8 or tab.
Keep line breaks with existing UTF-8 BOMs, and new lines will be typed in LF or CRLF to match the
first line breaks in the file.
Each of the first and last verses of the Qur’an is written in the Qur’aan.
When dealing with the same XML in the Design tab and the Text tab, first save the current tab.
When you save the text of a document you're designing, you validate the document and then update the
screen on the Design tab.
If the contents of the disc change during editing, stop saving.
To keep your edits, give `Ctrl+Shift+S` a different name.

| Input | Actions in Text Tabs |
| --- | --- |
| `Ctrl+Shift+N`, `Ctrl+W` | Create a new text file or close the Text tab. |
| Linux file dialog in `Ctrl+U` | Clears the path or file name you are typing in. When saving a new file, delete the default name, `untitled.txt`, and enter the desired name. |
| Mouse drag, `Shift`+direction key, `Ctrl+A` | Select a range or select the entire document. |
| `Ctrl+X`, `Ctrl+C`, `Ctrl+V` | Cut or copy the selected text and paste it from the editor's internal clipboard. |
| `Tab`, `Shift+Tab`, `Enter` | Increase or decrease indentation. The new line follows the indentation of the front row. |
| `Home`, `End`, `Ctrl+Home`, `Ctrl+End` | Moves to the beginning and end of the current line or document. |
| `Ctrl+Z`, `Ctrl+Y` | Undo or re-apply. |

### Text size

Choose **Large Text**, **Small Text**, **Default Text Size** from the **View** menu, or press `+`,
`-`, and `0` while holding down `Ctrl`.
`Ctrl+=`, `+` and `-` of the numeric pad are also available.
Adjust 1px at a time, defaults to 13px.

| Operation Position | Changing Text | Range |
| --- | --- | --- |
| Design tab, Linux file dialog | The base size of the menus, panels, lists, and fields changes. The text size of the widget you are designing will remain intact. | 10~16px |
| Text Tabs | The size of the text and line numbers changes. Line spacing, cursor and selection are also adjusted. | 9~32px |

The two sizes can be set individually and are retained until the editor is closed.
`Ctrl+0` initializes only the size of the page currently being manipulated.

### Controls

| Input | Behavior |
|---|---|
| `↑` `↓` `←` `→` / `Enter` / `Esc` with menu open | Move between items or menus / Run the selected command / Close menu |
| `+ Screen` or `Ctrl+N` | Create a new screen. If you have not saved any changes, check the status line for instructions. Run the same command again to discard the change. |
| When unsaved warnings are displayed in the list of files, search results, and modules | Cancel the switch to `Esc` and save the tab you were working on. Press `Enter` to discard the changes and open the selected item. |
| Mouse wheel on the `<`, `>` or top of the palette | If the window height is low, the page number and the Move button appear. Roll the wheel up to show the previous page, roll down to show the next page. |
| widget after canvas drag | Place in the innermost containers (`Screen`, `Panel`, `Group`, and `Dialog`) of the holdpoints in a drag size. Click to use the default size. |
| Click on widget / Shift·Ctrl+click (X11) | If you click on another widget, it's a single choice. Shift·Ctrl+click adds or disables the same parent's widget |
| Selection of widgets | Moving together. Reparenting in another container |
| Handle Drag | Resize Selection (Adjust Configuration Widget to Ratio) |
| Arrow keys (Shift: 10px) | Moving the widget |
| widget → Fit width / Fit height | Select more than one widget from the same parent, then apply the width or height of the first selected widget to the rest. The position and size of the other axis are maintained and can be undone at once |
| `Ctrl+Shift+L/R/T/B` | Left/Right/Up/Down Sort |
| `Ctrl+Shift+E/M` | Horizontal/vertical center alignment |
| `Ctrl+Shift+H/V` | Horizontal/Vertical Spacing Distribution (3 or more choices) |
| Preview `100%/75%/50%` | Resize the live screen to check anchor relocation while retaining the document size. Create / move / size control of canvas drag is not 100%, select / attribute lookup and direct attribute editing is possible |
| `격자/스냅` | Turn the canvas grid display and 4px snaps on or off together |
| `Delete` | Delete |
| Design tab `PageUp`/`PageDown` | Send the selected widget forward or backward. |
| `Esc` | Cancel placement, or choose a parent widget |
| `Tab`, `Shift+Tab`, `↑` `↓` | Moves between editable items in the displayed properties field. Apply with `Enter` and cancel with `Esc`. |
| `↑` `↓`, `Esc` from the combo list | Explore items or close the list. The selection widget of the design screen remains intact. |
| `Ctrl+Z` / `Ctrl+Y` | Undo / Redo |
| `Ctrl+S` / `Ctrl+Shift+S` | Saves the active tab or by a different name. Save the project's screen as `Ctrl+S` at the specified path. |
| `Ctrl+O` / `Ctrl+F` | Open the file dialog or folder search view. |
| `Ctrl+D` | Duplicate |
| `Ctrl+G` | Create code |
| `Ctrl+T` | Start a preview of the design screen or return to editing. |
| Mouse wheel over property panel or widget tree | Scroll the area with the pointer. |

- The **Input verification:** invalid value (numbered range, color format, anchor name, reserved id,
  duplicate id, unsupported event) does not apply and shows the reason in the status line.
  The documents are always kept valid.
- The blue background of the **Number of widget anchors:** edge button is all on, and the blue
  border is only partially on.
  Press to turn all selected edges on or off, and keep the rest of them.
  `Ctrl+Z` You can revert the entire change once.
- **X11 Raw Input:** X11 build's `ExHost::onX11Event(const void*)` virtual handler can handle raw
  events such as keypress/dispress, button push/disable, pointer move, entry/departure, etc. with
  `const XEvent*`.
  If you return `false`, you continue with the basic input process with XIM, and if you return
  `true`, you consume that event.
  This pointer is only valid during callback execution.
  The multiple selections in the builder follow the Shift/Ctrl state of each click, not the last raw
  event.
- If the **Enter Hangul:** input method (XIM, e.g. XIM mode in ibus/fcitx) is running, a combined
  Hangul is entered.
- The **test mode:** canvas widget actually works.
  If the event occurs, it will appear on the status line like
  `[테스트] btnOk.onClick value=0 → btnOkClicked()`.
  When you return to editing, it will be restored to the document state.
- The new screen starts with `untitled.xml`.
  If the name overlaps, it will be numbered like `untitled2.xml`.
  name the file dialog when saving for the first time.
  On the unsaved screen, press Generate to name the code and create it.
- In the tab of the document you haven't saved, `●` will appear in the window title, `*`.
  Check the status line for instructions to discard changes when switching to a new document or
  closing a window.
- When you save XML in the Designs tab, it cleans up the order of attributes and removes
  annotations.
  Edit on the Text tab to keep comments.

### Generating code

On the Design tab, press **build → generate code** or `Ctrl+G` to create the following file in the
same directory as the document.
Unsaved documents are saved first.
This command does not build or run any real apps.

| File | Description | Regenerate |
|---|---|---|
| `<이름>_ui.h/.cpp` | widget member, `build()`, empty virtual handler | Update matching generated files only |
| `<이름>.h/.cpp` | Handler Override (User Code) | Preserve implementations, add new callbacks, and update `override` in generated declarations |
| `<이름>_main.cpp` | Call `main()` to `ExHost::runGui()` and create windows and UI from GUI thread to `runWindow()` to run | Create only when missing |
| `<이름>.mk` | build file | Create only when missing |

For projects generated with an earlier version, run `gen` again with the same XML.
In the preserved `<name>_main.cpp` file and user code, replace `EtHost` with `ExHost` and
`<etbuilder.h>` with [`<exbuilder.h>`](../libex2/exux/exbuilder.h).
Update other toolkit types and free functions to use the `Ex` and `ex` prefixes.
For custom widgets, update the [declaration macros](../libex2/exux/exbasic.h) to
`EX_DECLARE_CLASS`, `EX_DECLARE_CLASS_BASE`, and `EX_DECLARE_CONTAINER_CLASS`, then rebuild.

`gen -o` creates a subpath without the specified output directory.
If there is a regular file in its path, it will output the error and keep the file intact.
If a user file occupies a generated file path, the builder stops before writing any files.
Choose another base name with `--name` or change the output directory.
The builder writes and closes all temporary files before replacing the originals.

```sh
out/dbg/extkbldr_x11_x64_a.bin gen extkbldr/ui/demo.xml --main -o out/demo-ui
make -C out/demo-ui -f demo.mk
out/demo-ui/demo
```

The callback body is written in `<이름>.cpp`.
Even if you add callbacks in the builder and generate the code again, the code you write remains.
When you rename or disconnect a callback, the builder keeps the original function body and removes
only `override` from the generated declaration.
Reconnecting the same name restores `override`.

## Projects and dialogs

`<Dialog file="…">` in `<Project>` is a module that references separate screen files.
[Palette Dialog](#camera-selection-example) currently contains children in `<Screen>` and works as a
modal when calling `open()`.

Existing `<Screen>` files do not change format.
List the start screen and dialog in a separate XML like
[Configuration Example](ui/settings-project/settings-demo.xml) and declare the link.

```xml
<Project startup="main" title="설정 예제">
  <Window id="main" file="main.xml"/>
  <Dialog id="settings" file="settings.xml"/>
  <Link module="main" widget="btnSettings" event="onClick" action="open" target="settings"/>
  <Link module="settings" widget="btnClose" event="onClick" action="close"/>
</Project>
```

- The project puts one `Window` and one `Dialog` or more to launch.
  Module `file` is a relative path to project XML, and the resources on each screen are found based
  on that `<Screen>` file.
  Modules do not overwrite each other using the same resource ID.
- `open` opens the dialog on the Start screen, and `close` closes the current dialog.
  The widget on the link requires explicit `id` and `onClick` support.
  `onClick` in one widget does not specify a project link and a C++ handler at the same time.
- Select the module to edit from the left **Settings** view or from the **Projects** menu.
  If you changed the title and screen size in **Settings**, save it as `Ctrl+S` before switching
  modules.
  Select widget and specify Open or Close in **callback → Project Link**.
  `Ctrl+S` saves the current screen and link.
  Link changes are managed separately from the Undo history on the screen, and the associated widget
  disappears.
- `Ctrl+T` tests from the start screen regardless of the module you are currently editing.
  You can open the dialog with the Settings button and close it with the Close button or `Esc`.
  The dialog displays only one at a time and does not send a pointer input to the start screen while
  it is open.

```sh
proj=extkbldr/ui/settings-project/settings-demo.xml
out/dbg/extkbldr_x11_x64_a.bin check "$proj"
out/dbg/extkbldr_x11_x64_a.bin edit "$proj"
```

`gen` in your project contains project and screen XML in `<이름>_project.h/.cpp`, which you recreate
every time.
`--main` creates `<이름>_main.cpp` for users and `<이름>.mk` for Linux build.
Existing files are retained unless `--force` is specified.
You don't need an XML file to run the creation app, but you do need a font/image file.
When you move a file, it retains its relative path structure and passes the new project reference
directory to the execution argument.
When a resource path uses `..`, it also leaves a module directory where that path passes.
The resource registered as an absolute path will not be changed to this argument.
Normal C++ callback can be connected from `onModule` to `doc.bind()` in the generated `main`.
The output files of a single `<Screen>` can be viewed in [Create code](#generating-code).

### Build and run on Linux with X11

When you open the project and select **build → build and run**, save the changes you are editing,
and then proceed to the project validation → code generation → `make` build → separate window
execution sequence.
Even during build and execution, the builder responds.
The failed steps are displayed in the status bar, and the output of compilers and apps can be seen
in the log file that is shown in the terminal.
If the new compilation fails, it will not run even if the previous executable is present.

In the command line, build the library and editor for X11 in [Build](#build) and run it as below.

```sh
proj=extkbldr/ui/settings-project/settings-demo.xml
out/dbg/extkbldr_x11_x64_a.bin build-run "$proj" -o out/settings-demo
# Check compilation only in a headless environment
out/dbg/extkbldr_x11_x64_a.bin build-run "$proj" -o out/settings-demo --build-only
```

If `-o` is omitted, use `build/<이름>/` under the directory where the project XML is located.
`<이름>_project.h/.cpp` renews, but `<이름>_main.cpp` and `<이름>.mk` remain.
Logs remain in the output directory `build-run.log.*` for each run.

Directory created with `gen --main` can be reused with `-o`.
If you specify `--name` or `--class` in `gen`, pass the same to `build-run`.
`build-run` builds separately without taking over control settings such as `MAKEFLAGS` in the top
Make.
As a result, the mock run option in Top Make does not let you skip compilation.

The working directory of the app is the output directory, and the default resource path maintains
the original project criteria.
The build and app execution are non-interactive and standard input returns EOF immediately.
Apps that require terminal input should compile to `--build-only` and then run the executable file
directly from the terminal.
`build-run` in the command line waits for the app to finish and returns the exit code.
Closing the builder or stopping the command while running also terminates the task.

This feature is dedicated to Linux X11 `<Project>`.
The single `<Screen>` code generation and the **test mode**(`Ctrl+T`) in the project's builder can
be used in the traditional way.

## Commands

Table `extkbldr` points to `out/dbg/extkbldr_x11_x64_a.bin` in the X11 x86-64 base build.

| Command | Description |
|---|---|
| `extkbldr [edit] [파일] [--text] [--view 뷰]` | `--text` opens the XML text. `--view` selects [Left view](#window-layout). Save the editor screen as PNG with `--snapshot out.png`. On the Design tab, specify the selection status with `--select id`, `--tab props\|callbacks\|resources`, and `--arm Widget`. |
| `extkbldr check <파일>` | Validate the screen or project and links and output them in `파일:줄: error/warning:` format. If there is an error exit code 1 |
| `extkbldr preview <파일> [--outline]` | Opens a preview window. When a single screen is saved, it will reload automatically (X11). The project will run the Start screen and dialog links and will not reload automatically. |
| `extkbldr render <파일> -o out.png [--outline]` | Rendering to PNG without display. Project renders the splash screen |
| `extkbldr gen <파일> [-o dir] [--name base] [--class Name] [--no-stub] [--main] [--force]` | Generate C++ code. `--main` also creates an entry point for execution. For a single screen, preserve user implementations, update declarations, and add new handlers (`updated`) |
| `extkbldr build-run <project.xml> [-o dir] [--name base] [--class Name] [--build-only]` | Validate, create, and run Linux X11 projects. `--build-only` does not launch apps |
| `extkbldr classes [--md]` | Print widget and property list ([WIDGETS.md](WIDGETS.md) is a file created with this output) |

`edit --text` starts with an empty text tab.
If you specify a file path, it will read it.
For text files, you can use `--view files` and `--view search`.
When using `--arm` and `--view` together, specify `--view widgets`.

The `--set id.prop=value` option can be used in preview and render and can be specified multiple
times.
It is used to check a particular state without executing code.
Example: `--set btnStop.enabled=true --set chkBt.checked=true`

Single Screen `preview` Operation:

| Input | Behavior |
|---|---|
| `Esc` | Cancels the list of values being edited or open combos. If there is no cancellation, it ends. |
| `o` | Toggle display of widget borders |
| `r` | Force Reload |
| Right-click | output the widget's property and handler below the pointer |

If the field contains focus, `o` and `r` are entered as characters.
When the event occurs, the log is output as `[event] btnApply.onClick value=0 -> applyClicked`.

In Project `preview`, press widget directly to run the dialog link.
`Esc` takes one step at a time to cancel input, close dialog, and end preview.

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

- **Root element:** must be `<Screen w h>`.
- **Coordinates and anchors:** `x y w h` is the parent coordinate.
  `anchor` fixes the widget on the parent's edges (`left`, `right`, `top`, `bottom`).
  The default `left,top` is the same as the existing absolute batch.
  If you specify both edges of the same axis, it expands to that axis, and if you specify only
  `right` or `bottom`, it stays at the end interval and moves.
  `anchor="none"` does not fix edges.
  If you turn off all anchors in the Properties tab, `none` is saved, and pressing × returns to the
  default.
  In a `ExHost` window that supports resizing, the root `Screen` follows the host canvas size when
  the window size changes.
- **Resource:** `<Resources>` can only be placed directly below `<Screen>`.
  The file path is based on the document location.
  - If no fonts are available, search by `EX_FONT` environment variable,
    `<문서>/font/NanumGothic.ttf`, or system font.
    The generated code is searched in the same order.
- **Color:** `#RGB`, `#RRGGBB`, `#RRGGBBAA` format or name (`white`, `transparent`, etc.).
- Must be a **id:** C++ identifier (no reserved words). It will be a member name in the generated
  code.
  A widget without id is local variable like `label1`.
- Specify the handler name (C++ identifier) with the **The event:** `onClick`, `onChange`,
  `onPress`, and `onRelease` properties.
  Each widget is supported by [WIDGETS.md](WIDGETS.md).
- `ListBox`, `ListView`, `ComboBox`, `TabBar`, `items` are vertically separated, like
  `items="자동|수동|예약"`.

## Standard widgets

| Category | The widget |
|---|---|
| Document Root | Screen (create a new document with `+ Screen`) |
| Container | Panel, Group, Dialog |
| Mark | Label, Image, ProgressBar, Gauge, Surface |
| Button/Optional | Button, CheckBox, RadioButton, Switch, TabBar |
| Enter value | TextField, Slider, SpinBox |
| List | ListBox, ListView, ComboBox |

[20 registered](WIDGETS.md) of `Screen` is the root of each document.
[Palette](src/editwin.cpp) displays the remaining 19 as a placement tool.
For example, with `edit --arm ListView`, you can open a page with a list view and place it right
away.
`--arm Screen` is an error.
Make a new screen with `+ Screen`.
[Palette regression test](test/editor_main.cpp) checks to see if all the placement tools can be
selected even after the window has been reduced.

Changing the preview size in [Gallery](ui/widgets.xml) changes the width of the top `Panel`, and the
taped `Group` keeps the right spacing.
In [the Class Layer](../docs/refdoc/en/api/ClassHierarchy.md#libextk), you can see the relationship
between XML tagging classes and C++ widgets.

After modifying the widget's properties or events, rebuild the editor and update the reference.

```sh
make -j4 extkbldr
out/dbg/extkbldr_x11_x64_a.bin classes --md > extkbldr/WIDGETS.md
```

- **RadioButton:** is the same as the parent, and `group` is the same.
  `onChange` occurs with a value of 1 on the newly selected button.
- Press and hold the **SpinBox:** -/+ button to repeat.
  The value is limited to `min`~`max`.
- **ListBox:** Drag to scroll, tap to select.
  Each time `onClick` taps, `onChange` only happens when the selection changes.
- Tap **ComboBox:** to open the drop-down list at the top of the screen.
  If there is not enough space below, it opens up.
  Tap outside the list to close it without selection.
- **Gauge:** 270° arc gauge (read only).
  Specify the arc color with `fg`.

### Camera selection example

Open [Gallery](ui/widgets.xml) and enter test mode with `Ctrl+T`.
If you select `Camera 03` from the list view below, the value to be passed to `selectionChanged` is
displayed as 2.
The test mode shows the event and handler names.
Connect frame delivery and modal open in the app.

| widget and ID | XML Properties and Actions | API for the app |
| --- | --- | --- |
| `ListView viewFiles` | There are 9 vertically separated cameras in the `items`. `selected="1"` is the second item and `-1` is the deselect. When the user changes the selection, `onChange` passes an index starting with 0. | Read the selection index with `getSelected()` in [ExXmlListView](../libex2/exux/exxmllistview.h) and access the internal [ExListView](../libex2/exux/exlistview.h) with `view()`. |
| `Surface previewSurface` | You will see the phrase **Frame is waiting** in `placeholder` until the first frame is displayed. | Get the handle from GUI to [ExXmlSurface](../libex2/exux/exxmlsurface.h)'s `producer()`. The worker fills the ARGB32 image with `publish()` of the handle copy and the GUI adopts the latest finished version with `present()`. see [frame forwarding example](../docs/refdoc/en/api/ExSurface.md#examples). |
| `Dialog sampleDialog` | `title` is **Camera Settings**. It is displayed inside the child widget. `onClick` in `btnApply` has `applyClicked` specified. | Start a modal session with [ExXmlDialog](../libex2/exux/exxmldialog.h)'s `open()`. `accept()` passes 1, `reject()` passes 0 to `onChange`, `dialogFinished`. |

The code below is an example that calls once in a GUI thread after successful
`ExDoc::load("extkbldr/ui/widgets.xml", parent)`.
Press **Check** in the left column to open the hidden dialog and focus on `btnApply`.
When you press **Implemented**, the selected camera name appears in the waiting area for the first
frame.
Keep the widget connected until you drop the document.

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

The editor's test mode, preview and creation apps use the same widget.
If the app connects to `ExHost::onKey` and the receiver sets `consumed`, the key is processed.
Other keys are passed from the widget with `ExFocusScope` focus to the parent.

| Controls | Behavior |
|---|---|
| `Tab`, `Shift+Tab` | Cycle between display and inputable widgets. When the dialog opens, it only moves inside. |
| `Enter`, `Space` | Run the button that received the focus or the selected widget. |
| rudder key, `Home`, `End` | Change the values for sliders, spinboxes, tabs, and lists. The list also supports `PageUp` and `PageDown`. |
| `Enter`, `Esc` from the combo list | Confirm or cancel your choice. |
| `Esc` in dialog | If the widget is not handled first, close the dialog and restore the previous focus. |

Use [ExTextField](../libex2/exux/extextfield.h) for one line input.

```xml
<TextField id="txtName" x="20" y="60" w="208" h="36" placeholder="이름 입력" onChange="nameChanged"/>
```

Press `Enter` or move focus to confirm the changed text.
`Esc` restores the final confirmation.
If `onCommit` returns `false` in C++, it will refuse to change.
After confirmation, the integer argument of `onChange` is 0 and the string is read as
`txtName->getText()`.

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
| `demo_ui.h/.cpp` | `class DemoUi`: widget member, `build()`, empty virtual handler | The builder updates matching generated files only. Do not edit them. |
| `demo.h/.cpp` | `class Demo : public DemoUi`'s handler implementation | Preserve existing implementations, update declarations, and add new handlers |

When migrating an existing project, change the first parameter of the event handler declarations
and definitions in `demo.h` and `demo.cpp` to `ExBasic&`.
Use `doc.get<ExLabel>("preview")` to look up a widget whose `src` and `fit` you need to access.
Use names such as `ExEvent::Click` for widget events in user code.
Keep XML event attributes such as `onClick` unchanged and run `gen` again.
Use `<exbasic.h>` wherever you include the base class header directly.

Headers in `libex2/exux/` and generated headers use include guards of the form `__filename_h__`.
`demo_ui.h` uses `__demo_ui_h__` and `demo.h` uses `__demo_h__`.
If the file name has hyphens, such as project `settings-demo_project.h`, replace them with
underlines in the guard.

The `Demo` object remains while using the screen.
`resDir` passes the directory where the XML document was located.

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
External `OUTDIR` uses the specified source tree when compiling.
When using the generated Makefile in a different location, specify the absolute path of `EXTK` to
`extk-1.2/`.
Select the build configuration with `CONF`, `MACH`, and `RELEASE_BUILD`.
The library path for the standard build is debug `$(EXTK)/out/dbg/` and release `$(EXTK)/out/rel/`.
Specify the directory in `OUTDIR` when writing a separate library of paths.
The executable of the creation app is created in the directory where the generated Makefile was
executed, like in the example `out/demo-ui/`.

To compile the generated C++17 code directly on Linux from `extk-1.2/`, specify
`-Ilibex2/excu -Ilibex2/exgl -Ilibex2/extk -Ilibex2/exux`.
Add `-DCONF_X11` for X11 builds.
Follow the [generated Makefile](src/projectgen.cpp) and link the matching static archives
`libextk` and `libex2` in that order, followed by the system libraries.
The actual example is in [test/gen_main.cpp](test/gen_main.cpp).
Runtime load and widget input processing examples are found in
[test/widgets_main.cpp](test/widgets_main.cpp).

## Loading XML at runtime without generating code

Keep the document alive while the screen is in use.
The `ExDoc` destructor releases the widget tree.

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
5. `main()` calls `ExRegistry::add(&MyWidget::klass)`.

This allows check, preview, render, gen, classes to automatically recognize the new widget.

## Current limitations

- **Layout** supports absolute coordinates and anchors with fixed offsets.
  Automatic row, column, grid, and flex layouts are unavailable.
  A group is a container for child widgets. It does not arrange them automatically.
- Only **Tag:** widget colors and themes (`ExTheme`) are available.
  There is no style class or status style.
- XML's `TextField` widget receives one line.
  In builder [Text Editor](#editing-text), you can edit multiple lines.
- If you give `enabled="false"` to a **Enabled Inheritance:** container, the child widget will be
  blocked, but the child will not be dimmed.
- In **The GUI builder:** X11, multiple widgets of the same parent can be selected.
  Callback is a single choice.
  The resource file path is saved as the selected file path, and there is no path replacement UI for
  the existing resource yet.
- Add/delete **Project:** modules and specify startup modules to edit project XML.
  There are no Menu modules for native multi-windows and creation apps yet.
  Build and run only support host Linux X11 and do not integrate cross-build and debugger.
- **Generated apps:** The window backend verified by this repository is Linux X11.
  For framebuffer, you need to write `main()` yourself.
- If you specify **Image of the widget:** `radius`, the image itself will not be cut into rounded
  corners.
