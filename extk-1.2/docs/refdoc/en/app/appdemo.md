# appdemo

[App index](README.md) · [API index](../api/README.md) · [Examples](#examples) · [Implementation walkthrough](#implementation-walkthrough) · [한국어](../../ko/app/appdemo.md)

Run the `libex2` demo to explore widget input, focus navigation, modal dialogs, and screen updates.

## Implementation walkthrough

| Chapter | Key functions |
| --- | --- |
| [01 · Startup and the first frame](appdemo-01.md) | `app_main_proc()` · `WndMain::start()` |
| [02 · The widget tree and panel layout](appdemo-02.md) | `initBtn()` · `WndMain::onLayout()` |
| [03 · Button input and focus navigation](appdemo-03.md) | `onActBtns()` · `moveFocus()` |
| [04 · Popup menus and modal dialogs](appdemo-04.md) | `showPopup()` · `ExModalBlock()` |
| [05 · Timers and screen updates](appdemo-05.md) | `onTimerToy()` · `onDrawToy()` |
| [06 · Console commands and shutdown](appdemo-06.md) | `WatchApp::on_cmdline()` · `setHalt()` |

## Synopsis

```sh
(cd appdemo && ../out/dbg/appdemo_x11_x64_a.bin)
```

On x86-64 Linux, run this command from `extk-1.2`. There are no application-specific options or file arguments.

## Description

The default window is 800 × 480 pixels and contains a menu and button panels. The right panel starts hidden.
The [main window](../../../../appdemo/src/view/wndmain.cpp) uses a [timer](../api/ExTimer.md#start) to update text and the image it draws on a separate canvas.
Use the buttons to move a panel or outline the repainted rectangles to see which areas the application [redraws](../api/ExWindow.md#render).

![The appdemo window with both side panels visible and btns0-1 focused in the bottom row](img/appdemo-panels.png)

Select the second button on the bottom row, `btns0-1`, to show the right panel (`pan2`) as pictured. It contains six buttons, `btns2-0` through `btns2-5`. Select `btns0-1` again to hide the entire panel.

Start the application in `appdemo/` because it looks for configuration files and resources relative to the working directory.
The [resource loader](../../../../appdemo/src/res.cpp) checks `../../res`, `../res`, and `res` in that order and uses the first directory it finds.
If text or images are missing, check `res.path` and any file loading errors in the terminal.
The [working directory buffer](../../../../appdemo/src/env.h) holds 64 bytes. The application cannot read an absolute working directory path longer than 63 bytes.

The X11 window supports sizes from 640 × 360 through 1280 × 720. The application suspends image uploads while hidden and refreshes the window on remap.
The [GUI watch](../../../../appdemo/src/watch.cpp) uses [onXeventSample()](../api/Global.md#onxeventsample) to distinguish keys, committed characters, pointer buttons, and wheels. Losing focus cancels a pending button action.

## Controls

| Input | Action |
| --- | --- |
| Arrow keys, `Tab`, `Shift+Tab` | Move focus between buttons and panels in the main window. |
| `Home`, `Backspace` | Move focus to the first button on the left panel. |
| `Space`, `Enter` | Activate the focused widget. |
| Bottom panel, `btns0-0` | Traverse the widget tree in both directions and print the results to the terminal. |
| Bottom panel, `btns0-1` | Show or hide the right panel. |
| Bottom panel, `btns0-2`, `btns0-3` | Move the right panel 10 pixels to the left or right. Press and hold to repeat. |
| Left panel, `btns1-0` | Start or stop automatic movement of the left panel. |
| Left panel, `btns1-1` | Open the [Setup](../../../../appdemo/src/view/wgtsetup.cpp) dialog. Drag the title bar to move it. Select `close`. After a mouse click, `Esc` also closes the dialog. If you [opened it from the keyboard](appdemo-04.md), `Esc` can exit the application. |
| Left panel, `btns1-5` | Toggle colored outlines around the rectangles being repainted. |
| [File → Exit](../../../../appdemo/src/view/wgtmenu.cpp), `btns0-4` on the bottom panel, or `Esc` in the main window | Exit the application. |

While the application is running, send commands one line at a time through standard input or `/tmp/appdemo.fifo`.
Use `enum` to print the list and count of widgets, `dp` to print the debug output level, and `halt` to request shutdown.
An empty line repeats the previous command.

## Environment

| Variable | Description |
| --- | --- |
| `DISPLAY` | Selects the X server for [X11 initialization](../../../../libex2/exapp.cpp). If unset, the application tries `:0.0`. The default screen must use 24-bit or 32-bit `TrueColor`. |
| `CONF_X11` | Pass `CONF_X11=y` to `make` when [building](../../../../appdemo/Makefile) for X11. The default backend is fb0. |

## Files

| Path | Purpose |
| --- | --- |
| `./ex2demo.ini` | The [configuration loader](../../../../appdemo/src/env.cpp) reads the window size, locale, screen rotation, touch orientation, and other settings. If the file is missing, the application uses defaults. It writes the settings to the working directory on normal exit. |
| [`appdemo/res/font/`](../../../../appdemo/res/font/), [`appdemo/res/img/`](../../../../appdemo/res/img/) | Contain the Nanum fonts and the background images `S01090.bmp` and `S01051.PNG`. |
| `/tmp/appdemo.fifo` | The [input handler](../../../../appdemo/src/watch.cpp) creates an owner-only FIFO and removes it on exit. If a file or FIFO already exists, the application leaves it in place and reads commands only from standard input. |
| `/dev/watchdog` | Both builds try to open the [watchdog](../../../../appdemo/src/wdmgr.cpp) device. The application continues if the open fails. If it succeeds, the application sets a timeout and requests deactivation on exit. |
| `/dev/fb0`, `/dev/input/event2` | The fb0 build uses these devices for display output and touch input, respectively. The [display code](../../../../appdemo/src/lcdout.cpp) uses 32-bit ARGB pixels and the driver's row stride. Startup fails if the display cannot be mapped or the touch axis ranges are unavailable. |

## Exit status

The [entry point](../../../../appdemo/src/appdemo.cpp) returns the result of [ExMainLoop()](../api/Global.md#exmainloop).
A normal exit request returns `0`. If the GUI watch, X11 connection, output surface, or main window fails to initialize, or the application catches a runtime exception, it returns `EXIT_FAILURE`.
Failures to load resources or save settings do not affect the exit status.

## Examples

Start each example in `extk-1.2`.

### Observe panel movement on X11

The `appdemo` target in the [top-level Makefile](../../../../Makefile) first builds `libex2` with the same configuration.

```sh
make CONF_X11=y appdemo
(cd appdemo && ../out/dbg/appdemo_x11_x64_a.bin)
```

Select `btns0-1` to show the right panel. Select `btns1-5`, then press and hold `btns0-2` to see which areas the application updates as the panel moves. Press `Esc` to exit.

### Inspect the visibility of the right panel

Start the X11 demo and wait for its window to open. While this instance owns `/tmp/appdemo.fifo`, run the following command in a second terminal. Select `btns0-1` and repeat the command.

```sh
test -p /tmp/appdemo.fifo && printf 'enum\n' > /tmp/appdemo.fifo
```

In the terminal running the demo, `[ ] pan2` changes to `[*] pan2`. Both listings end with `enum: total 31 widgets`. The child buttons stay in the tree when the panel is hidden, so check the visibility flag on their parent, `pan2`, too.

### Run on an x86-64 framebuffer device

Check that the display and touch devices are available at the paths listed above and that you have permission to access them.

```sh
make CONF_X11=n appdemo
(cd appdemo && ../out/dbg/appdemo_fb0_x64_a.bin)
```

## Classification

Interactive GUI example for Linux. It uses C++17 and `libex2`. The default build links `libex2` statically.

## See also

Tutorials in Korean · [Using appdemo](../../../extk.api/intro/libex2-02.md) · [Callbacks](../../../extk.api/intro/libex2-03.md) · [Event loops and threads](../../../extk.api/intro/libex2-04.md) · [Rendering and damage](../../../extk.api/intro/libex2-05.md)

[appdemo2](appdemo2.md) · [apptetris](apptetris.md) · [ExWindow::giveFocus()](../api/ExWindow.md#givefocus) · [ExModalBlock()](../api/Global.md#exmodalblock) · [ExWidget::damage()](../api/ExWidget.md#damage)
