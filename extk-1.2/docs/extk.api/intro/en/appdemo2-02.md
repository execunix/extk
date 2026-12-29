# [appdemo2-02] Working with the libex2 API

[한국어](../appdemo2-02.md)

[All articles](README.md) · Article 19 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=19) · [Blog (Korean)](https://www.execunix.net/2026/12/extk-12-api-reference.html)

## Overview

Start the app and briefly press `+` on the Widgets page. The counter changes from 40 to 41 and the gauge grows slightly longer.
Follow the calls from the button press to the redraw of the counter and gauge. Which parts of the screen change?

The examples use [appdemo2](../../../../appdemo2/README.en.md) on Linux with X11 or fb0 and on Windows. The core widgets and message handling come from libex2. List views and modal dialogs come from libextk.
In each article, try the action on screen first. Then find the functions named in the tables and diagrams in the source code.
For build instructions and basic controls, see [Introduction and usage](appdemo2-01.md).
Follow the [first exercise](#first-exercise) to activate a button with a command and capture the result.

**Key points**

- The `+` button listener calls `addCounter()` to change the value and `damage()` to request a redraw. Then `flush()` presents the accumulated changes.
- A mouse click and a command that names the widget take different routes to the same activation listener.
- Activating a button by name skips the press and repeat stages. Use pointer input to test a long press.

## Contents

| The Book | Topic | Actions to check for yourself | Key APIs and implementations |
| --- | --- | --- | --- |
| 01 | [Introduction and usage](appdemo2-01.md) | Make the counter 0 and check the Reset button. Record key input selected 02 times in the list view to play. | `appdemo2.ini`, `capture`, `--record`, `--replay` |
| 02 | [Working with the libex2 API](#from-input-to-display) | Run the Increase button and save the screen with the counter turned 41. | `onActivate()`, `addCounter()`, `damage()`, `flush()` |
| 03 | [Program startup and input messages](appdemo2-03.md) | Open the list view demo with F4 and check that the clock is still moving. | `ExApp`, `ExWatch`, `ioAdd()`, `ExMsg` |
| 04 | [Widget tree and layout](appdemo2-04.md) | Expand the menu and replace the position shown in `enum` with the window coordinates. | `ExWidget::init()`, `layout()`, `Ex_CbLayout` |
| 05 | [Widget events and focus](appdemo2-05.md) | Compare short clicks and long presses, and find the touch area outside the button. | `tryAddListenerCopy()`, `setSelect()`, `setCapture()`, `giveFocus()` |
| 06 | [Drawing and partial updates](appdemo2-06.md) | Compare the regions updated for the clock and the robot stage. | `damage()`, `ExRender`, `AppCr`, `flush()` |
| 07 | [Resources and timers](appdemo2-07.md) | Check the skins and language stored separately in both apps, stop the robot, and observe the clock and cursor. | `initRes()`, `saveEnv()`, `ExTimer`, `ExSurface` |
| 08 | [Message filters and modal popups](appdemo2-08.md) | Use the filter to intercept button presses and resolve conflicts when saving user edits. | `tryAddFilterCopy()`, `unbind()`, `addHandler()`, `ExDialog::exec()` |
| 09 | [Commands and input automation](appdemo2-09.md) | Select 36 times for both recording and playback to see why the counter changes to 0 and 40. | `WatchApp`, `WatchGui`, `WndMain::handleWidgetCommand()`, `capturePng()` |
| 10 | [Special event handlers](appdemo2-10.md) | If the first row of the list view changes from 01 to 04 with a scale of one wheel, see why the selection is retained. | `on_x11()`, `ExDialog::onWheel()`, `ExListView::scrollBy()`, `on_ev2dev()` |
| 11 | [Testing behavior and analyzing performance](appdemo2-11.md) | Checks the boundaries on which click targets change, the user role after rerun, and the scene-specific transmission area. | `dp cbtrk`, `dp fps`, `onFlush()`, `XPutImage()` |

**The list view** is a widget that marks items as rows and handles selection and scrolling.
Both **List view Demo** and `user` open with F4 and **User list view** open with [`WgtList`](../../../../appdemo2/src/view/wgtlist.h).

## From input to display

![Keyboard and mouse input on X11 and Windows, evdev touch events, and synthetic commands all lead to widget state changes and screen updates.](img/appdemo2-02-01-architecture.svg)

The method of receiving input varies from platform to platform. When the message arrives at the window, first check the **Did the filter consume the message?**.
When the filter returns `Ex_Break`, the message process ends in its place.
The path to the listener is different when you click the button directly and when you run it by name.

| Step | Actions to be checked from source |
| --- | --- |
| Mouse click | The [default event handler](../../../../libex2/extk/exwproc.cpp) remembers the widget that received the press. If you [release the pointer](../../../../libex2/extk/exwproc.cpp) over the same button, the handler activates the button unless the press was canceled. |
| Activate by name | The [widget command handler](../../../../appdemo2/src/widgetcommand.cpp) stores the path `PageWidgets/btn_inc` and sends its identifier in `WM_APP_WIDGET_COMMAND`. When the app processes the message, it finds the button on the current screen and calls its activation listener directly, skipping the press and repeat stages. |
| Where the two paths meet | [`onActivate()`](../../../../appdemo2/src/view/wgtpages.cpp), [The listener on the button](../../../../appdemo2/src/view/wgtpages.cpp), identifies the Increase button and calls `addCounter(+1)`. |
| Update value and screen | [`addCounter()`](../../../../appdemo2/src/view/wgtpages.cpp) changes the value in the range from 0 to 100 and requests `damage()` on the gauge and page. The changes collected in [`flush()`](../../../../libex2/extk/exwindow.cpp) are reflected on the screen. |

## First exercise

Go to the `extk-1.2/appdemo2/` directory in the X11 session on Linux x86-64.
Follow [Build to go.](../../../../appdemo2/README.en.md#build) to create an executable file with the following command:

```sh
make CONF_X11=y -j"$(nproc)"
```

Run the command below from the same terminal. Create separate directories each time to preserve existing settings and capture files.
The app runs the Increase button once, saves the screen as PNG, and exits.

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
The default settings are Night Skin and English. Check the length of the **Counter: 41 / 100** and gauge.

![After one press of the increment button, the 800×480 screen shows a counter value of 41 and a green gauge filled to 41 percent.](../img/appdemo2-02-02-counter.png)

Run `../out/dbg/appdemo2_x11_x64_a.bin` from the original terminal to directly press it.
In a new window, press and hold `+` to increase the number even before you release the button.
[Part 05](appdemo2-05.md) calculates the number of iterations and the effect of the last click on the value.

## Platform notes

| Environment | Check before training | Learn more |
| --- | --- | --- |
| Linux X11 | If the window size is different, the click coordinates of the example and the update range are also different. The coordinate example is based on 800×480 if there is no separate notation. | [Batch Calculation](appdemo2-04.md) · [Update Logs](appdemo2-06.md) |
| Windows | The distribution supports Visual Studio 2022·2026 and MSYS2 MINGW64. The command passes to a named pipe or to a redirected standard input. | [Set up Windows build and text placement](appdemo2-01.md#get-started-on-windows) · [Commands and input automation](appdemo2-09.md) |
| Linux fb0 | Check your touch device's coordinate correction and framebuffer rotation. The canvas is stored in the capture before rotation. | [Install and Run](../../../../appdemo2/README.en.md#build) · [Touch Input](appdemo2-10.md) |

In the [image directory](../img/), the filename prefix `appdemo2-02-01` identifies the first figure in Part 02. The screenshot of the initial state in Part 01 and the screenshot of the incremented counter here come from separate runs of the app.
The repository provides schematics such as [Full Flow](img/appdemo2-02-01-architecture.svg) as SVG, so the text and lines are clear even when zoomed in.
On the board, **View original** opens a 920-pixel-wide PNG matching the SVG dimensions. Screenshots use the captured PNGs directly.

## Wrapping up

If the counter stays at its original value, check whether the activation listener ran. If the value changed but the display did not, first check whether `damage()` requested a redraw, then whether `flush()` presented the result.
The table of contents lists each step and links to the relevant APIs.
The next article follows the program from startup to its first input messages.
Thank you for reading.

[appdemo2 Launch Guide](../../../../appdemo2/README.en.md#run) · [Previous · Introduction and usage](appdemo2-01.md) · [Contents](#contents) · [Next · Program startup and input messages](appdemo2-03.md)
