# appdemo 01 · Startup and the first frame

[appdemo](appdemo.md) · [App index](README.md) · [한국어](../../ko/app/appdemo-01.md)

## Overview

Start the X11 application on x86-64 Linux and match the first frame to the terminal log. With the defaults, an 800 × 480 window shows a title, menus, buttons along the left and bottom, animated text, and a translucent viewer. The right panel starts hidden.

**Key points**

- The top-level `appdemo` target builds `libex2` first. After launch, `enum` shows a tree of 31 widgets.
- `WatchApp::startup()` registers the X11 connection with the GUI watch, and `WndMain::start()` prepares the canvas and runs the first layout in a `WM_CREATE` filter.
- Output waits until the window is mapped, and `WM_SHOWWINDOW` then requests a redraw. The log shows which startup step failed.

## Run the application and check the result

In a terminal connected to X11, change to `extk-1.2/`. Install a C++17 compiler, GNU make, and the [development packages](../../../extk.api/intro/libex2-02.md) for X11, GTK 3, Cairo, FreeType, and HarfBuzz, among others.

```sh
make -j"$(nproc)" CONF_X11=y appdemo
(cd appdemo && ../out/dbg/appdemo_x11_x64_a.bin)
```

The `appdemo` target in the [top-level Makefile](../../../../Makefile) builds `libex2` first. The `_a` suffix means the executable links the core statically. The system libraries listed in the [application link rules](../../../../appdemo/Makefile) must be available at runtime. You can build this example independently of `libextk` and `appdemo2`.

1. Leave the window open and type `enum` in the launching terminal. The default view produces a tree rooted at `AppDemoWndMain` and ends with `enum: total 31 widgets`.
2. Click `btns0-1` along the bottom to reveal the right panel. Check that both text and background images appear.
3. Enter `halt` in the terminal, then run the executable again. A clean exit saves settings to `appdemo/ex2demo.ini`. The visibility of the right panel is transient.

## Trace the first frame

[main() and app_main_proc()](../../../../appdemo/src/appdemo.cpp) select the GUI watch and prepare the devices and output surface. The Linux startup sequence is as follows.

```text
ExApp::init(&gWatchApp, ...)
  → initEnv() → initRes()
  → gWatchApp.startup() → gLcdOut.init()
  → gWatchApp.enter() → Dev / Map → gWatchdog.init()
  → WndMain → flushFunc = LcdOut::onFlush
  → start() → flush() → ExMainLoop()
```

[WatchApp::startup()](../../../../appdemo/src/watch.cpp) calls `ExWatch::init(16UL, 0UL)` to monitor input on the main thread. It passes the file descriptor opened by `ExApp::initX11(this)` to `ioAdd()` and registers `onXeventSample()`. The same GUI thread handles X11 input and widget callbacks.

[WndMain::start()](../../../../appdemo/src/view/wndmain.cpp) prepares a 1280 × 720 canvas. Its `WM_CREATE` filter calls `layout()` with the actual window size. If the window is still unmapped at the first `flush()`, the [output function](../../../../appdemo/src/lcdout.cpp) defers transmission. On `WM_SHOWWINDOW`, the window updates `x11Mapped` and calls `damage()` to request a redraw.

## Diagnose startup from the log

| Observation | Where to look |
| --- | --- |
| No window appears and the log says `Cannot start the X11 event reader.` | Check `XOpenDisplay` and `XDefaultDepth` in [X11 initialization](../../../../libex2/exapp.cpp). Without `DISPLAY` the app tries `:0.0`. The default screen must use 24-bit or 32-bit TrueColor. |
| Buttons appear with missing text or images. | Check `res.path` in the [resource loader](../../../../appdemo/src/res.cpp). The first match wins in the order `../../res`, `../res`, `res` relative to the working directory. |
| The same binary behaves differently under a long path. | [initEnv()](../../../../appdemo/src/env.cpp) reads the working directory into a 64-byte buffer. Try an absolute path of 63 bytes or fewer. |

A startup failure releases the devices initialized so far and skips `ExMainLoop()`. A missing settings file on the first run uses defaults. Look for `onLayout(AppDemoWndMain)` after the file warning to confirm that startup continued.

## Wrapping up

Matching the first frame to the log makes it easy to find the failing stage later, when you add widgets or change devices. Because X11 input and widget processing share one GUI thread, the startup sequence is also simple to follow.

The next article covers the widget tree and panel layout. Thank you for reading.

[App index](README.md) · [App contents](appdemo.md) · [Next · 02](appdemo-02.md)
