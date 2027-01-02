# libexux change history

[한국어](libexux.md)

[API reference](en/api/README.md) · [Application index](en/app/README.md) · [Implementation notes](../../libex2/exux/workmemo.en.md)

## 2027-01-02 · Paragraph layout and drawing contexts

- The shared widget library now links as `libexux`. For static builds, link `libexux`, `libex2`, and system libraries in that order.
- [ExCanvas](en/api/ExCanvas.md#gc) reuses contexts across callbacks. [ExBasic](en/api/ExBasic.md) draws with EXGL. Apps that select Cairo use [AppGl](en/api/AppGl.md#appgl) to draw into the same pixel buffer.
- [ExTextLayout::Block](en/api/ExTextLayout.md#block) lays out paragraphs, and [ExRes](en/api/ExRes.md#setfallbackfonts) sets the fallback font order. [ExLabel](en/api/ExLabel.md#setwrap) supports wrapping, and [ExTextField](en/api/ExTextField.md#setmultiline) supports multiline input.
- [ExTextDocument](en/api/ExTextDocument.md) manages UTF-8 documents. [ExTextEditor](en/api/ExTextEditor.md) handles selection and editing, and [ExClipboard](en/api/ExClipboard.md) transfers text.
- Initialize the app with [ExHost](en/api/ExHost.md#init) and handle file paths with [ExPath](en/api/ExPath.md). See [ExProject](en/api/ExProject.md) for document and project save functions.

## 2026-12-31 · Protecting generated files and handling editor input

- New Makefiles from [extkbldr](en/app/extkbldr.md#files) store intermediate files in `.<name>.build/` and check for changes to the executable before building or running `clean`. The editor discards a drag when pointer input is canceled.
- [ExCodegen](en/api/ExCodegen.md#write) preserves existing `ScreenUi` entry points and recognizes parameters with `[[maybe_unused]]`. It also checks X11 event names, `XEvent`, and `XImage` when choosing a default class name.

## 2026-12-30 · Menu and popup input areas

- [ExComboBox](en/api/ExComboBox.md#open) draws a popup the size of the list and accepts outside clicks within the screen. You can select items at their new positions immediately after moving the screen. When `setGeometry()` resizes the screen and applies anchors, the popup checks again whether to place the list above or below the box.
- [extkbldr](en/app/extkbldr.md#controls) keeps the focus outline on the menu bar while a menu is open. Moving between commands redraws the previous and new rows.

## 2026-12-29 · Saving and code generation in extkbldr

- [extkbldr](en/app/extkbldr.md#save-conflicts-and-code-generation) asks before replacing a file that appeared before the first save. It stops a module source save if the project file changed on disk. The builder preserves Korean project names in output paths and checks which project owns existing files. Even with `--force`, generation stops if a build output would overwrite an input XML file.
- [ExCodegen](en/api/ExCodegen.md#excodegenoptions) appends `Form` to default user class names that conflict with X11. It preserves class names when regenerating only the UI and recognizes existing handlers written with `int32 const value`. If the old header declares a different class, regenerate in a separate folder and transfer your code.

## 2026-12-29 · Common widgets, drawing, and message delivery

- [ExDoc](en/api/ClassHierarchy.md#libexux) looks up IDs in the current widget tree. `ExBasic::setId()` reports success or failure and preserves the old name and ID on failure. A failed child factory leaves the previous screen and shared resources in place. Run the [builder](en/app/extkbldr.md#description) with `gen` again to apply properties and the first layout in the same order as the XML loader.
- [List views](en/api/ExListView.md) use the document’s default font for item names and scroll button labels. The labels also appear when you [render the gallery to PNG](en/app/extkbldr.md#check-the-camera-selection-and-placement-tool). Since `ExListView` now retains document resources, rebuild `libexux` and apps that use list views with the same headers.
- The [integrated design](../devnote/en/22_Integrated_Design.md) pairs `<excu2.h>` with `libec2` for console apps and `<extk2.h>` with `libex2` for GUI apps. `libexux` provides the [common widgets](../../libex2/exux/exux2.h) and the [builder runtime](../../libex2/exux/exbuilder.h). The sources, build rules, and tests are in [libex2/exux/](../../libex2/exux/).
- The [widget hierarchy](en/api/ClassHierarchy.md#libexux) follows `ExWidget` → `ExBasic` → `ExLabel` → `ExButton`. [ExLabel](en/api/ExButton.md#setsrc) manages `src` and `fit`. XML `<Image>` and `<Label>` create an `ExLabel`, and `<Button>` creates an `ExXmlButton`. After regenerating the files with the [builder](en/app/extkbldr.md#files), update the first argument of user handlers to `ExBasic&`.
- [ExEvCnt](en/api/ExEvCnt.md) accumulates signals across threads. [ExEvent](../../libex2/exux/excore.h) identifies the widget events `Click`, `Change`, `Press`, and `Release`. Only GUI builds provide [modal loops](en/api/ExWatch.md#beginmodal).
- The `u64` array in [ExMsg](en/api/ExMsg.md#exmsg) holds two 64-bit values. [ExMsgFifo](en/api/ExMsgFifo.md#post) reclaims slots for expired receivers. Calls to [ExPostMessage](en/api/Global.md#expostmessage) share a wakeup notification until the queue drains.
- Common widgets draw with [EXGL](en/api/AppGl.md#exglctx). Selecting `CONF_CAIRO=y` for [appdemo](en/app/appdemo.md#exgl) compiles `appcommon/appgl.cpp` into the app and links Cairo. [Draw callbacks](en/api/ExCallback.md#exdrawfunc) must never modify widgets.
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
- The public function signatures are unchanged. Because the layouts of `ExTimer` and `ExWatch` changed, rebuild `libex2`, `libexux`, and applications with the same headers and settings. [Development Note 18](../devnote/en/18_ExTimer_Intrusive_Red_Black_Tree.md) describes the implementation and measurements.

## 2026-12-26 · Modal control by watch

- Removed the global functions `ExBeginModal`, `ExRunModal`, `ExEndModal`, and `ExCancelModal`. Register a modal loop with [ExWatch::beginModal()](en/api/ExWatch.md#beginmodal). Call `runModal()`, `endModal()`, and `cancelModal()` on the same watch.
- Removed `ExModalBlock`, `ExModalUnblock`, `ExWatch::modalBlock`, and `ExWatch::modalUnblock`. Pass the handle to the callback by value and inspect `ExModalResult::end` and `ExModalResult::value` for the outcome.
- [ExDialog::exec](en/api/ExDialog.md#exec) takes the watch that runs the modal loop as its first argument. For example, `appdemo2` calls `exec(gWatchGui, &btn_ok)`. Rebuild libraries and applications with matching headers.

## 2026-12-24 · ExLink rename and stream·socket API

- [ExLink](en/api/ExLink.md) replaces `ExConnection`. `ExWidget::connect()` became [link()](en/api/ExWidget.md#link), `connected()` became [linked()](en/api/ExLink.md#linked), `disconnect()` became [unlink()](en/api/ExLink.md#unlink), and `ExButton::connectGroup()` became [linkGroup()](en/api/ExButton.md#linkgroup).
- [exlink.h](../../libex2/excu/exlink.h) and [exlink.cpp](../../libex2/excu/exlink.cpp) handle connections and lifetimes. If you include the header directly, use `#include <exlink.h>`. The shorter names for `ExLifetime` and `ExWeakLifetime` are [ExLife](en/api/ExLife.md) and [ExWeakLife](en/api/ExWeakLife.md).
- `ExIoFd` replaces `ExOsFd` as the descriptor type registered with `ExWatch`. `ExIoFdNone` denotes an unopened descriptor.
- [ExStream](en/api/ExStream.md) and [ExSerial](en/api/ExSerial.md) handle pipes and serial ports. [ExSocket](en/api/ExSocket.md), [ExServer](en/api/ExServer.md), and [ExDatagram](en/api/ExDatagram.md) handle TCP, UDP, and local sockets. All use nonblocking I/O on the watch thread and deliver events to a single receiver registered with [ExIoHandle::link()](en/api/ExIoHandle.md#link).
- `ExSerial`, `ExSocket`, and `ExDatagram` derive from `ExStream`, so one receiver taking an `ExStream*` can handle all three. Each `ExDatagram::write()` sends one datagram to the peer specified by [setPeer()](en/api/ExDatagram.md#setpeer). [exserial.h](../../libex2/excu/exserial.h) declares `ExSerial`.
- This version stored stream input in a fixed 64 KiB ring buffer (`tmemfifo`). The callback registered with [linkFramer()](en/api/ExStream.md#linkframer) determines the packet length. The stream delivers one `Readable` event per packet. `ExDatagram` frames packets within each datagram and drops input if no framer is present. `ExIoEvent` gained a `size` field.
- Windows gained support for streams and sockets. Files, pipes, and serial ports use overlapped I/O. Sockets register with the watch through `WSAEventSelect()`. Events match those on Linux. Use [getModel()](en/api/ExIoHandle.md#getmodel) to identify the I/O model. MinGW builds link `ws2_32`. The Windows build and runtime were unverified at the time of this change.
- A derived class can replace the watch’s I/O handler with [setIoProc()](en/api/ExIoHandle.md#derived-handles). The default `ExStream::onIo()` uses `onReady()` and `onOverlapped()` for buffering. `ExServer` uses `onAccept()`. Derived classes no longer override a virtual `onIo()`.
- The wait procedure delivers `ExIoEvent::Timeout` if the handle transfers no data for the interval set by [setWaitTimeout()](en/api/ExIoHandle.md#setwaittimeout). Only actual reads or writes update the deadline. If the timer fires early, it reschedules itself for the remaining interval. Use `setWaitProc()` to replace the wait procedure.
- [ExGate](en/api/ExGate.md) in [exlink.h](../../libex2/excu/exlink.h) supports a single listener. Use [block()](en/api/ExGate.md#block) and `unblock()` to suspend and resume calls while keeping the connection. [ExGateOf](en/api/ExGate.md#exgateof) checks callback types at compile time and supports lifetime-bound lambdas, move-only lambdas, and ordinary functions. It rejects lambdas that return `bool` at compile time to prevent `true` from being interpreted as `Ex_Remove`. Because `ExLife` converts implicitly to [ExWeakLife](en/api/ExWeakLife.md#exweaklife), you can pass `ExLife` directly where a token is expected. The `ExIoHandle` receiver and the `ExStream` framer use this conversion. `ExSocket` gained [adopt()](en/api/ExSocket.md#adopt) for taking ownership of a connected socket.
- The [ExHost](en/api/ExHost.md#input-gates) callbacks `onKey`, `onButton`, `onPointerDown`, `onCloseRequest`, `onFrame`, and `onResize` now use `ExGateOf` in place of `std::function`. Replace assignments such as `host.onKey = ...` with `host.onKey.link(view.lifetime(), [&view](ExHost*, ExHostKey* e) { ... })` to disconnect automatically when the receiver is destroyed. Return results in the event’s output fields (`ExHostKey::consumed` and `ExHostClose::allow`). The unused return value of `onButton` was removed. Update the `host.onResize` line in previously generated `_main.cpp` files. Both `ExHost` and `ExProjectView` now expose `lifetime()`.
- [ExTimer](en/api/ExTimer.md) uses an internal `ExGate` to manage the callback and its link to the receiver’s lifetime. As before, returning `Ex_Remove` stops repetition and preserves the connection. Removing the protected `callback` member and adopting `ExGate` changed the x86-64 object size from 136 B to 152 B at the time.
- Streams now report discarded data through [`ExIoEvent::Dropped`](en/api/ExIoHandle.md#exioevent). `size` gives the number of bytes discarded. `error` gives the reason — `EMSGSIZE` for a packet that cannot be completed, `EBADMSG` for an unframed tail in a datagram, `ENOMSG` for a datagram stream without a framer, or the OS error for a rejected queued datagram. Previously only `getError()` recorded the error.
- Inside a framer, inspect data with [peek()](en/api/ExStream.md#peek). Calls to `read()`, `readAll()`, and `skip()` fail with `EBUSY`. A call to `close()` takes effect after the framer returns.
- Added [ExIoFifo](en/api/ExIoFifo.md) for interprocess communication. It uses a POSIX FIFO on Linux and a named pipe on Windows, and serves as an example of a derived stream.
- The [ExIoOverlap](en/api/ExIoOverlap.md) engine ([exoverlap.h](../../libex2/excu/exoverlap.h)) now manages overlapped reads and writes on Windows. A replaceable `Port` handles OS calls, so a test double can simulate them on Linux. If a read or write outside `ExStream` collects the result of another completed operation, the next operation sets the event again. Previously, the watch could miss the wakeup and delay input or the next write. Cancellation affects only the stream’s own two operations.
- Every build checks at compile time that the element type of `tmemfifo` is trivially copyable. Earlier versions checked only for standard layout and only in debug builds. The `at()` bounds check still runs in debug builds.
- Rebuild libraries and apps together after the class and function renames. The Visual Studio projects now include the new files.

## 2026-12-20 · Korean and English Reference and Practice Example Update

- [Text layout](en/api/ExTextLayout.md#shape) describes platform defaults and fixed-width layout rules. The [Hangul jamo and NFC examples](en/api/ExTextLayout.md#check-hangul-and-nfc) check UTF-8 byte boundaries in the original text and the results of normalization.
- The [application manuals](en/app/README.md) and [EXTK.API tutorials](../extk.api/intro/en/README.md) now cover build paths, focus navigation, input recording, and screen updates.

## 2026-12-20 · apptetris Windows Project

- The [Visual Studio 2022 and 2026 solutions](en/app/apptetris.md#build-and-run-on-windows) now include `apptetris`. Both x64 Debug and Release builds can open the game window or save the initial screen as a PNG with `--snapshot`.

## 2026-12-20 · ICU settings in Visual Studio

- Visual Studio 2022 and 2026 use the ICU library built into Windows 10 version 1903 and later by default. The [external ICU settings](../../appdemo2/README.en.md#building-on-windows) specify the x64 ICU installation path and libraries.

## 2026-12-20 · Prevent event handling and storage conflicts

- On Linux, the watch no longer delivers pending events to a file descriptor after removal or re-registration. On Windows, [ExEvCnt](en/api/ExEvCnt.md) updates its counter and signal together. Its size changed, so rebuild the Windows libraries and apps together.
- The [builder](en/app/extkbldr.md) refuses to overwrite a standalone screen XML file that another program has changed or deleted. When saving a project, it also checks for broken links and conflicting output paths. See the [regression tests](../../libex2/exux/CHANGELOG.en.md) for details.

## 2026-12-20 · X11 Window event and Cairo wrapper

- In [onXeventSample()](en/api/Global.md#onxeventsample), [appdemo](en/app/appdemo.md) routes key events, committed text, button and wheel events, and state changes to the appropriate window. The [design guide](../../appdemo/SDD.en.md) describes the order of Xlib queue processing and screen updates.
- [AppGl](en/api/AppGl.md) now provides additional wrappers for surfaces, devices, patterns, glyphs, PNG streams, and FreeType. New [Cairo tests](../../libex2/exux/tests/cairo.cpp) and [X11 tests](../../libex2/exux/tests/x11/events.cpp) cover these changes. Rebuild the core and apps together because the structure layout changed.

## 2026-12-20 · Enter and display Hangul for Linux and Windows

- The core handles [character conversion](en/api/ExIconv.md) and [window titles](en/api/ExWindow.md#settitle). It reports invalid UTF-8 and invalid XML characters and supports Korean paths for fonts, images, and XML files.
- The [shared input handler](en/api/ExTextInput.md) distinguishes composition, commit, and cancellation in XIM and Windows IME. The toolkit now includes [Dubeolsik and Cheonjiin input](en/api/ExHangulInput.md). In [appdemo2](en/app/appdemo2.md#description), `gkrry` produces ‘학교’ and `gkRy` produces ‘하꾜’.
- The [single-line text field](en/api/ExTextField.md) and [builder](en/app/extkbldr.md#open-and-search-text-files) use [ICU to find grapheme boundaries](en/api/ExTextLayout.md#exgraphemeboundaries). Search, navigation, and deletion treat decomposed and precomposed Hangul as the same character while preserving the original UTF-8 representation.
- Windows apps and the builder use [shared Make rules](../../mkcore/extk-win32.mk). See the [test cases](../../libex2/exux/CHANGELOG.en.md) and [device-specific checks](../../libex2/exux/workmemo.en.md#hangul-input-and-display).

## 2026-12-20 · ExTk Icons and Text Size

- The [builder](en/app/extkbldr.md#description) now shows the ExTk icon in its menu and windows. A window title encoding fix on X11 prevents garbled Korean text.
- [Text size shortcuts](en/app/extkbldr.md#controls) adjust the design tools and source text independently. `Ctrl+0` restores the defaults.

## 2026-12-20 · extkbldr Dark Style and Text Editor

- The [left toolbar](en/app/extkbldr.md#description) opens the file explorer, folder search, widget palette, project settings, and preview. Select the same icon again to collapse the adjacent view.
- On Linux, choose folders and files inside the builder when opening or saving files or adding resources. The [text editor](en/app/extkbldr.md#examples) shows line numbers and highlights syntax in UTF-8 files. Selecting a search result moves the caret to the matching line and column.
- [Saving and validation](../../libex2/exux/workmemo.en.md#editor-and-file-saving) explains how the editor prevents concurrent edits in the Design and Text tabs and how it replaces files.

## 2026-12-20 · New screen with extkbldr widget palette

- The [editor](en/app/extkbldr.md) can place 19 widget types, including `ListView`, `Surface`, and `Dialog`. Use `+ Screen` to create a screen. When the window is too short to show the entire palette, use the arrows or mouse wheel to change pages.
- The [gallery](../../extkbldr/ui/widgets.xml) shows [20 widgets](../../extkbldr/WIDGETS.md). The [toolkit class hierarchy](en/api/ClassHierarchy.md#libexux) and [C++ examples](../../libex2/exux/README.en.md#connecting-the-palette-to-c-widgets) show how XML widgets relate to common widgets in C++.

## 2026-12-20 · Core and Toolkit class hierarchy

- The [core](en/api/ClassHierarchy.md#libex2) and [toolkit](en/api/ClassHierarchy.md#libexux) class diagrams now include an [English edition](en/api/ClassHierarchy.md). The [C++17 examples](en/api/ClassHierarchy.md#examples) compare the base classes of `ExButton` and `ExXmlButton` on the same panel.
- The [development notes](../devnote/en/README.md) describe the current API, the update sequence for dedicated canvases, performance measurements, and regression tests.

## 2026-12-20 · Change connection and life management file names

- The connection and lifetime management files were renamed to `exbind.h` and `exbind.cpp`. At this revision, code that included the individual header needed `#include <exbind.h>`. Code using `<extk2.h>` and the public APIs of `ExConnection`, `ExLifetime`, and `ExWeakLifetime` remained unchanged.

## 2026-12-20 · ExWindow Full Screen Display

- [ExWindow::showFullScreen()](en/api/ExWindow.md#showfullscreen) can open a window in full-screen mode or switch an existing window to that mode. It reuses the same handle when showing a hidden window. Repeated calls keep the window in full-screen mode.
- Full-screen mode uses the entire monitor on Windows and the root window dimensions on X11. The fb0 backend uses the logical size in `ExApp::smSize` or keeps the current logical resolution if no size is set.
- [ExWindow::isFullScreen()](en/api/ExWindow.md#isfullscreen) reports the request state stored in `ExWindow`. On X11, the window manager may resize the window asynchronously. Rebuild the libraries and apps with matching headers because `ExWindow` gained internal state.

## 2026-12-20 · Buttons and button groups available from libexux

- [ExButton](en/api/ExButton.md) moved to [exbutton.h](../../libex2/exux/exbutton.h) and [exbutton.cpp](../../libex2/exux/exbutton.cpp). Apps that use buttons must include [exux2.h](../../libex2/exux/exux2.h). Rebuild the libraries and apps together. For static linking, list `libexux` before `libex2`.
- [ExButtonGroup::addButton()](en/api/ExButtonGroup.md#addbutton) accepts an `ExButton*`. [ExButton::connectGroup()](en/api/ExButton.md#linkgroup) still allows each button to belong to only one group.
- The [listener connection](en/api/ExLink.md#examples) and [focus navigation](en/api/ExFocusScope.md#examples) examples use `ExWidget`. Both require only [extk2.h](../../libex2/extk/extk2.h) and `libex2`.

## 2026-12-20 · libex2 core API and source location unified

- [Focus navigation](en/api/ExFocusScope.md), [screen coordinate conversion](en/api/ExScreenTransform.md), [listener connections](en/api/ExLink.md), and [lifetime management](en/api/ExLife.md) moved to `libex2/`. Implementation files and headers use the `ex` prefix. Public classes use `Ex`.
- [ExWidget::connect()](en/api/ExWidget.md#link) returns an `ExConnection`. A regular receiver owns an `ExLifetime` and passes an [ExWeakLifetime](en/api/ExWeakLife.md) token to listeners, timers, and messages.
- At this stage, the button moved into the core and gained [connectGroup()](en/api/ExButton.md#linkgroup) to avoid a direct dependency on the group implementation. Apps continued to register buttons with [ExButtonGroup::addButton()](en/api/ExButtonGroup.md#addbutton).
- Apps using only the base widget can build with [extk2.h](../../libex2/extk/extk2.h) and `libex2`. The `libexux` library provides extensions such as [ExButtonGroup](en/api/ExButtonGroup.md) and [ExDialog](en/api/ExDialog.md). Rebuild the libraries and apps together after the class names and function signatures change.

## 2026-12-20 · appdemo2 animation and Windows support

- The [robot animation](../../appdemo2/src/view/wgtpages.cpp) uses [ExSurface](en/api/ExSurface.md) to prepare the next frame. The worker uses copies of the pose and colors. The GUI displays the completed frame or draws the pose directly if the frame is late.
- The [Windows build](../../appdemo2/win32.mk) and [regression tests](../../libex2/exux/tests/appdemo2/win32.cpp) cover initial client dimensions, resizing, loss of mouse capture, wheel coordinates, named pipe reconnection, and Korean filenames.
- [Window creation](en/api/ExWindow.md#showwindow) distinguishes the first display from a previously saved display state. Windows now preserves coordinates and input cancellation flags in [internal messages](en/api/Global.md#expostmessage) and processes native input as Unicode.
- On Windows, [appdemo2](en/app/appdemo2.md) uses GDI to present the updated region. It locks and replaces the settings file and protects existing files when creating recordings and PNGs.
- Standardized list view terminology and the order of tutorial steps, and documented [illustration, publication, and indexing guidelines](web/README.en.md).

## 2026-12-20 · C++ declaration and license unification

- Applied the [common copyright and license notice](../../libex2/extk/exwidget.h) to C/C++ sources and headers in the libraries and apps. Retained third-party notices.
- Const objects now support queries for children, siblings, widgets by ID, and selected radio buttons in the [widget tree](../../libex2/extk/exwidget.h) and [toolkit widgets](../../libex2/exux/exbasic.h).
- Exception specifications now cover coordinate calculations and state queries. If listener registration fails during construction, combo boxes and popups propagate the exception to the caller. The [tests](../../libex2/exux/tests/test.cpp) check const return types and exception specifications.
- The Korean and English function signatures linked from the [API index](en/api/README.md) now include `const`, `noexcept`, and `override`. Rebuild apps and libraries that use the changed C++ member functions with the same headers.

## 2026-12-20 · Rendering and Frame Transfer

- [ExRender](en/api/ExRender.md) recalculates occlusion from front to back when sibling order or placement changes. A dedicated canvas tracks the region to draw separately from the region to copy to its parent. Existing `render4MT()` entry points use the same GUI thread path.
- With [ExSurface](en/api/ExSurface.md), the GUI displays the latest frame the worker has completed. The [EGL and GLES compositing test](../../libex2/exux/tests/gles/composite.cpp) builds as a separate target.
- [appdemo2](en/app/appdemo2.md) now registers the opaque areas of the title bar and panel with the renderer. Use `dp msg` and `dp cbtrk` to trace messages and callbacks. Widget paths can be up to 255 bytes long. Installation copies the fonts and sample images.
- The [build settings](../../mkcore/config.mk) now use the same dependency paths for direct builds and recursive Make invocations. Rebuild the libraries and apps together because `ExCanvas` gained new members.

## 2026-12-20 · API and App Example Enhancements

- Diagrams and expected example results now accompany 23 [API entries](en/api/README.md#examples) in both languages. The [button layout example](examples/buttons.cpp) saves PNGs at two sizes. The [seven basic API examples](en/api/README.md#run-standalone-examples) can be extracted from the documentation and built directly.
- The [app manuals](en/app/README.md) now show how to reproduce the panel display, the list view before and after selection, a game with a fixed seed, a builder callback, and the temperature settings screen.

## 2026-12-20 · Executable file name by link type

- Apps and tools that link `libex2` statically now add `_a` before the executable’s extension. Shared builds use no extra suffix. Library filenames stay the same.
- On i.MX8, [appdemo2](../../appdemo2/Makefile) builds `appdemo2_fb0_a64_a.bin` by default and `appdemo2_fb0_a64.bin` with `LINK_LIBEX2_AR=n`. Both builds reuse the same object files.

## 2026-12-20 · MX8 Cross build

- Cross-builds target i.MX8 (AArch64, `CONF_SDK=MX8`). Host builds still omit the SDK setting.

## 2026-12-19 · Debug and release build path separation

- [config.mk](../../mkcore/config.mk) uses `out/dbg/` for the default build and `out/rel/` for `make release` and `RELEASE_BUILD=y`.
- Removed the release-only suffix to unify object directories, executables, and library names in both configurations. For example, an X11 x64 build creates `out/dbg/libexux_x11_x64.a` and `out/rel/libexux_x11_x64.a`, respectively.
- The [generated Makefile](../../extkbldr/src/projectgen.cpp) and the launch and deployment scripts now locate the output directory for the selected configuration. An explicit `OUTDIR` takes precedence.

## 2026-12-19 · Initial design

Development began on `libexux`.
[The first version](../../libex2/exux/exbuilder.h) is `EXLIBVER 0x20261219`.

| Component | Responsibilities | Public header |
| --- | --- | --- |
| [libex2](../../libex2/) | Base widgets, windows, events, timers, focus, and screen coordinate conversion | [extk2.h](../../libex2/extk/extk2.h) |
| [libexux](../../libex2/exux/README.en.md) | Buttons, button groups, layouts, list views, dialogs, text input, [HanShape text layout](en/api/ExTextLayout.md#shape), and resource management | [exux2.h](../../libex2/exux/exux2.h) |
| `libexux` builder runtime | Load XML screens and projects, generate C++ code, manage windows, and write PNG files | [exbuilder.h](../../libex2/exux/exbuilder.h) |

`libexux` depends on `libex2`.
On Linux, run `make libexux` from `extk-1.2/` to build both libraries.
For static linking, place `libexux` before `libex2` and the system libraries last.
For shared linking, deploy both shared libraries for the same display backend and architecture with the app.

The first version of [extkbldr](en/app/extkbldr.md) supported 17 standard widgets for screen editing, preview, and code generation.
[appdemo](en/app/appdemo.md) demonstrates base widgets and event handling, [appdemo2](en/app/appdemo2.md) shows a list view and settings dialog, and [apptetris](en/app/apptetris.md) illustrates window resizing and timers.

[Build and test](../../libex2/exux/README.en.md#building-and-testing) · [Regression test](../../libex2/exux/CHANGELOG.en.md#regression-tests)
