# appdemo2

[한국어](README.md)

appdemo2 demonstrates how to build a user interface with
[libex2 and libexux](../libex2/exux/README.en.md).
`libex2` handles input and drawing, and `libexux` provides common widgets such as list views and
dialogs.
Select a page from the two-level menu on the left to change the main content.
Use the buttons on each page to adjust a counter or play an animation.
The screen shows a clock at the top and status information at the bottom.

| Platform | Input | Partial updates |
| --- | --- | --- |
| Linux X11 | Keyboard and mouse | `XPutImage()` transfers the modified rectangle. |
| Linux fb0 | Touch via evdev | The app rotates the clip region and pixels together before copying the pixels to the mapped framebuffer. |
| Windows | Keyboard and mouse | The `WM_PAINT` handler transfers the updated region with `SetDIBitsToDevice()`. |

The [introduction to appdemo2](../docs/extk.api/intro/en/appdemo2-01.md) explains how to
run the example.
The [tutorial index](../docs/extk.api/intro/en/appdemo2-02.md) links to libex2 and libexux code and
diagrams for widget setup, input, drawing, timers, modal dialogs, and automation.

## Directory structure

```
appdemo2/
  Makefile              Build rules using mkcore/config.mk and mkcore/depend.mk
  win32.mk              MSYS2 MINGW64 build rules
  deploy-remote-arm.sh  Deploy the executable and resources to the board, then start gdbserver
  deploy-local-x86.sh   Stop the running instance on the host
  .vscode/              Build tasks, GDB configuration, and IntelliSense settings
  src/
    appdemo2.h/.cpp     App ID macros, signal handlers, startup, shutdown, options, and commands
    env.h/.cpp          Global environment (Env) and INI loading and saving
    res.h/.cpp          Fonts, colors, images, and strings
    message.h/.cpp      WM_COMMAND IDs, custom callback types, touch calibration, and input messages
    watch.h/.cpp        Command input in WatchApp and GUI processing in WatchGui
    inputrecording.h/.cpp Input event recording files and timer-based playback
    widgetcommand.h/.cpp Activation and focus commands by widget name
    lcdout.h/.cpp       Canvas output and PNG capture
    osal/osal.h         Platform headers
    view/
      cursorfeedback.h/.cpp Pointer position indicator and fade
      drawing.h/.cpp      Shared drawing helpers (panels, buttons, menu items, list view rows,
                          scrollbars, text, and gauges)
      popupdrag.h/.cpp    Dragging modal titles and keeping dialogs on screen
      wgtbutton.h/.cpp    WgtButton applies the app skin to ExButton
      wgtmenu.h/.cpp      WgtMenu, a table-driven two-level menu
      wgtlist.h/.cpp      WgtList applies the app skin to ExListView
      wgtlistpopup.h/.cpp WgtListPopup, a modal dialog containing a list view
      wgtpages.h/.cpp     Three content pages (widgets, animation, and information)
      wgtpopup.h/.cpp     Modal message box (ExDialog)
      wgtsettings.h/.cpp Modal dialog for choosing a skin and language
      wgtuseredit.h/.cpp  Modal dialog for editing a name and role
      wgtuserlistpopup.h/.cpp User profile list with add, edit, and delete actions
      wndmain.h/.cpp      Main window, layout, focus navigation, message filters, and handlers
```

In `res.cpp`, the `Res::Colors` initializers define the Day and Night skins.
`Res::Strings` supplies English and Korean menu labels, status messages, popup text, and sample list
view entries.
Drawing and label updates use the active `res.c` and `res.s` resources.

## Menu

The menu is defined in the `WgtMenu::entries[]` table.
An entry with `depth` 1 belongs to the group immediately above it.
Clicking the group row expands or
collapses its entries and shifts the rows below.
Collapsed entries stay hidden and drop out of the focus traversal order.
Switching pages redraws only the menu rows whose selection changes.
Toggling a group updates its arrow and any rows that move, resize, appear, or disappear.

```
Widgets        depth 0, page 0
Toy Animation  depth 0, page 1
About          depth 0, page 2
Demos          depth 0, group (expand/collapse, triangle on the right)
  List demo    depth 1, open the modal list view demo
Edit users     depth 0, open user profiles
Settings       depth 0, open skin and language settings
Quit           depth 0, open the exit confirmation dialog
```

To switch pages, a menu item sends `WM_COMMAND` with `CMD_PAGE_SHOW`.
To open a popup, the item sends `WM_APP_SHOW` with `POPUP_LIST`, `POPUP_USER_EDIT`,
`POPUP_SETTINGS`, or `POPUP_QUIT_ASK`.
`Quit` (`종료`) at the bottom of the menu and the exit button on the About page open the same
confirmation popup.
The command `widget menu/menu_7` also activates Quit.

## Settings

Select `Settings` (`설정`) on the left to choose the Day or Night skin and English or Korean as the
display language.
The defaults are Night and English.
Click Save to apply both settings immediately.
The app saves `ui.theme` and `ui.language` in `appdemo2.ini` in the working directory.
Click Cancel or press Esc to discard changes.

## Widget demo

- In **Touch area**, pressing anywhere inside the dotted outline increments the hit count, even
  outside the small button.
  `layout()` positions the button, and `ExWidget::setSelect(ExBox)` expands its hit area.
  The command `widget PageWidgets/hit_target` invokes the same activation callback.
  [Touch area configuration](src/view/wgtpages.cpp)
- Click **Install input filter** to register a temporary window filter.
  When you press a button on the Widgets page, the filter intercepts the press and displays its
  coordinates relative to the window.
  Click **Remove input filter** or press Esc to restore normal input.
  Switching pages or opening a popup automatically removes the filter.
  The command `widget PageWidgets/input_filter` also toggles the filter.
  [Filter implementation](src/view/wgtpages.cpp)

## Toy Animation

Press F2 to open the wind-up robot animation.
Use **Start/Stop** to control playback and **Slower/Faster** to adjust the speed.
Leaving the page stops playback.
A robot you stopped manually stays stopped when you return.

The [robot page](src/view/wgtpages.cpp) places an [ExSurface](../libex2/exux/exsurface.h) widget
inside the stage.
The main thread computes the current phase in 50 ms steps from the elapsed time.
The worker thread draws the robot and its shadow using a copy of the next pose and colors from the
GUI thread.
The GUI thread displays only the frame for the current phase.
If that frame is not ready, the GUI thread draws directly on the stage.
See [frame swapping](../docs/extk.api/intro/en/appdemo2-07.md) and
[measuring the updated area](../docs/extk.api/intro/en/appdemo2-11.md).

## Editing users

Select `Edit users` (`사용자 편집`) on the left to manage up to 100 profiles.
Click Add to create a profile, or select a row and click Edit to change one.
Both actions open the editor for the profile’s name and role.
To delete a profile, select its row and click Delete.

| Where | Save | Cancel or Esc |
| --- | --- | --- |
| Profile editor | Apply the changes to the current row. | Discard edits to the current row. |
| User list view | Write the list to `appdemo2.ini` in UTF-8. | Discard all unsaved changes in the list. |

If an older configuration contains a single profile, the app displays it in the first row.
Save in the list view converts even an unchanged profile to the current list format.

When several instances edit the user list, the [save routine](src/env.cpp) compares three versions.
If the latest list on disk differs from both the original list and the edited list, the app cancels
the save and reports a conflict in the status bar.
Reopen the user list view to continue editing the latest version.

Display names can contain up to 32 Unicode code points, including Latin letters, digits, and Hangul.
Use the role button to switch between Operator and Observer.

- **English** uses a standard English keyboard layout.
- **Dubeolsik** uses [ExHangulInput](../libex2/exux/exhangulinput.h).
  On an English keyboard, `gkrry` produces ‘학교’ and `gkRy` with Shift produces ‘하꾜’.
- To use the **system Korean input method**, select English mode in the app, then switch the system
  input language to Korean.
  On X11 and Windows, the editor previews the composition and inserts only committed characters into
  the name.
- **Cheonjiin** combines `ㅣ`, `ㆍ`, and `ㅡ` to form vowels.
  Pressing the same consonant key again quickly changes the consonant.
  Press `Commit` (`확정`) to finish composing the current character.
  On X11, the number keys 1–0 follow the order of the on-screen keypad.

Use Tab and Shift+Tab to move focus between fields and buttons, and F6 to switch input modes.
Backspace removes the most recent Hangul component from the active composition first.

## List view demo

`WgtList` reuses seven row widgets to display 36 items.
Each row displays the item at index `offset + row ID`.
Scrolling changes `offset`.
The list view redraws the visible rows and scrollbar.

| Input | Behavior |
| --- | --- |
| Tap a row | Select the item in that row. |
| Drag a row | Scroll the list view without selecting an item. |
| Mouse wheel | Scroll up or down while the pointer is over the list view. |
| Click the scrollbar track | Jump to the clicked position. |
| Drag the scrollbar thumb | Scroll while holding down the left mouse button. |
| `^` or `v` button | Scroll one row at a time. Hold the button for automatic repeat. |
| Drag while holding down `v` | Scroll in the direction of pointer movement. |
| Up/Down, PgUp/PgDn, Home/End | Move the selection. The view scrolls to keep the selection visible. |

`WgtListPopup::askModal()` returns the selected item's index or -1 on cancellation.
Results are displayed in the status bar.

## Build

On Linux, run `make CONF_CAIRO=n appdemo2` in `extk-1.2/` for EXGL.
Run `make CONF_CAIRO=y appdemo2` for the default Cairo build.
Both configurations use the same executable name.
In Visual Studio, pass `/p:CONF_CAIRO=n` or `/p:CONF_CAIRO=y` to MSBuild.
In MSYS2, run `make -C appdemo2 -f win32.mk CONF_CAIRO=n` to select EXGL.

[HanShape](../libex2/exux/exhanshape.cpp) in `libexux` lays out modern Hangul, Latin letters,
and digits from left to right for supported FreeType fonts.
Both builds use ICU to map the NFC text used for display to the original UTF-8 grapheme boundaries.
If the selected font lacks a grapheme, the app uses the default NanumGothic font when it
covers the entire grapheme.
[AppTextLayout](src/view/drawing.cpp) delegates layout to Cairo for fonts that HanShape
does not support in the Cairo build.
The EXGL build loads fonts with `ExRes` and lays out text with
[ExTextLayout](../libex2/exux/extextlayout.cpp).
Both builds reuse the line advance when aligning ordinary labels with
[`ExglText::align()`](../docs/refdoc/en/api/ExglText.md#align).
The Cairo build uses ink bounds for lines with leading or trailing spaces, tabs,
fixed-width cells, or multiple fonts.
Both builds include leading spaces when mapping clicks and positioning the IME caret in a name.
On Debian and Ubuntu, install `libicu-dev` and `libfreetype-dev`.
The Cairo build also requires `libcairo2-dev`.

### Building on Windows

#### Build and run in Visual Studio 2022 and 2026

In the [Visual Studio 2022](../build-vs2022/extk-1.2-vs2022.sln) or
[Visual Studio 2026](../build-vs2026/extk-1.2-vs2026.sln) solution, select `appdemo2` as the startup
project.
Building `Debug | x64` also builds `libex2` and `libexux`.
Launch the demo with F5.

Both solutions default to `ExtkUseExternalIcu=false`.
On Windows 10 version 1903 and later, the default build uses [built-in ICU][windows-icu].
This configuration requires `icu.h` and `icu.lib` from the Windows SDK.

To use an external ICU installation, pass `/p:ExtkUseExternalIcu=true` to MSBuild or set the
`ExtkUseExternalIcu` environment variable to `true` before starting Visual Studio.
Set the `EXTK_TEXT_ROOT` environment variable or MSBuild property to the x64 ICU installation
directory containing `include/unicode/` and `lib/`.
If you omit the path, the [shared build settings](../mkcore/msvc/extk-text.props) look for
`extk/include/unicode/unorm2.h` under each solution and use that `extk` directory.
Set `ExtkTextLibraries` if your library names differ from `icuuc.lib` and `icuin.lib`.
Ensure that `PATH` includes the directory containing the DLLs.

In the Visual Studio 2022 Developer Command Prompt, change to `extk-1.2/` and run the build command
below.

```bat
msbuild build-vs2022\extk-1.2-vs2022.sln -t:appdemo2 -p:Configuration=Debug -p:Platform=x64 -m
```

#### MSYS2 MINGW64

In an MSYS2 MINGW64 shell, change to `extk-1.2/`.
Install a C++17 compiler with POSIX thread support, GNU Make, and `pkg-config`.
Verify that the same
environment can locate the libraries in [win32.mk](win32.mk).

The commands below use the default configuration.
For EXGL, omit `cairo` from the `pkg-config` command and add `CONF_CAIRO=n` to the `make`
commands for both builds and tests.

The FreeType DLL can load HarfBuzz in either configuration.
See [deployment dependencies](../docs/TEXT-DEPLOY.en.md) to build a private FreeType DLL and
check the package.

```sh
pkg-config --modversion cairo freetype2 libjpeg libpng icu-uc icu-i18n
make -C appdemo2 -f win32.mk
./out/dbg/appdemo2_win32_x64_a.exe
```

The executable links `libexux` and `libex2` statically.
The runtime `PATH` must include the directories containing external library DLLs.
The app loads fonts and images from [appdemo/res](../appdemo/res/).
Exit the app and run `make -C appdemo2 -f win32.mk test` from the same shell.
The [message handling test](../libex2/exux/tests/win32/message.cpp) checks lock ownership during
message retrieval, dialog reentry, and exit code preservation with one and two threads.
The [Windows regression test](../libex2/exux/tests/appdemo2/win32.cpp) runs the app in a temporary
working directory and checks window thread ownership, resizing, pipe commands, input recording,
capture, and shutdown.
To verify that the clock updates while moving and resizing the window, close all other appdemo2
instances and run `make -C appdemo2 -f win32.mk test WIN32_TEST_ARGS=--move-size` in the same shell.
Leave the mouse untouched until this optional test finishes.
See [Commands and input automation](../docs/extk.api/intro/en/appdemo2-09.md) for examples of named
pipes, standard input redirection, recording, and replay.

### Build on Linux

Run `make appdemo2 CONF_X11=y` from `extk-1.2/` or run a command from the table below in
`extk-1.2/appdemo2/`.
The build also compiles `libex2` and `libexux` for the same backend and architecture.
Output paths in the table are relative to `extk-1.2/`.
The default output directory is `out/dbg/`.
Run `make release` or set `RELEASE_BUILD=y` in the
environment or on the command line to use `out/rel/`.
Debug and release builds use the same filenames.
`make OUTDIR=path` uses the specified directory as given.
Choose separate paths to keep both
configurations.

The appdemo2 [Makefile](Makefile) links both libraries statically by default (`LINK_LIBEX2_AR=y`).
Statically linked executables end in `_a.bin`.
With shared linking (`LINK_LIBEX2_AR=n`), `.bin` follows the architecture directly.
Both methods use the same object directory.

| Command | Output | Notes |
| --- | --- | --- |
| `make CONF_X11=y -j$(nproc)` | `out/dbg/appdemo2_x11_x64_a.bin` | Host X11, for development |
| `make -j$(nproc)` | `out/dbg/appdemo2_fb0_x64_a.bin` | Host fb0 backend |
| `make CONF_SDK=MX8 CONF_X11=n -j$(nproc)` | `out/dbg/appdemo2_fb0_a64_a.bin` | i.MX8, AArch64, fb0 |
| `make CONF_X11=y LINK_LIBEX2_AR=n -j$(nproc)` | `out/dbg/appdemo2_x11_x64.bin` | Host X11, `libexux_x11_x64.so` and `libex2_x11_x64.so` in the same directory |
| `make CONF_X11=y RELEASE_BUILD=y` | `out/rel/appdemo2_x11_x64_a.bin` | `-O2`, `dprint` disabled |
| `make CONF_X11=y release` | `out/rel/appdemo2_x11_x64_a.bin` | Same as above, with symbols stripped |
| `make CONF_X11=y LINK_LIBEX2_AR=n release` | `out/rel/appdemo2_x11_x64.bin` | Host X11 with release builds of both shared libraries |

On the host, run `make test` to verify that the rotated fb0 display distinguishes a back-and-forth
drag from a tap.
The test uses an in-memory canvas and synthetic touch coordinates.
`xvfb-run -a make CONF_X11=y test` checks keyboard input in the nested editor and tests saving and
canceling settings in a temporary directory.
Add `LINK_LIBEX2_AR=n` to either command to test with shared libraries.

To cross-compile for i.MX8, load the SDK environment in a separate shell.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make CONF_SDK=MX8 CONF_X11=n -j$(nproc)
```

`make install CONF_X11=y` installs the executable, two fonts, and the About page image in
`../pkg/bin_x11_x64/`.
Shared builds also install both shared libraries.
For i.MX8, run `make install CONF_SDK=MX8 CONF_X11=n` in the SDK environment to populate
`../pkg/bin_fb0_a64/`.

## Installing the package

On x86-64 Linux, run these commands from `extk-1.2/`.
Set `PKGDIR` to change the installation directory.

```sh
make -C appdemo2 install CONF_X11=y
cd pkg/bin_x11_x64
./appdemo2_x11_x64_a.bin
```

## Run

### View logs in the Windows console

Build `Debug | x64` in Visual Studio 2022, then run these commands in PowerShell from the repository
root.
For Visual Studio 2026, replace `build-vs2022` with `build-vs2026` in the path.

```powershell
Set-Location .\extk-1.2\build-vs2022\appdemo2
.\x64\Debug\appdemo2.exe
```

With the window open, start another PowerShell session in the same directory and run
`.\appdemo2ctl.ps1 'page 1' 'capture anim.png'` to save the animation screen.
Close the app, then run the commands below to redirect standard input and read the log as UTF-8.

```powershell
@('help', 'dp', 'quit') | Set-Content -Encoding ascii stdin-test.actions
cmd.exe /d /c 'x64\Debug\appdemo2.exe < stdin-test.actions > appdemo2.log 2>&1'
Get-Content -Encoding utf8 .\appdemo2.log
```

### Linux host and i.MX8

On the host, run the app from `extk-1.2/appdemo2/`.

```sh
DISPLAY=:0 ../out/dbg/appdemo2_x11_x64_a.bin
```

On i.MX8, run the command below from the deployment directory.
The app writes to fb0 and reads input from evdev.

```sh
./appdemo2_fb0_a64_a.bin
```

- The app locks `appdemo2.ini.lock` in the working directory and merges changes into the latest
  `appdemo2.ini`.
  The [save routine](src/env.cpp) replaces the file with `rename()` on Linux and `MoveFileExW()` on
  Windows.
- On Linux, the instance that creates `/tmp/appdemo2.fifo` removes the FIFO on exit.
  Windows uses `\\.\pipe\appdemo2`.
  Control additional instances by redirecting standard input.
- Fonts and images come from `extk-1.2/appdemo/res/`.
  On Linux, the app searches `res`, `../res`, `../../res`, `appdemo/res`, `../appdemo/res`,
  `../../appdemo/res`, and `../../../appdemo/res` in that order.
  If none exists, the app checks `res` and `../../appdemo/res` relative to the executable.
  On Windows, the search includes two more parent directories.
  If the search from the working directory fails, the app repeats the same search from the
  executable directory.
  See the full [resource search order](../docs/extk.api/intro/en/appdemo2-07.md).
  When deploying to a target, place `res` next to the executable.
- Resizing the X11 window resizes the canvas and display back buffer and updates the layout of the
  page and any open dialogs.
  The minimum window size is 640×360.
- On fb0, setting `fb0_rotate` to 90° or 270° swaps the canvas width and height.
  Touch input uses the inverse of the output transform.
  PNG captures use the canvas before rotation.

To debug on i.MX8, set `TARGET_IP` to the board's IP address and run
`./deploy-remote-arm.sh "$TARGET_IP" appdemo2_fb0_a64_a.bin` from `extk-1.2/appdemo2/`.
The [deployment script](deploy-remote-arm.sh) looks for the executable in `../out/dbg/` by default.
To deploy the release build, run
`RELEASE_BUILD=y ./deploy-remote-arm.sh "$TARGET_IP" appdemo2_fb0_a64_a.bin` with the same file
name.
The script then uses `../out/rel/`.
If you specify the environment variable `OUTDIR`, its path takes precedence.
After transferring the binary and `appdemo/res`, the script stops the app and debugger in the
existing deployment directory and installs the new files.
Installation stops if another process is using the command FIFO.
For a shared build, deploy `appdemo2_fb0_a64.bin` and place `libexux_fb0_a64.so` and
`libex2_fb0_a64.so` from the same build beside the executable on the board.

## Controls

| Input | Behavior |
| --- | --- |
| Arrow keys, Tab/Shift+Tab | Move focus around the focus ring built at runtime |
| Space, Enter | Activate the focused widget |
| F1–F3 | Switch pages |
| F4 | Open the list view demo |
| F6 | Switch input modes in the user editor |
| Home | Focus the menu item for the current page |
| Esc | Close the open popup or remove the temporary input filter. Otherwise, exit the app. |
| Touch or mouse | Press a button and hold it for automatic repeat |
| Mouse movement, click, or touch | Show a circle at the pointer. It fades within about a second of the last input. |
| Drag the About image | Move the image within the content area |
| Drag a popup title | Move the popup within the window |

An open dialog receives all keyboard input.
In the list view dialog, Up/Down, PgUp/PgDn, and Home/End navigate the list.
The [message popup](src/view/wgtpopup.cpp) wraps the message and adjusts its height.
If the text exceeds the available space, scroll with the up and down arrow keys.
Home and End jump to the beginning and end.
Enter and Space activate the focused button, and Esc cancels.
Tab and the left and right arrow keys move focus between OK and Cancel.
About 5% of the background shows through the popup panel.

## FIFO and standard input commands

The Linux FIFO, the Windows [named pipe](../docs/extk.api/intro/en/appdemo2-09.md), and redirected
standard input accept the same commands.
The Main Watch (`gWatchApp`) collects commands from each source and sends them to the GUI
thread (`gWatchGui`).
A GUI timer executes one line at a time.
After the last line, the Main Watch resumes reading from that source.
For example, sending `capture` on the line after `click` includes the popup opened by the click in
the PNG.
This example sends a command to an app already running on Linux.

```
[ -p /tmp/appdemo2.fifo ] && echo 'page 1' > /tmp/appdemo2.fifo
```

| Command | Behavior |
| --- | --- |
| `help` | Print the command list |
| `page <n>` | Switch to page 0, 1, or 2 |
| `about` | Open the modal About dialog |
| `list` | Open the list view demo dialog |
| `user` | Open the user list view |
| `settings` | Open skin and language settings |
| `capture <path>` | Save the current app window to a new PNG file |
| `enum` | Print the widget tree and each widget's geometry |
| `widget [activate] <path>` | Find a widget by name and activate it |
| `widget focus <path>` | Move keyboard focus to a named widget |
| `key <name>` | Synthesize a key press. Use up, down, left, right, tab, shift+tab, home, end, pgup, pgdn, backspace, delete, enter, space, esc, f1–f4, f6, or a decimal or hexadecimal key code. `key down`, `key 40`, and `key 0x28` send the same key. |
| `click <x> <y>` | Synthesize a tap with a press and release |
| `drag <x> <y> <x2> <y2>` | Synthesize a press, eight moves, and a release |
| `dp`, `dp <level>` | Inspect log settings or change global verbosity |
| `dp evt [level]` | Trace input events and wheel scrolling in the list view (debug) |
| `dp fps [level]` | Track output clips (debug) |
| `dp msg [level]` | Track `WM_COMMAND` and app-defined messages |
| `dp cbtrk [level]` | Trace callbacks, target widgets, and call types |
| `quit` | Request GUI loop termination with `ExQuitMainLoop()` |
| `halt` | Request GUI loop termination with `gWatchGui.setHalt()` |

`dprint` is an alias for `dp`.
Global verbosity defaults to 3 in debug builds and 0 in release builds.
Each category defaults to
level 9.
Specifying a category without a level sets its level to 0.
The INI file stores category changes, so restore the previous values after the
[tutorial](../docs/extk.api/intro/en/appdemo2-09.md).

`key`, `click`, and `drag` use the same message path as physical input.
Use them to test a board
without a keyboard or touch panel or to script a demo.
Supply logical screen coordinates to `click` and `drag`.
The app calibrates raw evdev coordinates before posting touch messages.
Synthetic drags and touch input both disable move event coalescing.

```
if [ -p /tmp/appdemo2.fifo ]; then
    printf '%s\n' 'list' 'drag 362 280 362 100' 'key end' 'key enter' > /tmp/appdemo2.fifo
fi
```

Join widget names from `enum` with `/` to form a path of 1–255 bytes.
If a name is unique in the widget tree, use the name alone.
The script below opens Settings, selects the Day skin and Korean, and saves both settings.
Activation invokes the widget's existing action regardless of pointer position or window size.
The widget must be visible and enabled on the current screen.
When a modal popup is open, only widgets in the frontmost popup accept commands.

```sh
cat > settings.actions <<'EOF'
widget menu/menu_6
widget WgtSettings/settings_day
widget WgtSettings/settings_korean
widget WgtSettings/settings_save
EOF

[ -p /tmp/appdemo2.fifo ] && cat settings.actions > /tmp/appdemo2.fifo
# Alternatively, use standard input for a new instance
../out/dbg/appdemo2_x11_x64_a.bin < settings.actions
```

### Capturing a PNG with a command

`capture` flushes pending drawing operations and saves the app canvas as a PNG.
After an X11 window resize, the PNG uses the new dimensions.
Relative paths start in the app's working directory.
Type paths containing spaces directly after the
command.
The command creates a new file and reports an error if the path already exists.
On success, the app prints `capture: saved <path>` to standard output.
[PNG capture implementation](src/lcdout.cpp)

```sh
[ -p /tmp/appdemo2.fifo ] && printf '%s\n' 'widget menu/menu_6' 'capture settings view.png' > /tmp/appdemo2.fifo
printf 'page 2\ncapture about.png\nquit\n' | ../out/dbg/appdemo2_x11_x64_a.bin
```

## Recording and replaying input

On Linux and Windows, `--record FILE` records input received by the window to a new file.
The recording includes left mouse button events, pointer movement, wheel events, keys, characters,
fb0 touch input, and synthetic input from `key`, `click`, and `drag`.
The file stores window-relative coordinates and elapsed time since the first input.
Existing files are not overwritten.
Close the window or send `quit` to complete recording.
Run this example from `extk-1.2/appdemo2/` on Linux with X11.

```sh
../out/dbg/appdemo2_x11_x64_a.bin --record demo.inputs
# Repeat the actions in the UI, then exit the application
../out/dbg/appdemo2_x11_x64_a.bin --replay demo.inputs
```

`--replay` delivers recorded input to the app in the original order and at the original intervals.
Use replay to repeat a demonstration, edit a profile, or drag a popup.
For coordinate-based input, start with the same window size and initial screen state as the
recording.
The window stays open after replay so you can inspect the final screen.
If the recording includes a keystroke that closes the app, replay sends that keystroke too.
Save direct commands such as `widget` and `page` in a separate script like `settings.actions` above
and rerun the script as needed.

## Partial updates and rendering cost for translucent widgets

appdemo2 composites popup panels at 95% opacity and the dark backdrop outside the panel at 55%
opacity.
The selected list view row and the About image also use alpha blending.
Regardless of opacity, repeated updates composite only the intersection of the dirty region computed
by libex2 and each widget's visible region.
[Initial alpha values](src/res.cpp) · [Popup compositing](src/view/drawing.cpp)

1. `ExWidget::damage()` merges the widget's visible region into the canvas update region.
   When layout or visibility changes, the `ExRender` culling pass includes both the old and new
   regions and excludes areas hidden behind any declared opaque region.
   [ExWidget::damage](../libex2/extk/exwidget.cpp) · [Culling](../libex2/extk/exrender.cpp) ·
   [Opaque region calculation](../libex2/extk/exwidget.cpp)
2. The drawing pass skips callbacks for widgets outside the dirty region.
   In the Cairo build, `AppGl` calls `cairo_clip()` with the rectangles passed to the callback.
   In the EXGL build, `ExglCtx` restricts drawing to the same region.
   Overlapping translucent widgets blend with the layer beneath them only inside the clip.
   [ExRender drawing](../libex2/extk/exrender.cpp) · [AppGl clipping](../appcommon/appgl.cpp) ·
   [Cairo clipping](https://www.cairographics.org/manual/cairo-cairo-t.html#cairo-clip)
3. On Linux, `LcdOut::onFlush()` copies the rectangles returned by `render(painted)`.
   Cairo combines them into one clip, and EXGL copies each rectangle with `ExglPresenter`.
   On X11, `XPutImage()` transfers each rectangle.
   When only the clock at the top and the status display at the bottom change, the transfer skips
   the pixels between them.
   [Output clipping](src/lcdout.cpp) · [X11 transfers](src/lcdout.cpp) ·
   [Clock updates](src/view/wndmain.cpp)

Opening or closing a popup also changes the dark backdrop across the entire window.
Dragging the title can trigger a full redraw because the current implementation lays out the
full-window popup widget again.
On X11, an exposure event can also trigger a transfer of the entire last completed frame.
[Popup layout](src/view/wndmain.cpp) · [Title dragging](src/view/popupdrag.cpp) ·
[X11 exposure handling](src/lcdout.cpp)

### Measuring the updated area on X11

When only the [clock and status display](src/view/wndmain.cpp) change, `dp fps 0` reports two clips
measuring 200×44 and 280×30.
Together they cover 17,200 pixels.
The clips cover 4.48% of an 800×480 window or 2.42% of a 1142×622 window.
A single frame can produce multiple clip records.
See [Output and rotation](../docs/extk.api/intro/en/appdemo2-06.md) and
[Comparing scenes](../docs/extk.api/intro/en/appdemo2-11.md) for the commands and calculations.

[setPaneOpaque()](src/view/drawing.cpp) registers only fully opaque areas with `setOpaqueRegion()`.
The renderer redraws the underlying content when compositing rounded corners and translucent popups.

## libex2 patterns used in appdemo2

[WgtButton](src/view/wgtbutton.h) inherits along the chain
`ExWidget → ExBasic → ExLabel → ExButton → WgtButton`.
By default, [ExButton](../libex2/exux/exbutton.cpp) calls `ExLabel::paintContent()` to draw the
image and text.
[WgtButton::init()](src/view/wgtbutton.cpp) replaces the drawing callback.
The app’s `onDraw()` draws the button background and text with the selected renderer.

- Bind the drawing callback with `ExDrawFunc(this, &C::onDraw)` and create one `AppGl` per draw
  call.
  Draw callbacks read widget state and paint only within the supplied region.
  Change widgets and call `damage()` outside Draw callbacks.
- For each button, `tryAddListenerCopy(gWatchGui.cbpool, activate, Ex_CbActivate)` registers a copy
  of its activation listener in the GUI thread's fixed pool.
  Callbacks return a combination of `Ex_Continue`, `Ex_Break`, and `Ex_Remove`.
- The main window registers the filter with `tryAddFilterCopy()` and the handler with
  `addHandler(mainHandler)`.
  `WM_SIZE` runs layout only when the size changes.
  For the initial layout, the `WM_CREATE` filter
  calls `window->layout(rc)` and then removes itself by returning `Ex_Break | Ex_Remove`.
- In `Ex_CbButRepeat`, `cbinfo->exmsg` points to a copy of the initial press message that remains
  valid only during the callback.
- `flushFunc` calls `render(painted)` and skips the transfer if `painted` is empty.
- After creating the main window, the app registers X11 events with `gWatchGui`.
  `Expose` maps to `WM_PAINT`, and `paintFunc` resends the last frame.
  When the queue fills, [WatchGui::postX11()](src/watch.cpp) saves unsent messages in `x11_pending`.
  The app retries those messages before reading the next X11 event.
- The app posts touch and synthetic pointer messages with `ExPostMessage(em, throttle)`.
  The queue copies the message and wakes the GUI thread.
  Subsequent messages share that wakeup until the queue empties.
  The evdev handler tracks raw coordinates and contact state, then posts a calibrated message on
  `SYN_REPORT`.
- The `displayTimer` in [`WndMain`](src/view/wndmain.h) computes the clock time, robot phase, and
  cursor opacity on the main thread.
  The timer runs on the Main Watch passed to `window.start(gWatchApp)`.
  One notification lets the GUI thread retrieve the latest values for all three and update the
  corresponding widgets.
  Linux uses `gWatchGui.postFrame()`, and Windows uses `PostMessageW()` with `WM_APP_FRAME`.
  Before window cleanup, `stopDisplay()` locks the Main Watch and unregisters the timer.
  Input replay uses `ExTimer::initBound()` to register its timer with `exWatchDisp`.
- List view rows and the scrollbar track capture the pointer with `setCapture()` on `Ex_CbButPress`.
  The down button captures the pointer only when scrolling is possible.
  The up button never captures
  it.
  The same widget receives move and release messages even after the pointer leaves the row.
  Releasing the button ends capture.
- Dragging a modal popup by its title also captures the pointer.
  The panel and its child widgets move together.
  If the old and new panel areas overlap, including the border, the app redraws their bounding box.
  If the areas are disjoint, the app redraws each separately.
  Several moves in one frame can split the update region into bands.
  When those bands cover the entire panel, the app uses one clip for its title and labels.
  Resizing the window constrains the panel position again.
- The cursor indicator reads pointer messages and forwards them for normal processing.
  Each new input updates the last input time.
  The circle stays visible for about 650 ms, then fades over about 350 ms.
  The indicator uses `setPos()` to move and `damage()` to redraw as it fades.
- The Widgets page installs its temporary input filter with `tryAddFilterCopy()` and removes it with
  `inputFilter.unbind()`.
  Input recording and the cursor indicator see the events first.
- In [ExListView](../libex2/exux/exlistview.cpp), `exScrollThumbRect()` uses the same geometry for
  drawing and dragging the scrollbar thumb.

[windows-icu]: https://learn.microsoft.com/en-us/windows/win32/intl/international-components-for-unicode--icu-
