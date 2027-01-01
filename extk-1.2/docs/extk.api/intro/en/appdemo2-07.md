# [appdemo2-07] Resources and timers

[한국어](../appdemo2-07.md)

[All articles](README.md) · Article 24 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=24) · [Blog (Korean)](https://www.execunix.net/2026/12/extk-appdemo2-07.html)

## Overview

In Settings, select **Korean** and save. The menu labels on the left and the button text change together.
Press **F2** to start the wind-up robot. Move the mouse, then stop for a moment.
The circle that followed the pointer gradually fades away.
We’ll look at when the app switches drawing resources and how the GUI thread displays the values calculated by the timer on the main thread.

**Key points**

- `Env` holds user settings and device values. `Res` holds the colors, strings, fonts, and images used for drawing.
- Changes in Settings take effect when you save. After locking the file, `saveEnv()` reads the latest settings and merges only the fields you changed.
- The clock, robot, and cursor share one timer on the main thread. A single pending notification lets the GUI thread retrieve the latest values for all three.

## 1. Runtime settings and drawing resources

[`Env`](../../../../appdemo2/src/env.h) contains user-selected settings and read values from the device.
[`Res`](../../../../appdemo2/src/res.h) contains the color, string, font, and image used by the widget's drawing function.
For example, if you read `env.ui.language`, you will know the language you chose.
`res.s.menu_animation` contains the menu label in the selected language.

![Startup loads settings from the INI file, then fonts and images. Widgets share the resources until shutdown, when the app releases widgets, canvases, fonts, and images.](img/appdemo2-07-01-resources.svg)

Before starting the GUI thread, [`WatchApp::runApp()`](../../../../appdemo2/src/appdemo2.cpp) calls [`initEnv()`](../../../../appdemo2/src/env.cpp) to read settings and [`initRes()`](../../../../appdemo2/src/res.cpp) to prepare drawing resources on the main thread.
On the GUI thread, [`WatchGui::runGui()`](../../../../appdemo2/src/appdemo2.cpp) initializes the devices and output. Then [`beginEnvSession()`](../../../../appdemo2/src/env.cpp)
records a new baseline for the settings the app can save.
The app can now distinguish the original device dimensions from a size the user chose later.

| Location | Examples | When the app reads or updates the data |
| --- | --- | --- |
| `env.ui` | `theme`, `language` | The [default configuration](../../../../appdemo2/src/env.h) uses the night skin and English. The app [reads the INI file](../../../../appdemo2/src/env.cpp) at startup and updates the values when you save the settings. |
| `env.users` | User profiles with names and roles | Save in the [user list view](../../../../appdemo2/src/view/wndmain.cpp) to write the profiles to the file. |
| `env.flush_count`, `env.gui_tick` | Update count and elapsed time at the last update | The app updates these values during display output. The [status bar](../../../../appdemo2/src/view/wndmain.cpp) reads them. The app does not save them to the INI file. |
| `res.c`, `res.s` | Highlight colors, menu labels, and status text formats | The app [replaces the color and string tables](../../../../appdemo2/src/res.cpp) when it applies the settings. |
| `res.f`, `res.i` | Regular and bold Nanum Gothic fonts and the logo on the About page | The app [loads these resources at startup](../../../../appdemo2/src/res.cpp) and reuses them across widgets. |

### Where the app looks for fonts and images

Starting from the [working directory](../../../../appdemo2/src/env.cpp),
[`find_res_path()`](../../../../appdemo2/src/res.cpp) checks the following paths in order.

| Step | Path Candidate |
| --- | --- |
| 1. Packages and Parent Directory | `res` → `../res` → `../../res` |
| 2. Resources from existing examples | `appdemo/res` → `../appdemo/res` → `../../appdemo/res` → `../../../appdemo/res` |

- On **Linux**, if the search fails, the app calls `ExModule::getPath()` to find the executable’s directory from `/proc/self/exe` and checks `res` and `../../appdemo/res` relative to that directory.
- **Windows** also checks `../../../../appdemo/res` and `../../../../../appdemo/res` after the last candidate in the table above. If the search relative to the working directory fails, the app calls `ExModule::getPath()` and repeats the search from the executable’s directory in the same order.

Stores the first discovered directory in `res.path`. Even if the individual files are missing,
Not going to the next candidate. `initRes()`'s return value tells us if we have found the directory,
Fonts and images must check the load status of each object.
[`initRes()`](../../../../appdemo2/src/res.cpp) calls `applyUiSettings(env.ui)` to prepare the color palette and strings even if it cannot find the directory. It returns `false` in that case, but `WatchApp::runApp()` continues.

- **Fonts**. The app loads `font/NanumGothic.ttf` and `font/NanumGothicBold.ttf`.
  The Cairo build calls `AppGl::Face::initFtLib()` to initialize FreeType and uses Cairo’s default font if `crf` is empty.
  The EXGL build manages fonts with `ExRes`. [`drawText()`](../../../../appdemo2/src/view/drawing.cpp) chooses the regular or bold face.
  If Hangul characters appear as boxes, check the resource path on the About page and verify that both files exist.
- **Image**. The app calls `ExImage::load()` to load `img/S01051.PNG`.
  The [About page](../../../../appdemo2/src/view/wgtpages.cpp) scales the image to fit the widget’s layout rectangle
  when the widget is visible and `res.i.logo.bits` is available.

The app keeps its configuration file `./appdemo2.ini` in the **working directory**.

### Settings that determine Hangul glyph widths and positions

[`drawText()`](../../../../appdemo2/src/view/drawing.cpp) selects a font and passes one line to the internal [`exDrawText<AppTextLayout>()`](../../../../libex2/exux/extextdraw_p.h) function.
The function lays out the text with [`AppTextLayout::shape()`](../../../../appdemo2/src/view/drawing.h). It reuses a [button’s](../../../../appdemo2/src/view/wgtbutton.cpp) saved layout if the caption, font settings, and registered fonts are unchanged.
Each time the app draws the line, `align()` computes the baseline origin and `draw()` renders the text.
The [user name field](../../../../appdemo2/src/view/wgtuseredit.cpp) also uses `AppTextLayout` to lay out text and calls `xAt()` to find the horizontal cursor position.

- **Grapheme boundaries** come from ICU. For example, `한` occupies nine bytes in the original string. The app normalizes it to `한` in NFC for display. Moving the caret by one grapheme skips all nine original bytes.
- **Glyph placement** uses [HanShape](../../../../libex2/exux/exhanshape.cpp) in `libexux`. It lays out modern Hangul, Latin letters, and digits from left to right for supported FreeType fonts. The Cairo build uses Cairo for other fonts. In the EXGL build, `AppTextLayout` is an alias for [ExTextLayout](../../../../libex2/exux/extextlayout.h) in `libexux`.

When comparing screens, check the [build settings](appdemo2-01.md#get-started-on-windows) and the font that the app loaded. The font can affect character spacing and the position of combining marks.

## 2. Save settings and update the screen

### When changes in the popup take effect

[`WndMain::showSettings()`](../../../../appdemo2/src/view/wndmain.cpp) copies `env.ui` to local variable `edited`
Passed [`WgtSettings::askModal()`](../../../../appdemo2/src/view/wgtsettings.cpp).
Selecting a skin or language changes the selection in popup. When you press **Save**, the two selected values are reflected in `edited`.
When you close with **Cancel** or Esc, the `env.ui` and the screen remain the same.

`showSettings()` stores the previous settings in `previous`, puts `edited` in `env.ui`, and calls `saveEnv()`.
If the save fails, it will recover to its previous settings and display a failure in the status bar.
The following code runs after a successful save. If the skin changes, the app recalculates the layout and opaque regions for the new palette.

```cpp
applyUiSettings(env.ui);
(void)setTitle(res.s.title);
if (env.ui.theme != previous.theme) {
    ExRect bounds(area);
    (void)layout(bounds);
}
pageWidgets.refreshStrings();
pageAnim.refreshStrings();
pageAbout.refreshStrings();
setStatus(res.s.settings_saved);
(void)damage();
```

When `applyUiSettings()` rebuilds [Color palette](../../../../appdemo2/src/res.cpp) and [Text by Language](../../../../appdemo2/src/res.cpp),
`setTitle()` updates the window title to the language of your choice. [Menu](../../../../appdemo2/src/view/wgtmenu.cpp) reads a new string with `res.s.*e.label` the next time you draw it.
The button copies its caption with [`setText()`](../../../../libex2/exux/exbasic.cpp), which it inherits from [ExLabel](../../../../libex2/exux/exbasic.h).
Each page therefore calls `refreshStrings()` to update the captions on existing buttons.
[Robot Page](../../../../appdemo2/src/view/wgtpages.cpp) checks the playback status and displays either ‘Start’ or ‘Stop’.

### When two instances edit the same INI file

Run `appdemo2` twice from the same working directory without `appdemo2.ini`.
**Keep both apps open before the first save** is important.
Both apps start with night skins and English.

1. Select only **Day** from **Settings** in App A and press **Save**.
2. In app B, select only **한국어** (Korean) in **Settings** and press **Save**.
3. Compare the two apps and close them and run them again in the same directory.

![Instance A saves the Day skin and B saves Korean. The two screens differ until restart, when both use the Day skin with Korean text.](img/appdemo2-07-02-settings.svg)

[Figure 07-02 · View original](img/appdemo2-07-02-settings.svg)

We reproduced this sequence with app commands under Xvfb on Linux. Immediately after the second save, app A showed the **Day skin in English** and app B showed the **Night skin in Korean**.
The file contained both `ui.theme=day` and `ui.language=ko`. After a restart, the settings popup showed **주간** (Day) and **한국어** (Korean) selected.

[`saveEnv()`](../../../../appdemo2/src/env.cpp) compares the current value `current` to the baseline `saved_local` when the app starts or last saves by item.
Instance B changed only the language. After locking and rereading the file, B keeps the `day` skin that A saved in `latest` and sets the language to `ko`.
Each running instance still displays the settings in its own copy of `env.ui`.

In `ChangesOnly` mode, if nothing changed, the app returns `Saved` without locking or writing the file.
If anything has changed, [EnvFileLock](../../../../appdemo2/src/env.cpp) locks `appdemo2.ini.lock` with `flock()` on Linux or `LockFileEx()` on Windows.
`writeEnv()` writes and closes a temporary file named with the process ID. It replaces the INI file with `rename()` on Linux or `MoveFileExW()` on Windows.
If locking, reading, writing, or replacing the file fails, the app returns `Error`.
The app writes only the settings it manages. Saving can remove comments and custom keys that you added by hand.

The app checks the skin and language independently. [Saving in the user list view](appdemo2-08.md#6-what-the-two-save-buttons-do) compares the entire user list.

## 3. Read the time in the main thread and display it in the GUI thread

[`run_window()`](../../../../appdemo2/src/appdemo2.cpp) calls `window.start(gWatchApp)`. [`WndMain::start(WatchApp& app)`](../../../../appdemo2/src/view/wndmain.cpp) displays the window and registers the timer.

```cpp
clockDue = ExGetTickCount() / 1000U + 1000U;
displayTimer.init(&app, this, &WndMain::onDisplay);
displayTimer.start(1000U);
```

The GUI thread draws the first frame with `onClock(readClock())`. It then attaches the `displayTimer` of `WndMain` to the Main Watch passed as an argument and schedules the first callback one second later.
After that, `WndMain::onDisplay()` runs on the main thread. `readClock()` finds the local time in a separate `tm` for each call and writes it in `HH:MM:SS` in a 9-byte array.

[`WndMain`](../../../../appdemo2/src/view/wndmain.h) stores the time, the robot’s tick number and phase, and the cursor opacity in one `DisplayFrame`. The main thread calculates these values. Only the GUI thread modifies widgets.
If you've already sent a notification, change only the latest value. If you don't send a notification, try again after 1 ms.
On Linux, `gWatchGui.postFrame()` notifies the GUI thread. On Windows, `PostMessageW()` sends `WM_APP_FRAME`. Both paths pass a session number so the GUI thread can ignore notifications from previous windows.
[`WndMain::presentFrame()`](../../../../appdemo2/src/view/wndmain.cpp) pulls out the value, unlocks the lock, and updates the widget. On Linux, the GUI loop prints the screen. On Windows, when you receive a message while moving or adjusting the size, you call `flush()` immediately.

| API or return value | Meaning | Use in appdemo2 |
| --- | --- | --- |
| `init(watch, receiver, callback)` | Set the watch, callback receiver, and function to call. | Register the display timer for `WndMain` with `gWatchApp` so the main thread calls `WndMain::onDisplay()`. |
| `initBound(watch, life, receiver, callback)` | Specify the callback receiver and the object that determines the timer’s lifetime separately. | [Input replay](../../../../appdemo2/src/inputrecording.cpp) runs on `exWatchDisp` and stops when `window.lifetime()` ends. |
| `start(initial)` | Run once after the specified delay. | Reschedule the display timer for the earliest clock, robot, or cursor update. |
| [`start(initial, repeat)`](../../../../libex2/excu/extimer.cpp) | Set the initial delay and repeat interval in milliseconds, replacing any existing schedule. | The [pending command timer](../../../../appdemo2/src/watch.cpp) runs on `gWatchGui` with `start(1U, 1U)`. |
| `stop()` | Clears pending bookings. | If you read the normal file that you connected to with standard input on Linux to the end, the read timer stops. |
| `Ex_Continue` | Schedules the next call if the timer has a repeat interval and the callback has neither stopped nor rescheduled it. | Processes any remaining commands or completion notifications on the next call. |
| `Ex_Break`, `Ex_Remove` | [Timer Launcher](../../../../libex2/excu/extimer.cpp) omits auto-repeat. | When you complete all the wait commands and send a completion notification, you return `Ex_Break`. |
| [`fini()`](../../../../libex2/excu/extimer.cpp) | Detach the timer from its watch. | `WndMain::stopDisplay()` holds the Main Watch lock while detaching the display timer. |

The [GUI loop](../../../../libex2/extk/exmodal.cpp) handles messages, runs expired GUI timers, and updates the display in that order.
If callback takes a long time, the next input and output may be delayed. The period of the display timer is the basis of the calculation and the actual display interval may vary.
Return `Ex_Break` from a repeating timer callback to stop automatic rescheduling.
Calling `stop()` in the callback also prevents the [timer dispatcher](../../../../libex2/excu/extimer.cpp) from rescheduling the timer. Returning `Ex_Continue` afterward does not restart it.

## 4. Three ways to use the same second

![The clock changes once a second and the robot moves every 50 ms. The cursor remains opaque for 650 ms after the last input, then fades over about 350 ms.](img/appdemo2-07-03-timers.svg)

The clock and robot update at regular intervals. Each input event resets the cursor’s time reference.
Once the cursor fades, its calculations stop until the next input event.

| Target | Calculation of main thread | GUI thread processing |
| --- | --- | --- |
| [Clock](../../../../appdemo2/src/view/wndmain.cpp) | Read `time()` at 1000 ms. | Display the current time and update to `damage(ExBox)` only on the right side of the title bar and status bar. |
| [Clockwork robot](../../../../appdemo2/src/view/wgtpages.cpp) | Calculates the phase from the elapsed playback time in 50 ms steps. | If a frame is ready for the current tick, `robot.present()` displays it. Otherwise, the app draws the robot directly. |
| [Show Cursor](../../../../appdemo2/src/view/cursorfeedback.cpp) | Calculate opaque degrees based on the last input time. | `setPos()` when moving, `damage()` when changing opaque, and `setVisible(false)` when expiration. |

### What changes when you adjust the robot’s speed?

![Korean animation page with the Night skin. The wind-up robot moves 6 degrees per tick at 20 Hz. Stop, Slower, and Faster buttons appear below the stage.](../img/appdemo2-07-04-animation.png)

On the stage, “6 degrees per tick at 20 Hz while playing” means that we use 50 ms as a tick and proceed 6 degrees per tick.
[`WgtPageAnim::updateMotion()`](../../../../appdemo2/src/view/wgtpages.cpp) starts playing or changes the speed of the current phase and angle per tick
Transfer to [`WndMain::setMotion()`](../../../../appdemo2/src/view/wndmain.cpp). When you stop, you send an angle to zero to clear the previous calculation.

The main thread divides the elapsed time (ms) by 50, finds `tick`, and calculates the phase with `(robotOrigin + (tick % 360) × robotStep) % 360`.
At the [initial setting](../../../../appdemo2/src/view/wgtpages.cpp) of `step = 6`, the phase completes a full turn in 60 ticks, or 3 seconds.
For example, if the GUI updates after 3 ticks, it shows the robot 18 degrees farther along. The [Faster and Slower buttons](../../../../appdemo2/src/view/wgtpages.cpp)
adjust `step` from 1 to 30 degrees. Each tick still lasts 50 ms.

### Which thread draws the robot and which one displays it?

Press F2 and look for `PageAnim/stage/robot` with the `enum` command.
The `stage` widget draws the background and floor line. Its [ExSurface](../../../../libex2/exux/exsurface.h) child
composites the robot and its shadow over the stage from a transparent image.

1. In the GUI thread, [prepareFrame()](../../../../appdemo2/src/view/wgtpages.cpp) copies the position, magnification, and color values for the next phase.
   A change in playback speed, skin, or window size changes the request number `revision`. Stopping playback also changes it. The app discards results from earlier requests still in progress.
2. On the worker thread, [RobotWorker](../../../../appdemo2/src/view/wgtpages.cpp) uses `ExSurface::Producer` to
   call [publish()](../../../../libex2/exux/exsurface.cpp). It draws on the borrowed image only inside the callback and never accesses widgets or global resources.
3. On the GUI thread, `applyMotion()` presents the prepared frame with `robot.present()` and updates the position only when the tick number advances by one.
   Updating the [old and new positions](appdemo2-06.md) together keeps the robot from leaving a trail.
4. On the first frame or immediately after a skin or size change, the app draws directly on the stage. If a tick is skipped or the next frame is late,
   the app draws the current pose without waiting for the worker. [PNG captures](appdemo2-09.md) show the same pose.

On a [page change](../../../../appdemo2/src/view/wndmain.cpp), the app calls `setRunning(index == 1)` to indicate whether the animation page is visible.
[`setRunning()`](../../../../appdemo2/src/view/wgtpages.cpp) only shows the page and the user has not paused
Request a phase calculation on the main thread. That's why you'll still be on the other page after you stop.

### How the cursor fades at its last position

1. [Pointer Filter](../../../../appdemo2/src/view/cursorfeedback.cpp) observes the movement, pressing, and leaving of the window.
   The coordinates are stored in the GUI thread and the last input time is updated with [`WndMain::setPointer()`](../../../../appdemo2/src/view/wndmain.cpp).
2. 1 ms after the first input, the main thread calculates the opaque diagram. [`applyOpacity()`](../../../../appdemo2/src/view/cursorfeedback.cpp) places the 32×32 marker in front of the front and places it in the most recent coordinates.
   If a popup opens while the app processes input, the marker appears above the popup.
3. The main thread checks the elapsed time after the last input approximately every 33 ms. Maintain opaqueness for the first 650 ms and for about 350 ms thereafter
   Lower the opaque to the percentage of time left. When a new input comes in, the display wait value is also changed to 1, so that the previous result does not hide the new marker.
4. After the display time, hide the marker and end the cursor update.
   Upon receiving `PTR_CANCELLED`, the marker is immediately hidden and the pending opaque is also cleared.

The return value of [`ExGetTickCount()`](../../../../libex2/excu/exwatch.cpp) is in microseconds.
[`WndMain::onDisplay()`](../../../../appdemo2/src/view/wndmain.cpp) divides this value by 1000 and calculates it in milliseconds.
`start()` also passes the remaining time to the next update in milliseconds.

### Timers for commands and input replay

| Purpose | Reservation | Suspended Retry Conditions |
| --- | --- | --- |
| [Run pending commands](../../../../appdemo2/src/watch.cpp) | Run one line at a time with `start(1, 1)`. | Wait for space in the GUI message queue. If the completion notification fails after the last command, retry only the notification. |
| [Read redirected input from a regular file](../../../../appdemo2/src/watch.cpp) | The Main Watch checks the file at 1 ms intervals. | Read the next batch after handling the current commands. Stop at EOF. |
| [Windows standard input pipe](../../../../appdemo2/src/watch.cpp) | The Main Watch checks after 1 ms and every 16 ms thereafter. | Check for available data with `PeekNamedPipe()` and stop when the pipe closes. |
| [Play input for Linux and Windows](../../../../appdemo2/src/inputrecording.cpp) | Limit the remaining time to the next event to 1 to 60,000 ms for a short reservation. | Early calls are rescheduled, and if the queue is full, retry the same event after 1 ms. |

## 5. Exercise · Verify saved settings and timer behavior

### Step 1. Run in a separate working directory

From the Linux x86-64 terminal connected to the X11 screen, go to `extk-1.2/appdemo2/`.
Create a resource link in the temporary directory to leave the existing settings intact and run the app in it.

```sh
make CONF_X11=y -j"$(nproc)"
demo="$PWD/../out/dbg/appdemo2_x11_x64_a.bin"
work=$(mktemp -d) &&
ln -s "$PWD/../appdemo/res" "$work/res" &&
(cd "$work" && "$demo")
```

### Step 2. Watch the changes on screen

| Step | Controls | Expected result |
| --- | --- | --- |
| 1 | In Settings, select Day and Korean and tap Cancel. | Night English screen is maintained. |
| 2 | In Settings, select Night and Korean and tap Save. | Menus and buttons change to Korean. |
| 3 | Press F2 and then press “Quickly”. | The status phrase changes from 6 to 8 degrees per tick. |
| 4 | Press “Stop” and then F1 and F2. | The robot returns to a standstill and you see the “Start” button. |
| 5 | Move the mouse and stop. | Even if the robot stops, the cursor will disappear after about a second, and the clock will continue to move. |

### Step 3. Check the saved settings and shutdown order

Press Esc to exit while popup is closed, then run it from the same terminal.

```sh
grep '^ui\.' "$work/appdemo2.ini"
(cd "$work" && "$demo")
```

`ui.theme=night` and `ui.language=ko` are printed, and the reopening app starts at night and in Korean.
Returning to F2, the animation replays at an initial speed. `paused` and `step`
The value that the running page holds. How to capture the same screen with the command
Check with [Part 09](appdemo2-09.md).

[`WndMain::stopDisplay()`](../../../../appdemo2/src/view/wndmain.cpp) disables the display timer and clears the pending value when the window destroy callback runs or leaves `run_window()`. The callback closes the input method.
[Cursor Filter](../../../../appdemo2/src/view/cursorfeedback.cpp) and the temporary input filter are cleaned up and the robot stops playing.
[Robot worker thread](../../../../appdemo2/src/view/wgtpages.cpp) also terminates when the page expires.
[When the GUI thread cleans up and exits the widget, canvas, and output devices](../../../../appdemo2/src/appdemo2.cpp) main thread joins GUI thread.
Clean up command input in the main thread, then [`finiRes()`](../../../../appdemo2/src/res.cpp) releases the font object and closes the FreeType library. When the global `Res` object reaches the end of its lifetime,
the [`ExImage` destructor](../../../../libex2/extk/eximage.cpp) frees the pixel buffer owned by the image.

## Wrapping up

The app stores settings (`Env`) separately from drawing resources (`Res`). When the language or skin changes, the app only needs to rebuild its color palette and text.
One timer schedules updates for the clock, robot, and cursor. The GUI thread draws the latest values, so it can skip intermediate robot poses after a delay.
The next article shows how message filters intercept input and how modal popups handle it.
Thank you for reading.

[Previous · Drawing and partial updates](appdemo2-06.md) · [Contents](appdemo2-02.md#contents) · [Next · Message filters and modal popups](appdemo2-08.md)
