# appdemo 01 · Startup and the first frame

[appdemo](appdemo.md) · [App index](README.md) · [한국어](../../ko/app/appdemo-01.md)

## Overview

Start the X11 application on x86-64 Linux. The default 800 × 480 window shows a title, menus, buttons along the left and bottom, animated text, and a translucent viewer. The right button panel starts hidden. Compare the steps that produce the first frame with the terminal log.

**Key points**

- `make appdemo` also builds the required `libex2` library. After launch, `enum` shows a tree of 31 widgets.
- `WatchGui::startup()` registers the X11 connection with `gWatchGui` on the GUI thread, and `gWndMain->start(gWatchApp)` prepares the canvas and runs the first layout in a `WM_CREATE` filter.
- Calling `flush()` before the window is mapped defers the image transfer. On `WM_SHOWWINDOW`, the window requests a redraw.

## Run the application and check the result

In a terminal connected to X11, change to `extk-1.2/`. The default EXGL build needs a C++17 compiler, GNU Make, pkg-config, and [development packages](../../../extk.api/intro/en/libex2-06.md#2-default-build-settings) for X11, FreeType, and libpng.

```sh
make -j"$(nproc)" CONF_X11=y appdemo
(cd appdemo && ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

The `appdemo` target in the [top-level Makefile](../../../../Makefile) uses the [application link rules](../../../../appdemo/Makefile) to prepare `libex2`. The `_a` suffix means the executable links `libex2` statically. The system libraries listed in those rules must be available at runtime. You can build this example independently of `libec2`, `libextk`, and `appdemo2`.

1. Leave the window open and type `enum` in the launching terminal. The default view produces a tree rooted at `AppDemoWndMain` and ends with `enum: total 31 widgets`.
2. Click `Right Panel` along the bottom to reveal the right panel. Check that both text and background images appear.
3. Enter `halt` in the terminal, then run the executable again. A clean exit saves settings to `appdemo/ex2demo.ini`. The visibility of the right panel is transient.

## Trace the first frame

[`WatchApp::runApp()`](../../../../appdemo/src/appdemo.cpp) initializes the Main Watch and loads settings and resources on the main thread. After `startup()` registers standard input and the FIFO, [ExApp::runGui()](../../../../libex2/extk/exapp.cpp) runs `gWatchGui.runGui()` on a new GUI thread. The main thread handles common I/O and timers in `process()`. The following steps lead to the first frame on Linux.

| Thread | Call sequence |
| --- | --- |
| Main | `main()` → `ExApp::init(&gWatchApp, ...)` → `gWatchApp.runApp()` |
| Main | `init(16U, 0U)` → `initEnv()` → `initRes()` → `startup()` → `ExApp::runGui()` |
| GUI | `gWatchGui.runGui()` → `run_window(*this)` → `startup()` → `gLcdOut.init()` |
| GUI | Create `WndMain` → bind `LcdOut::onFlush` to `flushFunc` |
| GUI | `gWndMain->start(gWatchApp)` → `gWndMain->flush()` → `ExMainLoop()` |

[WatchGui::startup()](../../../../appdemo/src/watch.cpp) opens the X11 connection on the GUI thread with `ExApp::initX11(this)`. After `ioAdd()` registers the connection file descriptor and `x11Handler`, incoming input triggers `WatchGui::onX11()`, which calls `onXeventSample()`. The same thread runs widget callbacks.

[`WndMain::start(WatchApp& app)`](../../../../appdemo/src/view/wndmain.cpp) prepares a 1280 × 720 canvas. Its `WM_CREATE` filter calls `layout()` with the actual window size. Just before returning, `start()` calls `startFrames(app)` to schedule the animation timers on the Main Watch. If the window is still unmapped at the first `flush()`, the [output function](../../../../appdemo/src/lcdout.cpp) defers transmission. On `WM_SHOWWINDOW`, the window updates `x11Mapped` and calls `damage()` to request a redraw. In builds with exception support, if initialization or a callback throws, `WatchGui::runGui()` cleans up the window and devices on the GUI thread and returns `EXIT_FAILURE`.

On Windows, `gWatchApp.startup()` calls [`WatchApp::initIomux()`](../../../../appdemo/src/watch.cpp). This example handles event signals and directory change notifications on the Main Watch. A debug build prints `hWakeupNoti signaled...` about every five seconds. On shutdown, `finiIomux()` stops the timers, removes the registrations, and closes the handles.

## Diagnose startup from the log

| Observation | Where to look |
| --- | --- |
| No window appears and the log says `Cannot start the X11 event reader.` | Check `XOpenDisplay` and `XDefaultDepth` in [X11 initialization](../../../../libex2/extk/exapp.cpp). Without `DISPLAY` the app tries `:0.0`. The default screen must use 24-bit or 32-bit TrueColor. |
| The terminal reports `EXGL needs a valid .fonts pack` or `EXGL needs a valid .images pack`. | Check that the `.fonts` and `.images` packs used by the [loader](../../../../appdemo/src/res.cpp) are beside the executable. If `EXGL_FONTS` or `EXGL_IMAGES` is set, check the specified path. |
| The window size changes when you launch the application from a different directory. | [initEnv()](../../../../appdemo/src/env.cpp) reads `ex2demo.ini` in the working directory. Run the application from `extk-1.2/appdemo/` again to reuse the same settings. |

A startup failure releases the devices initialized so far and skips `ExMainLoop()`. A missing settings file on the first run uses defaults. Look for `onLayout(AppDemoWndMain)` after the file warning to confirm that startup continued.

## Wrapping up

If the first frame is missing, check the X11 connection and resource loading logs. An `onLayout(AppDemoWndMain)` entry shows that startup reached the initial layout. You can then check window mapping and image transfer.

The next article covers the widget tree and panel layout. Thank you for reading.

[App index](README.md) · [App contents](appdemo.md) · [Next · 02](appdemo-02.md)
