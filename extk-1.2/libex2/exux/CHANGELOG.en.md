# libextk change log

[한국어](CHANGELOG.md)

[Project Change History](../../docs/refdoc/libextk.en.md) · [Implementation notes](workmemo.en.md) ·
[API index](../../docs/refdoc/en/api/README.md) ·
[Application index](../../docs/refdoc/en/app/README.md)

## 2026-12-29 · Widget initialization and frame recovery

- [Widget tests](tests/test.cpp) check the return types of `ExListView::init()` and
  `ExDialog::initDialog()`, failed name storage, child cleanup, reinitialization, and frame
  publication by `ExSurface`.
- [Rendering tests](tests/render.cpp) check that a region storage failure discards one frame
  and allows another canvas and the next frame to render normally.
- [Gallery tests](../../extkbldr/test/widgets_main.cpp) check that rendering failure preserves
  the existing PNG and that setting and clearing the font, size, and color affects only list rows.

## 2026-12-29 · XML screen replacement and widget lookup

- The [builder test](../../extkbldr/test/gen_main.cpp) checks ID changes, duplicate IDs,
  detaching and reattaching children, lookup after destruction, and lookup inside a modal dialog.
  It also checks that a failed child factory preserves the old tree and shared resources and
  that the latest request takes precedence when a callback requests a build or unload.
- The [ListBox example](../../extkbldr/test/selection.xml) varies the attribute order across
  four widgets to compare selection, scroll position, and pixels in XML and generated C++.

## 2026-12-29 · Document fonts in list views

- The [builder gallery test](../../extkbldr/test/widgets_main.cpp) renders the list view without a
  global font, clears only the labels, and renders it again.
  It checks that pixels change in each of the seven rows and both scroll buttons.
- The [widget test](tests/test.cpp) checks that widgets inherit document resources across a plain
  widget and that inheritance stops at a separate `ExWindow` or a nested screen that uses the
  global registry.

## 2026-12-29 · Toolkit names and widget hierarchy

- See the [design guide](../../docs/devnote/en/22_Integrated_Design.md) and
  [widget hierarchy](../../docs/devnote/en/img/22-01-widget-hierarchy.svg) for library roles and
  inheritance.
- [Queue tests](tests/connection.cpp) check expired receiver slot reclamation and message order.

- Toolkit types and enumerators use `Ex`. Filenames and free functions use `ex`.
  The [widget tests](tests/test.cpp) check the `ExWidget → ExBasic → ExLabel → ExButton`
  inheritance chain and image rendering.
- The `src` and `fit` image properties and image rendering code moved to [ExLabel](exbasic.h).
  The [builder tests](../../extkbldr/test/gen_main.cpp) check that `<Image>` and `<Label>` both
  generate `ExLabel` and that `<Button>` generates `ExXmlButton`.
  XML tags remain unchanged.
- The environment variable for the default font file is now `EX_FONT`.
  Update existing launch scripts to set the path with the new name.
- [Widget declaration macros](exbasic.h) start with `EX_DECLARE_`.
  In the [builder header](exbuilder.h), `EXLIBNAME` and `EXLIBVER` retain the library name and
  version.

## 2026-12-27 · Lock and dialog reentry in Win32 message processing

- [Message Processing Test](tests/win32/message.cpp) checks the lock ownership of the window
  procedures called by `ExMsgFifo::filter()` and `ExPeekMessage()` on a single thread and two
  threads.
  If you hide or destroy dialog while filtering the mouse input, make sure that you can receive a
  modal response on the next run, without creating a session.
  Check the exit code of `WM_QUIT`.
- If you specify [Windows App Trial](tests/appdemo2/win32.cpp) to `--move-size`, make sure that the
  time calculated by Main Watch continues to appear in the GUI thread during movement and resizing.
  In
  [Part 11](../../docs/devnote/en/11_Window_Message_Thread_Design.md#6-execution-order-and-locking-in-the-two-demos),
  you can see the start and end order of the two demos, the lock range and the test results.

## 2026-12-27 · Use the intrusive red-black tree for timer scheduling

- [Timer Test](../../appdemo/tests/watch_timer.cpp) checks the scheduling order of the timer that
  expires at the same time, the location of the rebooked timer and the cap of the number of
  callbacks to be processed at once.
  See how timer works when it misses the cycle of repetition.
  Checks the expiry order and recurring reservations when the visual counter passes from the maximum
  value to 0.
  The timer is compared to the result of 4,096 executions of 96 scheduled, cancelled, and expired
  procedures, which are calculated as an array of order and waiting times.
- [Connection Test](tests/connection.cpp) checks whether the previous reservation does not come back
  when timer callback cancels or restarts, when receiver or timer expires.
- [watch Performance Test](../../appdemo/tests/watch_bench.cpp) measures the cost of adding and
  canceling timer between existing bookings.
  Compare callback execution and rebooking costs when there is only the same expiry timer and
  one-time timer that expires later.
  Check out the comparison conditions and results in
  [Development Note 18](../../docs/devnote/en/18_ExTimer_Intrusive_Red_Black_Tree.md).

## 2026-12-27 · Reuse glyph placement of buttons and list view and select EXGL

- [Text placement test](tests/layout.cpp) checks the contents of the same buffer, font size changes,
  invalid UTF-8 and long phrases.
- [EXGL Test](tests/exgl/widgets.cpp) checks the button status, damage region, and list view scrolls
  for unsorted solid color fills.
  Check the build command in
  [Use by composition](README.en.md#choosing-a-renderer-for-buttons-and-list-views).

## 2026-12-26 · Use the same watch for modal registration and response

- Pass `*exWatchDisp` to `exec(watch, initialFocus)` in [ExDialog](exdialog.h).
  During `runGui()`, the modal loop runs on the GUI thread.
  [The Dialog Test](tests/dialog.cpp) rejects the display when passing another watch, responds to
  the watch at the time of registration, immediately checks the response in the initial focus and
  the order of the return of the nested dialog.
- [watch test](../../appdemo/tests/watch_runtime.cpp) checks for expired handles, handles from
  different watch, duplicate responses, depth limits, and responses from different threads.
  [Signature checks](tests/test.cpp) verify the return types of the modal member functions and
  the parameters of `ExDialog::exec`.

## 2026-12-24 · Streams and sockets

- [Stream Test](tests/stream.cpp) checks the read and write of the pipe, event block after the
  receiver lifetime, `EPIPE` when the stream is destroyed in callback, and `ENOBUFS` and `Drained`
  according to the output limit.
- Checks for `ECONNREFUSED`, UDP datagrams, and address conversions for loopback TCP connections and
  rejected connections.
  Make sure the framer skips the noise and gathers incoming packets, discards the rest of the unread
  packets and packets that exceed the input limit.
  Checks the processing of multiple packets in a single datagram and the disposal of datagrams
  without a framer.
  Check if the socket is open even after `EDESTADDRREQ` and `EMSGSIZE`.
  A pseudoterminal tests raw-mode serial transmission and reception.
- [Connection test](tests/connection.cpp) and [Input test](tests/input.cpp) use `ExLink`, `link()`,
  `linked()`, `unlink()` and `ExButton::linkGroup()`.
- The connection test checks the connection of the `ExGate`, the expiration of the lifetime, the
  release according to the `Ex_Remove`, and the reconnection within the callback.
  If callback destroys the gate, make sure that `invoke()` returns `false`.
  If you block calls with `block()`, the connection will be maintained and if you reconnect, the
  block will not resolve.
  Checks if you can block your own gates in callback.
  Make sure that the lambda connected to `ExGateOf` is unlocked after its lifetime.
  Checks if the running lambda is retained until it returns when it connects another callback.
  Connect the removable lambda directly to `ExLife`, and make sure that if you disconnect, lambda
  disappears.
  Check the regular function, the null function pointer, and the `Ex_Remove` returned by lambda.
  If you change a connection to a member function in lambda or destroy the gate, make sure the
  existing lambda disappears.
  If the new lambda is not connected, only the lambda is destroyed and the existing connection is
  maintained.
- In the timer test, callback returns `Ex_Remove` and then restarts with `start()`.
  Checks if the same callback is called again, regardless of lifetime connection.
  If you pass the end-of-life receiver to `initBound()`, make sure that the timer stops even if you
  call `start()`.
- [Input test](tests/input.cpp) checks to see if the `ExHost`'s `onResize` connection is lost in the
  event of a receiver extinction.
  Checks whether the `consumed` stops passing keys or if the blocked gate does not receive keys.
  Also check if lambda is releasing their registration with `Ex_Remove`.
- The stream test checks to see if `Timeout` occurs once per cycle when idle.
  In fact, when you read or write data, you check to see if you count the latency again.
  Make sure that the input left in the buffer is not counted as a transfer even if the opponent
  continues to send it.
  If the wait time is `0`, ensure that the notification is turned off or that `Timeout` callback is
  safe to destroy the stream.
  Make sure to keep buffering even in the derived streams that replaced the I/O and standby
  procedures.
  It also checks to run its own procedure instead of `Timeout`.
  At the time, the test environment did not have a Windows compiler, so it was not possible to build
  or run a stream socket for Windows.
- When discarding packets or datagrams, make sure that the `Dropped` delivers the right reason and
  size.
  Checks packets that exceed the input limit or the datagram size and the rest that the framer fails
  to split.
  Check for datagrams without framer and local datagrams rejected by queues.
- If you take the input from within the framer, make sure it is rejected as `EBUSY`.
  If you call `close()` from within the framer, make sure that the packet forwarding stops after the
  framer returns.
- In `ExIoFifo`, make sure the server is open even if the write side repeats the connection and
  release.
  Checks if FIFO files are deleted when the server is closed.
  Checks whether the write server can write before the read side and also checks for `ENOENT`,
  `ENXIO`, and `EEXIST` errors.
- [Overlapped engine test](tests/overlap.cpp) checks `ExIoOverlap` with a fake port on Linux.
  Check the offset of the next read, the end of the stream, and the retry after 0 bytes read when
  split-read.
  After a short write, the remaining data is processed, write failures and instant failures, as well
  as a cancellation queue.
  Checks if the shared event you initialized at the start of the task is re-set as a result of
  another task that has already been completed or that you first reaped.
  Make sure you don't wake up further when there are no new results.
- [tmemfifo test](tests/memfifo.cpp) checks to insert and eject the ring buffer boundaries, discard
  the overflow data, and make temporary columns of `tail()`, `peek_at()`, `tail_span()` and
  `commit()`.

## 2026-12-20 · Select HarfBuzz in Visual Studio

- Check the width and cursor position of the completed and disassembled Hangul from
  [Basic configuration and HarfBuzz configuration](README.en.md#building-and-testing) to
  [Text placement test](tests/layout.cpp), half-angle Hangul cap and tab, and the number of emojis.
- NFC normalization checks for long-length combined characters and NUL between strings.
  Compare NFC to [Search for test](../../extkbldr/test/workfiles_test.cpp) and check the original
  position.
- Depending on [Build Inspection Procedures](workmemo.en.md#hangul-input-and-display), make sure
  that the default configuration for both apps is not HarfBuzz-dependent.

## 2026-12-20 · event delivery and file storage

- Make sure that registration and deletion are reflected after the callback exception is raised in
  [Connection test](tests/connection.cpp), and no previous messages are left in the queue slot.
  Linux checks if previous notifications are not delivered when you re-register or delete a file
  descriptor from the same event bundle.
- [Windows Test](tests/win32/text.cpp) checks the total of signals sent by both threads and the
  counter after the event restart.
- [Screen Editor test](../../extkbldr/test/editor_main.cpp) ensures that screen XML files
  are not saved to existing paths when they are changed or deleted externally.

## 2026-12-20 · Exiting window and saving project while typing

- [Input test](tests/input.cpp) checks whether closing a window or an input method in callback stops
  subsequent input transfers, or whether calling `close()` again in a window destruction
  notification can open a new window.
- [Storage Path Test](tests/utf8.cpp) verifies that it rejects the wrong filename.
  On Linux, check whether broken symbolic links are maintained when you save a project, if you
  restore the destination, if you can retry saving, and if the link points to a project file to
  prevent overwriting.

## 2026-12-20 · Korean Input Regression Test

- In [Text Conversion and Paths](tests/utf8.cpp), check for invalid UTF-8, mutual gates, built-in
  NUL, XML declarations and character references, Hangul filenames, long path font and PNG.
- The [keyboard tests](tests/hangul.cpp) cover all 11,172 modern Hangul syllables, consecutive
  consonants and Shift in Dubeolsik, splitting compound final consonants, repeated taps in
  Cheonjiin, and deletion during composition.
  [App Trial](tests/ex.sh) checks if the name edited by the built-in keyboard is saved in the
  configuration file.
- Compare pixel, width, cursor and click position, selection, and deletion of finished and
  disassembled types in [Text Placement](tests/layout.cpp).
  [Search](../../extkbldr/test/workfiles_test.cpp)
  and [Editor](../../extkbldr/test/texteditor_test.cpp)
  check the original position, preserve the selection of the combination, clear it once and focus
  switch.
- [XIM Mock Test](../../extkbldr/test/x11_input.cpp) checks for long-determined string
  and combination
  callbacks, and [IBus Test](../../extkbldr/test/x11_ibus.sh) checks for blank and open order and
  combination cancellations.
  [Windows Demo Test](tests/win32/ime.cpp) checks for IMM32 results, combination cursors, candidate
  regions and focus changes.

## 2026-12-20 · Window title, ExTk icon and font size

- [X11 Window Test](../../extkbldr/test/x11_resize.cpp) checks Hangul when opening a window and
  changing its title.
  [Input test](../../extkbldr/test/x11_queued.cpp) checks for normal keys and numberpad keyboard
  shortcuts.
- [Editor test](../../extkbldr/test/editor_main.cpp) checks the click position
  and text size settings of the menu next to the logo.
  [Text test](../../extkbldr/test/texteditor_test.cpp) scans for Hangul selection
  and scroll position after zooming in.

## 2026-12-20 · extkbldr File Navigation and Source Editing

- Added dark style and files, search, widget, settings, and preview views to
  [Editor](../../extkbldr/README.en.md).
  Linux uses [File Dialog](../../extkbldr/src/filedlg_posix.cpp) in the builder.
- [exWriteTextFile()](explat.h) writes a temporary file to the destination folder in the same way as
  [Save Project](exproject.cpp) and renames it.
  Use to save a single screen and UTF-8 text.
- Double-click the search results in [Editor Regression Test](../../extkbldr/test/editor_main.cpp)
  to see if the edits are maintained, cancel with `Esc`, and verify the transition to `Enter`.

## 2026-12-20 · extkbldr widget palette

- 19 types can be placed in [Palette](../../extkbldr/README.en.md).
  `+ Screen` checks for unsaved changes and creates a new document.
  If the window height is low, switch the palette page with the arrows and wheels.
- [XML and C++ widget connections](README.en.md#connecting-the-palette-to-c-widgets) added
  `ListView`, `Surface`, and `Dialog`.
  The [Gallery](../../extkbldr/ui/widgets.xml) contains 20 standard widgets to the root.

## 2026-12-20 · Full Screen Window

- With [ExWindow::showFullScreen()](../../docs/refdoc/en/api/ExWindow.md#showfullscreen), you can
  display the window in full screen from the beginning.
  A window that has already been displayed can be switched to full screen while keeping the handle.

## 2026-12-20 · Default API and toolkit separation

- The source and header of [Connect and manage lifetimes](../excu/exlink.h),
  [Focus navigation](../extk/exfocus.h), and [Screen Coordinate Conversion](../extk/exscreen.h)
  were moved to `libex2/` and the `Ex` and `ex` prefixes were applied.
- We offer five types `ExConnection`, `ExLifetime`, `ExWeakLifetime`, `ExFocusScope` and
  `ExScreenTransform` in [Primary header](../extk/extk2.h).
  The API name has changed, so build your apps and libraries together again.
- I moved the build target of [ExButton](exbutton.h) to `libextk`.
  [ExButtonGroup](exbuttongroup.h) then connected the selection event to `ExButton::connectGroup()`.
  The current name is `ExButton::linkGroup()`.
  XML's `<Button>` continues to be generated as [ExXmlButton](exbasic.h).

## 2026-12-20 · Rendering and Frame Transfer

- In [ExRender](../extk/exrender.cpp), the clip of drawing and parent canvas synthesis is
  separated, and the sibling sequence is changed to actually update the overlap.
- [ExSurface](exsurface.h) separates the image of the worker from the image displayed by the GUI.
  [appdemo2](../../appdemo2/README.en.md) supports message and callback tracking of shared widgets.

## 2026-12-19 · Start Development

- In the initial configuration, we built the default buttons, connection and life management, focus
  navigation, and screen coordinate conversion together in `libex2`.
- [exux2.h](exux2.h) releases shared widgets and layouts.
  [exbuilder.h](exbuilder.h) brings together XML documents and projects, code generation, and window
  management APIs.
- [extkbldr](../../extkbldr/README.en.md) builds separately as `make extkbldr`.

## Regression tests

| Area | Guaranteed Action | Tests |
| --- | --- | --- |
| Browse and edit files | Scans search locations and UTF-8 edits, detect external changes, check overwrites, and switch between screen and text tabs. | [Search for files](../../extkbldr/test/workfiles_test.cpp) · [Text](../../extkbldr/test/texteditor_test.cpp) · [File Window](../../extkbldr/test/filedlg_test.cpp) · [Integration](../../extkbldr/test/editor_main.cpp) |
| Palette and XML | Check all the placement buttons and move pages in a small window, protect new documents, save and reload. Check list view input, video pixel, modal response, and focus restore, and compare the rendering results of C++ generated with XML. | [Editor](../../extkbldr/test/editor_main.cpp) · [The list view](tests/xmllistview.cpp) · [Gallery](../../extkbldr/test/widgets_main.cpp) |
| Full Screen | Verify the logical resolution of fb0 and recovery in case of creation failure. X11 checks window size, border, full-screen status, re-display and handle reuse after hiding. | [fb0](tests/test.cpp) · [X11](tests/x11/fullscreen.cpp) |
| C++ Declaration | The return type of the read-only tree, ID, radio group lookup, and the exception specification of the coordinate and frame API are checked. The previous and next sibling of the root widget returns an empty pointer. | [the Tree Circuit](tests/test.cpp) |
| rendering | Compares the memory pixel and partial transfer screen independently of the computed values in nested dedicated canvas, screening, moving, hiding, and reordering. Also check the translucent pixel and recovery after the resize failure. | [The Pixel Comparison](tests/render.cpp) |
| Frame Passing | The GUI only draws the latest frames that are completed. If you destroy or re-initialize during the operation, you will refuse to issue an existing handle. | [worker synchronization](tests/surface.cpp) |
| Optional Glies | Check the number of 4frame GUI upload pixel and the composite color. Runs on a `test-gles` target. | [EGL pbuffer](tests/gles/composite.cpp) |
| App Commands | 255 Checks the byte path and over-length rejection, message and callback history of subsequent commands, and saving settings. | [X11 Auto Input](tests/ex.sh) |
| Window and input | When you destroy a fb0 window, you unregister the handle for that window and its sub-independent window. If you hide the widget, it stops repeating, and the entry callback does not pass a push to the separate widget. | [Enter Window and Button](tests/test.cpp) |
| The widget separates | Cleans the input state of the subtree. If the parent is blocked or disappears from the focus callback, it will not point to the previous target. The order change in the same parent keeps the input. | [Focus and separation](tests/focus.cpp) |
| Standalone Window | The position of the independent window does not add the offset of the upper panel, and the focus path also ends in that window. | [Coordinates and focus](tests/focus.cpp) |
| Image | If you only read PNG information, the pixel and Cairo surfaces are empty. Re-reading with the same object will get the actual pixel. | [Image queries](tests/test.cpp) |
| fb0 Resolution | Rotating the 800×480 panel 90° or 270° will keep the windows and canvas 480×800 even after initial `WM_SIZE` processing. | [Window Size](tests/test.cpp) |
| Dilemma to destroy | Even if the destruction listener returns `Ex_Break`, it will call a completed callback and exit the nested loop from the inside. | [Destruction and Nesting](tests/dialog.cpp) |
| Watch End | A watch that uses an existing main thread does not call `join()` at the end. | [Main Watch](tests/connection.cpp) |
| timer | Calculates the initial expiry time based on the forging time at the time of booking. Block copy and move at compile stage and stop repeating if the receiver of `initBound()` disappears. | [timer lifetime](tests/connection.cpp) |
| Enter by | Disable pointer messages sent to the popup window only. Keeps    messages and auto-repeats in other windows. | [Untitled Message](tests/dialog.cpp) |
| Popup Hiding | `setVisible(false)` cancels the open session. The same popup can clean up an existing session and reopen it. | [Cancel and re-run](tests/dialog.cpp) |
| Touch Drag | Pass the evdev navigation table in order. Drag returned when more than one row was moved, but not if you taped it from the same location. | [Rotating screen touch](tests/appdemo2/touch.cpp) |
| Images and text | Check inheritance from `ExBasic` and verify image placement, text rendering, and pixels after clearing the image in `ExLabel` and `ExButton`. | [testWidgets(), testImageWidgets()](tests/test.cpp) |
| Button Link | `ExButton::linkGroup()` rejects expired tokens and duplicate registrations. If the receiver life is over or disconnects, you can re-register, and if you destroy the button, the connection will be lost. | [Button connection and lifetime](tests/input.cpp) |
| The Button Group | No single, multi-choice duplicates can be registered in a living group. You can re-register after the group expires. | [Group Registration](tests/input.cpp) |
| Search message | Skips messages from receivers where `seekMessage()` and `getMessage()` have expired. | [Queue circulation and lifetime](tests/connection.cpp) |
| Register a listener | Both the listener you add to the middle and end of the list does not run on the event and nested calls you are registering. | [Callback Tour](tests/connection.cpp) |
| Streams and sockets | Events stop when the receiver expires. A callback can safely destroy the handle. Writes that exceed the output limit fail with `ENOBUFS` and can resume after `Drained`. The framer splits streams and datagrams into packets in the same way. Tests cover loopback TCP and UDP and serial I/O with a pseudoterminal. | [Streams and sockets](tests/stream.cpp) |

The build command and the backend test method are outlined in
[Usage](README.en.md#building-and-testing).
