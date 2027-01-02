# libexux change log

[한국어](CHANGELOG.md)

[Project Change History](../../docs/refdoc/libexux.en.md) · [Implementation notes](workmemo.en.md) ·
[API index](../../docs/refdoc/en/api/README.md) ·
[Application index](../../docs/refdoc/en/app/README.md)

## 2027-01-02 · Drawing and document editing

- [Drawing tests](tests/exgl/drawing.h) check that nested callbacks restore paths and clips.
  [Cairo tests](tests/cairo.cpp) exercise both renderers on the same canvas.
- [Layout tests](tests/layout.cpp) cover paragraphs and color ranges.
  [Document tests](tests/document.cpp) cover UTF-8 edits and searches.
  [Editor tests](tests/editor.cpp) check selection and wrapping.
- [X11 clipboard tests](tests/x11/clipboard.cpp) check text transfers.
  [Fullscreen tests](tests/x11/fullscreen.cpp) cover canvas resizing.

## 2026-12-31 · Protecting build outputs and handling consecutive input events

- [Command-line tests](../../extkbldr/test/run.sh) check that generating and building preserve
  other project XML files and user entry points at the executable path, even if the file changes
  after generation.
- [Generation tests](../../extkbldr/test/gen_main.cpp) cover X11 event and type name conflicts,
  C++17 parameter attributes, and regeneration with an older UI entry point.
- [Editor tests](../../extkbldr/test/editor_main.cpp) cover pointer cancellation and placement on
  hidden roots.
  [Popup tests](tests/appdemo2/x11.cpp) cover consecutive and diagonal moves before painting.

## 2026-12-30 · Menu and popup input areas

- The [combo box tests](tests/test.cpp) check selection before the first paint, outside clicks,
  focus restoration, isolated screen bounds, and redraws when opening and closing the popup.
  They compare popup placement after a direct `setSize()` call and anchor layout by `setGeometry()`.
- The [editor tests](../../extkbldr/test/editor_main.cpp) check input bounds immediately after
  opening or closing a menu or resizing the window.
  They also check that moving between commands redraws only the two affected rows.
- The [appdemo2 tests](tests/appdemo2/x11.cpp) check redraws when selecting or expanding menu
  items, moving a popup, and switching keyboard layouts.
  They compare partial and full redraws after moving a popup diagonally with Korean and English
  titles in NanumGothic.

## 2026-12-29 · Saving and code generation in extkbldr

- [Editor tests](../../extkbldr/test/editor_main.cpp) cover the first save, external project
  changes, source synchronization, drag cancellation, hidden widgets, multiple selection,
  and changes to resource paths.
  They check the outline, movement, and undo behavior of a button selected with a hidden widget.
- [Generation tests](../../extkbldr/test/gen_main.cpp) cover X11 name conflicts, handlers
  mentioned in comments, and existing files without generation markers.
  They also check class names after UI-only regeneration and `const` placement on value parameters.
- [Command-line tests](../../extkbldr/test/run.sh) check missing option values, Korean project
  names, output conflicts, and user code preservation after relocating a project.
  They verify that even `--force` rejects build outputs that would overwrite an input XML file.
  They compare the original modules after building and running `clean` in a separate directory.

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

-  Toolkit types and enumerators use `Ex`.
  Filenames and free functions use `ex`.
  The [widget tests](tests/test.cpp) check the `ExWidget → ExBasic → ExLabel → ExButton` inheritance
  chain and image rendering.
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

- The [message processing test](tests/win32/message.cpp) checks lock ownership in window procedures
  that `ExMsgFifo::filter()` and `ExPeekMessage()` call in single-threaded and two-threaded runs.
  If a mouse input filter hides or destroys the dialog, no modal session should start.
  The test checks that the next run accepts a modal response and verifies the `WM_QUIT` exit code.
- The [Windows app test](tests/appdemo2/win32.cpp) with `--move-size` checks that the GUI thread
  keeps displaying the time computed by the Main Watch as the window moves or resizes.
  [Development note 11][demo-locks] describes startup and shutdown order, lock scope, and test
  results for both demos.

[demo-locks]: ../../docs/devnote/en/11_Window_Message_Thread_Design.md#6-execution-order-and-locking-in-the-two-demos

## 2026-12-27 · Use the intrusive red-black tree for timer scheduling

- The [timer test](../../appdemo/tests/watch_timer.cpp) checks scheduling order for timers with
  identical deadlines, the position of a rescheduled timer, and the limit on callbacks per pass.
  It also checks how repeating timers handle missed intervals.
  When the clock counter wraps to 0, the test verifies expiration order and rescheduling.
  For 4,096 scheduling, cancellation, and expiration operations on 96 timers, the test compares
  the order and wait times against an array-based calculation.
- The [connection test](tests/connection.cpp) checks that the old schedule stays canceled when
  a timer callback cancels or restarts the timer or when the receiver or timer is destroyed.
- The [watch benchmark](../../appdemo/tests/watch_bench.cpp) measures the cost
  of inserting a timer between existing deadlines and canceling it.
  It compares callback and rescheduling costs for repeating timers with a common deadline,
  with and without an additional one-shot timer that expires later.
  [Development note 18](../../docs/devnote/en/18_ExTimer_Intrusive_Red_Black_Tree.md)
  describes the test conditions and results.

## 2026-12-27 · Reusing glyph layouts for buttons and list views and selecting EXGL

- The [text layout test](tests/layout.cpp) covers changes to the contents of the same
  buffer, font size changes, invalid UTF-8, and long strings.
- The [EXGL test](tests/exgl/widgets.cpp) checks button states, damaged regions,
  list view scrolling, and unaligned solid fills.
  See the [renderer configurations](README.en.md#choosing-a-renderer-for-buttons-and-list-views)
  for build commands.

## 2026-12-26 · Use the same watch for modal registration and response

- Pass `*exWatchDisp` to `exec(watch, initialFocus)` in [ExDialog](exdialog.h).
  During `runGui()`, the modal loop runs on the GUI thread.
  The [dialog test](tests/dialog.cpp) checks that passing a different watch
  prevents the dialog from opening.
  It also checks responses on the original watch, immediate responses during initial focus,
  and the order in which nested dialogs return.
- The [watch test](../../appdemo/tests/watch_runtime.cpp) covers expired handles, handles
  from another watch, duplicate responses, nesting limits, and responses from other threads.
  [Signature checks](tests/test.cpp) verify the return types of the modal member
  functions and the parameters of `ExDialog::exec`.

## 2026-12-24 · Streams and sockets

- The [stream test](tests/stream.cpp) checks pipe reads and writes, event suppression
  after the receiver expires, `EPIPE` when a callback destroys the stream,
  and `ENOBUFS` and `Drained` at the output limit.
- The test covers TCP loopback connections, `ECONNREFUSED` for refused connections, UDP datagrams,
  and address conversions.
  It checks that the framer skips noise, assembles packets from fragments, and discards unread
  packet tails and packets that exceed the input limit.
  It also covers multiple packets in one datagram and discarding datagrams without a framer.
  The socket must stay open after `EDESTADDRREQ` and `EMSGSIZE`.
  A pseudoterminal tests raw-mode serial transmission and reception.
- The [connection test](tests/connection.cpp) and [input test](tests/input.cpp) use
  `ExLink`, `link()`, `linked()`, `unlink()`, and `ExButton::linkGroup()`.
- The connection test covers replacing an `ExGate` connection, disconnecting on expiration
  or `Ex_Remove`, and reconnecting inside a callback.
  If the callback destroys the gate, `invoke()` must return `false`.
  The test checks that `block()` preserves the connection and that reconnecting leaves the gate
  blocked.
  A callback can also block its own gate.
  The test verifies that `ExGateOf` releases a lambda when the associated lifetime ends.
  A running lambda must stay alive until it returns, even if it connects another callback.
  The test connects a move-only lambda directly with `ExLife` and checks that disconnecting
  destroys the lambda.
  It also covers free functions, null function pointers, and lambdas that return `Ex_Remove`.
  Switching to a member function or destroying the gate must destroy the original lambda.
  If a new lambda fails to connect, only the new lambda is destroyed.
  The previous connection remains active.
- After a callback returns `Ex_Remove`, the timer test calls `start()`.
  With or without a lifetime binding, the same callback must run again.
  If `initBound()` receives an expired receiver, the timer must stay stopped even after
  a call to `start()`.
- The [input test](tests/input.cpp) checks that `ExHost` disconnects
  `onResize` when the receiver expires.
  It verifies that `consumed` stops key propagation, blocked gates receive no keys, and a lambda
  can unregister itself by returning `Ex_Remove`.
- The stream test checks that an idle stream receives one `Timeout` per interval.
  Actual reads and writes restart the idle timer.
  Input left in a full buffer does not count as a transfer even if the peer keeps sending.
  The test verifies that a timeout of `0` disables notifications and that the `Timeout` callback
  can safely destroy the stream.
  Derived streams that override the I/O and wait procedures must retain buffering and run their
  own procedure in place of `Timeout`.
  No Windows compiler was available for this test, so the Windows stream and socket code was
  neither built nor run.
- The test checks that `Dropped` reports the correct reason and size for each discarded packet
  or datagram.
  Cases include packets larger than the input limit or the datagram, leftover bytes the framer
  cannot split, datagrams without a framer, and local datagrams the queue rejects.
- Reading input from inside the framer must fail with `EBUSY`.
  If the framer calls `close()`, packet delivery must stop when the framer returns.
- The `ExIoFifo` test checks that the server stays open as writers connect and disconnect
  repeatedly and that closing the server removes the FIFO file.
  It also covers writing from a server before a reader connects and the `ENOENT`, `ENXIO`,
  and `EEXIST` errors.
- The [overlapped I/O test](tests/overlap.cpp) uses a mock port on Linux to check `ExIoOverlap`.
  It checks the next offset after a partial read, end of stream, and retries after a zero-byte read.
  It also covers the remaining data after a short write, write failures, immediate failures,
  and waiting for cancellation.
  When starting an operation resets the shared event, the test checks whether another completed
  operation or a result collected earlier signals it again.
  No further wakeup should occur without a new result.
- The [tmemfifo test](tests/memfifo.cpp) covers writes and reads across the ring
  buffer boundary, discarded overflow data, the temporary slot in `tail()`,
  `peek_at()`, `tail_span()`, and `commit()`.

## 2026-12-20 · ICU settings in Visual Studio

- In the [built-in and external ICU configurations](README.en.md#building-and-testing),
  the [text layout test](tests/layout.cpp) checks width and cursor positions for precomposed
  and decomposed Hangul, halfwidth Hangul jamo, tabs, and the number of cells occupied by emoji.
- NFC tests cover combining characters that expand during normalization and Hangul after an
  embedded NUL.
  The [search test](../../extkbldr/test/workfiles_test.cpp) checks positions
  in the original text after NFC comparison.
- The [build checks](workmemo.en.md#hangul-input-and-display) verify that `appdemo2` and
  `extkbldr` use the ICU library built into Windows by default.

## 2026-12-20 · Event delivery and saving files

- The [connection test](tests/connection.cpp) verifies that registrations and removals still
  take effect after a callback throws and that queue slots retain no previous messages.
  On Linux, removing or re-registering a file descriptor within the same event batch must
  suppress stale notifications.
- The [Windows test](tests/win32/text.cpp) checks the total number of signals from two
  threads and the counter after event reinitialization.
- The [screen editor test](../../extkbldr/test/editor_main.cpp) verifies that the editor refuses
  to overwrite a screen XML file after another program changes or deletes it.

## 2026-12-20 · Closing a window and saving a project during text input

- The [input test](tests/input.cpp) checks that closing a window or input method
  in a callback stops further input delivery.
  A new window must still open after a destruction notification calls `close()` again.
- The [save path test](tests/utf8.cpp) checks that invalid filenames are rejected.
  On Linux, saving a project must preserve broken symbolic links, allow a retry after the
  target is restored, and prevent overwrites when a link points to a project file.

## 2026-12-20 · Korean Input Regression Test

- The [character conversion and path tests](tests/utf8.cpp) cover invalid UTF-8,
  surrogates, embedded NULs, XML declarations and character references, Hangul
  filenames, and fonts and PNGs on long paths.
- The [keyboard tests](tests/hangul.cpp) cover all 11,172 modern Hangul syllables,
  consecutive consonants and Shift in Dubeolsik, splitting compound final consonants,
  repeated taps in Cheonjiin, and deletion during composition.
  The [app test](tests/ex.sh) verifies that the configuration file stores
  the name edited with the built-in keyboard.
- The [text layout test](tests/layout.cpp) compares pixels, widths, cursor and click
  positions, selection, and deletion for precomposed and decomposed Hangul.
  The [search](../../extkbldr/test/workfiles_test.cpp)
  and [editor](../../extkbldr/test/texteditor_test.cpp) tests check original text positions,
  selection preservation during composition, undoing a commit in one step, and focus changes.
- The [mock XIM test](../../extkbldr/test/x11_input.cpp) covers long committed
  strings and composition callbacks.
  The [IBus test](../../extkbldr/test/x11_ibus.sh) checks the order of spaces
  and newlines and cancellation of composition.
  The [mock Windows test](tests/win32/ime.cpp) checks IMM32 results, the composition
  cursor, the candidate area, and focus changes.

## 2026-12-20 · Window title, ExTk icon, and font size

- The [X11 window test](../../extkbldr/test/x11_resize.cpp) checks Hangul in the title
  when opening a window and changing its title.
  The [input test](../../extkbldr/test/x11_queued.cpp) checks shortcuts
  on the main keyboard and numeric keypad.
- The [editor test](../../extkbldr/test/editor_main.cpp) checks click positions
  and text size settings in the menu next to the logo.
  The [text test](../../extkbldr/test/texteditor_test.cpp) checks Hangul
  selection and scroll position after zooming in.

## 2026-12-20 · extkbldr File Navigation and Source Editing

- The [editor](../../extkbldr/README.en.md) now has a dark theme and views
  for files, search, widgets, settings, and preview.
  On Linux, the builder uses its own [file dialog](../../extkbldr/src/filedlg_posix.cpp).
- [exWriteTextFile()](exproject.h) writes a temporary file in the destination directory and renames
  it, just as [project saving](exproject.cpp) does.
  It saves individual screens and UTF-8 text files.
- The [editor regression test](../../extkbldr/test/editor_main.cpp) verifies that double-clicking
  a search result preserves edits, `Esc` cancels the switch, and `Enter` confirms it.

## 2026-12-20 · extkbldr widget palette

- The [palette](../../extkbldr/README.en.md) offers 19 widget types.
  `+ Screen` checks for unsaved changes before creating a document.
  In a short window, use the arrows or mouse wheel to switch palette pages.
- The [XML and C++ widget mappings](README.en.md#connecting-the-palette-to-c-widgets)
  now include `ListView`, `Surface`, and `Dialog`.
  The [gallery](../../extkbldr/ui/widgets.xml) includes all 20 standard
  widget types, counting the root.

## 2026-12-20 · Full Screen Window

- [ExWindow::showFullScreen()](../../docs/refdoc/en/api/ExWindow.md#showfullscreen)
  opens a window in full-screen mode.
  An existing window can switch to full-screen mode without changing its handle.

## 2026-12-20 · Separating the core API from the toolkit

- The sources and headers for [connections and lifetime management](../excu/exlink.h),
  [focus navigation](../extk/exfocus.h), and [screen coordinate conversion](../extk/exscreen.h)
  moved to `libex2/` and adopted the `Ex` and `ex` prefixes.
- The [public header](../extk/extk2.h) exposes five types, `ExConnection`, `ExLifetime`,
  `ExWeakLifetime`, `ExFocusScope`, and `ExScreenTransform`.
  Rebuild the apps and libraries together to pick up the new API names.
- [ExButton](exbutton.h) moved to the `libexux` build.
  [ExButtonGroup](exbuttongroup.h) used `ExButton::connectGroup()` at
  the time to connect selection events.
  The function is now called `ExButton::linkGroup()`.
  The builder still generates [ExXmlButton](exbasic.h) for the XML `<Button>` tag.

## 2026-12-20 · Rendering and Frame Transfer

- [ExRender](../extk/exrender.cpp) uses separate clips for drawing
  and compositing onto the parent canvas.
  Reordering siblings updates the area where they overlap.
- [ExSurface](exsurface.h) keeps the worker image separate from the image the GUI displays.
  [appdemo2](../../appdemo2/README.en.md) can trace messages and callbacks for common widgets.

## 2026-12-19 · Initial design

- [libexux](Makefile) provides common widgets and the builder runtime.
  [HanShape](exhanshape.cpp) positions FreeType glyphs for common widgets and `appdemo2`.
  Link `libexux`, `libex2`, and the system libraries in that order for static builds.
- The initial design groups buttons with the common widgets.
  The first build included `ExButton` in `libex2` alongside connection and lifetime management,
  focus navigation, and screen coordinate conversion.
- [exux2.h](exux2.h) exposes common widgets and layouts.
  [exbuilder.h](exbuilder.h) provides APIs for XML documents and projects,
  code generation, and window management.
- Build [extkbldr](../../extkbldr/README.en.md) separately with `make extkbldr`.

## Regression tests

| Area | Expected behavior | Tests |
| --- | --- | --- |
| Library selection | Check `EXLIBNAME`, the static link order, and the installation of both shared libraries with `appdemo2`. | [Widget tests](tests/test.cpp) · [Link tests](../../appdemo/tests/library_links.sh) |
| Build settings | Check that unchanged `.a.abi` files survive `strip` and that the build restores missing or incorrect files. Check the archive paths and mismatch diagnostics in generated projects. | [Build tests](../../mkcore/test-build.sh) · [Builder tests](../../extkbldr/test/run.sh) |
| File navigation and editing | Search results point to the correct positions. Tests cover UTF-8 editing, external changes, overwrite confirmation, and switching between screen and text tabs. | [Files and search](../../extkbldr/test/workfiles_test.cpp) · [Text](../../extkbldr/test/texteditor_test.cpp) · [File dialog](../../extkbldr/test/filedlg_test.cpp) · [Integration](../../extkbldr/test/editor_main.cpp) |
| Palette and XML | Tests cover every placement button, paging in small windows, protection against losing edits, saving, and reloading. They also check list view input, video pixels, modal responses, and focus restoration, and compare XML rendering with generated C++ output. | [Editor](../../extkbldr/test/editor_main.cpp) · [List view](tests/xmllistview.cpp) · [Gallery](../../extkbldr/test/widgets_main.cpp) |
| Full screen | Tests verify logical resolution on fb0 and recovery from window creation failures. X11 tests check size, borders, full-screen state, and handle reuse when showing a hidden window again. | [fb0](tests/test.cpp) · [X11](tests/x11/fullscreen.cpp) |
| C++ declarations | Tests verify return types for read-only tree traversal and ID and radio group lookups, along with exception specifications for coordinate and frame APIs. Both sibling queries on the root widget return null pointers. | [Declarations and tree traversal](tests/test.cpp) |
| Rendering | Tests compare in-memory pixels and partial screen transfers with independently calculated values for nested private canvases, occlusion, movement, hiding, and reordering. They also check translucent pixels and recovery after a failed resize. | [Pixel comparison](tests/render.cpp) |
| Frame transfer | The GUI draws only the latest completed frame. If the surface is destroyed or reinitialized during an update, the old handle can no longer publish a frame. | [Worker synchronization](tests/surface.cpp) |
| Optional GLES | The separate `test-gles` target checks GUI pixel upload counts and composited colors over 4 frames. | [EGL pbuffer](tests/gles/composite.cpp) |
| App commands | Tests cover 255-byte paths, rejection of longer paths, message and callback logs for subsequent commands, and saving settings. | [Automated X11 input](tests/ex.sh) |
| Windows and input | Destroying an fb0 window unregisters its handle and those of its independent child windows. Hiding a pressed widget stops auto-repeat. Widgets detached by the pointer entry callback do not receive the press. | [Window and button input](tests/test.cpp) |
| Widget detachment | Detaching a subtree clears its input state. Focus no longer points to the previous target if a parent is blocked or disappears during a focus callback. Reordering children of the same parent preserves input state. | [Focus and detachment](tests/focus.cpp) |
| Independent windows | The position of an independent window excludes the parent panel’s offset. The focus path ends at that window. | [Coordinates and focus](tests/focus.cpp) |
| Images | Reading only PNG metadata leaves the pixel buffer and Cairo surface empty. Loading the image again with the same object supplies the pixels. | [Image queries](tests/test.cpp) |
| fb0 resolution | Rotating an 800×480 panel by 90° or 270° keeps the window and canvas at 480×800 even after the first `WM_SIZE` message. | [Window size](tests/test.cpp) |
| Dialog destruction | Even when the destruction listener returns `Ex_Break`, the completion callback runs and nested loops exit from the innermost loop outward. | [Destruction and nested loops](tests/dialog.cpp) |
| Watch shutdown | The Main Watch runs on the existing main thread and skips `join()` on shutdown. | [Main Watch](tests/connection.cpp) |
| Timers | The timer computes its first deadline from the monotonic clock at scheduling time. Compile-time checks prevent copying and moving. Repetition stops when the receiver passed to `initBound()` expires. | [Timer lifetime](tests/connection.cpp) |
| Per-window input | Suppress pointer messages only for the window that opens the popup. Preserve release messages and auto-repeat in other windows. | [Per-window messages](tests/dialog.cpp) |
| Hiding a popup | `setVisible(false)` cancels the active session. The popup can reopen after cleanup. | [Cancellation and reopening](tests/dialog.cpp) |
| Touch dragging | The app receives evdev motion samples in order. Dragging at least one row away and back leaves the row unselected. Tapping the same position selects it. | [Touch on a rotated display](tests/appdemo2/touch.cpp) |
| Images and text | Check inheritance from `ExBasic` and verify image placement, text rendering, and pixels after clearing the image in `ExLabel` and `ExButton`. | [testWidgets(), testImageWidgets()](tests/test.cpp) |
| Button connections | `ExButton::linkGroup()` rejects expired tokens and duplicate registrations. A button can register again after the receiver expires or the connection is removed. Destroying the button disconnects it. | [Button connections and lifetime](tests/input.cpp) |
| Button groups | Both single- and multiple-selection groups reject duplicate registrations while the group is alive. A button can register again after the group is destroyed. | [Group registration](tests/input.cpp) |
| Message lookup | `seekMessage()` and `getMessage()` skip messages whose receivers have expired. | [Queue wraparound and lifetime](tests/connection.cpp) |
| Listener registration | A listener added in the middle or at the end of the list does not run during the current event or any nested calls. | [Callback traversal](tests/connection.cpp) |
| Streams and sockets | Events stop when the receiver expires. A callback can safely destroy the handle. Writes that exceed the output limit fail with `ENOBUFS` and can resume after `Drained`. The framer splits streams and datagrams into packets in the same way. Tests cover loopback TCP and UDP and serial I/O with a pseudoterminal. | [Streams and sockets](tests/stream.cpp) |

See the [usage guide](README.en.md#building-and-testing) for build commands
and backend-specific tests.
