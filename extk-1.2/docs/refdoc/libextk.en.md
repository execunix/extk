# libextk change history

[한국어](libextk.md)

[API reference](en/api/README.md) · [Application index](en/app/README.md) · [Implementation notes](../../libex2/exux/workmemo.en.md)

## 2026-12-29 · Shared widgets, drawing, and message delivery

- The [integrated design](../devnote/en/22_Integrated_Design.md) pairs `<excu2.h>` with `libec2` for console apps and `<extk2.h>` with `libex2` for GUI apps. `libextk` provides the [shared widgets](../../libex2/exux/exux2.h) and the [builder runtime](../../libex2/exux/exbuilder.h). The sources, build rules, and tests are in [libex2/exux/](../../libex2/exux/).
- The [widget hierarchy](en/api/ClassHierarchy.md#libextk) follows `ExWidget` → `ExBasic` → `ExLabel` → `ExButton`. [ExLabel](en/api/ExButton.md#setsrc) manages `src` and `fit`. XML `<Image>` and `<Label>` create an `ExLabel`, and `<Button>` creates an `ExXmlButton`. After regenerating the files with the [builder](en/app/extkbldr.md#files), update the first argument of user handlers to `ExBasic&`.
- [ExEvCnt](en/api/ExEvCnt.md) accumulates signals across threads. [ExEvent](../../libex2/exux/excore.h) identifies the widget events `Click`, `Change`, `Press`, and `Release`. Only GUI builds provide [modal loops](en/api/ExWatch.md#beginmodal).
- The `u64` array in [ExMsg](en/api/ExMsg.md#exmsg) holds two 64-bit values. [ExMsgFifo](en/api/ExMsgFifo.md#post) reclaims slots for expired receivers. Calls to [ExPostMessage](en/api/Global.md#expostmessage) share a wakeup notification until the queue drains.
- Shared widgets draw with [EXGL](en/api/AppCr.md#exgl). Selecting `CONF_CAIRO=y` for [appdemo](en/app/appdemo.md#exgl) compiles `appcommon/appcr.cpp` into the app and links Cairo. [Draw callbacks](en/api/ExCallback.md#exdrawfunc) must never modify widgets.
- Public types and memory layouts have changed. Rebuild the libraries, generated sources, and apps with the same headers and settings.

## 2026-12-28 · Fixed storage and reply validation

- [ExWatch](en/api/ExWatch.md#init) accepts caller-owned I/O slots and queue storage. Configure the [post budget and timer check interval](en/api/ExWatch.md#post) independently. [ExTimer](en/api/ExTimer.md#startus) accepts relative delays and [absolute deadlines](en/api/ExTimer.md#startat) in microseconds.
- [appcore](en/app/appcore.md#outstanding-requests-and-deadlines) and [appdemo](en/app/appdemo.md#connect-4) share session and reply deadline checks. [Windows sockets](en/api/ExSocket.md#connect) recheck the selected read and write directions after an event mask change.
- [ExWidget](en/api/ExWidget.md#destroy) uses embedded links for destruction and reclamation. Callers can supply storage for [regions](en/api/ExRegion.md#exregion), [pixels](en/api/ExImage.md#init), [canvases](en/api/ExCanvas.md#init), and [font packs](en/app/appdemo.md#exgl).
- Existing initialization calls still work, but object layouts have changed. Rebuild libraries and applications with the same headers and settings. The [libec2 source SDK](../../libex2/SDK.en.md) explains how to build and test the core without a GUI.

## 2026-12-27 · Win32 message processing and execution of two demos

- [ExMsgFifo](en/api/ExMsgFifo.md#filter) and `ExPeekMessage()` keep the GUI thread’s `ExWatch` lock held while retrieving messages on Windows. Filtering input can reenter the window procedure, so [ExDialog](en/api/ExDialog.md) rechecks the dialog and window state after filtering.
- [appdemo](en/app/appdemo-01.md) and [appdemo2](en/app/appdemo2-01.md) prepare the environment and resources in `WatchApp::runApp()`. `WatchGui::runGui()` creates and destroys the windows. The main thread waits for the GUI thread to finish before releasing shared resources on the Main Watch.

## 2026-12-27 · Use the intrusive red-black tree for timer scheduling

- [ExWatch](en/api/ExWatch.md#gettick) schedules timers in a red-black tree whose links reside in each [ExTimer](en/api/ExTimer.md#start). With n timers, finding the earliest deadline takes O(1) time. Insertion and removal each take O(log n) time in the worst case. Timers with equal deadlines run in scheduling order.
- The public function signatures are unchanged. Because the layouts of `ExTimer` and `ExWatch` changed, rebuild `libex2`, `libextk`, and applications with the same headers and settings. [Development Note 18](../devnote/en/18_ExTimer_Intrusive_Red_Black_Tree.md) describes the implementation and measurements.

## 2026-12-26 · Modal control by watch

- Removed the global functions `ExBeginModal`, `ExRunModal`, `ExEndModal`, and `ExCancelModal`. Register a modal loop with [ExWatch::beginModal()](en/api/ExWatch.md#beginmodal). Call `runModal()`, `endModal()`, and `cancelModal()` on the same watch.
- Removed `ExModalBlock`, `ExModalUnblock`, `ExWatch::modalBlock`, and `ExWatch::modalUnblock`. Pass the handle to the callback by value and inspect `ExModalResult::end` and `ExModalResult::value` for the outcome.
- [ExDialog::exec](en/api/ExDialog.md#exec) takes the watch that runs the modal loop as its first argument. For example, `appdemo2` calls `exec(gWatchGui, &btn_ok)`. Rebuild libraries and applications with matching headers.

## 2026-12-24 · ExLink rename and stream·socket API

- Changed `ExConnection` to [ExLink](en/api/ExLink.md). `ExWidget::connect()` became [link()](en/api/ExWidget.md#link), `connected()` and `disconnect()` became [linked()](en/api/ExLink.md#linked) and [unlink()](en/api/ExLink.md#unlink), and `ExButton::connectGroup()` became [linkGroup()](en/api/ExButton.md#linkgroup).
- The connection and life management files are [exlink.h](../../libex2/excu/exlink.h) and [exlink.cpp](../../libex2/excu/exlink.cpp). Change the code that contains the individual headers to `#include <exlink.h>`. `ExLifetime` and `ExWeakLifetime` were reduced to [ExLife](en/api/ExLife.md) and [ExWeakLife](en/api/ExWeakLife.md).
- We changed the descriptor type `ExOsFd` that registers with `ExWatch` to `ExIoFd`, and added `ExIoFdNone`, which represents an unopened value.
- [ExStream](en/api/ExStream.md) and [ExSerial](en/api/ExSerial.md) handle pipes and serial ports. [ExSocket](en/api/ExSocket.md), [ExServer](en/api/ExServer.md), and [ExDatagram](en/api/ExDatagram.md) handle TCP, UDP, and local sockets. All perform nonblocking I/O on the watch thread and send events to a single receiver registered with [ExIoHandle::link()](en/api/ExIoHandle.md#link).
- `ExSerial`, `ExSocket`, and `ExDatagram` derive from `ExStream`, so one receiver taking an `ExStream*` can handle all three. Each `ExDatagram::write()` sends one datagram to the peer specified by [setPeer()](en/api/ExDatagram.md#setpeer). [exserial.h](../../libex2/excu/exserial.h) declares `ExSerial`.
- This version stored stream input in a fixed 64 KiB ring buffer (`tmemfifo`). The callback registered with [linkFramer()](en/api/ExStream.md#linkframer) determines the packet length. The stream delivers one `Readable` event per packet. `ExDatagram` frames packets within each datagram and drops input if no framer is present. `ExIoEvent` gained a `size` field.
- Windows gained support for streams and sockets. Files, pipes, and serial ports use overlapped I/O. Sockets register with the watch through `WSAEventSelect()`. Events match those on Linux. Use [getModel()](en/api/ExIoHandle.md#getmodel) to identify the I/O model. MinGW builds link `ws2_32`. The Windows build and runtime were unverified at the time of this change.
- Derived classes can replace the I/O procedure with [setIoProc()](en/api/ExIoHandle.md#derived-handles). The default `ExStream::onIo()` handles buffering through `onReady()` and `onOverlapped()`. `ExServer` uses `onAccept()`. Overriding the virtual `onIo()` function is deprecated.
- The wait procedure delivers `ExIoEvent::Timeout` if the handle transfers no data for the interval set by [setWaitTimeout()](en/api/ExIoHandle.md#setwaittimeout). Only actual reads or writes update the deadline. If the timer fires early, it reschedules itself for the remaining interval. Use `setWaitProc()` to replace the wait procedure.
- Added [ExGate](en/api/ExGate.md) for a single listener to [exlink.h](../../libex2/excu/exlink.h). Provides [block()](en/api/ExGate.md#block) and `unblock()` to block calls while maintaining connections. [ExGateOf](en/api/ExGate.md#exgateof) checks when compiling the type of callback, and also connects to a lambda that is tied to its lifetime. Lambda and generic functions are also accepted, and Lambda, which returns `bool` to prevent `true` from being interpreted as `Ex_Remove`, rejects it as a compilation error. [ExWeakLife](en/api/ExWeakLife.md#exweaklife) is implicitly converted from `ExLife`, so you can pass `ExLife` directly to where you receive the token. The receiver of `ExIoHandle` and the framer of `ExStream` use this. `ExSocket` adds [adopt()](en/api/ExSocket.md#adopt) to receive connected sockets.
- [ExHost](en/api/ExHost.md#input-gates)'s `onKey`, `onButton`, `onPointerDown`, `onCloseRequest`, `onFrame` and `onResize` have been changed from `std::function` to `ExGateOf` gates. Instead of `host.onKey = ...`, like `host.onKey.link(view.lifetime(), [&view](ExHost*, ExHostKey* e) { ... })`, it binds to the life of the receiver, and when the receiver disappears, the connection is automatically disconnected. The return value is passed to the output fields of the argument structure (`ExHostKey::consumed`, `ExHostClose::allow`). The return value of `onButton` is not used. `_main.cpp` in a previously created project should replace the `host.onResize` line with a new format. `ExHost` and `ExProjectView` added `lifetime()`.
- [ExTimer](en/api/ExTimer.md) manages the callback and receiver lifetime through an internal `ExGate`. Returning `Ex_Remove` stops repetition and preserves the connection. This change removed the protected `callback` member and increased the x86-64 object size from 136 B to 152 B at the time.
- Streams now report discarded data through [`ExIoEvent::Dropped`](en/api/ExIoHandle.md#exioevent). `size` gives the number of bytes discarded. `error` gives the reason — `EMSGSIZE` for a packet that cannot be completed, `EBADMSG` for an unframed tail in a datagram, `ENOMSG` for a datagram stream without a framer, or the OS error for a rejected queued datagram. Previously only `getError()` recorded the error.
- Inside a framer, inspect data with [peek()](en/api/ExStream.md#peek). Calls to `read()`, `readAll()`, and `skip()` fail with `EBUSY`. A call to `close()` takes effect after the framer returns.
- Added [ExIoFifo](en/api/ExIoFifo.md) for interprocess communication. It uses a POSIX FIFO on Linux and a named pipe on Windows, and serves as an example of a derived stream.
- Windows overlapped I/O's read and write progress logic to the [ExIoOverlap](en/api/ExIoOverlap.md) engine ([exoverlap.h](../../libex2/excu/exoverlap.h)). OS calls are handled by replaceable `Port`, so you can also test them on Linux with fake ports. If you reap the results of another task that ended in a write or read call outside of `ExStream`, set the event again when you start the next task. In this case, the watch could not wake up, causing the input or the next output to be delayed. Canceling a task only applies to two tasks in the stream itself.
- `tmemfifo` checks if the element type is trivially copyable or when compiling from any build. Previously, only debug build tested standard layouts. `at()` checks the range in the debug build.
- Class and function names have been changed, so rebuild your library and apps together. I also added new files to the Visual Studio project.

## 2026-12-20 · Korean and English Reference and Practice Example Update

- [Text Placement](en/api/ExTextLayout.md#shape) lists the platform-specific defaults and fixed width placement rules. [Hangul Jamo and NFC examples](en/api/ExTextLayout.md#check-hangul-and-nfc) examines the UTF-8 bytes boundary and normalization results of the original text.
- [Application manuals](en/app/README.md) and [EXTK.API Practice](../extk.api/intro/en/README.md) reflect build path, focus movement, input recording and screen update behavior.

## 2026-12-20 · apptetris Windows Project

- [Visual Studio 2022 and 2026 solutions](en/app/apptetris.md#build-and-run-on-windows) added the `apptetris` project. You can open game windows in x64 Debug and Release, or save the initial screen as PNG with `--snapshot`.

## 2026-12-20 · Set up text placement in Visual Studio

- The default configuration for Visual Studio 2022 and 2026 uses the built-in ICU and Cairo on Windows 10 version 1903 and later. With [HarfBuzz build options](../../appdemo2/README.en.md#building-on-windows), you can select the existing FreeType glyph placement. Linux, i.MX8 and MSYS2 continue to use HarfBuzz.

## 2026-12-20 · Prevent event handling and storage conflicts

- Fixed a pending event on Linux that would not be deleted or forwarded to the re-registered file descriptor. Windows updates the counter and signal of [ExEvCnt](en/api/ExEvCnt.md) together. Object size changes so you need to rebuild libraries and apps for Windows together.
- [The Builder](en/app/extkbldr.md) stops saving single-screen XML that you have changed or deleted externally. When you save a project, you also see broken links and overlapping paths. You can check the details in [Regression Test](../../libex2/exux/CHANGELOG.en.md).

## 2026-12-20 · X11 Window event and Cairo wrapper

- In [onXeventSample()](en/api/Global.md#onxeventsample), the [appdemo](en/app/appdemo.md) passes the key, the definitive character, the button, the wheel and the window state changes by window. In [Design](../../appdemo/SDD.en.md), you can check the Xlib queue and the screen update order.
- [AppCr](en/api/AppCr.md) complements surfaces, devices, patterns, glyphs, PNG streams and FreeType related wrappers. [Cairo Exam](../../libex2/exux/tests/cairo.cpp) and [X11 Test](../../libex2/exux/tests/x11/events.cpp) added. To reflect the structural layout changes, rebuild the core and app together.

## 2026-12-20 · Enter and display Hangul for Linux and Windows

- [Convert Text](en/api/ExIconv.md) and [Window Title](en/api/ExWindow.md#settitle) are handled at the core. Returns an error when reading invalid UTF-8 and XML characters, and supports font, images, and XML in Hangul path.
- [Common input methods](en/api/ExTextInput.md) distinguishes the combination, determination, and cancellation of XIM and Windows IME. Moved [the Heavens and the Earth](en/api/ExHangulInput.md) to the toolkit. In [appdemo2](en/app/appdemo2.md#description), `gkrry` becomes ‘school’ and `gkRy` becomes ‘under’.
- [One-line field](en/api/ExTextField.md) and [The Builder](en/app/extkbldr.md#open-and-search-text-files) search for [Find the letter boundary with ICU](en/api/ExTextLayout.md). Decomposition and completion Hangul with the same letter, move and delete, and preserve the original UTF-8 expression.
- Apps and builders for Windows use [Common make rules](../../mkcore/extk-win32.mk). [Test cases](../../libex2/exux/CHANGELOG.en.md) and [How to check by device](../../libex2/exux/workmemo.en.md#hangul-input-and-display).

## 2026-12-20 · ExTk Icons and Text Size

- We have applied the ExTk icon to the menus and windows of [The Builder](en/app/extkbldr.md#description) and modified the character encoding of the broken X11 window.
- [Text size keyboard shortcut](en/app/extkbldr.md#controls) allows you to resize the design tools and source body respectively and restore the defaults to `Ctrl+0`.

## 2026-12-20 · extkbldr Dark Style and Text Editor

- In [Left Toolbar](en/app/extkbldr.md#description), you can select File Explorer, Folder Search, widget palette, project settings and preview. Pressing the same icon again folds the view next to it.
- On Linux, when you open and save files or add resources, select folders and files from within the builder. [Text Editor](en/app/extkbldr.md#examples) displays line numbers and syntax highlighting in UTF-8 files. If you select a search result, it will be moved to the line and column.
- In [Storage and Validation](../../libex2/exux/workmemo.en.md#editor-and-file-saving), you can see how to prevent simultaneous editing and file replacement of the Design tab and the Text tab.

## 2026-12-20 · New screen with extkbldr widget palette

- 19 types can be placed in [Editor](en/app/extkbldr.md), including `ListView`, `Surface`, and `Dialog`. `+ Screen` creates a new screen, and when the window is low, you can change the palette page with arrows and wheels.
- The [gallery](../../extkbldr/ui/widgets.xml) shows [20 widgets](../../extkbldr/WIDGETS.md). The [toolkit class hierarchy](en/api/ClassHierarchy.md#libextk) and [C++ examples](../../libex2/exux/README.en.md#connecting-the-palette-to-c-widgets) map XML widgets to their C++ classes.

## 2026-12-20 · Core and Toolkit class hierarchy

- [the Core Layer](en/api/ClassHierarchy.md#libex2) and [Toolkit class hierarchy](en/api/ClassHierarchy.md#libextk) were added with [English Version](en/api/ClassHierarchy.md). In [C++17 examples](en/api/ClassHierarchy.md#examples), you can compare the base classes of `ExButton` and `ExXmlButton` on the same panel.
- In [Development notes](../devnote/en/README.md) we have compiled the update process, performance measurement examples and regression verification procedures for the current API and dedicated canvas.

## 2026-12-20 · Change connection and life management file names

- I changed the name of the connection and life management files to `exbind.h` and `exbind.cpp`. Change the code that contains the individual headers to `#include <exbind.h>`. The code that uses `<extk2.h>` and the public APIs in `ExConnection`, `ExLifetime`, and `ExWeakLifetime` remain.

## 2026-12-20 · ExWindow Full Screen Display

- With [ExWindow::showFullScreen()](en/api/ExWindow.md#showfullscreen), you can display a window full-screen from the start or switch existing windows. The hidden window will be displayed again with the same handle, and repeat calls will retain the entire screen.
- Use the full monitor area on Windows and the root window size on X11. fb0 uses the logical size specified in `ExApp::smSize`, otherwise it retains the existing logical resolution.
- [ExWindow::isFullScreen()](en/api/ExWindow.md#isfullscreen) returns the status of the request recorded in `ExWindow`. In X11, the window manager can handle resizing asynchronous. `ExWindow`'s internal state has been added, so build your library and apps back to the same header.

## 2026-12-20 · Buttons and button groups available from libextk

- I moved [ExButton](en/api/ExButton.md) to [exbutton.h](../../libex2/exux/exbutton.h) and [exbutton.cpp](../../libex2/exux/exbutton.cpp). Apps that use the button include [exux2.h](../../libex2/exux/exux2.h) and rebuild the library and apps together. The static linking order is `libextk` and `libex2`.
- [ExButtonGroup::addButton()](en/api/ExButtonGroup.md#addbutton) gets `ExButton*`. The [ExButton::connectGroup()](en/api/ExButton.md#linkgroup) maintains existing actions that connect only one group to a button.
- [Listener Connection Example](en/api/ExLink.md#examples) and [Focus Moving Example](en/api/ExFocusScope.md#examples) use `ExWidget`. Both examples can only be used with [extk2.h](../../libex2/extk/extk2.h) and `libex2`.

## 2026-12-20 · libex2 core API and source location unified

- [Moving focus](en/api/ExFocusScope.md), [Screen Coordinate Conversion](en/api/ExScreenTransform.md), [Connect the listener](en/api/ExLink.md) and [Lifecycle Management](en/api/ExLife.md) moved to `libex2/`. Use the `ex` prefix for implementation files and headers, and `Ex` prefix for public classes.
- [ExWidget::connect()](en/api/ExWidget.md#link) returns `ExConnection`. The regular receiver owns the `ExLifetime` and passes the [ExWeakLifetime](en/api/ExWeakLife.md) token to the listener, timer, and message.
- At the time, we added [connectGroup()](en/api/ExButton.md#linkgroup) to the button we moved to the core so that the button does not rely directly on group implementations. Use the existing [ExButtonGroup::addButton()](en/api/ExButtonGroup.md#addbutton) to register a button with a group.
- Apps that use only the default widget can be built with [extk2.h](../../libex2/extk/extk2.h) and `libex2`. Extensions such as [ExButtonGroup](en/api/ExButtonGroup.md) and [ExDialog](en/api/ExDialog.md) are provided by `libextk`. The class name and function signature have been changed, so rebuild the library and apps together.

## 2026-12-20 · appdemo2 animation and Windows support

- [Robot Animation](../../appdemo2/src/view/wgtpages.cpp) prepares the next frame with [ExSurface](en/api/ExSurface.md). The worker uses only the position and color copy. The GUI displays the prepared frame and draws the delayed frame directly.
- [Build for Windows](../../appdemo2/win32.mk) and [Regression tests](../../libex2/exux/tests/appdemo2/win32.cpp) added. Check the window's initial client size, resize, clear mouse capture, wheel coordinates, relink named pipes, and Hangul filenames.
- [Create Window](en/api/ExWindow.md#showwindow) distinguishes between the first display and the previous display state. Windows also preserves [Internal message](en/api/Global.md#expostmessage)'s coordinates and input cancel flag, and native input is treated as Unicode.
- [appdemo2](en/app/appdemo2.md) outputs the update region from Windows to GDI. Lock and replace configuration files, and protect existing files when recording and PNG are created.
- Standardized list view terminology and the order of tutorial steps, and documented [illustration, publication, and indexing guidelines](web/README.en.md).

## 2026-12-20 · C++ declaration and license unification

- Applied the [common copyright and license notice](../../libex2/extk/exwidget.h) to C/C++ sources and headers in the libraries and apps. Retained third-party notices.
- In [The widget tree](../../libex2/extk/exwidget.h) and [Toolkit widget](../../libex2/exux/exbasic.h), it is a read-only object that allows viewing of children, siblings, IDs, widgets, and selected radio buttons.
- The exception specifications for coordinate calculations and status lookups have been compiled. The combo box and popup pass an exception to the caller if the listener enrollment fails during creation. [Verification Code](../../libex2/exux/tests/test.cpp) verifies read-only return types and exception specifications.
- `const`, `noexcept`, and `override` are reflected in the Korean-English function signature connected to [API index](en/api/README.md). build again apps and libraries using the changed C++ member function with the same header.

## 2026-12-20 · Rendering and Frame Transfer

- [ExRender](en/api/ExRender.md) recalculates occlusion from front to back when sibling order or placement changes. A dedicated canvas tracks the region to draw separately from the region to copy to its parent. Existing `render4MT()` entry points use the same GUI thread path.
- Added [ExSurface](en/api/ExSurface.md). Adopts one of the most recent frames completed by the worker in the GUI. [EGL·GLES Composite Test](../../libex2/exux/tests/gles/composite.cpp) builds as a star target.
- In [appdemo2](en/app/appdemo2.md), I registered the title bar and the opaque part of the panel. `dp msg` and `dp cbtrk` can track messages and callbacks. The widget path passes up to 255 bytes, and copies the font and the example image together when installing.
- In [Build settings](../../mkcore/config.mk), we have unified the dependency path of build and sub-Make calls directly. We've added members to `ExCanvas`, so you can rebuild your library and the apps you're using.

## 2026-12-20 · API and App Example Enhancements

- We added the expected results of the schematics and examples that explain the behavior to the 23 elements of [API reference](en/api/README.md#examples). [Button Placement Example](examples/buttons.cpp) stores two sized PNGs. The [7 basic API examples](en/api/README.md#run-standalone-examples) can be extracted from the document and built right away.
- In [Application manuals](en/app/README.md), we added a panel display, a list selection before and after, a fixed seed game screen, a builder callback, and a temperature setting screen, and recorded the reproducibility procedure.

## 2026-12-20 · Executable file name by link type

- `_a` is attached to the executable of apps and tools that statically link to `libex2`. No separate suffixes are attached to the shared link. The library file name remains the same.
- [appdemo2](../../appdemo2/Makefile) makes `appdemo2_fb0_a64_a.bin` from MX8 as the default build, and build with `LINK_LIBEX2_AR=n` to make `appdemo2_fb0_a64.bin`. Both methods use the same object.

## 2026-12-20 · MX8 Cross build

- Cross-build criteria are set to i.MX8 (AArch64, `CONF_SDK=MX8`). The host build does not specify the SDK as it used to.

## 2026-12-19 · Debug and release build path separation

- In [config.mk](../../mkcore/config.mk), the basic build uses `out/dbg/`, `make release` and `RELEASE_BUILD=y` build uses `out/rel/`.
- Removed the release-only suffix to unify object directories, executables, and library names in both configurations. For example, an X11 x64 build creates `out/dbg/libextk_x11_x64.a` and `out/rel/libextk_x11_x64.a`, respectively.
- [Makefile created by the builder](../../extkbldr/src/projectgen.cpp) and run/deploy scripts changed to find the appropriate directory for the configuration. If `OUTDIR` is specified, the route is preferred.

## 2026-12-19 · Start Development

We started with `libextk`.
[The first version](../../libex2/exux/exbuilder.h) is `EXLIBVER 0x20261219`.

| Component | Responsibilities | Public header |
| --- | --- | --- |
| [libex2](../../libex2/) | Convert screen coordinates with default widget, window, event, timer, focus | [extk2.h](../../libex2/extk/extk2.h) |
| [libextk](../../libex2/exux/README.en.md) | Button and button group, layout, list view, dialog, text input and resource management | [exux2.h](../../libex2/exux/exux2.h) |
| Builder Runtime | Load XML screens and projects, generate C++ code, manage windows and output PNG | [exbuilder.h](../../libex2/exux/exbuilder.h) |

At the start of development, [extkbldr](en/app/extkbldr.md) supported screen editing, previewing and code generation with 17 standard widgets.
[appdemo](en/app/appdemo.md) handles default widgets and events, [appdemo2](en/app/appdemo2.md) lists and configuration dialogs, and [apptetris](en/app/apptetris.md) uses window resizing and timer.

[Build and test](../../libex2/exux/README.en.md#building-and-testing) · [Regression test](../../libex2/exux/CHANGELOG.en.md#regression-tests)
