# appdemo2 04 · Robot animation and frame presentation

[appdemo2](appdemo2.md) · [App index](README.md) · [한국어](../../ko/app/appdemo2-04.md)

## Overview

Press **Faster** three times. The robot takes half as long to complete a round trip, and the update interval stays at 50 ms. Follow how the GUI thread selects a frame to match the phase calculated on the main thread.

**Key points**

- The main thread calculates the phase from elapsed time in 50 ms ticks. The speed buttons change the angle `step` advanced per tick.
- When the GUI thread requests the next pose, the worker thread draws it into the `ExSurface` `back` image and swaps it with `middle`.
- The GUI thread calls `present()` to swap `middle` and `front` only on the predicted tick. If the GUI skips a tick or no image is ready, the stage draws the current pose directly.

## Compare speed and pause behavior

Run the debug build in a Linux x86-64 X11 session using the [launch instructions](appdemo2.md#examples) in `extk-1.2/`. Press F2 to start the robot. Measure one cycle from the moment it reaches the rightmost point until it reaches that point again.

| Action | Degrees per tick | Ticks per cycle | Time at 50 ms intervals |
| --- | ---: | ---: | ---: |
| First visit with F2 | 6° | 60 | 3 s |
| Press Faster once | 8° | 45 | 2.25 s |
| Press Faster twice more | 12° | 30 | 1.5 s |

Press **Stop**, leave with F1, and return with F2. The robot should remain still in the same position. Press **Start** and switch pages in the same sequence. This time the robot resumes moving when you return.

## Calculate the phase from elapsed time

[`WndMain::showPage()`](../../../../appdemo2/src/view/wndmain.cpp) passes the result of testing for page index 1 to `pageAnim.setRunning()`. [`WgtPageAnim::onActivate()`](../../../../appdemo2/src/view/wgtpages.cpp) copies the current `running` value into `paused` when you press Start or Stop. `setRunning()` runs the animation only when the page requests it and `paused` is clear. Leaving the page stops the animation while preserving the user's pause setting.

When playback starts or the speed changes, `WgtPageAnim::updateMotion()` sends the displayed phase and the angle per tick to [`WndMain::setMotion()`](../../../../appdemo2/src/view/wndmain.cpp). The speed buttons change `step` by two degrees and clamp it to 1–30. When `displayTimer` calls `WndMain::onDisplay()` on the main thread, the callback divides elapsed milliseconds by 50 to get `tick` and computes the phase as `(robotOrigin + (tick % 360) × robotStep) % 360`. For example, if the first update arrives at 150 ms, the robot has advanced 18° at the default speed.

[`WndMain`](../../../../appdemo2/src/view/wndmain.h) stores the robot’s tick number and phase, clock text, and cursor opacity in one `DisplayFrame`. While a notification is pending, each field retains its latest value. On Linux, `gWatchGui.postFrame()` schedules [`WndMain::presentFrame()`](../../../../appdemo2/src/view/wndmain.cpp). On Windows, a filter calls the same method when it receives `WM_APP_FRAME`. The Windows GUI thread then calls `flush()` immediately, even during a move or resize.

`RobotPose` converts the phase to radians and uses `sin(angle)` for horizontal position. The vertical lift is `3 - 3 × cos(4 × angle)`, giving four bounces per round trip. `bounds()` computes a rectangle large enough to include the antenna, shadow, and partially transparent edge pixels.

## Render the next pose ahead of time

1. On the GUI thread, `prepareFrame()` copies the next tick’s pose and palette into a request for `RobotWorker::request()`. Each new request or cancellation on pause increments `revision`, updates the pending `next` slot, and clears the previous result’s `ready` rectangle.
2. When the condition variable wakes the worker, it takes the request and releases the lock. [`ExSurface::Producer::publish()`](../../../../libex2/exux/exsurface.cpp) paints the `back` image, then swaps it with `middle` under lock. If `revision` changed during painting, the worker leaves the obsolete pose's rectangle out of `ready`.
3. On the GUI thread, `applyMotion()` calls `take()` for the prepared rectangle only if the tick number has advanced by exactly one. If `present()` swaps `middle` with `front`, the GUI positions and shows the robot widget. It then requests work for the following tick.

## Check what happens when no image is ready

A resize makes `onLayout()` hide the old robot image. If the worker could not start, the image arrives late, or the GUI skips a tick, the stage’s `onDraw()` draws the current pose directly. When a prepared image becomes available again, `stage.damage()` repaints the stage to erase the previous pose. A stage too small for a positive `scaleFor()` shows only the background.

Enter `dp fps 0` in the app terminal. Compare the [`LcdOut::onFlush()`](../../../../appdemo2/src/lcdout.cpp) logs during steady animation and immediately after resizing the window. Each `clip` is a rectangle to transfer. A single flush can transfer several rectangles, so counting log lines gives an inaccurate frame rate. Restore `dp fps 9` if you began with fresh settings.

## Wrapping up

Doubling the angle per tick halves the number of ticks the robot needs for a round trip. If the GUI thread falls behind, it skips to the latest phase calculated by the main thread. If the prepared pose does not match that phase, the GUI thread draws the robot directly on the stage.

The next article covers Korean name editing and save conflicts. Thank you for reading.

[Previous · 03](appdemo2-03.md) · [App contents](appdemo2.md) · [Next · 05](appdemo2-05.md)
