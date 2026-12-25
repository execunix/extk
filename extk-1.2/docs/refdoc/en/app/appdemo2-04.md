# appdemo2 04 · Robot animation and frame presentation

[appdemo2](appdemo2.md) · [App index](README.md) · [한국어](../../ko/app/appdemo2-04.md)

## Overview

**Press Faster three times to halve the robot's round-trip time while keeping the timer interval fixed.** Follow a tick through pose calculation, pixel generation, and presentation to see when each happens.

**Key points**

- The timer keeps its 50 ms interval, and the speed buttons change only the phase `step` advanced per tick.
- When the GUI thread requests the next pose, the worker thread draws it into the `EtSurface` `back` image and swaps it with `middle`.
- On the next tick `present()` swaps `middle` and `front` for display. If no image is ready, the stage draws the same pose directly.

## Compare speed and pause behavior

Run the debug build in a Linux x86-64 X11 session using the [launch instructions](appdemo2.md#examples) in `extk-1.2`. Press F2 to start the robot. Measure one cycle from the moment it reaches the rightmost point until it reaches that point again.

| Action | Degrees per tick | Ticks per cycle | Time at 50 ms intervals |
| --- | ---: | ---: | ---: |
| First visit with F2 | 6° | 60 | 3 s |
| Press Faster once | 8° | 45 | 2.25 s |
| Press Faster twice more | 12° | 30 | 1.5 s |

Press **Stop**, leave with F1, and return with F2. The robot should remain still in the same position. Press **Start** and switch pages in the same sequence. This time the robot resumes moving when you return.

## Identify what the timer advances

[`WndMain::showPage()`](../../../../appdemo2/src/view/wndmain.cpp) passes the result of testing for page index 1 to `pageAnim.setRunning()`. [`WgtPageAnim::onActivate()`](../../../../appdemo2/src/view/wgtpages.cpp) copies the current `running` value into `paused` when you press Start or Stop. `setRunning()` runs the timer only when the page requests it and `paused` is clear. Leaving the page stops the timer while preserving the user's pause setting.

`timer.start(50U, 50U)` sets both the first delay and subsequent intervals to 50 ms. Each `onTimer()` computes `phase = (phase + step) % 360`. The speed buttons change `step` by two degrees and clamp it to 1–30. A late callback still advances just one step, so measured times can exceed the table values.

`RobotPose` converts the phase to radians and uses `sin(angle)` for horizontal position. The vertical lift is `3 - 3 × cos(4 × angle)`, giving four bounces per round trip. `bounds()` computes a rectangle large enough to include the antenna, shadow, and partially transparent edge pixels.

## Render the next pose ahead of time

1. On the GUI thread, `prepareFrame()` copies the next tick's pose and palette into a request for `RobotWorker::request()`. This overwrites the single `next` slot and clears the previous result's `ready` rectangle.
2. When the condition variable wakes the worker, it takes the request and releases the lock. [`EtSurface::Producer::publish()`](../../../../libextk/etsurface.cpp) paints the `back` image, then swaps it with `middle` under lock. If a new request arrived during painting, the worker leaves the obsolete pose's rectangle out of `ready`.
3. On the next timer tick, if `take()` returns a valid rectangle and `present()` swaps `middle` with `front`, the GUI positions and shows the robot widget. It then requests work for the following tick.

## Check what happens when no image is ready

A resize makes `onLayout()` hide the old robot image. If the worker could not start or the image misses its tick, the stage's `onDraw()` can draw the same pose directly. When a prepared image becomes available again, `stage.damage()` repaints the stage to erase the previous pose. A stage too small for a positive `scaleFor()` shows only the background.

Enter `dp fps 0` in the app terminal and compare [`LcdOut::onFlush()`](../../../../appdemo2/src/lcdout.cpp) output during steady motion and just after resizing. Each `clip` is a rectangle to transfer. A single flush can transfer several rectangles, so counting log lines gives an inaccurate frame rate. Restore `dp fps 9` if you began with fresh settings.

## Wrapping up

Moving drawing to a worker thread and swapping only finished frames lets the GUI thread concentrate on input and timers. A fallback path in which the stage draws directly keeps the screen from going blank when an image is late.

The next article covers Korean name editing and save conflicts. Thank you for reading.

[Previous · 03](appdemo2-03.md) · [App contents](appdemo2.md) · [Next · 05](appdemo2-05.md)
