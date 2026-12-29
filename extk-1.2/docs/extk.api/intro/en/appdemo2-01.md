# [appdemo2-01] Introduction and usage

[한국어](../appdemo2-01.md)

[All articles](README.md) · Article 18 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=18) · [Blog (Korean)](https://www.execunix.net/2026/12/appdemo2-api-09.html) · [Previous article](appdemo-03.md)

## Overview

**appdemo2** combines the device handling in `appdemo` with the common UX widgets in `libextk`.
`libex2` handles input and drawing. `libextk` provides buttons, list views, and dialogs.
When the counter reaches 0, **Reset** becomes disabled. Press **+** once. Which indicators change together?
After checking the button states, select a row in the list view. Record the keystrokes and replay them to select the same row again.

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
C++17 compiler and development packages such as Make, X11, Cairo, GTK 3, ICU, HarfBuzz and more are required.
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

If there is no configuration file, it starts with an English menu and a night skin. On Windows, you can check the [How to build and run](#get-started-on-windows) first.

1. Select the left **Widgets** or press F1. The counter is 40 and the toggle is off.
2. Press **Toggle off** once and press **Reset**. The counter is zero, and the gauge is empty and the toggle is on.
3. Press the **−** briefly. The value stays at 0 and **Reset** continues to be inactive.

![The counter reads 0 and the gauge is empty. Reset is disabled and the toggle is on.](../img/appdemo2-01-01-reset.png)

Now press the **+** briefly. As the counter becomes 1, the left end of the gauge is filled and you can press **Reset** again.
The **Toggle on** is the same. [Button Handler](../../../../appdemo2/src/view/wgtpages.cpp) manages counters and toggles separately.

## 2. Build and run on each platform

### Get started on Windows

The distribution has a **Visual Studio 2022·2026** solution. If you are not using Visual Studio, you can build it using the **MSYS2 MINGW64** command below.

#### Run the distribution from Visual Studio

Open `build-vs2022\extk-1.2-x64.sln` or `build-vs2026\extk-1.2-vs2026.sln` of `extk-1.2/` according to [Windows Build Guide](../../../../appdemo2/README.en.md#building-on-windows).
Specify `appdemo2` as the startup project, select `Debug | x64`, and press F5.

The default setting, `ExtkUseHarfBuzz=false`, handles the text boundary and NFC normalization with the built-in ICU of Windows 10 version 1903 or later, and places the text in Cairo.
Windows SDK requires `icu.h` and `icu.lib`. To place the FreeType font in HarfBuzz, specify the freeType support for HarfBuz and ICU's x64 installation path as `EXTK_TEXT_ROOT` and add `/p:ExtkUseHarfBuzz=true` to MSBuild.

#### Build with MSYS2 MINGW64

In MSYS2, both HarfBuzz and ICU are required according to [Common build settings](../../../../mkcore/extk-win32.mk).
Get ready for C++17 compiler, GNU Make and `pkg-config` with POSIX thread support. DLLs in the same MINGW64 environment should be found in `PATH`.
In the MINGW64 shell, change to `extk-1.2/` and run the following command.

```sh
pkg-config --modversion cairo freetype2 libjpeg libpng harfbuzz icu-uc icu-i18n
make -C appdemo2 -f win32.mk
./out/dbg/appdemo2_win32_x64_a.exe
```

Press F2 to see if the robot is moving. the [Public resources](../../../../appdemo/res/) F3
You can check the [Command Pipe](appdemo2-09.md) path.

Close the app and run `make -C appdemo2 -f win32.mk test` in the same shell to check text layout, input methods, window behavior, and the command pipe.

### Choose a Linux build target

The following command is based on `extk-1.2/appdemo2/`. [Makefile](../../../../appdemo2/Makefile) builds libextk and libex2 together.
The default output path is `../out/dbg/`. Using `make release` or `RELEASE_BUILD=y` results in an executable that is optimized for `../out/rel/`. `release` targets also remove debug symbols.

| Target | Build Command | Executable Files |
| --- | --- | --- |
| X11 | `make CONF_X11=y` | `appdemo2_x11_x64_a.bin` |
| fb0 | `make CONF_X11=n` | `appdemo2_fb0_x64_a.bin` |
| i.MX8 fb0 | `make CONF_SDK=MX8 CONF_X11=n` | `appdemo2_fb0_a64_a.bin` |
| Share X11 | `make CONF_X11=y LINK_LIBEX2_AR=n` | `appdemo2_x11_x64.bin` |

If you build with the default `LINK_LIBEX2_AR=y`, it will statically link libextk and libex2 and attach `_a` before the extension of the executable. Linux and i.MX8 also require ICU and HarfBuzz in this case.
The shared build uses `libextk_x11_x64.so` and `libex2_x11_x64.so` next to the executable.
X11 receives keyboard and mouse input, and fb0 receives evdev touch input.

### Install Linux packages

`make install` installs two executable and shared font, an information page image. In a shared build, copy both shared libraries together.
Here is an example of installing and running in the X11 environment of x86-64.

```sh
make install CONF_X11=y
(cd ../pkg/bin_x11_x64 && ./appdemo2_x11_x64_a.bin)
```

For cross-build for **i.MX8**, go to `extk-1.2/appdemo2/` in the new terminal and apply the SDK environment. Change the SDK installation path to suit your environment.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make install CONF_SDK=MX8 CONF_X11=n -j"$(nproc)"
```

Copy `../pkg/bin_fb0_a64/`'s executable and `res/` to the board, then run `./appdemo2_fb0_a64_a.bin` from that directory.

### Check the window size and configuration files

- **Window Size** when reading the settings [Calibrates to 640×360 or higher](../../../../appdemo2/src/env.cpp).
  If you change the window size, replace canvas and re-place pages and popup.
  `fb0_rotate` only applies to framebuffer output.
- **Configuration file** is the `appdemo2.ini` of the folder where the app was launched.
  Launch the two apps from the same folder, [Save the settings to the same file](appdemo2-07.md#when-two-instances-edit-the-same-ini-file).
- **font and images** reuses `extk-1.2/appdemo/res/`.
  If `res` and `appdemo/res` of the task folder and parent path are not found in [Search in order](../../../../appdemo2/src/res.cpp)., check [Platform-specific candidate path](appdemo2-07.md#where-the-app-looks-for-fonts-and-images) in the folder where the executable is located.
  If you don't see the image, check with [Resource Paths](../../../../appdemo2/src/res.cpp).

## 3. Navigate with the menu and keyboard

### Select the Day skin and Korean text

Switching languages and skins is optional. To match the screenshots below, keep English and the Night skin selected through Section 5.

Select **Day** and **Korean** from **Settings** and press **Save** to brighten the background and change the menu to Korean.
To apply a night skin to your Korean menu like [04 episodes of Main Screen](appdemo2-04.md#1-identify-parents-and-children-on-screen), select **Night** from **Settings** and press **Save**.
You can check in [Part 07](appdemo2-07.md#when-changes-in-the-popup-take-effect) if the same setting applies when you run it again.

### Switch pages and open popups

| Left menu | keyboard shortcut or command | Actions to check on screen |
| --- | --- | --- |
| Widgets · The widget | F1 | Test buttons and input filters. |
| Toy Animation · Toy Animation | F2 | Controls the speed of the robot. |
| About · Information | F3 | You can drag the image inside the text. |
| Demos · Demo | Click on a row with a triangle | Expand or fold the submenu. |
| Demos → List demo | F4 and `list` | Open the list view demo. |
| Edit users · Edit User | `user` | Manage your profile from the user list view. |
| Settings · Settings | `settings` | Change the skin and display language. |
| Quit · Shutdown | `widget menu/menu_7` | Open the confirmation popup, such as the Exit button on the Information page. |

When you fold **Demos**, the submenu skips when you move to the keyboard.
You can open a list view demo with F4 even when the menu is folded.
Compare [Display status of menu](appdemo2-04.md#5-show-and-hide-menus-and-pages) and [keyboard shortcuts](../../../../appdemo2/src/view/wndmain.cpp).

Move focus to the direction keys, Tab, Shift+Tab, and run it to Enter or Space.
Home returns to the menu row of the current page.
When popup opens, key input is passed to popup.
Let’s move the title to popup.
The back of the panel is about 5% blank.

**Esc** closes the open popup or releases the temporary input filter.
Without both, the app will close immediately.

## 4. Use the widgets and animation controls

### Compare button behavior with the input filter off and on

Press F1, press **Install input filter**, and then press **+** briefly.
The coordinates are displayed and the counter is still there.
Press Esc once to turn off the filter, and you can manipulate the button again.
If you followed Section 1, pressing **+** changes the counter from 1 to 2. In a new instance, it changes from 40 to 41.

Pressing the small button between the **Touch area** and the dotted line increases the number of inputs.
You can see the [Input Area](appdemo2-05.md) and [The filter intercepts input](appdemo2-08.md#2-intercept-presses-and-remove-the-temporary-filter), respectively, which are larger than the picture.

### Check the playback state of the wind-up robot

Press F2, then press **Slower** four times. The rotation angle per tick displayed on the stage is reduced from 6 degrees to 4 degrees, 2 degrees, 1 degrees, and 1 degree on the fourth.
The **20 Hz** next to the numbers is the same. If you change the speed in [Robot screen and timer](appdemo2-07.md#what-changes-when-you-adjust-the-robots-speed), you can see why the update period is the same.
Press **Stop** and go through F1 to return to F2 until you stop pressing **Start**.

## 5. Use the list view and user editor

### Distinguish scrolling from selection

Return to F1 and open the list view demo with F4.
Press Home, then press the down arrow key once to select **02 Display settings**.
Check the border of the **2 / 36** and **OK** buttons below.

![Row 02 Display settings is selected among the first seven rows. The status reads 2 / 36 and OK has keyboard focus.](../img/appdemo2-01-02-selection.png)

Press Enter to activate **OK**, closing popup and displaying **List: 02 Display settings** in the status bar.
Select items in the same order and press Esc to deselect them.
[Function to display selection results](../../../../appdemo2/src/view/wndmain.cpp) sets the status bar phrase to the value returned after popup is closed.

| Controls | Result |
| --- | --- |
| Press a row to release it from the same line | Select that line. |
| Drag over one row height, wheel roll, scroll handle drag | Moves the display range while retaining the selection. Compare with [10 scrolls before and after screen](appdemo2-10.md#5-exercise--verify-wheel-behavior). |
| Up/Down, PgUp/PgDn, Home/End | Changes the selection and scrolls to show it. |
| Tab, Left and Right | Move the focus between confirmation and cancellation. Go to Enter or Space. |

### Enter a name and save it in two steps

Select left **Edit users** with default user **Demo User** only.

1. Press **Add** and enter `MINA` in the name.
2. Change the role from **Operator** to **Observer** and press **Save** in the editor.
3. A second row appears in the user list view and displays **Observer 2 / 100** in the upper right corner.

![The new user MINA is selected in the user list view. The upper right corner shows Observer and 2 / 100.](../img/appdemo2-01-03-users.png)

In this state, press **Cancel** in the user list view and then reopen **Edit users**.
`MINA` disappears and only one **Demo User** is left. The name you saved in the editor was still in the list view.
To leave the file, you must also press **Save** in the user list view.
[Korean input](appdemo2-08.md#5-enter-a-name-with-the-two-set-korean-keyboard-layout) and [Handling storage conflicts](appdemo2-08.md#6-what-the-two-save-buttons-do) can be found on Flight 08.

## 6. Control the app with commands

This time, we will run the button with the hand-manipulated name.
Close the existing app and navigate from Terminal X11 to `extk-1.2/appdemo2/` on Linux x86-64.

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

If you send multiple lines, [Command Queue](appdemo2-09.md#3-command-queue-and-gui-message-queue) executes one line.
[Linux FIFO and Windows named pipes](appdemo2-09.md#2-send-commands-to-a-running-app) and [Command List and Log Settings](appdemo2-09.md#4-commands-and-their-handlers) that send commands to running apps can be found in Flight 09.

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

In the second app, list view is opened, closed, and item 02 appears in the status bar without pressing a key.
Check the results and close it with Esc.
[09 Recording Practices](appdemo2-09.md#select-the-last-item-in-the-list-view) compares key input and `widget` commands to which actions are played.

## 8. The cost of partial updates and translucent popups

Launch the app again to open **Settings** and drag the title to move the panel to the top right.
At first, the clock outside the panel looks faint behind the panel.
The clock changes every 1 second after the pointer has disappeared.

When you move the panel, it restores the screen from the previous location and composites the background and panel from the new location.
If the panel stops but the view changes from the back, the overlap needs to be redrawn.
In [Update region of page 06](appdemo2-06.md#4-calculate-the-area-sent-for-one-clock-update) and [Comparison of 11 transmission modes](appdemo2-11.md#7-compare-a-single-transfer-with-separate-region-transfers), you can see the area and the number of transfers.

## 9. Find libex2 usage patterns in the source

| Results from the screen | Let's take a look. | Related topics |
| --- | --- | --- |
| If the counter is 0, you cannot press Reset. | [WgtPageWidgets::addCounter() and onActivate()](../../../../appdemo2/src/view/wgtpages.cpp) | [Buttons and Focus](appdemo2-05.md) |
| The item selected in the list view remains in the status bar. | [WndMain::showListDemo()](../../../../appdemo2/src/view/wndmain.cpp) | [Even if popup is open, why does the clock move](appdemo2-03.md#why-the-clock-keeps-ticking-while-the-list-view-is-open) |
| Move the Settings panel to stay inside the window. | [PopupDrag::movePane()](../../../../appdemo2/src/view/popupdrag.cpp) | [Resize and Place](appdemo2-04.md#4-handle-the-initial-layout-and-window-resizing) |
| PNG shows the result of the previous command. | [LcdOut::capturePng()](../../../../appdemo2/src/lcdout.cpp) | [Capture Processing Order](appdemo2-09.md#7-from-capture-request-to-png-file) |

### Source files by feature

To change the Hangul label or color, look at `Res::Strings` and `Res::Colors` in `res.cpp`.
When you draw a screen, refer to `res.s` and `res.c` for your current language and skin.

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

The PNG shows the button states at zero. The input file reproduces the steps that selected row 02 in the list view. Keeping the screenshot and the input sequence separately makes it easier to repeat the test after changing the app.
You can check the interface and its behavior on a development PC running X11 or Windows before you have the target board. On the board, build the same source for fb0.
The next article lists the topics in this series and traces input from a button press to a screen update.
Thank you for reading.

[appdemo2 Launch Guide](../../../../appdemo2/README.en.md) · [Contents](appdemo2-02.md#contents) · [Next · Working with the libex2 API](appdemo2-02.md)
