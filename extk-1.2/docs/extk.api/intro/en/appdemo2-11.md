# [appdemo2-11] Testing behavior and analyzing performance

[한국어](../appdemo2-11.md)

[All articles](README.md) · Article 28 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=28) · [Blog (Korean)](https://www.execunix.net/2026/12/extk-appdemo2-11.html)

## Overview

With the window 861 pixels wide, click `(350, 210)`. The counter rises from 40 to 41.
Increase the width to 862 pixels and click the same coordinates. The counter stays at 40.
In the robot animation, press **Faster** three times to double the rotation speed. The phase calculation still uses a 50 ms base interval.

Sections 1–3 compare screenshots, callback logs, and configuration files to verify how the app handles input and saves changes.
Sections 4–6 measure the area and number of X11 transfers separately and examine the cost of overlapping the stage with a translucent panel.
Section 7 compares the cost of sending the same image in one transfer and in separate regions.

**Key points**

- The result of `click 350 210` changes from 41 to 40 at a window width of 862 pixels and to 39 at 910 pixels. The layout uses integer division to calculate button widths.
- The robot stage covers `(W − 214) × (H − 256)` pixels, so its transfer area grows with the window. A translucent panel over the stage also requires the app to blend the overlapping pixels again.
- In an 800×480 window, sending the clock and status display as two rectangles costs one extra call to `XPutImage()` but saves 117,200 pixels per update. Compare the cost per request and per pixel on the target board.

## Contents

1. [Input paths and verification criteria](#1-input-paths-and-verification-criteria)
2. [How window width changes the click target](#2-how-window-width-changes-the-click-target)
3. [Verify the language setting and saved user data](#3-verify-the-language-setting-and-saved-user-data)
4. [X11 transfer area by window size](#4-x11-transfer-area-by-window-size)
5. [Transfer counts and CPU usage by playback speed](#5-transfer-counts-and-cpu-usage-by-playback-speed)
6. [Effects of update area and panel opacity](#6-effects-of-update-area-and-panel-opacity)
7. [Compare a single transfer with separate region transfers](#7-compare-a-single-transfer-with-separate-region-transfers)
   - [What to measure on the target board](#what-to-measure-on-the-target-board)

## 1. Input paths and verification criteria

When you turn on the temporary input filter in the 800×480 window, the counter stays at 40 when you press the Increase button.
If you run `widget PageWidgets/btn_inc` with the filter on, it will go up to 41.

[`click`](../../../../appdemo2/src/appdemo2.cpp) and [`widget`](../../../../appdemo2/src/widgetcommand.cpp) both go through the message queue.
The [window filter](../../../../appdemo2/src/view/wndmain.cpp) handles pointer press and release messages separately from widget activation requests.
The entire flow from input to output is checked in [widget activation path](appdemo2-02.md#from-input-to-display).

![After the window filter, click checks the pointer coordinates. The widget command checks the widget path and modal scope.](img/appdemo2-11-01-input-paths.svg)

[Figure 11-01 · View original](img/appdemo2-11-01-input-paths.svg) · The dotted line shows the path where the increment button does not activate.

In the Linux X11 debug build, run `dp cbtrk 0` on the Widgets page. Follow the steps below without restarting the app.

| Executed command | Results from screen and log | Counter |
| --- | --- | ---: |
| `widget PageWidgets/input_filter` Next `click 350 210` | [Temporary Filter](../../../../appdemo2/src/view/wgtpages.cpp) shows `Captured 350, 210` in English and `감지 좌표 350, 210` in Korean. `btn_inc` has no activation history. | 40 |
| `widget PageWidgets/btn_inc` | [Activation listener](../../../../appdemo2/src/widgetcommand.cpp) to `WM_APP_WIDGET_COMMAND`. | 41 |
| `settings` Next `widget PageWidgets/btn_inc` | [Modal Range Inspection](../../../../appdemo2/src/widgetcommand.cpp) to `widget: unavailable target PageWidgets/btn_inc`. | 41 |

[Opening the settings popup](../../../../appdemo2/src/view/wndmain.cpp) removes the temporary input filter. Close the popup with `key esc` and turn off tracing with `dp cbtrk 9`.
Use coordinates to verify the name, placement, and input filters when testing the button's change in value.

[Command handling](appdemo2-09.md#how-the-app-looks-up-a-widget-by-name) · [Back to contents](#contents)

## 2. How window width changes the click target

**If the window width is 862~909 pixels when running `click 350 210` once, the counter remains 40.**
Each time you change the width, you open a new window, the height is 480 pixels, and the counter is set to 40. The window size is standard inside except for the border.
Turn off temporary filters and close popup.
I checked the placement with `enum` and contrasted `dp cbtrk 0`'s `Ex_CbActivate` record with the screenshot.

| Window Width (pixel) | The last x of the `−` button | First x of the `+` button | Position of x=350 | After Click | After running the `btn_inc` |
| ---: | ---: | ---: | --- | ---: | ---: |
| 640 | 282 | 295 | `+` | 41 | 42 |
| 800 | 322 | 335 | `+` | 41 | 42 |
| **861** | 337 | 350 | `+`'s First Pixel | 41 | 42 |
| **862** | 338 | 351 | Between buttons | 40 | 41 |
| **909** | 349 | 362 | Between buttons | 40 | 41 |
| **910** | 350 | 363 | `−`'s Last Pixel | 39 | 40 |
| 960 | 362 | 375 | `−` | 39 | 40 |
| 1280 | 442 | 455 | `−` | 39 | 40 |

### Why does a single pixel make a difference?

If the window width is `W`, then [Text Width](../../../../appdemo2/src/view/wndmain.cpp) is `W − 174`.
Subtract 40 pixels for the two margins and 36 pixels for the three gaps between buttons. The integer quotient after division by 4 gives the [width of one button](../../../../appdemo2/src/view/wgtpages.cpp), `b`.

- `b = ⌊(W − 250) ÷ 4⌋`, the y range of both buttons is 195-230.
- The `−` button starts at x=186. The last pixel of [It doesn't include the right boundary.](../../../../libex2/extk/exgeomet.h) is `185 + b`.
- The `+` button starts at `198 + b` with a spacing of 12 pixels. If the window width changes from 861 to 862, `b` will stretch from 152 to 153, and the first pixel will move from 350 to 351.

When you apply the same calculation, x=350 is placed between the two buttons in the **862~909 pixels** section.
At this time, there is no button activation according to `WM_LBUTTONUP`, but the increment button executed with the name like in the last column of the table will work fine.
In the 960×600 window, the reduction button with the same coordinates was pressed to display 39.

### Test the boundary widths

After completing [The debug build](../../../../appdemo2/README.en.md#build) in X11 session on Linux x86-64, run it on `extk-1.2/appdemo2/`.
Saves the log of each window and the screen immediately after clicking to a separate directory.

```sh
for width in 861 862 909 910; do
    (
        run_dir=$(mktemp -d "./click-$width.XXXXXX") || exit 1
        printf '%s\n' "$run_dir"
        cd "$run_dir" || exit 1
        printf 'wnd.w=%s\nwnd.h=480\n' "$width" > appdemo2.ini
        printf '%s\n' 'dp cbtrk 0' 'enum' 'click 350 210' 'capture click.png' \
            'widget PageWidgets/btn_inc' 'capture widget.png' 'quit' |
            ../../out/dbg/appdemo2_x11_x64_a.bin > run.log 2>&1 || exit 1
        grep -E 'WM_CREATE |widget=btn_(inc|dec) type=Ex_CbActivate' run.log
    ) || break
done
```

check the size shown on `WM_CREATE` and the counter on `click.png` first.
When the window width is 862 pixels and 909 pixels, only `WM_APP_WIDGET_COMMAND` of `btn_inc` remains in the activation record. `widget.png` shows 41.

### Touch areas and list view movement

| Inputs executed in 800×480 windows | Judging basis | Confirmed Results |
| --- | --- | --- |
| `click 400 270` Next `click 463 270` | The [Extended horizontal input range](../../../../appdemo2/src/view/wgtpages.cpp) of the small button is 391-462. | Only the first input enabled callback in `hit_target`. |
| `list` Next `drag 362 280 362 181` | Divide 99 pixels by [Line height calculated by ExListView](../../../../libex2/exux/exlistview.cpp) 33 pixels. | The offset changed from 0 to 3, and the first row moved from 01 to 04. |

The [Information Image Drag](../../../../appdemo2/src/view/wgtpages.cpp) also reflects the position first caught in the image.
For example, if the pointer is `(250, 160)`, the page origin is `(166, 52)`, and the point caught is `(20, 10)` inside the image, the image position before the boundary limit is `(64, 98)`.

[Back to contents](#contents)

## 3. Verify the language setting and saved user data

### Change only the default user’s role

This test used a separate, empty working directory from the test that adds a user named “한글”.
On WSL's x86-64 Linux, we ran `appdemo2` (800×480) with Xvfb (1280×800) and reproduced the following operation with the app command:
In **Edit users**, we edited the default user `Demo User`, changing the role from operator (`Operator`) to observer (`Observer`).
Save in the editor and in the user list view, then exit the app and run it again in the same directory.

| Checklist | First screen launched | Relaunched screen | [Value recorded in configuration file](../../../../appdemo2/src/env.cpp) |
| --- | --- | --- | --- |
| Number of users | 1 person | 1 person | `users.count=1` |
| First row name | `Demo User` | `Demo User` | `users.0.name=Demo User` |
| Role | `Operator` | `Observer` | `users.0.role=observer` |

**Observer 1 / 100** is displayed at the top right of the user list view.
We found that the number of users and the name of the first row were the same and only the role was changed.
In the working directory running the app on Linux, check the three values with the following command:

```sh
grep -E '^(users[.]count|users[.]0[.](name|role))=' appdemo2.ini
```

### Test adding a user with a Korean name and canceling an edit

After switching to Korean, we added a user named “한글”.
We saved the entry in the editor both times. Only **the last button pressed in the user list view** differed.
We started the first run in an empty working directory. After each step we closed the app and restarted it in the same directory.

| When confirmed after the end | `ui.language` | `users.count` | `users.1.name` |
| --- | --- | ---: | --- |
| After saving Korean settings | `ko` | 1 | No items |
| Save Editor → Cancel User List View | `ko` | 1 | No items |
| Add again → Save editor → Save user list view | `ko` | 2 | `한글` |
| Re-run → Confirm second row with `user` → Cancel after | `ko` | 2 | `한글` |

If cancelled, only [Data being edited in user list view](../../../../appdemo2/src/view/wgtuserlistpopup.cpp) will be removed.
[When Saving](../../../../appdemo2/src/view/wndmain.cpp) writes to the file up to the second user.
On the last run, the Korean screen displays `Demo User` and `한글` in succession, and both users are left when they cancel again.

Go to the working directory where you run the app on Linux and check all three items with the following command:
The user number starts at 0, so the name of the second row is `users.1.name`.

```sh
grep -E '^(ui[.]language|users[.]count|users[.]1[.]name)=' appdemo2.ini
```

[Merge settings](appdemo2-07.md#when-two-instances-edit-the-same-ini-file) · [Edit and save users](appdemo2-08.md#6-what-the-two-save-buttons-do) · [Back to contents](#contents)

## 4. X11 transfer area by window size

When only the [clock and status display](../../../../appdemo2/src/view/wndmain.cpp) change, the app transfers just [the 17,200 pixels calculated in Part 06](appdemo2-06.md#4-calculate-the-area-sent-for-one-clock-update).
If you increase the window from 640×360 to 1280×720, the proportion of this area will be reduced from 7.47% to 1.87%.
[Robot Stage](../../../../appdemo2/src/view/wgtpages.cpp), on the other hand, grows to `(W − 214) × (H − 256)`, depending on the width `W` inside the window and the height `H`.

The ratio of a table is the number of pixels that a frame transmits divided by the number of pixel throughout the window.
The stage column is the value of the entire stage. When displaying a frame on [ExSurface](appdemo2-07.md) in a row, only the previous and new positions of the robot are updated.

| Window size | Clock and status display | Stage update |
| --- | ---: | ---: |
| 640×360 | 17,200 (7.47%) | 44,304 (19.23%) |
| 800×480 | 17,200 (4.48%) | 131,264 (34.18%) |
| 960×480 | 17,200 (3.73%) | 167,104 (36.26%) |
| 960×600 | 17,200 (2.99%) | 256,624 (44.55%) |
| 1142×622 | 17,200 (2.42%) | 339,648 (47.82%) |
| 1280×720 | 17,200 (1.87%) | 494,624 (53.67%) |

The orange line shows the share of pixels sent when the clock and status display used **one bounding rectangle** in the original implementation. The green line shows the two separate rectangles sent by the [current X11 output code](../../../../appdemo2/src/lcdout.cpp).
In an 800×480 window, the two methods send 35.00% and 4.48% of the pixels, respectively.

![Across six window sizes, the chart compares the full robot stage with clock and status updates sent as one rectangle or two.](img/appdemo2-11-02-x11-transfer-area.svg)

[Figure 11-02 · View original](img/appdemo2-11-02-x11-transfer-area.svg)

### Measurement conditions and log interpretation

Launch the app with the X11 debug build, type `dp fps 0`, and move the pointer out of the window. Compare the update of the widget page with the update of `page 1`'s stage like [The 06th Exercise](appdemo2-06.md).
In the [Clip Log](../../../../appdemo2/src/lcdout.cpp) of the 960×600 window, the hyphen front is the top left coordinates and the back is the width and height.

```text
onFlush: clip 760,0-200x44
onFlush: clip 680,570-280x30
onFlush: clip 186,140-746x344
onFlush: clip 658,176-263x266
```

The first two lines are the clock and status indicator. Send each of the two fallen areas. The third row is the entire stage, and the last row is the example of the robot moving. The position and width of the clip depend on the distance and direction of travel.
A frame can contain several rectangles, so counting `clip` lines can overestimate the frame count.

[`clip` Log](appdemo2-06.md#5-compare-the-x11-and-fb0-output-paths) on Windows is the area where you requested to update to `InvalidateRect()`. Multiple requests can be combined into one `WM_PAINT`, so the calculation of the number of X11 transfers below cannot be applied to Windows.

![A 32×32 cursor moves 16 pixels to the right. The old and new positions overlap by 16×32 pixels.](img/appdemo2-11-03-cursor-damage.svg)

[Figure 11-03 · View original](img/appdemo2-11-03-cursor-damage.svg) · When the [cursor](../../../../appdemo2/src/view/cursorfeedback.cpp) moves, count the overlapping region B only once. The updated area is 48×32 = 1,536 pixels.

[Back to contents](#contents)

## 5. Transfer counts and CPU usage by playback speed

In a 960×600 window, open `page 1` and compare the default playback, fast three times, and stop status respectively.
The default rotation is 6 degrees per tick. Press **Faster** three times to increase the rotation to 12 degrees per tick.

The [Faster button](../../../../appdemo2/src/view/wgtpages.cpp) changes the angle the robot advances in one tick.
[The length of a tick](../../../../appdemo2/src/view/wndmain.cpp) is maintained at 50 ms, reducing the number of ticks needed per cycle from 60 to 30.

### Measurement method and commands to reproduce the test

`extk-1.2/appdemo2/` to X11 debug build. Collect logs for 5 seconds, excluding the first 0.8 seconds for each condition.
To use Xvfb as a measurement environment in this section, paste `xvfb-run -a` before the executable on the right side of the pipe.
```sh
for mode in normal fast paused; do
    (
        run_dir=$(mktemp -d "./rate-$mode.XXXXXX") || exit 1
        printf '%s\n' "$run_dir"
        cd "$run_dir" || exit 1
        printf 'wnd.w=960\nwnd.h=600\n' > appdemo2.ini
        {
            printf '%s\n' 'page 1'
            case "$mode" in
                fast)
                    for i in 1 2 3; do
                        printf '%s\n' 'widget PageAnim/btn_faster'
                    done ;;
                paused) printf '%s\n' 'widget PageAnim/btn_run' ;;
            esac
            sleep 0.8
            printf '%s\n' 'dp fps 0'
            sleep 5
            printf '%s\n' 'dp fps 9' 'quit'
        } | ../../out/dbg/appdemo2_x11_x64_a.bin > run.log 2>&1 || exit 1
        awk -F'[-x]' '
            /onFlush: clip [0-9]+,176-[0-9]+x266$/ { robot++; pixels += $(NF-1) * $NF }
            /onFlush: clip 186,140-746x344$/ { stage++; pixels += 746 * 344 }
            END { print "robot", robot+0, "stage", stage+0, "pixels", pixels+0 }
        ' run.log
    ) || break
done
```

In Linux x86-64 on WSL2, each condition was measured once in a 960×600 window using the GCC 13.3.0 debug static build and Xvfb.
The clip around the robot was separated by the top coordinates 176 and the height 266, and the entire stage was separated by `186,140-746x344`.

| 5 seconds of operation | Clip around the robot | Stage Full Clips | Two types of transmission area total |
| --- | ---: | ---: | ---: |
| Play Default | 100 times | 0 views | 7,175,882 pixels |
| Quickly three times. | 100 times | 0 views | 7,632,072 pixels |
| Stop | 0 views | 0 views | 0 pixels |

Both playback tests updated the area around the robot 100 times in five seconds. After three presses of **Faster**, the robot moved farther in the same number of ticks, increasing the total updated area. If a frame arrives late, drawing directly on the stage and then switching back to a worker frame can each trigger a full stage update.
The table shows only two types of clips. The clock and status indicator were updated five times in each of the three conditions.
Depending on the delay in timer execution, window exposure and pointer movement, the result will vary, and if you change the window size, the aggregate condition must also be met.
Measure the CPU utilization by dividing the app and the X server process under the same conditions. If you turn off the logs and measure them again, you can also see the impact of the output cost.

[Back to contents](#contents)

## 6. Effects of update area and panel opacity

Run `page 1` to show the robot, then `settings` to open the settings popup. An overlay covers the entire window, and the robot keeps moving behind it.
Since the base panel is 95% opaque, the stage and overlap are re-combined. When you close popup, restore the hidden part below.
During [occlusion culling](appdemo2-06.md), the renderer can skip drawing behind a widget only within the opaque region that the widget declares. Even when the transfer area stays the same, CPU usage can vary with the number of compositing operations.

[Back to contents](#contents)

## 7. Compare a single transfer with separate region transfers

Sending the clock and status display together also transfers the pixels between them.
The [current X11 output code](../../../../appdemo2/src/lcdout.cpp) calls `XPutImage()` once per rectangle, so it sends the two regions separately.

| Window size | One bounding rectangle (1 call) | Two rectangles (2 calls) | Pixels saved by the extra call |
| --- | ---: | ---: | ---: |
| 800×480 | 280×480 = 134,400 pixels | 17,200 pixels | 117,200 pixels |
| 960×600 | 280×600 = 168,000 pixels | 17,200 pixels | 150,800 pixels |

At 800×480, the transmission area is reduced by 87.2%. The running time depends on the cost of additional calls.
Both X11 and fb0 combine the rectangles into a Cairo clip and copy them with a single `cairo_paint()` call. The table counts calls to the X11 transfer function in the next step.

![In a 960×600 window, transferring the clock and status display together sends 168,000 pixels. Two separate rectangles send 17,200 pixels.](img/appdemo2-11-04-transfer-methods.svg)

[Figure 11-04 · View original](img/appdemo2-11-04-transfer-methods.svg) · In a 960×600 window, compare the area of the empty space between the two rectangles.

### What to measure on the target board

Let `F` be the fixed cost of one transfer request (µs) and `P` the cost of copying and transferring one pixel (µs/pixel). The following formulas estimate the time for each method.
`B` counts the pixels in the bounding rectangle. `S` counts the updated pixels with overlaps removed. `N` is the final number of rectangles.

| Method | Estimated Time |
| --- | --- |
| ① One transfer | `F + B × P` |
| ② One transfer per rectangle | `N × F + S × P` |

**Method ① is faster if the time to copy the extra pixels, `(B − S) × P`, is less than the time to prepare the extra requests, `(N − 1) × F`.**
In the 960×600 example, both approaches cost the same when `F = 150,800 × P`. Below that cost per request, sending the two rectangles separately with method ② is faster.
The model assumes sequential requests and a constant cost per pixel. On the target board, memory access patterns, row stride, and rotation can affect the cost.

In `appdemo2`'s fb0 path, compare the time it takes to copy and write the memory.

On the target board, check the standby screen that only moves the clock and the robot that moves it.
To see where the cost increases, record **the number of output calls, the total pixels copied, and the time spent on output** with the same update sequence and screen rotation settings.

## Wrapping up

Sending the clock and status regions separately skips the pixels between them at the cost of one extra output request. To decide which method works better on the target board, measure the area transferred, the number of requests, and the time spent on output for both methods.
This concludes the appdemo2 series.
To test another app, replay the same input and compare the callback log with a screenshot. The two records help identify whether a discrepancy arose while handling input or drawing the result.
See the [API reference](ref-api.md) for function arguments and return values and [Application examples](ref-app.md) for instructions on running each program.
Thank you for following the series through its final article.

[Back to contents](#contents)

[Previous · Special event handlers](appdemo2-10.md) · [Contents](appdemo2-02.md#contents) · [appdemo2 Launch Guide](../../../../appdemo2/README.en.md) · [Next · API reference](ref-api.md)
