# [appdemo2-01] Introduction and usage

[한국어](../appdemo2-01.md)

[All articles](README.md) · Article 18 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=18) · [Blog (Korean)](https://www.execunix.net/2026/12/appdemo2-api-09.html) · [Previous article](appdemo-03.md)

## Overview

**appdemo2** combines the device handling in `appdemo` with the common UX widgets in `libexux`.
`libex2` handles input and drawing. `libexux` provides buttons, list views, and dialogs.
When the counter reaches 0, **Reset** becomes disabled. Press **+** once. Which indicators change together?
Check the button states, then record the keystrokes that select a row in the list view. Replay the recording to check that the same row is selected.

**Key points**

- The counter stops at 0 and **Reset** becomes disabled. The toggle keeps its previous state.
- The selected row in the list view and the button with keyboard focus can differ. Pressing Enter activates the focused button.
- The `capture` command saves a single frame as a PNG. Use `--record` to save input and `--replay` to repeat it in a new instance.

**Contents**

- **Setup and first run** · [Check the counter](#1-check-the-counter-on-the-opening-screen) · [Build and run on each platform](#2-build-and-run-on-each-platform)
- **Using the interface** · [Menus and keyboard navigation](#3-navigate-with-the-menu-and-keyboard) · [Widgets and animation](#4-use-the-widgets-and-animation-controls) · [List views and the user editor](#5-use-the-list-view-and-user-editor)
- **Automation** · [Control the app with commands](#6-control-the-app-with-commands) · [Record and replay input](#7-record-and-replay-input)
- **Performance and implementation** · [Partial updates and translucent popups](#8-the-cost-of-partial-updates-and-translucent-popups) · [libex2 usage patterns](#9-find-libex2-usage-patterns-in-the-source) · [Source files by feature](#source-files-by-feature)

## 1. Check the counter on the opening screen

On the X11 desktop in Linux x86-64, navigate to the folder where you downloaded the storage.
The default build requires a C++17 compiler, GNU Make, and development packages for X11, Cairo, FreeType, and ICU.
For EXGL, add `CONF_CAIRO=n` to the `make` command below. The EXGL build uses the same executable name and does not require the Cairo development package.
The command below creates a new practice folder and leaves the existing `appdemo2.ini` intact.

```sh
cd extk-1.2/appdemo2
make CONF_X11=y -j"$(nproc)"
(
    run_dir=$(mktemp -d ./intro-01.XXXXXX) || exit 1
    cd "$run_dir" || exit 1
    ../../out/dbg/appdemo2_x11_x64_a.bin
)
```

Without a configuration file, the app starts with English menus and the night skin. On Windows, see the [build and run instructions](#get-started-on-windows) first.

1. Select **Widgets** on the left or press F1. The counter reads 40 and the toggle is off.
2. Press **Toggle off** once, then press **Reset**. The counter drops to zero, the gauge empties, and the toggle stays on.
3. Briefly press **−**. The value stays at 0 and **Reset** remains disabled.

![The counter reads 0 and the gauge is empty. Reset is disabled and the toggle is on.](../img/appdemo2-01-01-reset.png)

Tap **+** once. The counter reaches 1, the left edge of the gauge fills in, and **Reset** becomes available again.
The toggle still reads **Toggle on**. The [button handler](../../../../appdemo2/src/view/wgtpages.cpp) manages the counter and toggle independently.

## 2. Build and run on each platform

### Get started on Windows

The distribution includes solutions for **Visual Studio 2022 and 2026**. If you do not use Visual Studio, follow the **MSYS2 MINGW64** commands below.

#### Run the distribution from Visual Studio

Open `build-vs2022\extk-1.2-vs2022.sln` or `build-vs2026\extk-1.2-vs2026.sln` under `extk-1.2/` as described in the [Windows build guide](../../../../appdemo2/README.en.md#building-on-windows).
Specify `appdemo2` as the startup project, select `Debug | x64`, and press F5.

With the default setting, `ExtkUseExternalIcu=false`, the app uses the ICU library built into Windows 10 version 1903 and later to find grapheme boundaries and normalize text to NFC. The build requires `icu.h` and `icu.lib` from the Windows SDK.
To use external ICU, set `EXTK_TEXT_ROOT` to the x64 ICU installation directory and pass `/p:ExtkUseExternalIcu=true` to MSBuild. Both ICU configurations use HanShape in `libexux` to lay out text for supported FreeType fonts. The app draws with Cairo by default. Pass `/p:CONF_CAIRO=n` to MSBuild to use EXGL.

#### Build with MSYS2 MINGW64

MSYS2 requires ICU as specified in the [shared build settings](../../../../mkcore/extk-win32.mk).
Install a C++17 compiler with POSIX thread support, GNU Make, and `pkg-config`. Make sure `PATH` includes the DLLs from the same MINGW64 environment.
In the MINGW64 shell, change to `extk-1.2/` and run the following command.

The commands below use the default configuration.
For EXGL, omit `cairo` from the `pkg-config` command and add `CONF_CAIRO=n` to the `make`
commands for both builds and tests.

```sh
pkg-config --modversion cairo freetype2 libjpeg libpng icu-uc icu-i18n
make -C appdemo2 -f win32.mk
./out/dbg/appdemo2_win32_x64_a.exe
```

After starting the app, press F2 to check that the wind-up robot moves. Press F3 to see the image from the [shared resources](../../../../appdemo/res/)
and check the [command pipe](appdemo2-09.md) path.

Close the app and run `make -C appdemo2 -f win32.mk test` in the same shell to check text layout, input methods, window behavior, and the command pipe.

### Choose a Linux build target

The following command is based on `extk-1.2/appdemo2/`. [Makefile](../../../../appdemo2/Makefile) builds libexux and libex2 together.
The default output directory is `../out/dbg/`. Both `make release` and `RELEASE_BUILD=y` produce an optimized executable in `../out/rel/`. The `release` target also strips debug symbols.

| Target | Build Command | Executable Files |
| --- | --- | --- |
| X11 | `make CONF_X11=y` | `appdemo2_x11_x64_a.bin` |
| fb0 | `make CONF_X11=n` | `appdemo2_fb0_x64_a.bin` |
| i.MX8 fb0 | `make CONF_SDK=MX8 CONF_X11=n` | `appdemo2_fb0_a64_a.bin` |
| X11 with shared libraries | `make CONF_X11=y LINK_LIBEX2_AR=n` | `appdemo2_x11_x64.bin` |

The default setting, `LINK_LIBEX2_AR=y`, links libexux and libex2 statically and adds `_a` before the executable’s file extension. Static builds on Linux and i.MX8 still require ICU.
The shared build uses `libexux_x11_x64.so` and `libex2_x11_x64.so` next to the executable.
X11 receives keyboard and mouse input, and fb0 receives evdev touch input.

### Install Linux packages

`make install` installs the executable, two NanumGothic fonts, and the image for the About page. For a shared build, it also copies both shared libraries.
On x86-64 Linux with X11, use these commands to install and run the app.

```sh
make install CONF_X11=y
(cd ../pkg/bin_x11_x64 && ./appdemo2_x11_x64_a.bin)
```

To cross-compile for **i.MX8**, open a new terminal, change to `extk-1.2/appdemo2/`, and load the SDK environment. Adjust the SDK path to match your installation.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make install CONF_SDK=MX8 CONF_X11=n -j"$(nproc)"
```

Copy the executable and the `res/` directory from `../pkg/bin_fb0_a64/` to the board. Run `./appdemo2_fb0_a64_a.bin` from the destination directory.

### Check the window size and configuration files

- When the app reads the settings, it [enforces a minimum **window size** of 640×360](../../../../appdemo2/src/env.cpp).
  When you resize the window, the app replaces the canvas and lays out the pages and popups again.
  `fb0_rotate` only applies to framebuffer output.
- The **configuration file** is `appdemo2.ini` in the directory where you started the app.
  If you start two instances from the same directory, both [save their settings to the same file](appdemo2-07.md#when-two-instances-edit-the-same-ini-file).
- The app reuses **fonts and images** from `extk-1.2/appdemo/res/`.
  The app [searches in order](../../../../appdemo2/src/res.cpp) for `res` and `appdemo/res` in the working directory and its parent directories. If the search fails, it checks [platform-specific paths](appdemo2-07.md#where-the-app-looks-for-fonts-and-images) relative to the executable’s directory.
  If an image is missing, check the [resource paths](../../../../appdemo2/src/res.cpp) first.

## 3. Navigate with the menu and keyboard

### Select the Day skin and Korean text

Switching languages and skins is optional. To match the screenshots below, keep English and the Night skin selected through Section 5.

In **Settings**, select **Day** and **한국어** (Korean), then press **Save**. The background brightens and the menu switches to Korean.
To apply the night skin to the Korean menu on the [main screen in part 04](appdemo2-04.md#1-identify-parents-and-children-on-screen), select **야간** (Night) in **설정** (Settings) and press **저장** (Save).
See [Part 07](appdemo2-07.md#when-changes-in-the-popup-take-effect) to check whether the app keeps your settings after a restart.

### Switch pages and open popups

| Left menu | Keyboard shortcut or command | What to try |
| --- | --- | --- |
| Widgets · 위젯 | F1 | Test the buttons and input filter. |
| Toy Animation · 장난감 애니메이션 | F2 | Adjust the speed of the wind-up robot. |
| About · 정보 | F3 | Drag the image within the text area. |
| Demos · 데모 | Click the row with a triangle | Expand or collapse the submenu. |
| Demos → List demo | F4 or `list` | Open the list view demo. |
| Edit users · 사용자 편집 | `user` | Manage profiles in the user list view. |
| Settings · 설정 | `settings` | Change the skin and display language. |
| Quit · 종료 | `widget menu/menu_7` | Open the same confirmation popup as the exit button on the About page. |

When **Demos** is collapsed, keyboard navigation skips its submenu.
You can open a list view demo with F4 even when the menu is folded.
Compare [Display status of menu](appdemo2-04.md#5-show-and-hide-menus-and-pages) and [keyboard shortcuts](../../../../appdemo2/src/view/wndmain.cpp).

Move focus to the direction keys, Tab, Shift+Tab, and run it to Enter or Space.
Home returns to the menu row of the current page.
While a popup is open, it receives keyboard input.
Drag the title to move the popup.
About 5% of the background shows through the panel.

**Esc** closes the open popup or releases the temporary input filter.
Without both, the app will close immediately.

## 4. Use the widgets and animation controls

### Compare button behavior with the input filter off and on

Press F1 to open the Widgets page, select **Install input filter**, and tap **+**.
The page shows the coordinates of the tap, but the counter stays at the same value.
Press Esc once to remove the filter. The button now responds again.
If you followed Section 1, pressing **+** changes the counter from 1 to 2. In a new instance, it changes from 40 to 41.

In **Touch area**, tap between the small button and the dotted outline. The input count increases even though you tapped outside the button.
The examples show how far the [input area](appdemo2-05.md) extends beyond the visible button and [how the filter intercepts input](appdemo2-08.md#2-intercept-presses-and-remove-the-temporary-filter).

### Check the playback state of the wind-up robot

Press F2, then press **Slower** four times. The angle per tick shown on the stage drops from 6° to 4°, then 2°, then 1°. It stays at 1° on the fourth press.
The **20 Hz** label beside the angle stays the same. See [Robot display and timer](appdemo2-07.md#what-changes-when-you-adjust-the-robots-speed) for why changing the speed leaves the update interval unchanged.
Press **Stop**, switch to the Widgets page with F1, and return with F2. The robot stays still until you press **Start**.

## 5. Use the list view and user editor

### Distinguish scrolling from selection

Return to F1 and open the list view demo with F4.
Press Home, then press the down arrow key once to select **02 Display settings**.
Check the **2 / 36** indicator below the list view and the outline around **OK**.

![Row 02 Display settings is selected among the first seven rows. The status reads 2 / 36 and OK has keyboard focus.](../img/appdemo2-01-02-selection.png)

Press Enter to activate **OK**. The popup closes and the status bar shows **List: 02 Display settings**.
Repeat the selection and press Esc to cancel it.
The [selection handler](../../../../appdemo2/src/view/wndmain.cpp) uses the return value from the popup to set the status bar text.

| Controls | Result |
| --- | --- |
| Press and release on the same row | Selects that row. |
| Drag by at least one row, turn the wheel, or drag the scroll thumb | Scrolls without changing the selection. Compare the [screenshots before and after scrolling in Part 10](appdemo2-10.md#5-exercise--verify-wheel-behavior). |
| Up/Down, PgUp/PgDn, Home/End | Changes the selection and scrolls to show it. |
| Tab, Left, or Right | Moves focus between OK and Cancel. Press Enter or Space to activate the focused button. |

### Enter a name and save it in two steps

With only the default user **Demo User** in the list, select **Edit users** on the left.

1. Press **Add** and enter `MINA` in the name.
2. Change the role from **Operator** to **Observer** and press **Save** in the editor.
3. A second row appears in the user list view and displays **Observer 2 / 100** in the upper right corner.

![The new user MINA is selected in the user list view. The upper right corner shows Observer and 2 / 100.](../img/appdemo2-01-03-users.png)

Now press **Cancel** in the user list view and reopen **Edit users**.
`MINA` disappears and only **Demo User** remains. Saving in the editor updated just the working copy in the list view.
To save the changes to disk, press **Save** in the user list view as well.
See Part 08 for [Korean input](appdemo2-08.md#5-enter-a-name-with-the-two-set-korean-keyboard-layout) and [handling save conflicts](appdemo2-08.md#6-what-the-two-save-buttons-do).

## 6. Control the app with commands

Activate the button from section 1 by name this time.
Close the app and change to `extk-1.2/appdemo2/` in an X11 terminal on x86-64 Linux.

```sh
(
    run_dir=$(mktemp -d ./capture-01.XXXXXX) || exit 1
    printf 'Capture saved to %s/intro.png\n' "$run_dir"
    cd "$run_dir" || exit 1
    printf '%s\n' 'widget PageWidgets/btn_toggle' 'widget PageWidgets/btn_reset' \
        'capture intro.png' 'quit' | ../../out/dbg/appdemo2_x11_x64_a.bin
)
```

If you see `capture: saved intro.png` in the terminal, open the file in the output path.
As in [the screenshot in Section 1](#1-check-the-counter-on-the-opening-screen), the screen shows **Counter: 0 / 100**, **Toggle on**, and a disabled **Reset** button.

If you send several lines, the [command queue](appdemo2-09.md#3-command-queue-and-gui-message-queue) runs them one at a time.
For instructions on sending commands to a running app, see [Linux FIFOs and Windows named pipes](appdemo2-09.md#2-send-commands-to-a-running-app) and [Commands and log settings](appdemo2-09.md#4-commands-and-their-handlers) in Part 09.

## 7. Record and replay input

### Record how you select a list view row

Now record the keystrokes that selected **02 Display settings** in Section 5.
In Linux x86-64, navigate to `extk-1.2/appdemo2/` in the X11 environment and run the following command.
When you close the first app, the second app reads the recording file.

```sh
(
    run_dir=$(mktemp -d ./record-01.XXXXXX) || exit 1
    cd "$run_dir" || exit 1
    app=../../out/dbg/appdemo2_x11_x64_a.bin
    "$app" --record intro.inputs || exit 1
    "$app" --replay intro.inputs
)
```

1. In the first app, press F4 → Home → Down Arrow → Enter.
2. Check **02 Display settings** in the status bar and exit with the close button in the window title bar.
   When you exit from Esc on the normal screen, the key is also recorded and the app is closed during playback.

### Check the replay results

In the second run, the list view opens and closes without any keystrokes from you. Item 02 appears in the status bar.
Check the results and close it with Esc.
The [recording exercise in Part 09](appdemo2-09.md#select-the-last-item-in-the-list-view) combines keystrokes and `widget` commands to show which actions replay.

## 8. The cost of partial updates and translucent popups

Restart the app, open **Settings**, and drag the panel by its title to the top right.
The clock appears faintly behind the panel.
The clock continues to update once per second after the pointer indicator disappears.

Moving the panel restores the background at the previous position and composites the panel with the background at its new position.
Even when the panel is stationary, each clock update redraws the overlapping area.
Compare the [update region diagram in Part 06](appdemo2-06.md#4-calculate-the-area-sent-for-one-clock-update) and the [transfer methods in Part 11](appdemo2-11.md#7-compare-a-single-transfer-with-separate-region-transfers) to see how much area the app transfers and how often.

## 9. Find libex2 usage patterns in the source

| What you see on screen | Functions to check first | Related topics |
| --- | --- | --- |
| If the counter is 0, you cannot press Reset. | [WgtPageWidgets::addCounter() and onActivate()](../../../../appdemo2/src/view/wgtpages.cpp) | [Buttons and Focus](appdemo2-05.md) |
| The item selected in the list view remains in the status bar. | [WndMain::showListDemo()](../../../../appdemo2/src/view/wndmain.cpp) | [Why the clock keeps running while a popup is open](appdemo2-03.md#why-the-clock-keeps-ticking-while-the-list-view-is-open) |
| Move the Settings panel to stay inside the window. | [PopupDrag::movePane()](../../../../appdemo2/src/view/popupdrag.cpp) | [Resize and Place](appdemo2-04.md#4-handle-the-initial-layout-and-window-resizing) |
| PNG shows the result of the previous command. | [LcdOut::capturePng()](../../../../appdemo2/src/lcdout.cpp) | [Capture Processing Order](appdemo2-09.md#7-from-capture-request-to-png-file) |

### Source files by feature

To change the Korean labels or the color scheme, see `Res::Strings` and `Res::Colors` in `res.cpp`.
The drawing code uses `res.s` and `res.c` for the current language and skin.

```text
extk-1.2/appdemo2/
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
    lcdout.h/.cpp       Canvas output, PNG capture, and canvas replacement on window resize
    osal/osal.h         Platform headers
    view/
      cursorfeedback.h/.cpp Pointer position indicator and fade
      drawing.h/.cpp      Shared drawing helpers (panels, buttons, menu items, list view rows,
                          scrollbars, text, and gauges)
      popupdrag.h/.cpp    Dragging modal titles and keeping dialogs on screen
      wgtbutton.h/.cpp    WgtButton using ExButton
      wgtmenu.h/.cpp      WgtMenu, a table-driven two-level menu
      wgtlist.h/.cpp      WgtList based on ExListView
      wgtlistpopup.h/.cpp WgtListPopup, a modal dialog containing a list view
      wgtpages.h/.cpp     Three content pages (widgets, animation, and information)
      wgtpopup.h/.cpp     Modal message box based on ExDialog
      wgtsettings.h/.cpp  Modal dialog for choosing a skin and language
      wgtuseredit.h/.cpp  Modal dialog for editing a name and role
      wgtuserlistpopup.h/.cpp User profile list view with add, edit, and delete actions
      wndmain.h/.cpp      Main window, layout, focus navigation, message filters, and handlers
```

## Wrapping up

The PNG records the button states when the counter is zero. The input file reproduces the steps that select row 02 in the list view. Saving the screen and the input separately lets you replay the same input and compare screenshots before and after a change to the app.
You can preview the interface and test its behavior on a development PC running X11 or Windows before you have the target board. To run the app on the board, build the same source for fb0.
The next article lists the topics in this series and traces input from a button press to a screen update.
Thank you for reading.

[appdemo2 Launch Guide](../../../../appdemo2/README.en.md) · [Contents](appdemo2-02.md#contents) · [Next · Working with the libex2 API](appdemo2-02.md)
