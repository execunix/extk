# libextk change history

[한국어](libextk.md)

[API reference](en/api/README.md) · [Application index](en/app/README.md) · [Implementation notes](../../libextk/workmemo.en.md)

## 2026-12-27 · Win32 message processing and execution of two demos

- [ExMsgFifo](en/api/ExMsgFifo.md#filter) and `ExPeekMessage()` keep the `ExWatch` lock of the GUI thread obtained by the caller when ejecting the message from Windows. [EtDialog](en/api/EtDialog.md) checks the status of the dialog and window after the window procedure completes the input filtering that can be called back.
- [appdemo](en/app/appdemo-01.md) and [appdemo2](en/app/appdemo2-01.md) prepare the environment and resources in `WatchApp::runApp()`. Create and destroy windows in `WatchGui::runGui()`. The main thread waits for the GUI thread to finish and then releases the public resource from Main Watch.

## 2026-12-27 · Use the intrusive red-black tree for timer scheduling

- [ExWatch](en/api/ExWatch.md#gettick) forms a red-black tree with a link inside [ExTimer](en/api/ExTimer.md#start). The earliest expiration time lookup is O(1) when the scheduled timer is n, and the worst case O(log n) for insertion and deletion, respectively. If the expiration time is the same, run it in the scheduled order.
- The public function's signature remains the same, and the memory layout of `ExTimer` and `ExWatch` is different. Rebuild `libex2`, `libextk` and apps with the same header and settings. You can see the implementation and measurement results in [Development Note 18](../devnote/en/18_ExTimer_Intrusive_Red_Black_Tree.md).

## 2026-12-26 · Modal control by watch

- Removed `ExBeginModal`, `ExRunModal`, `ExEndModal`, and `ExCancelModal` global functions. To register a modal loop, call `beginModal()` in [ExWatch](en/api/ExWatch.md#beginmodal). For execution, termination, and cancellation, use the same `ExWatch`, `runModal()`, `endModal()`, and `cancelModal()`.
- `ExModalBlock` and `ExModalUnblock`, `ExWatch::modalBlock` and `ExWatch::modalUnblock` are removed. The callback copies and passes the handle. The response is checked with `end` and `value` in `ExModalResult`.
- [EtDialog::exec](en/api/EtDialog.md#exec) receives a watch to run a modal loop with the first argument. Currently, `appdemo2` calls `exec(gWatchGui, &btn_ok)`. Build libraries and apps all back to the same header.

## 2026-12-24 · ExLink rename and stream·socket API

- Changed `ExConnection` to [ExLink](en/api/ExLink.md). `ExWidget::connect()` became [link()](en/api/ExWidget.md#link), `connected()` and `disconnect()` became [linked()](en/api/ExLink.md#linked) and [unlink()](en/api/ExLink.md#unlink), and `EtButton::connectGroup()` became [linkGroup()](en/api/EtButton.md#linkgroup).
- The connection and life management files are [exlink.h](../../libex2/exlink.h) and [exlink.cpp](../../libex2/exlink.cpp). Change the code that contains the individual headers to `#include <exlink.h>`. `ExLifetime` and `ExWeakLifetime` were reduced to [ExLife](en/api/ExLife.md) and [ExWeakLife](en/api/ExWeakLife.md).
- We changed the descriptor type `ExOsFd` that registers with `ExWatch` to `ExIoFd`, and added `ExIoFdNone`, which represents an unopened value.
- Handles pipes and serial ports with [ExStream](en/api/ExStream.md) and [ExSerial](en/api/ExSerial.md), and TCP, UDP, and local sockets with [ExSocket](en/api/ExSocket.md), [ExServer](en/api/ExServer.md), and [ExDatagram](en/api/ExDatagram.md) as non-blocking in the thread of the watch. The event is passed to one receiver connected to [ExIoHandle::link()](en/api/ExIoHandle.md#link).
- `ExSerial`, `ExSocket`, and `ExDatagram` all inherit from `ExStream`, so you can handle them with one receiver that receives `ExStream*`. `ExDatagram` sends a datagram every `write()` to the opponent designated as [setPeer()](en/api/ExDatagram.md#setpeer). `ExSerial` is declared in [exserial.h](../../libex2/exserial.h).
- Stream inputs are stored in a 64 KiB fixed ring buffer (`tmemfifo`). When callback connected to [linkFramer()](en/api/ExStream.md#linkframer) calculates the packet length, it delivers `Readable` per packet. `ExDatagram` divides packets directly into datagrams, and if there is no framer, the input is dropped. `ExIoEvent` added `size`.
- Windows also works with streams and sockets. Files, pipes, and serial ports are overlapped I/O, sockets are registered to watch with `WSAEventSelect()`, and events are the same as Linux. The handle is checked with [getModel()](en/api/ExIoHandle.md#getmodel). MinGW build links `ws2_32`. Windows code has not yet been built or run on Windows.
- The input/output procedure that watch calls can be changed to [setIoProc()](en/api/ExIoHandle.md#derived-handles) by the derived class. `ExStream`'s basic procedure `onIo()` buffers with `onReady()` and `onOverlapped()`, while `ExServer` uses `onAccept()`. The virtual function `onIo()` override is deprecated.
- If there is no event on the watch for the time specified by [setWaitTimeout()](en/api/ExIoHandle.md#setwaittimeout), the wait procedure passes `ExIoEvent::Timeout`. In fact, only when you read or write the data is counted again, the transmission only records the deadline, and the timer is locked back as long as it remains when it wakes up before the deadline. You can change the standby procedure with `setWaitProc()`.
- Added [ExGate](en/api/ExGate.md) for a single listener to [exlink.h](../../libex2/exlink.h). Provides [block()](en/api/ExGate.md#block) and `unblock()` to block calls while maintaining connections. [ExGateOf](en/api/ExGate.md#exgateof) checks when compiling the type of callback, and also connects to a lambda that is tied to its lifetime. Lambda and generic functions are also accepted, and Lambda, which returns `bool` to prevent `true` from being interpreted as `Ex_Remove`, rejects it as a compilation error. [ExWeakLife](en/api/ExWeakLife.md#exweaklife) is implicitly converted from `ExLife`, so you can pass `ExLife` directly to where you receive the token. The receiver of `ExIoHandle` and the framer of `ExStream` use this. `ExSocket` adds [adopt()](en/api/ExSocket.md#adopt) to receive connected sockets.
- [EtHost](en/api/EtHost.md#input-gates)'s `onKey`, `onButton`, `onPointerDown`, `onCloseRequest`, `onFrame` and `onResize` have been changed from `std::function` to `ExGateOf` gates. Instead of `host.onKey = ...`, like `host.onKey.link(view.lifetime(), [&view](EtHost*, EtHostKey* e) { ... })`, it binds to the life of the receiver, and when the receiver disappears, the connection is automatically disconnected. The return value is passed to the output fields of the argument structure (`EtHostKey::consumed`, `EtHostClose::allow`). The return value of `onButton` is not used. `_main.cpp` in a previously created project should replace the `host.onResize` line with a new format. `EtHost` and `EtProjectView` added `lifetime()`.
- [ExTimer](en/api/ExTimer.md) manages callback and receiver lifetime connections with the internal `ExGate`. The action is the same, and when callback returns `Ex_Remove`, it stops repeating and the connection remains. The protected member `callback` seen in the derived class is gone, and the object size has been increased from x86-64 to 136 B to 152 B.
- When the stream discards the data, it informs [`ExIoEvent::Dropped`](en/api/ExIoHandle.md#exioevent). `size` is the discarded byte number, and `error` is the reason. Incomplete packets are `EMSGSIZE`, in datagrams the framer cannot divide, the rest are `EBADMSG`, in datagraphic streams without the framer are `ENOMSG`, and in queues the rejected datagrams are errors in the OS. Previously, only `getError()` remained.
- Within the framer, `read()`, `readAll()`, and `skip()` are rejected as `EBUSY`, and `close()` is applied after the framer returns. check with [peek()](en/api/ExStream.md#peek).
- Added [ExIoFifo](en/api/ExIoFifo.md) to the process with the name FIFO. Linux uses POSIX FIFO, Windows uses named pipes, which can be referenced when creating a derived stream.
- Windows overlapped I/O's read and write progress logic to the [ExIoOverlap](en/api/ExIoOverlap.md) engine ([exoverlap.h](../../libex2/exoverlap.h)). OS calls are handled by replaceable `Port`, so you can also test them on Linux with fake ports. If you reap the results of another task that ended in a write or read call outside of `ExStream`, set the event again when you start the next task. In this case, the watch could not wake up, causing the input or the next output to be delayed. Canceling a task only applies to two tasks in the stream itself.
- `tmemfifo` checks if the element type is trivially copyable or when compiling from any build. Previously, only debug build tested standard layouts. `at()` checks the range in the debug build.
- Class and function names have been changed, so rebuild your library and apps together. I also added new files to the Visual Studio project.

## 2026-12-20 · Korean and English Reference and Practice Example Update

- [Text Placement](en/api/EtTextLayout.md#shape) lists the platform-specific defaults and fixed width placement rules. [Hangul Jamo and NFC examples](en/api/EtTextLayout.md#check-hangul-and-nfc) examines the UTF-8 bytes boundary and normalization results of the original text.
- [Application manuals](en/app/README.md) and [EXTK.API Practice](../extk.api/intro/en/README.md) reflect build path, focus movement, input recording and screen update behavior.

## 2026-12-20 · apptetris Windows Project

- [Visual Studio 2022 and 2026 solutions](en/app/apptetris.md#build-and-run-on-windows) added the `apptetris` project. You can open game windows in x64 Debug and Release, or save the initial screen as PNG with `--snapshot`.

## 2026-12-20 · Set up text placement in Visual Studio

- The default configuration for Visual Studio 2022 and 2026 uses the built-in ICU and Cairo on Windows 10 version 1903 and later. With [HarfBuzz build options](../../appdemo2/README.en.md#building-on-windows), you can select the existing FreeType glyph placement. Linux, i.MX8 and MSYS2 continue to use HarfBuzz.

## 2026-12-20 · Prevent event handling and storage conflicts

- Fixed a pending event on Linux that would not be deleted or forwarded to the re-registered file descriptor. Windows updates the counter and signal of [ExEvent](en/api/ExEvent.md) together. Object size changes so you need to rebuild libraries and apps for Windows together.
- [The Builder](en/app/extkbldr.md) stops saving single-screen XML that you have changed or deleted externally. When you save a project, you also see broken links and overlapping paths. You can check the details in [Regression Test](../../libextk/CHANGELOG.en.md).

## 2026-12-20 · X11 Window event and Cairo wrapper

- In [onXeventSample()](en/api/Global.md#onxeventsample), the [appdemo](en/app/appdemo.md) passes the key, the definitive character, the button, the wheel and the window state changes by window. In [Design](../../appdemo/SDD.en.md), you can check the Xlib queue and the screen update order.
- [ExCairo](en/api/ExCairo.md) complements surfaces, devices, patterns, glyphs, PNG streams and FreeType related wrappers. [Cairo Exam](../../libextk/tests/cairo.cpp) and [X11 Test](../../libextk/tests/x11/events.cpp) added. To reflect the structural layout changes, rebuild the core and app together.

## 2026-12-20 · Enter and display Hangul for Linux and Windows

- [Convert Text](en/api/ExIconv.md) and [Window Title](en/api/ExWindow.md#settitle) are handled at the core. Returns an error when reading invalid UTF-8 and XML characters, and supports font, images, and XML in Hangul path.
- [Common input methods](en/api/EtTextInput.md) distinguishes the combination, determination, and cancellation of XIM and Windows IME. Moved [the Heavens and the Earth](en/api/EtHangulInput.md) to the toolkit. In [appdemo2](en/app/appdemo2.md#description), `gkrry` becomes ‘school’ and `gkRy` becomes ‘under’.
- [One-line field](en/api/EtTextField.md) and [The Builder](en/app/extkbldr.md#open-and-search-text-files) search for [Find the letter boundary with ICU](en/api/EtTextLayout.md). Decomposition and completion Hangul with the same letter, move and delete, and preserve the original UTF-8 expression.
- Apps and builders for Windows use [Common make rules](../../mkcore/extk-win32.mk). [Test cases](../../libextk/CHANGELOG.en.md) and [How to check by device](../../libextk/workmemo.en.md#hangul-input-and-display).

## 2026-12-20 · ExTk Icons and Text Size

- We have applied the ExTk icon to the menus and windows of [The Builder](en/app/extkbldr.md#description) and modified the character encoding of the broken X11 window.
- [Text size keyboard shortcut](en/app/extkbldr.md#controls) allows you to resize the design tools and source body respectively and restore the defaults to `Ctrl+0`.

## 2026-12-20 · extkbldr Dark Style and Text Editor

- In [Left Toolbar](en/app/extkbldr.md#description), you can select File Explorer, Folder Search, widget palette, project settings and preview. Pressing the same icon again folds the view next to it.
- On Linux, when you open and save files or add resources, select folders and files from within the builder. [Text Editor](en/app/extkbldr.md#examples) displays line numbers and syntax highlighting in UTF-8 files. If you select a search result, it will be moved to the line and column.
- In [Storage and Validation](../../libextk/workmemo.en.md#editor-and-file-saving), you can see how to prevent simultaneous editing and file replacement of the Design tab and the Text tab.

## 2026-12-20 · New screen with extkbldr widget palette

- 19 types can be placed in [Editor](en/app/extkbldr.md), including `ListView`, `Surface`, and `Dialog`. `+ Screen` creates a new screen, and when the window is low, you can change the palette page with arrows and wheels.
- You can see [Gallery](../../extkbldr/ui/widgets.xml) to [20 widgets.](../../extkbldr/WIDGETS.md). [Toolkit class hierarchy](en/api/ClassHierarchy.md#libextk) and [C++ examples](../../libextk/README.en.md#connecting-the-palette-to-c-widgets) summarize the relationship between XML widgets and shared widgets.

## 2026-12-20 · Core and Toolkit class hierarchy

- [the Core Layer](en/api/ClassHierarchy.md#libex2) and [Toolkit class hierarchy](en/api/ClassHierarchy.md#libextk) were added with [English Version](en/api/ClassHierarchy.md). In [C++17 examples](en/api/ClassHierarchy.md#examples), you can compare the base classes of `EtButton` and `EtXmlButton` on the same panel.
- In [Development notes](../devnote/en/README.md) we have compiled the update process, performance measurement examples and regression verification procedures for the current API and dedicated canvas.

## 2026-12-20 · Change connection and life management file names

- I changed the name of the connection and life management files to `exbind.h` and `exbind.cpp`. Change the code that contains the individual headers to `#include <exbind.h>`. The code that uses `<ex2.h>` and the public APIs in `ExConnection`, `ExLifetime`, and `ExWeakLifetime` remain.

## 2026-12-20 · ExWindow Full Screen Display

- With [ExWindow::showFullScreen()](en/api/ExWindow.md#showfullscreen), you can display a window full-screen from the start or switch existing windows. The hidden window will be displayed again with the same handle, and repeat calls will retain the entire screen.
- Use the full monitor area on Windows and the root window size on X11. fb0 uses the logical size specified in `ExApp::smSize`, otherwise it retains the existing logical resolution.
- [ExWindow::isFullScreen()](en/api/ExWindow.md#isfullscreen) returns the status of the request recorded in `ExWindow`. In X11, the window manager can handle resizing asynchronous. `ExWindow`'s internal state has been added, so build your library and apps back to the same header.

## 2026-12-20 · Buttons and button groups available from libextk

- I moved [EtButton](en/api/EtButton.md) to [etbutton.h](../../libextk/etbutton.h) and [etbutton.cpp](../../libextk/etbutton.cpp). Apps that use the button include [extk.h](../../libextk/extk.h) and rebuild the library and apps together. The static linking order is `libextk` and `libex2`.
- [EtButtonGroup::addButton()](en/api/EtButtonGroup.md#addbutton) gets `EtButton*`. The [EtButton::connectGroup()](en/api/EtButton.md#linkgroup) maintains existing actions that connect only one group to a button.
- [Listener Connection Example](en/api/ExLink.md#examples) and [Focus Moving Example](en/api/ExFocusScope.md#examples) use `ExWidget`. Both examples can only be used with [ex2.h](../../libex2/ex2.h) and `libex2`.

## 2026-12-20 · libex2 core API and source location unified

- [Moving focus](en/api/ExFocusScope.md), [Screen Coordinate Conversion](en/api/ExScreenTransform.md), [Connect the listener](en/api/ExLink.md) and [Lifecycle Management](en/api/ExLife.md) moved to `libex2/`. Use the `ex` prefix for implementation files and headers, and `Ex` prefix for public classes.
- [ExWidget::connect()](en/api/ExWidget.md#link) returns `ExConnection`. The regular receiver owns the `ExLifetime` and passes the [ExWeakLifetime](en/api/ExWeakLife.md) token to the listener, timer, and message.
- At the time, we added [connectGroup()](en/api/EtButton.md#linkgroup) to the button we moved to the core so that the button does not rely directly on group implementations. Use the existing [EtButtonGroup::addButton()](en/api/EtButtonGroup.md#addbutton) to register a button with a group.
- Apps that use only the default widget can be built with [ex2.h](../../libex2/ex2.h) and `libex2`. Extensions such as [EtButtonGroup](en/api/EtButtonGroup.md) and [EtDialog](en/api/EtDialog.md) are provided by `libextk`. The class name and function signature have been changed, so rebuild the library and apps together.

## 2026-12-20 · appdemo2 animation and Windows support

- [Robot Animation](../../appdemo2/src/view/wgtpages.cpp) prepares the next frame with [EtSurface](en/api/EtSurface.md). The worker uses only the position and color copy. The GUI displays the prepared frame and draws the delayed frame directly.
- [Build for Windows](../../appdemo2/win32.mk) and [Regression tests](../../libextk/tests/appdemo2/win32.cpp) added. Check the window's initial client size, resize, clear mouse capture, wheel coordinates, relink named pipes, and Hangul filenames.
- [Create Window](en/api/ExWindow.md#showwindow) distinguishes between the first display and the previous display state. Windows also preserves [Internal message](en/api/Global.md#expostmessage)'s coordinates and input cancel flag, and native input is treated as Unicode.
- [appdemo2](en/app/appdemo2.md) outputs the update region from Windows to GDI. Lock and replace configuration files, and protect existing files when recording and PNG are created.
- The project guidelines now cover list view terminology, the order of tutorial steps, image and article formats, and index maintenance.

## 2026-12-20 · C++ declaration and license unification

- C and C++ source and header files in the libraries and applications now use a common copyright and license notice. Existing third-party copyright notices remain intact.
- In [The widget tree](../../libex2/exwidget.h) and [Toolkit widget](../../libextk/etwidget.h), it is a read-only object that allows viewing of children, siblings, IDs, widgets, and selected radio buttons.
- The exception specifications for coordinate calculations and status lookups have been compiled. The combo box and popup pass an exception to the caller if the listener enrollment fails during creation. [Verification Code](../../libextk/tests/test.cpp) verifies read-only return types and exception specifications.
- `const`, `noexcept`, and `override` are reflected in the Korean-English function signature connected to [API index](en/api/README.md). build again apps and libraries using the changed C++ member function with the same header.

## 2026-12-20 · Rendering and Frame Transfer

- [ExRender](en/api/ExRender.md) re-calculates the clipping from the front when the sibling order or placement changes. In a dedicated canvas, we separated the grille area from the copy area to the parent. Existing `render4MT()` entry points also use the same GUI thread path.
- Added [EtSurface](en/api/EtSurface.md). Adopts one of the most recent frames completed by the worker in the GUI. [EGL·GLES Composite Test](../../libextk/tests/gles/composite.cpp) builds as a star target.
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
[The first version](../../libextk/etbuilder.h) is `ETLIBVER 0x20261219`.

| Configuration | Mobile Site | Public header |
| --- | --- | --- |
| [libex2](../../libex2/) | Convert screen coordinates with default widget, window, event, timer, focus | [ex2.h](../../libex2/ex2.h) |
| [libextk](../../libextk/README.en.md) | Button and button group, layout, list view, dialog, text input and resource management | [extk.h](../../libextk/extk.h) |
| Builder Runtime | Load XML screens and projects, generate C++ code, manage windows and output PNG | [etbuilder.h](../../libextk/etbuilder.h) |

At the start of development, [extkbldr](en/app/extkbldr.md) supported screen editing, previewing and code generation with 17 standard widgets.
[appdemo](en/app/appdemo.md) handles default widgets and events, [appdemo2](en/app/appdemo2.md) lists and configuration dialogs, and [apptetris](en/app/apptetris.md) uses window resizing and timer.

[Build and test](../../libextk/README.en.md#building-and-testing) · [Regression test](../../libextk/CHANGELOG.en.md#regression-tests)
