# appcai 01 · Grid layout and audio channel selection

[appcai](appcai.md) · [App index](README.md) · [한국어](../../ko/app/appcai-01.md)

## Overview

Run the app with the [2×2 configuration in the manual](appcai.md#files) and click the upper-right tile. Its border lights up and `CAM 1` appears at the top. Play two videos with sound and switch tiles to see how the display and audio change.

**Key points**

- The row and column determine the channel number. Resizing the window keeps the same channel in each position.
- Both clicks and keystrokes call `CameraView::select()`. The display and audio use the same channel number.
- Changing channels clears the previous audio queue. All video decoders keep running.

## Dividing the grid

When the [configuration parser](../../../../appcai/src/env.cpp) finds `COL=2` and `ROW=2`, `Config::count()` returns 4. [CameraView::build()](../../../../appcai/src/view/wndmain.cpp) creates four `CameraTile` widgets on an `ExScreen` and selects channel 0. Each `CameraTile` derives from `ExXmlButton`.

`setGeometry()` numbers rows and columns from zero and uses `row * columns + col` to locate each tile. At 1280×720, a 44-pixel header and a 4-pixel outer gap leave 1276×672 pixels to divide. Calculating each boundary separately keeps the last tile aligned with the right edge even at odd widths.

| Tile | Row, column | Channel | Input |
| --- | --- | --- | --- |
| Top left | 0, 0 | `CAM 0` | `left.mp4` |
| Top right | 0, 1 | `CAM 1` | `right.mp4` |
| Bottom left | 1, 0 | `CAM 2` | `No source` |
| Bottom right | 1, 1 | `CAM 3` | `No source` |

## How clicks and keys select a channel

Clicking the top-right tile selects channel 1. The `ExEvent::Click` callback does this by calling `select(1)`. Pressing the right arrow from channel 0 has the same effect. `CameraView::onKey()` adds 1 to the initial channel number and calls the same function. From channel 1, the down arrow adds the column count of 2 to select channel 3.

`select()` passes the channel number to [Monitor::select()](../../../../appcai/src/ffctx.cpp), updates the audio label in the header, and calls `refresh()`. When the channel changes during playback, `Monitor` locks a mutex, clears the audio queue, and updates the selection. MSVC builds use WinMM, and GNU Make builds on Linux and MSYS2 use SDL2. Before queuing audio, the worker locks the same mutex and rechecks the selected channel. Even if audio conversion for the previous channel finishes late, those samples stay out of the queue.

## When the video updates

[Monitor::start()](../../../../appcai/src/ffctx.cpp) starts one worker thread for each tile with an input. Each worker publishes the latest decoded frame as a `std::shared_ptr<const Frame>`. [CameraView::tick()](../../../../appcai/src/view/wndmain.cpp) calls `refresh()` whenever the timer expires. `CameraTile::update()` calls `damage()` to request a redraw if the frame, playback state, or selection changes.

The [snapshot code](../../../../appcai/src/camee.cpp) skips the display timer. Once every tile with an input has a frame, the app calls `refresh()` once and saves the grid with `ExHost::renderPng()`. All tiles share a single five-second deadline.

## Wrapping up

Handling input and video updates separately keeps all the videos playing as you switch audio channels. Use the same settings in the [examples](appcai.md#examples) to compare the channel layout in the window and the PNG. Thank you for reading.

[App index](README.md) · [App contents](appcai.md) · [App index](README.md)
