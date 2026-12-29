# [appdemo-03] Building your own app from the example patterns

[한국어](../appdemo-03.md)

[All articles](README.md) · Article 17 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=17) · [Blog (Korean)](https://www.execunix.net/2026/12/appdemo2-api-08.html) · [Previous article](appdemo-02.md) · [Next article](appdemo2-01.md)

## Overview

In appdemo, holding `Move Left` moves the right panel in 10-pixel steps. A short press moves it just once. This article explains how appdemo implements buttons, dragging, animation, modal dialogs, and console commands, then shows how to bring those patterns into your own app.

See [ExCallback design](libex2-02.md) for callback registration and return codes. For hands-on exercises, follow the [appdemo code walkthrough](../../../refdoc/en/app/appdemo.md#implementation-walkthrough).

**Key points**

- Move the panel only on `Ex_CbButRepeat` or on `Ex_CbActivate` with `subtype` equal to zero. Releasing the button after a long press then causes no extra movement.
- A timer on the main thread computes animation values. The GUI thread updates the widgets.
- To add a console command, register a handler in `ExCallbackList`. Returning `Ex_Break` stops the command from reaching the next handler.

**Contents**

1. [Creating member widgets and buttons](#1-creating-member-widgets-and-buttons)
2. [Layout callbacks](#2-layout-callbacks)
3. [Dragging a widget](#3-dragging-a-widget)
4. [Timer-driven animation](#4-timer-driven-animation)
5. [Back buffer widget](#5-back-buffer-widget)
6. [Modal dialogs](#6-modal-dialogs)
7. [Keyboard filters](#7-keyboard-filters)
8. [Display output with LcdOut](#8-display-output-with-lcdout)
9. [Console command handlers](#9-console-command-handlers)
10. [Starting your own app](#10-starting-your-own-app)

## 1. Creating member widgets and buttons

### Button presses and releases

Press `Right Panel` to move the focus. If you activate it by placing it on the same button, the right panel `pan2` will appear or disappear. If you move it out of the button, the panel is still there. Check out [Activation Conditions](libex2-02.md#83-handling-multiple-widgets-with-one-listener) and then [WndMain::initBtn() and onActBtns()](../../../../appdemo/src/view/wndmain.cpp).

`panes` and `btns0` are [Member of WndMain](../../../../appdemo/src/view/wndmain.h). Multiple buttons use the same drawing function and listener. Below is the panel display of `Right Panel`(`btns0-1`) and the code that pulled the exit action of `Exit`(`btns0-4`).

```cpp
bool WndMain::initBtn(ExWidget* parent, ExWidget* btn, const char* name) {
    btn->init(parent, name, nullptr);
    btn->setFlags(Ex_Selectable | Ex_AutoHighlight | Ex_FocusRender);
    btn->drawFunc = ExDrawFunc(this, &WndMain::onDrawBtns);
    return bool(btn->tryAddListenerCopy(gWatchGui.cbpool,
        ExCallback(this, &WndMain::onActBtns), Ex_CbActivate));
}

uint32 WndMain::onActBtns(ExWidget* widget, ExCbInfo* cbinfo) {
    if (cbinfo->type == Ex_CbButPress)
        giveFocus(widget);
    if (widget == &btns0[1] && cbinfo->type == Ex_CbActivate) {
        panes[2].setVisible(!panes[2].isFlagVisible());
        return Ex_Continue;
    }
    if (widget == &btns0[4] && cbinfo->type == Ex_CbActivate)
        return Ex_Halt;
    return Ex_Continue;
}
```

`tryAddListenerCopy()` copies the callback into the GUI thread’s fixed pool, `gWatchGui.cbpool`. If registration fails, `initBtn()` returns `false` and `WndMain::start()` stops initialization. In the same pool, `start()` also registers a captureless lambda that prints activation details. See [poly_test()](../../../../appdemo/src/appdemo.cpp) for examples of calling member functions and free functions with `ExCallback`.

The right second button `btns2[1]` also uses the same listener. [onActBtns()](../../../../appdemo/src/view/wndmain.cpp) calls `open()` or `close()` of [WgtChannels](../../../../appdemo/src/view/wgtchannels.cpp) when activated and requests `damage()` on the button. `onDrawBtns()` draws `Disconnect` when you start the connection operation, and `Connect 4` when you quit.

A Draw callback reads widget state and paints only within the supplied `damage` region. Use an input listener or a timer to change the button text or position and request an update with `damage()`.

### Long and short presses

Below is an example of moving the right panel to the left. Pass in the initialized buttons and panels. The panel must be valid while the button's callback is running.

```cpp
#include <extk2.h>

void bindMoveLeft(ExWidget& button, ExWidget& panel) {
    button.setFlags(Ex_FocusRender | Ex_Selectable | Ex_AutoHighlight);
    button.addListener([](void* data, ExWidget*, ExCbInfo* info) -> uint32 {
        if (info->type == Ex_CbButRepeat ||
            (info->type == Ex_CbActivate && info->subtype == 0)) {
            auto& target = *static_cast<ExWidget*>(data);
            ExPoint pos(target.area.u.pt);
            pos.x -= 10;
            target.setPos(pos);
        }
        return Ex_Continue;
    }, static_cast<void*>(&panel), Ex_CbActivate);
}
```

Press and hold the button to move the panel each time `Ex_CbButRepeat` appears. If you press it briefly, go to `Ex_CbActivate` once. Check if `subtype` is 0 and do not move again when you leave your hands. The original common handler also calls `Ex_CbButPress` to `giveFocus()`.

## 2. Layout callbacks

The first batch filter registered by [WndMain::start()](../../../../appdemo/src/view/wndmain.cpp) only processes `WM_CREATE` once. Linux uses the size you read in the settings, and Windows uses the size obtained with `GetClientRect()`. Below is an example of moving the lambda text from the Linux path. `env.h` is in [extk-1.2/appdemo/src/](../../../../appdemo/src/env.h). `Ex_Break` finishes processing the current message and `Ex_Remove` removes the filter.

```cpp
#include <extk2.h>
#include "env.h"

uint32 firstLayout(void*, ExWindow* window, ExCbInfo* info) {
    if (info->exmsg->message != WM_CREATE)
        return Ex_Continue;
    info->exmsg->lResult = 0;
    ExRect rc(0, 0, env.wnd.w, env.wnd.h);
    (void)window->layout(rc);
    return Ex_Break | Ex_Remove;
}
```

The windows and panels each have a `Ex_CbLayout` listener. If you call `panes[0].layout()` from the `onLayout()` window, excluding the title area and margins, the panel side listener will place five buttons below. After the deployment, set `cbinfo->subtype` to `Ex_LayoutDone`.

### Opaque regions and dedicated canvases

[Under Panel](../../../../appdemo/src/view/wndmain.cpp) is an octagon with 4 pixels edges. `onLayout()` specifies that only squares minus 8 pixels and 2 pixels above and below are opaque regions. The example below takes `panes[0]` and `a0` as arguments, and clears the previous area if the panel is too small to make a square.

```cpp
#include <extk2.h>

void setPaneOpaqueRegion(ExWidget& pane, const ExRect& area) {
    const ExBox inside(8, 2, area.w - 8, area.h - 2);
    pane.setOpaqueRegion(inside.valid() ? ExRegion(inside) : ExRegion());
}
```

The first panel, `panes[0]`, also sets `Ex_HasOwnGC`. Its layout callback sizes the panel's dedicated canvas. `onDrawPane()` draws the panel onto that canvas, then copies the result when drawing onto the parent. See [culling with a dedicated canvas](libex2-04.md#9-owngc-layers-and-multithreaded-rendering) for region calculations in both steps.

## 3. Dragging a widget

When `Ex_CbButPress` is received from `WndMain::onActBkgd()`, it remembers the pointer position and captures it with `setCapture(&wgtBkgd)`. When `Ex_CbPtrMove` arrives, check `Ex_ButPressed` and move it to `setPos()` as the difference between the previous and the current coordinates. The reference coordinates are also updated each time you move. You can also see this behavior in the panel below, the back buffer viewer, and the configuration dialog title bar.

On Windows and X11, drag the title widget above the menu. [WndMain::onTitle()](../../../../appdemo/src/view/wndtitle.cpp) moves the entire main window, so the gap between the title widget and the menu remains. Double-clicking at the same location switches the operating system's title bar and border display to `toggleBorder()`.

## 4. Timer-driven animation

[`WndMain::start(WatchApp& app)`](../../../../appdemo/src/view/wndmain.cpp) ends by calling `startFrames(app)` to register timers for the text, menu background, back buffer, and left panel with the Main Watch. The text timer `toyTimer` first fires after 1 ms and then every 50 ms. The main thread uses [elapsed time to calculate the character positions, spacing, opacity, and text](../../../../appdemo/src/view/wndmain.h). The GUI thread calls `toy.damage()` only when a value changes. Then `onDrawToy()` draws the updated text. The popup menu uses the same approach to calculate its background opacity every 33 ms. Redrawing translucent text also redraws the parts of the background and image beneath it. See the [text animation walkthrough](../../../refdoc/en/app/appdemo-05.md) for the comparison with the preceding frame.

## 5. Back buffer widget

The `wndBackBuf` is a 360×240-sized `ExWindow` back buffer widget with its own `ExCanvas`. Synthesize the result from another widget instead of directly showing it on the screen.

![When the back buffer button moves every 25 ms, the viewer requests an update, and the main window will synthesize the back buffer at that location at 75% opaque.](img/appdemo-03-01-back-buffer.svg)

Register member timer `backBufUpdater` in `WndMain::startFrames(WatchApp& app)` with Main Watch. `DemoAnimation::backDelayMs` is 1 ms and `motionPeriodMs` is 25 ms.

```cpp
backBufUpdater.init(&app, this, &WndMain::updateFrame);
backBufUpdater.start(DemoAnimation::backDelayMs, DemoAnimation::motionPeriodMs);
```

The main thread calculates the button’s horizontal position and the background offset every 25 ms. On the GUI thread, [presentFrame()](../../../../appdemo/src/view/wndmain.cpp) moves the button and calls `wndBackBuf.damage()` and `wndBackBuf.flush()`. In `onFlushBackBuf()`, only a successful `wndBackBuf.render()` triggers `wgtBackViewer.damage()`. When drawing the main window, `onDrawBackBuf()` positions the surface at the viewer’s current location and composites it with `AppCr::paint_with_alpha(.75)`. [AppCr](../../../../appcommon/appcr.h) aliases `Exgl` by default. With `CONF_CAIRO=y`, it wraps a Cairo context that draws into the same pixel buffer.

The 20 Hz of the character animation and 40 Hz of the back buffer are the frequency of calls calculated in the timer setting. The actual number of screen updates per second depends on the cost of drawing and the time it takes to process the event.

## 6. Modal dialogs

`WndMain` initializes `WgtSetup` and child widgets and pre-registers filters and handlers in the window. When `Setup` is pressed, [showModal()](../../../../appdemo/src/view/wgtsetup.cpp) registers the local control object with `gWatchGui.beginModal()` and attaches the dialog. Filter the remaining mouse messages in that window and continue to process input and drawing with `gWatchGui.runModal()`.

In this app, `exWatchDisp` points to `gWatchGui`. Only `gWatchGui` can enter a [modal loop](../../../refdoc/en/api/ExWatch.md#beginmodal). To open a dialog from the Main Watch, post the request with `gWatchGui.post()`. Other threads can reply or cancel with the registered handle.

Use `−` and `+` on the first tab, `TCP`, to adjust the target transfer rate and data size for [all four channels](../../../refdoc/en/app/appdemo.md#connect-4). [WgtPage1::onAdjust() and onKey()](../../../../appdemo/src/view/wgtsetup.cpp) both call `adjust()` to handle mouse and keyboard input. The terminal update timer keeps running in the modal loop. When the communication settings change, [WatchNet](../../../../appdemo/src/watchnet.h) suspends new requests on all four channels. Once all outstanding replies have been verified, [WgtChannels](../../../../appdemo/src/view/wgtchannels.cpp) sends `set` once. After the server replies with `SET tcp`, all four channels resume transmission with the new settings.

Press `F2` to open the [Stress Test](../../../refdoc/en/app/appdemo.md#stress-test) tab. While the test is `Off`, use `Tab` to move between fields and set the number of concurrent requests per channel, the target frame rate, and the number of translucent compositing passes. Press `F2 → End` to start the test, then `F1` to open the `TCP` tab. You can now raise the transfer rate to `Unlimited` and the payload size to 65,536 bytes. Press `F2 → Home` to stop the test and restore the previous rate and payload size. See [keyboard controls](../../../refdoc/en/app/appdemo-04.md#open-and-close-setup-from-the-keyboard) for the individual key bindings.

The top right close icons `×` and `Esc` pass `0x3f` to `gWatchGui.endModal()`. If a modal call is returned, hide the dialog and separate it from the tree. In the meantime, the test continues. The next time you open it, it reuses the same widget with a new handle, so the last tab and settings are retained.

Filters, handlers, and layout listeners are registered in the parent window even after the widget is separated. When cleaning up the widget, unregister from [WgtSetup::fini()](../../../../appdemo/src/view/wgtsetup.cpp) to `filter.unbind()`, `handler.unbind()` and `parentLayout.unbind()`.

## 7. Keyboard filters

Check `WM_KEYDOWN` and `VK_*` in [WndMain::onFilter()](../../../../appdemo/src/view/wndmain.cpp). The arrow keys and Tab move focus to `moveFocus()`, which references the app's navigation table, and Enter and Space send `Ex_CbActivate` to `invokeListener()` to the widget that received focus. If the configuration dialog is open, the filter in the dialog handles the key first. While [appcore Test Results](appdemo-01.md#button-actions) is displayed, close the resulting widget with Esc. If the exam is in progress, stop first. Press Esc on the main screen to call `ExQuitMainLoop()` and return `Ex_Halt`.

Filters and handlers are separate lists. In `onFilter()`'s test code, if the filter is called 20 times, it releases the handler with `mainHandler.unbind()`. On the 40th call, re-register with `tryAddHandlerCopy()` and return the number to 0. In this process, the list of filters currently circulating will not change.

## 8. Display output with LcdOut

`initBtn()` binds the button’s `drawFunc` to `WndMain::onDrawBtns`. On Linux, [run_window()](../../../../appdemo/src/appdemo.cpp) sets the main window’s `flushFunc` to `ExFlushFunc(&gLcdOut, &LcdOut::onFlush)`. [LcdOut::onFlush()](../../../../appdemo/src/lcdout.cpp) checks the final update region after `window->render(painted)` succeeds. It skips presentation if rendering fails or the update region is empty. Even an initially empty region can grow to include newly exposed pixels. The Cairo build follows these steps.

```text
ExRegion painted
  → window->render(painted)
  → skip the copy if painted.empty()
  → apply rotation and clip to painted.extent in Cairo
  → copy the window canvas to the XImage or memory-mapped framebuffer
```

If the default EXGL configuration lacks space to store the area, it retains the last finished frame. If the frame is drawn normally, `presenter.present()` takes the pixel buffer and `painted.extent` to get the output area. In X11, first check if the window is mapped to the screen. If there is no rotation and the boundary square of the final area is in the image, only that square, otherwise the entire image is sent once in `XPutImage()`. After `XFlush()`, we also call `onXeventSample()` so that there are no events left that have already passed from socket to Xlib buffer. [appdemo2, X11 Output](appdemo2-06.md) sends each square separately.

### Inspecting the updated region

When you press `Draw Trace` in the debug build, the color-changing border appears in the green area again. Press once more to remove the border. This is an example of moving [WndMain::onDrawTrap() and button callback](../../../../appdemo/src/view/wndmain.cpp) to an independent function. When you turn off markings, update the last border with `damage()`.

```cpp
#include <extk2.h>
#include <appcr.h>

static void drawTrap(void*, ExCanvas* canvas, const ExWgtRes*, const ExRegion* damage) {
    exgl_surface_flush(canvas->gc.crs);
    static int id = 0;
    static const uint32 color[] = { 0xff, 0xff00, 0xff0000, 0xffff,
                                    0xff00ff, 0xffff00, 0xffffff };
    for (int i = 0; i < damage->n_boxes; ++i) {
        ExBox box = damage->boxes[i];
        box.move(-canvas->origin.x, -canvas->origin.y);
        canvas->gc.drawBox(&box, color[id]);
    }
    exgl_surface_mark_dirty(canvas->gc.crs);
    id = (id + 1) % 7;
}

void toggleTrap(ExWindow& window) {
    if (!exDrawFuncTrap) {
        exDrawFuncTrap = ExDrawFunc(drawTrap, static_cast<void*>(nullptr));
    } else {
        exDrawFuncTrap = ExDrawFunc();
        window.damage();
    }
}
```

If the wide border continues to appear as small areas around the letter change, you can check the range of `damage` and the opaque area of the panel. `WndMain::onDrawBkgd()` precludes the area covered by the background image from `damage` and fills the remaining areas in solid color.

## 9. Console command handlers

### Dispatching commands with ExCallbackList

appdemo for Linux sends [Standard input and FIFO commands](../../../../appdemo/src/watch.cpp) from Main Watch to `gWatchGui.post()`. GUI thread calls `ExCallbackList`. Let's see which handler is called when you type in a line of `halt`.

```cpp
ExCallbackList cmdline_callback_list;

static uint32 cmdline_halt(void*, const int32* argc, const char** argv) {
    if (0 == exstrcmp(argv[0], "halt")) {
        gWatchGui.setHalt();
        return Ex_Break;            // handled
    }
    return Ex_Continue;             // pass to the next handler
}

cmdline_callback_list.add(cmdline_halt, static_cast<void*>(nullptr));
cmdline_callback_list.add(cmdline_dprint, static_cast<void*>(nullptr));
cmdline_callback_list.add(cmdline_window, static_cast<void*>(nullptr));
cmdline_callback_list.add(cmdline_coverage, static_cast<void*>(nullptr));

// Upon receiving one command line
cmdline_callback_list.invoke(&argc, &argv[0]);
```

The above example passes the function and data directly. [Real Apps](../../../../appdemo/src/appdemo.cpp) registers the four objects prepared in `gWatchGui.cbcmdline`. `cmdline_coverage` → `cmdline_window` → `cmdline_dprint` → `cmdline_halt` in order of priority When the last handler calls `gWatchGui.setHalt()`, the GUI loop ends. `Ex_Break` only stops touring the list of commands.

`ExCallbackList` receives two arguments as `const void*`. The actual types of `argc` and `argv` that are passed by the caller must be matched to each handler's argument.

### Counting widgets

When you type `enum` in Linux, the widget tree displays `enum: total … widgets` at the end. [cmdline_window()](../../../../appdemo/src/appdemo.cpp) passes the same `ExApp::mainWnd` to the start and end arguments of `ExWindow::enumBackToFront()`. `on_enum()` only counts the number of widgets including the main window by increasing `subtype` when receiving `Ex_CbEnumEnter`. After you check [Direction of widget tree](libex2-05.md#3-traversing-back-to-front-and-front-to-back), you can compare the output order of the two directions with the `List Widgets` button.

### Adding a command

On Linux, immediately after [`run_window(WatchGui& gui)`](../../../../appdemo/src/appdemo.cpp) registers an existing command, call `registerHello(cmdline_callback_list)` in the example below. This function counts the number of arguments, including the command name.

```cpp
#include <extk2.h>
#include <cstdio>
#include <cstring>

static uint32 hello(void*, const int32* argc, const char** argv) {
    if (*argc == 0 || std::strcmp(argv[0], "hello") != 0)
        return Ex_Continue;
    std::printf("hello, %d args\n", *argc);
    return Ex_Break;
}

void registerHello(ExCallbackList& commands) {
    commands.add(hello, static_cast<void*>(nullptr));
}
```

If you send `hello a b` immediately after registration, you will see `hello, 3 args`. Commands other than `hello` pass to the existing handler with `Ex_Continue`.
This example adds a callback outside the `gWatchGui.cbcmdline` array. When you exit, turn off `cmdline_callback_list.remove(ExCallback(hello, static_cast<void*>(nullptr)))` before verifying the remaining registrations in `WatchGui::runGui()`.

## 10. Starting your own app

1. On Linux, run `cp -R appdemo myapp` from `extk-1.2/` to copy the example. Append `myapp` to `SUBDIRS := libex2 libextk appdemo` in the [top-level Makefile](../../../../Makefile).
2. Change the first line of the rule that runs `make` in each subdirectory to `libex2 libextk appdemo appdemo2 apptetris appkodi appcai myapp:`. Add `myapp: libex2` on the line after `libextk: libex2` so the core builds first even in parallel builds.
3. Check that `make -n CONF_X11=y myapp` prints `make -C myapp all`, then run `make CONF_X11=y myapp`. On x86-64 Linux, the default EXGL debug build produces `out/dbg/myapp_x11_x64_exgl_a.bin`.
4. Clean up the example calls in `appdemo.cpp` and specify the configuration file name, FIFO path, screen and input device and resources to use.
5. Configure the widget and layout you need while maintaining the initialization order of `gWndMain->start(gWatchApp)` and the connection to `flushFunc`.
6. Long-term tasks such as communication and sensor processing run on a separate `ExWatch` and send the completed message to the GUI thread.

## Wrapping up

The buttons, panels, back buffer, and command handlers all use `libex2` widgets and callbacks. To keep the two-thread design, copy the patterns you need and preserve the initialization order in `gWndMain->start(gWatchApp)`.

This concludes the appdemo series. The next 11 articles explore appdemo2, which also uses widgets from libextk. Thank you for reading.

## References

- Source: [github.com/execunix/extk](https://github.com/execunix/extk)(`extk-1.2/appdemo/src/`)
- [[libex2-02] ExCallback design compared with Photon callbacks and Qt signals and slots](libex2-02.md)
- [[appdemo-02] Starting and stopping two threads](appdemo-02.md)
- License: MIT
