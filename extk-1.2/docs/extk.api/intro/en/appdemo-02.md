# [appdemo-02] Starting and stopping two threads

[한국어](../appdemo-02.md)

[All articles](README.md) · Article 16 · [Board (Korean)](https://api.execunix.net/board/bbs/board.php?bo_table=free&wr_id=16) · [Blog (Korean)](https://www.execunix.net/2026/12/appdemo2-api-07.html) · [Previous article](appdemo-01.md) · [Next article](appdemo-03.md)

## Overview

Type `enum` in a Linux terminal. The main thread reads the command and the GUI thread executes it to print the widget tree. Type `halt` and the GUI thread cleans up the windows before the main thread saves the settings and exits. This article traces the work of both threads from startup to shutdown. Pressing `Connect 4` starts one additional worker thread for communication.

For build instructions and controls, see [Using the appdemo example](appdemo-01.md). For details on the `ExWatch` loop and locking, see [ExWatch event loops and synchronization on Windows and Linux](libex2-03.md).

**Key points**

- The main thread handles shared I/O and animation calculations. The GUI thread handles window input and drawing.
- The main thread passes the command buffer to `gWatchGui.post()` and waits for the GUI thread to finish processing it before reading another command from the same source.
- The GUI thread cleans up the windows and display devices and exits. The main thread then releases shared I/O and other resources.

**Contents**

1. [Source layout](#1-source-layout)
2. [Responsibilities of each thread](#2-responsibilities-of-each-thread)
3. [Startup sequence](#3-startup-sequence)
4. [What each platform monitors](#4-what-each-platform-monitors)
5. [Forwarding commands and resuming input monitoring](#5-forwarding-commands-and-resuming-input-monitoring)
6. [Shutdown sequence](#6-shutdown-sequence)

## 1. Source layout

| appdemo Base Route | Role |
| --- | --- |
| `src/appdemo.cpp` | `main()` and `wWinMain()`, `WatchApp::runApp()` and `WatchGui::runGui()` start and end order, signal handling, console commands, callback API test code |
| `src/watch.h`, `src/watch.cpp` | Two watches with common I/O and GUI input, FIFO with screen device and command, separate test watch |
| `src/lcdout.cpp` | `flushFunc` to copy windows canvas to real screen (X11 XImage or fb0) |
| `src/env.cpp` | `ex2demo.ini` Read and Save |
| `src/res.cpp` | font, color, image, string resource |
| `src/wdmgr.cpp` | timer to update `/dev/watchdog` every 1 second |
| `src/message.h` | App-only `WM_COMMAND` command number |
| `src/tools.cpp` | Auxiliary Functions |
| [`src/coretest.cpp`](../../../../appdemo/src/coretest.cpp) | Launches `appcore`, sends commands on stdin, reads test results, the port number, and settings from stdout, and checks for child process termination. |
| [`src/coreclient.h`](../../../../appdemo/src/coreclient.h) | Sends TCP requests, validates responses, and records recent replies. |
| [`src/watchnet.h`](../../../../appdemo/src/watchnet.h) | Monitors four TCP sockets and updates transmission settings on the worker thread started by `Connect 4`. |
| `src/view/wndmain.cpp` | widget layout, button, drag, animation, back buffer, keyboard filter in the main window |
| [`src/view/wndtitle.cpp`](../../../../appdemo/src/view/wndtitle.cpp) | On Windows and X11, drag the title widget to move the main window or double-click it to toggle the title bar and borders. |
| `src/view/wgtmenu.cpp` | Menu bar and popup menu widget |
| [`src/view/wgtsetup.cpp`](../../../../appdemo/src/view/wgtsetup.cpp) | The modal settings dialog. Its first tab, `TCP`, controls the target rate and payload size. |
| [`src/view/wgtcoretest.cpp`](../../../../appdemo/src/view/wgtcoretest.cpp) | A nonmodal widget that displays individual appcore test results and totals. |
| [`src/view/wgtchannels.cpp`](../../../../appdemo/src/view/wgtchannels.cpp) | Starts and stops one server and `WatchNet`, lays out the terminals, and updates each channel's display. |
| `src/view/wndtest.cpp` | Second window example |
| `res/` | Nanum fonts and images |

## 2. Responsibilities of each thread

![The main thread reads commands and computes animation values. The GUI thread executes commands and draws the screen. With Connect 4 enabled, WatchNet monitors four TCP sockets and the GUI thread updates the terminals.](img/appdemo-02-01-watch-threads.svg)

In GUI mode, [WatchApp and WatchGui](../../../../appdemo/src/watch.h) run on the main and GUI threads, respectively. The Main Watch on the main thread is `gWatchApp`. On the GUI thread started by `ExApp::runGui()`, `gWatchGui` handles widget callbacks and drawing.

| Watch | Thread | Responsibilities |
| --- | --- | --- |
| `gWatchApp` (Main) | Main thread | TCP communication for the title widget with the server specified by `APPDEMO_CORE`, `timerTest`, animation calculations for text, the menu background, the back buffer, and the left panel, stdin, FIFO, and watchdog on Linux, and events and directory change notifications on Windows |
| `gWatchGui` (Gui) | GUI thread | Window messages, X11 or touch input, command execution, widget callbacks, animation updates, drawing, `appcore` process management, and terminal updates |
| `gWatchDev`, `gWatchMap` (Dev, Map) | Two worker threads used only in the Linux [watch test](../../../refdoc/en/app/appdemo.md#watch-pilot) | Split eight inputs between the workers to test response delivery. |
| `gWatchNet` (Net) | One worker thread started by `Connect 4` | Registers four sockets with `IoMux`, sends requests on each channel, and validates responses. |

The GUI thread uses [CoreTest](../../../../appdemo/src/coretest.cpp) to start `appcore` without arguments. It connects dedicated pipes to each child's stdin and stdout. When you press [Run appcore](../../../refdoc/en/app/appdemo.md#run-appcore), the GUI thread writes a single `selftest` line, closes the write end of the pipe, and reads the test results from the child's stdout.

When you press [Connect 4](../../../refdoc/en/app/appdemo.md#connect-4), the GUI thread launches one `appcore` process and sends `tcp listen 0`. It reads the port number from `READY tcp <port>`, sends the settings with `set`, and checks the `SET tcp` acknowledgment. On the `appdemo` side, [WatchNet](../../../../appdemo/src/watchnet.h) connects four [CoreClient](../../../../appdemo/src/coreclient.h) instances to that server port. On the `appcore` side, one `WatchNet` handles all four accepted sockets.

The GUI thread refreshes the terminals with a [33 ms timer](../../../../appdemo/src/view/wgtchannels.cpp) in normal mode or at the target frame rate during a [load test](../../../refdoc/en/app/appdemo.md#stress-test). With a single lock acquisition, [WatchNet::syncChannels()](../../../../appdemo/src/watchnet.h) passes the shared settings to all four channels and copies the response history. On the worker thread, `applyChannels()` applies the settings to the TCP clients. The GUI thread releases the lock before handling pipe I/O and drawing.

Each [`WatchNet::Storage`](../../../../appdemo/src/watchnet.h) contains watch storage, separate input and output rings for each channel, and one frame shared by the four clients. The worker services the clients in turn. A socket copies unsent bytes into its own ring before the next client reuses the frame. On a settings change, `pauseStatus()` stops new requests and waits for all four channels to verify their replies. If a request cannot be verified, disconnect and reconnect before changing settings.

When you press `Disconnect`, `WatchNet` closes all four sockets and its worker thread exits. The main and GUI threads continue running. See the [four-channel architecture diagram](../../../refdoc/en/app/appdemo.md#four-channel-architecture) and the [configuration example](appcore-04.md#62-connecting-four-channels-and-changing-their-settings) for control commands and responses.

### 2.1. Startup and shutdown hooks in the watch test

If you specify `--watch-pilot` or `--watch-pilot-batch` on Linux, [main()](../../../../appdemo/src/appdemo.cpp) starts two worker threads on [WatchPilot::init()](../../../../appdemo/src/watchpilot.h) without starting the GUI. Since the type of `worker.watch` is `ExWatch*`, `worker.watch->init(16)` calls `ExWatch::init()` on both watches. Both worker threads use a default hook.

When the worker thread requires a separate preparation and cleaning procedure, you can register a hook like [WatchDev::init()](../../../../appdemo/src/watch.h). Below is the function body that runs when `gWatchDev.init()` is called directly.

```cpp
hookStartup = ExHookProc(this, &WatchDev::startup);
hookProcess = ExHookProc(this, &WatchDev::process);
hookCleanup = ExHookProc(this, &WatchDev::cleanup);
return ExWatch::init(16UL, 32U*1024U*1024UL);
```

[ExWatch::proc()](../../../../libex2/excu/exwatch.cpp) calls start, process, and end hooks in worker thread. [WatchDev::process()](../../../../appdemo/src/watch.cpp) calls `ExWatch::process()`, so you can use the default event loop just by changing the preparation and cleanup process.

## 3. Startup sequence

In GUI mode on Linux, [main()](../../../../appdemo/src/appdemo.cpp) designates Main Watch as `ExApp::init()` and calls `gWatchApp.runApp()`. When the main thread prepares the environment and resources and calls `ExApp::runGui()`, `gWatchGui.runGui()` runs in the new GUI thread.

```text
Main  ExApp::init(&gWatchApp, argc, argv) → gWatchApp.runApp()
        → poly_test(), init_signal(), gWatchApp.init(16U, 0U)
        → initEnv(), initRes(), gWatchApp.startup() → ExApp::runGui(gWatchGui, …)
Gui   gWatchGui.runGui() → run_window(*this)
        → gWatchGui.startup(), gLcdOut.init()
        → register the command handler in cmdline_callback_list
        → create WndMain and bind LcdOut::onFlush to flushFunc
        → gWndMain->start(gWatchApp), gWndMain->flush(), ExMainLoop()
```

If `initEnv()` or `initRes()` fails, the GUI thread will not start. If both functions are successful, `gWatchApp.startup()` prepares standard input, command FIFO and timer. The GUI thread opens the screen device in `gWatchGui.startup()` and prepares the output surface in `gLcdOut.init()`. When both steps are complete, set `gWatchGui.ready` to `true`.

The main thread calls `ExApp::runGui()` without holding the lock of Main Watch. The GUI thread grabs the lock of `gWatchGui` and enters `WatchGui::runGui()`.

### 3.1. Linux watchdog refresh timer

[WatchApp::startup()](../../../../appdemo/src/watch.cpp) calls `gWatchdog.init()` on Linux. If [Watchdog::init()](../../../../appdemo/src/wdmgr.cpp) opens `/dev/watchdog` and succeeds in setting the device's timeout with `WDIOC_SETTIMEOUT`, register the timer with Main Watch in the following two lines:

```cpp
wdtimer.init(exWatchMain, this, &Watchdog::on_alive);
wdtimer.start(1000U, 1000U);
```

Every second after 1 second, `on_alive()` calls `keep()` to send `WDIOC_KEEPALIVE` to the device. On a development PC without watchdog, continue initializing the rest of the app without starting timer.

## 4. What each platform monitors

[ioAdd()](../../../../libex2/excu/exwatch.h) monitors file descriptors (fd) on Linux and handles (`HANDLE`) on Windows. `appdemo` registers a callback to the thread's watch to process the input as below.

| Environment and Input | Register to watch | Processing Function |
| --- | --- | --- |
| Connect X11 to Linux | `gWatchGui` | `onX11()` |
| Touch devices in the framebuffer configuration on Linux | `gWatchGui` | `on_ev2dev()` |
| Linux [Standard input and command FIFO](#5-forwarding-commands-and-resuming-input-monitoring) | `gWatchApp` | `on_cmdline()` |
| Notification of events and directory changes in Windows | `gWatchApp` | `onWakeEvent()`, `onStorageEvent()` |

### 4.1. X11 connections and touch devices on Linux

X11 input is **GUI thread**. `WatchGui::startup()` connects to the X server with `ExApp::initX11(this)`, then registers `x11Handler` with the `ioAdd()` connection file descriptor. [WatchGui::onX11()](../../../../appdemo/src/watch.cpp) calls `onXeventSample()`.

```cpp
#ifdef CONF_X11
if (!ExApp::initX11(this) ||
    !ioAdd(x11Handler, ConnectionNumber(ExApp::x11.display))) {
    return false;
}
#endif
```

Events that Xlib has already read may remain without a new signal in the connection fd. [LcdOut::onFlush()](../../../../appdemo/src/lcdout.cpp) calls `onXeventSample(exWatchDisp, nullptr)` to check buffers even when update region is empty.

In the framebuffer configuration, `WatchGui::startup()` opens `/dev/input/event2` and checks the coordinate axis range of the touch device. If you can't read the general coordinate axis, check the multi-touch coordinate axis. If one pair of the coordinates axis is valid, register `inputHandler` and then process the input in `WatchGui::on_ev2dev()`.

```cpp
ev2dev_fd = open(EV2DEV_NAME, O_RDONLY | O_NONBLOCK);
if (ev2dev_fd < 0) return false;
struct input_absinfo x{}, y{};
const auto readAxes = [&](int axisX, int axisY) {
    return ioctl(ev2dev_fd, EVIOCGABS(axisX), &x) == 0 &&
           ioctl(ev2dev_fd, EVIOCGABS(axisY), &y) == 0 &&
           x.maximum > x.minimum && y.maximum > y.minimum;
};
if (!readAxes(ABS_X, ABS_Y) && !readAxes(ABS_MT_POSITION_X, ABS_MT_POSITION_Y))
    return false;
env.abs_x_min = x.minimum;
env.abs_x_max = x.maximum;
env.abs_y_min = y.minimum;
env.abs_y_max = y.maximum;
if (!ioAdd(inputHandler, ev2dev_fd)) return false;
```

### 4.2. Events and directory change notifications on Windows

When you run `appdemo` as a debug build on Windows, it displays `hWakeupNoti signaled...` in Visual Studio's debug output approximately every 5 seconds. If you create a directory or rename it to the current drive, you can also see `hStorageNoti root fs changed...`.

[`WatchApp::initIomux()`](../../../../appdemo/src/watch.cpp) is a Windows I/O example called by `startup()`. One second later, `launchInput()` registers the auto reset event and directory change notification to Main Watch. `signalInput()` mimics an external signal with `SetEvent()` every five times that the 1-second cycle timer is called.

```cpp
void WatchApp::initIomux()
{
    launchInputTimer.init(this, this, &WatchApp::launchInput);
    launchInputTimer.start(1000U);
}

uint32 WatchApp::launchInput(ExTimer*, ExCbInfo*)
{
    dprint("launchInputTimer: %" PRIu64 "\n", getTick());
    wakeEvent = CreateEventW(nullptr, FALSE, FALSE, L"AppDemo");
    if (wakeEvent) {
        if (ioAdd(wakeHandler, wakeEvent)) {
            signalInputTimer.init(this, this, &WatchApp::signalInput);
            signalInputTimer.u32[0] = 0U;
            signalInputTimer.start(1U, 1000U);
        } else {
            (void)CloseHandle(wakeEvent);
            wakeEvent = nullptr;
        }
    }

    storageEvent = FindFirstChangeNotificationW(L"\\", TRUE, FILE_NOTIFY_CHANGE_DIR_NAME);
    if (storageEvent != INVALID_HANDLE_VALUE && !ioAdd(storageHandler, storageEvent)) {
        (void)FindCloseChangeNotification(storageEvent);
        storageEvent = INVALID_HANDLE_VALUE;
    }
    return Ex_Continue;
}

uint32 WatchApp::signalInput(ExTimer* timer, ExCbInfo*)
{
    if (++timer->u32[0] % 5U == 0U) (void)SetEvent(wakeEvent);
    return Ex_Continue;
}

uint32 WatchApp::onWakeEvent(ExWatch*, const epoll_event*)
{
    dprint("hWakeupNoti signaled...\n");
    return Ex_Continue;
}

uint32 WatchApp::onStorageEvent(ExWatch*, const epoll_event*)
{
    dprint("hStorageNoti root fs changed...\n");
    return FindNextChangeNotification(storageEvent) ? Ex_Continue : Ex_Remove;
}
```

`ioAdd()` keeps the address of the callback, so it uses `wakeHandler` and `storageHandler` as members of [`WatchApp`](../../../../appdemo/src/watch.h). When you are notified of a directory change, `FindNextChangeNotification()` requests the following notification. On exit, `finiIomux()` cleans up the two timer, unmonitors them with `ioDel()`, and then closes each handle with `CloseHandle()` and `FindCloseChangeNotification()`.

## 5. Forwarding commands and resuming input monitoring

On Linux, `WatchApp::startup()` prepares the command FIFO with `open_fifo()`. [WatchApp::startCommands()](../../../../appdemo/src/watch.cpp) initializes the transfer queue in both directions and registers the same callback in standard input and open FIFO. `on_cmdline()` determines which input to read with `ev->data.fd`.

```cpp
void WatchApp::startCommands(int terminalFd, int fifoFd)
{
    deliveries.init(*this, gWatchGui, delivery);
    acknowledgments.init(gWatchGui, *this, rearm);
    terminal.fd = terminalFd;
    fifo.fd = fifoFd;
    (void)ioAdd(commandHandler, terminal.fd, EPOLLIN);
    if (fifo.fd >= 0 && !ioAdd(commandHandler, fifo.fd, EPOLLIN)) fini_fifo();
}

uint32 WatchApp::on_cmdline(ExWatch*, const epoll_event* ev)
{
    CommandInput& input = ev->data.fd == fifo.fd ? fifo : terminal;
    const ssize_t n = read(input.fd, input.bytes, sizeof(input.bytes) - 1U);
    if (n < 0) {
        if (errno == EINTR || errno == EAGAIN) return Ex_Continue;
        return Ex_Remove;
    }
    input.size = static_cast<size_t>(n);
    input.bytes[n] = '\0';
    deliveries.send(input);
    return Ex_Remove;
}
```

On the main thread, `deliveries.send(input)` uses `gWatchGui.post()` to request processing on the GUI thread. Since `post()` passes the buffer address, the main thread temporarily unregisters the input with `Ex_Remove`. After the GUI callback posts completion, `WatchApp::resume()` registers the input again on the main thread. In either direction, if the destination queue is full, a timer on the sender retries pending posts in order every 1 ms. At end of input, the last command runs and the input remains unregistered.

The process by which two inputs share one command record can be verified in [appdemo Code Description 06 episodes](../../../refdoc/en/app/appdemo-06.md).

## 6. Shutdown sequence

After the GUI loop is over, the GUI thread releases the animation timer with `gWndMain->stopFrames()`. Call `destroy()` on the main window, then clean up the lag target with `ExApp::collect()` and release `gWndMain`. When you clean up the command callback and touch history, output surface and screen device, `gWatchGui.runGui()` is returned. After the GUI thread ends, the main thread cleans up the common I/O and timer with `gWatchApp.cleanup()` and releases the resource with `finiRes()`. Only calls `saveEnv()` and `sync()` when `gWatchGui.ready` is `true`. Finally, we call `gWatchApp.fini()` and `ExApp::fini(retCode)`.

```text
Gui   ExMainLoop() returns
        → gWndMain->stopFrames(), destroy windows, ExApp::collect(), release gWndMain
        → unregister the command callback, stopTouchRecord()
        → gLcdOut.fini(), gWatchGui.cleanup()
        → gWatchGui.runGui() returns
Main  process() on the Main Watch ends
        → wait for the GUI thread to exit, then return from ExApp::runGui()
        → gWatchApp.cleanup() releases input monitoring, the FIFO, and the watchdog
        → finiRes(), saveEnv(), sync()
        → gWatchApp.runApp() returns after gWatchApp.fini()
        → ExApp::fini(retCode)
```

The sequence above shows what happens when `halt` ends the GUI loop on Linux. If `gWatchGui.startup()` or `gLcdOut.init()` fails, the main thread skips `saveEnv()` and `sync()`. In builds with `LOG_BACKTRACE` enabled, `exWatchMain->setHalt()` wakes the main thread on `SIGTERM`. Once the main thread releases the lock, [ExApp::runGui()](../../../../libex2/extk/exapp.cpp) asks the GUI thread to stop and waits for it to exit.

## Wrapping up

The two threads exchange commands and completion notifications using `post()`. The GUI can continue processing input and drawing even when only part of a line has arrived on stdin. At shutdown, the GUI thread that created the windows cleans them up first, so the main thread can then release shared resources.

The next article explores patterns you can reuse from [appdemo's widgets and command handlers](appdemo-03.md). Thank you for reading.

## References

- Source: [github.com/execunix/extk](https://github.com/execunix/extk)(`extk-1.2/appdemo/src/appdemo.cpp`,`watch.h`,`watch.cpp`)
- [[appdemo-01] Using the appdemo example (extk 1.2)](appdemo-01.md)
- [[libex2-03] ExWatch event loops and synchronization on Windows and Linux](libex2-03.md)
- License: MIT
