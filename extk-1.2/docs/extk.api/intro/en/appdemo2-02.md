# [appdemo2-02] Working with the libex2 API

[한국어](../appdemo2-02.md)

[All articles](README.md) · Article 19 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=19) · [Blog (Korean)](https://www.execunix.net/2026/12/extk-12-api-reference.html)

## Overview

Start the app and briefly press `+` on the Widgets page. The counter changes from 40 to 41 and the gauge grows slightly longer.
Trace the calls from the button press to the redraw of the counter and gauge, and identify the parts of the screen that change.

The examples use [appdemo2](../../../../appdemo2/README.en.md) on Linux with X11 or fb0 and on Windows. The core widgets and message handling come from libex2. List views and modal dialogs come from libexux.
In each article, try the action on screen first. Then find the functions named in the tables and diagrams in the source code.
For build instructions and basic controls, see [Introduction and usage](appdemo2-01.md).
Follow the [first exercise](#first-exercise) to activate a button with a command and capture the result.

**Key points**

- The `+` button listener calls `addCounter()` to change the value and `damage()` to request a redraw. Then `flush()` presents the accumulated changes.
- A mouse click and a command that names the widget take different routes to the same activation listener.
- Activating a button by name skips the press and repeat stages. Use pointer input to test a long press.

## Contents

| Part | Topic | What to try | Key APIs and implementations |
| --- | --- | --- | --- |
| 01 | [Introduction and usage](appdemo2-01.md) | Set the counter to 0 and check the Reset button. Record and replay the keystrokes that select item 02 in the list view. | `appdemo2.ini`, `capture`, `--record`, `--replay` |
| 02 | [Working with the libex2 API](#from-input-to-display) | Activate the increment button and capture the screen when the counter reaches 41. | `onActivate()`, `addCounter()`, `damage()`, `flush()` |
| 03 | [Program startup and input messages](appdemo2-03.md) | Open the list view demo with F4 and check that the clock is still moving. | `ExApp`, `ExWatch`, `ioAdd()`, `ExMsg` |
| 04 | [Widget tree and layout](appdemo2-04.md) | Expand the menu and convert the position shown by `enum` to window coordinates. | `ExWidget::init()`, `layout()`, `Ex_CbLayout` |
| 05 | [Widget events and focus](appdemo2-05.md) | Compare short clicks and long presses, and find the touch area outside the button. | `tryAddListenerCopy()`, `setSelect()`, `setCapture()`, `giveFocus()` |
| 06 | [Drawing and partial updates](appdemo2-06.md) | Compare the regions the app draws and transfers when the clock and the robot stage change. | `damage()`, `ExRender`, `AppGl`, `flush()` |
| 07 | [Resources and timers](appdemo2-07.md) | Check the skins and language stored separately in both apps, stop the robot, and observe the clock and cursor. | `initRes()`, `saveEnv()`, `ExTimer`, `ExSurface` |
| 08 | [Message filters and modal popups](appdemo2-08.md) | Use the filter to intercept button presses and resolve conflicts when saving user edits. | `tryAddFilterCopy()`, `unbind()`, `addHandler()`, `ExDialog::exec()` |
| 09 | [Commands and input automation](appdemo2-09.md) | Find out why the counter reads 0 during recording and 40 during playback even though both runs select item 36. | `WatchApp`, `WatchGui`, `WndMain::handleWidgetCommand()`, `capturePng()` |
| 10 | [Special event handlers](appdemo2-10.md) | Find out why the selection stays the same when one wheel notch changes the first visible row from 01 to 04. | `on_x11()`, `ExDialog::onWheel()`, `ExListView::scrollBy()`, `on_ev2dev()` |
| 11 | [Testing behavior and analyzing performance](appdemo2-11.md) | Check where the click target changes, which role the user has after a restart, and how many pixels the app transfers in each scene. | `dp cbtrk`, `dp fps`, `onFlush()`, `XPutImage()` |

A **list view** displays items in rows and handles selection and scrolling.
The **list view demo** opened with F4 and the **user list view** opened with `user` both use [`WgtList`](../../../../appdemo2/src/view/wgtlist.h).

## From input to display

![Keyboard and mouse input on X11 and Windows, evdev touch events, and synthetic commands all lead to widget state changes and screen updates.](img/appdemo2-02-01-architecture.svg)

Each platform receives input differently. When a message reaches the window, first check **whether the filter consumes it**.
If the filter returns `Ex_Break`, processing stops there.
The path to the listener is different when you click the button directly and when you run it by name.

| Step | What to check in the source |
| --- | --- |
| Mouse click | The [default event handler](../../../../libex2/extk/exwproc.cpp) remembers the widget that received the press. If you [release the pointer](../../../../libex2/extk/exwproc.cpp) over the same button, the handler activates the button unless the press was canceled. |
| Activate by name | The [widget command handler](../../../../appdemo2/src/widgetcommand.cpp) stores the path `PageWidgets/btn_inc` and sends its identifier in `WM_APP_WIDGET_COMMAND`. When the app processes the message, it finds the button on the current screen and calls its activation listener directly, skipping the press and repeat stages. |
| Where the paths meet | [`onActivate()`](../../../../appdemo2/src/view/wgtpages.cpp), the [button listener](../../../../appdemo2/src/view/wgtpages.cpp), identifies the increment button and calls `addCounter(+1)`. |
| Update the value and screen | [`addCounter()`](../../../../appdemo2/src/view/wgtpages.cpp) keeps the value between 0 and 100 and calls `damage()` on the gauge and page. [`flush()`](../../../../libex2/extk/exwindow.cpp) presents the accumulated changes. |

## First exercise

Go to the `extk-1.2/appdemo2/` directory in the X11 session on Linux x86-64.
Follow the [build instructions](../../../../appdemo2/README.en.md#build) and run the following command to create the executable.

```sh
make CONF_X11=y -j"$(nproc)"
```

Run the command below from the same terminal. Create separate directories each time to preserve existing settings and capture files.
The app activates the increment button once, saves a PNG screenshot, and exits.

```sh
(
    run_dir=$(mktemp -d ./demo-run.XXXXXX) || exit 1
    printf 'Tutorial result %s/counter-41.png\n' "$run_dir"
    cd "$run_dir" || exit 1
    printf '%s\n' 'widget PageWidgets/btn_inc' 'capture counter-41.png' 'quit' |
        ../../out/dbg/appdemo2_x11_x64_a.bin
)
```

If you see `capture: saved counter-41.png` in the terminal, you can open the file in the path shown above.
The default settings are the Night skin and English. Look for **Counter: 41 / 100** and check the length of the gauge.

![After one press of the increment button, the 800×480 screen shows a counter value of 41 and a green gauge filled to 41 percent.](../img/appdemo2-02-02-counter.png)

To try the button yourself, run `../out/dbg/appdemo2_x11_x64_a.bin` in the original terminal.
Hold down `+` in the new window. The counter increases before you release the button.
[Part 05](appdemo2-05.md) shows how the repeat count and the final click affect the value.

## Platform notes

| Environment | What to check before the exercise | Learn more |
| --- | --- | --- |
| Linux X11 | Resizing the window changes the click coordinates and update regions. The examples assume an 800×480 window unless otherwise stated. | [Layout calculations](appdemo2-04.md) · [Update logs](appdemo2-06.md) |
| Windows | The distribution supports Visual Studio 2022 and 2026 and MSYS2 MINGW64. Send commands over a named pipe or redirect standard input. | [Windows builds and text layout](appdemo2-01.md#get-started-on-windows) · [Commands and input automation](appdemo2-09.md) |
| Linux fb0 | Check touch calibration and framebuffer rotation. A screenshot captures the canvas before rotation. | [Installation and startup](../../../../appdemo2/README.en.md#build) · [Touch input](appdemo2-10.md) |

In the [image directory](../img/), the filename prefix `appdemo2-02-01` identifies the first figure in Part 02. The screenshot of the initial state in Part 01 and the screenshot of the incremented counter here come from separate runs of the app.
The repository provides schematics such as [Full Flow](img/appdemo2-02-01-architecture.svg) as SVG, so the text and lines are clear even when zoomed in.
On the board, **View original** opens a 920-pixel-wide PNG matching the SVG dimensions. Screenshots use the captured PNGs directly.

## Wrapping up

If the counter stays at its original value, check whether the activation listener ran. If the value changed but the display did not, first check whether `damage()` requested a redraw, then whether `flush()` presented the result.
The table of contents lists each step and links to the relevant APIs.
The next article follows the program from startup to its first input messages.
Thank you for reading.

[appdemo2 Launch Guide](../../../../appdemo2/README.en.md#run) · [Previous · Introduction and usage](appdemo2-01.md) · [Contents](#contents) · [Next · Program startup and input messages](appdemo2-03.md)
