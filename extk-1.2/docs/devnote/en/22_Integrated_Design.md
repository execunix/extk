# EXTK 1.2 design and migration guide

[한국어](../22_Integrated_Design.md)

[Development notes](README.md) · [Design rationale](../../../../DESIGN.en.md) · [API index](../../refdoc/en/api/README.md) · [Previous note 21](21_ExTk_Library_Layout.md) · [Next note 23 · exDrawText call paths and layout reuse](23_DrawText_Call_Paths.md)

2026-12-29 · Nine commits from the branch point `2048839d` through `cbb32ed3` and subsequent working tree changes · [Design decisions by commit and verification results](../../../../DESIGN.en.md#14-branch-history-and-implementation)

Moving a panel in [appdemo](../../../appdemo/) requires only `libex2`. Scrolling a list view or entering Korean text in [appdemo2](../../../appdemo2/) also uses `libexux`. Both apps use the same graphics core.

**Design decision** — Console and GUI builds compile the common sources with their own settings. Each GUI app chooses which libraries to link based on the widgets it uses and selects its drawing backend. The implementation adopts the four source directories and public headers discussed in [note 20](20_ExTk_Library_Design.md) and [note 21](21_ExTk_Library_Layout.md). `libexux` provides common widgets and the builder runtime and depends on the GUI core `libex2`.

---
## 1. Headers and link order by application

| Use | Public header | Static link order | Examples |
| --- | --- | --- | --- |
| Console and communication | [`<excu2.h>`](../../../libex2/excu/excu2.h) | `libec2` | [appcore](../../../appcore/) |
| Widget tree and custom drawing | [`<extk2.h>`](../../../libex2/extk/extk2.h) | `libex2` | [appdemo](../../../appdemo/) |
| Common widgets and layouts | [`<exux2.h>`](../../../libex2/exux/exux2.h) | `libexux` → `libex2` | [appdemo2](../../../appdemo2/), [apptetris](../../../apptetris/), [appcai](../../../appcai/) |
| XML screens, projects, and code generation | [`<exbuilder.h>`](../../../libex2/exux/exbuilder.h) | `libexux` → `libex2` | [appkodi](../../../appkodi/), [extkbldr](../../../extkbldr/) |

Place system libraries after the libraries in the table. Because `libex2` also compiles [excu](../../../libex2/excu/) directly, link each executable with only one of `libec2` and `libex2`. Define `EX_CORE_ONLY` for every translation unit in a console build. GUI builds include graphics operations from [exgl](../../../libex2/exgl/) and windows, messages, and modal loops from [extk](../../../libex2/extk/).

[exux](../../../libex2/exux/) contains the `libexux` [build rules](../../../libex2/exux/Makefile), [tests](../../../libex2/exux/tests/), [guide](../../../libex2/exux/README.en.md), and builder runtime. Build the [editor](../../../extkbldr/src/) separately on the host.

[Library dependencies](21_ExTk_Library_Layout.md#23-current-library-dependencies) map source directories to build targets. The [appcore design](../../../appcore/SDD.en.md) explains how response validation determines whether to keep sending requests. The [appdemo design](../../../appdemo/SDD.en.md) describes how the screen reflects channel results.

---
## 2. Widget hierarchy and XML

![Five direct subclasses of ExWidget and the standard widgets under ExBasic](img/22-01-widget-hierarchy.svg)

[View the original widget diagram](img/22-01-widget-hierarchy.svg) · [API hierarchy and C++ example](../../refdoc/en/api/ClassHierarchy.md#libexux)

Arrows show C++ inheritance. The parent passed at creation determines which widget contains another on screen. For example, an `ExButton` created as a child of an `ExPanel` derives from `ExLabel`.

| Role | Declaration or factory | Behavior |
| --- | --- | --- |
| Common properties and events | [ExBasic](../../../libex2/exux/exbasic.h) | Provides IDs, position, size, anchors, appearance, `findById()`, and `on()`. |
| Image only | `<Image>` → `ExLabel::createImage()` | Uses `src` and `fit`. Draws a placeholder if the image is missing. |
| Image and text | `<Label>` → `ExLabel::create()` | Adds `text`, `align`, and `valign` to `src` and `fit`. Draws only text when `src` is empty. |
| C++ button | [ExButton](../../../libex2/exux/exbutton.h) | Inherits image and text support from `ExLabel`. The integer command ID is separate from the string widget ID. |
| XML button | `<Button>` → `ExXmlButton` | Derives directly from `ExBasic` and emits `Press`, `Release`, and `Click`. |

An `<Image>` inside `<Resources>` registers a resource. An `<Image>` on screen displays it. The two display tags share a C++ type but have separate properties and factories in the [registry](../../../libex2/exux/exbasic.cpp). The [code generator](../../../libex2/exux/excodegen.cpp) selects the factory with `ExClass::cppFactory` so generated widgets expose the same properties as widgets loaded from XML.

The [widget tree example](../../extk.api/intro/en/libex2-05.md#11-widget-inheritance) detaches a button from a panel and checks `getParent()` and `ExIsBase<ExLabel>()` separately. Detaching the button preserves the image and text features it inherits from the label.

---
## 3. Events, messages, and lifetimes

| Operation | Behavior and lifetime rules |
| --- | --- |
| Wake a thread | [ExEvCnt](../../../libex2/excu/exthread.h) accumulates signals. `ExWatch` uses `evWake`. Use `ExMutex` for recursive locking and `ExAutoLock` for scoped locking. |
| Handle a widget event | [ExEvent](../../../libex2/exux/excore.h) distinguishes `Click`, `Change`, `Press`, and `Release`. Generated handlers take `ExBasic& sender, int32 value`. |
| Post work to a watch | [ExWatch](../../refdoc/en/api/ExWatch.md) stores the callback and data addresses. The default queue holds 64 posts. `postBatch()` requires space for the whole batch. Keep both objects alive until the work completes. |
| Deliver a GUI message | The 256-slot [ExMsgFifo](../../refdoc/en/api/ExMsgFifo.md) copies [ExMsg](../../refdoc/en/api/ExMsg.md) under the lock. `u64[2]` holds 16 bytes. The sender manages the lifetimes of objects referenced by pointers. |
| Respond to a modal call | When `exWatchDisp` is set, only that watch can enter the [GUI modal loop](../../../libex2/extk/exmodal.cpp). Each call registers an `ExModalCtrl`. The watch records only the first response for each `ExModalHandle`. The innermost call returns first. |

During `ExApp::runGui()`, the Main Watch handles common I/O. On the GUI thread, `exWatchDisp` handles input, modal loops, and display updates. [ExPostMessage()](../../../libex2/extk/exmessage.cpp) enqueues a message and wakes `exWatchDisp` when necessary. `ExMsgFifo::post()` only enqueues the message. Pass `*exWatchDisp` to [ExDialog::exec()](../../../libex2/exux/exdialog.cpp).

[Core settings](../../../libex2/CORE.en.md) control the post queue capacity, the number of posts processed per pass, and the timer check interval independently. [Timers](../../refdoc/en/api/ExTimer.md) accept millisecond delays with `start()`, relative microsecond delays with `startUs()`, and absolute microsecond deadlines with `startAt()`.

[Streams](../../refdoc/en/api/ExStream.md) limit bytes sent and write attempts so other I/O can run. [Request tracking](../../../appcore/src/protocol.h) checks the session, sequence number, size, and timestamp in each response. Receiving bytes and confirming a valid response are separate events. Compare stream timeout errors against `EX_TIMEDOUT`.

### 3.1. From a message to a frame

![ExPostMessage copies the message. The watch on the GUI thread then handles messages and expired timers, presents a frame, collects widgets, and waits for I/O.](img/22-02-gui-dispatch.svg)

[View the original message flow diagram](img/22-02-gui-dispatch.svg)

In the [GUI loop](../../../libex2/extk/exmodal.cpp), `dispatch()` handles up to 64 messages per call. The loop then invokes up to 64 due timers. The limits are independent. If messages remain, the loop checks I/O with a zero timeout. On Windows, every eighth dispatch slot checks the native queue first, even under continuous internal traffic.

The wakeup callback for `evWake` handles [work posted to a watch](../../../libex2/excu/exwatch.cpp). A nested modal loop also checks for remaining posts on entry. By default, the watch checks deadlines every eight posted callbacks and defers the remaining work when a timer is due. Queue capacity and the per-dispatch limit are separate settings.

| Condition | Next action |
| --- | --- |
| The message receiver expires | [ExMsgFifo](../../../libex2/extk/exmessage.cpp) skips expired entries. When full, it reclaims expired slots and keeps the remaining messages in order. Posting fails if the queue still has no room. |
| Another dialog opens during a response | [Nested calls](12_Sync_Popup_Nested_Loop_Design.md) return from the inside out. An [asynchronous dialog](13_Async_Popup_Completion.md) releases its slot before invoking the completion callback. |
| A communication callback closes or replaces a stream | [ExGate](16_ExGate_Design.md) checks the target lifetime, and [ExStream](15_ExStream_Design.md) checks for a change of attachment. Processing for the old connection stops before it can affect the new one. |
| The separate GUI thread exits | [ExApp::runGui()](../../../libex2/extk/exapp.cpp) releases the Main Watch lock before waiting for the GUI thread to exit. It clears messages from the previous session and restores the watch pointers. |

[Window messages and threads](11_Window_Message_Thread_Design.md) compares the single-threaded and split configurations. The [timer design](18_ExTimer_Intrusive_Red_Black_Tree.md) explains why callbacks can start after their deadlines.

---
## 4. Drawing and storage

Change widget state in an input handler or timer and request a redraw with `damage()`. After [ExRender](../../../libex2/extk/exrender.cpp) computes the visible region, [ExDrawFunc](../../../libex2/extk/excbfunc.h) and `paint()` read widget state and draw only inside the supplied region. **Draw callbacks must leave every widget unchanged, including the one being drawn.** Create, destroy, move, show, hide, and focus widgets and call `damage()` outside drawing.

[ExCanvas](../../../libex2/extk/excanvas.h) embeds an [ExImage](../../../libex2/extk/eximage.h) in `fbo` and an `ExglCtx` for drawing. Callbacks borrow the EXGL context with `canvas->gc()`. After `canvas->prepare<AppGl>()` succeeds, apps can borrow a Cairo context for the same pixels with `canvas->gc<AppGl>()`. The app owns any custom backend it attaches to `dc`.

Callers can supply storage with `ExWatch::Storage`, `ExStream::Buffers`, and `ExImage::Buffer`. Keep borrowed buffers at a stable address while in use. [destroy()](../../../libex2/extk/exwidget.cpp) detaches widgets from the tree. [Collection](../../../libex2/extk/exapp.cpp) handles deferred cleanup for widgets with `Ex_FreeMemory` or a reclaim function.

After `saveDraw()` succeeds, reset the transform with `identityMatrix()` in EXGL or `cairo_identity_matrix(gl)` in Cairo. Apply every damage rectangle with `clip(damage)`. Call `restoreDraw()` on every exit, including early returns and exceptions, to restore the state and path. Nested calls on the same canvas and ordinary `save()` calls share eight EXGL slots.

### 4.1. Running out of storage

| Condition | State and recovery |
| --- | --- |
| A new widget name does not fit | If [setName()](../../../libex2/extk/exwidget.cpp) fails, the old name stays in place. Bind a caller buffer before assigning the first name. |
| A canvas exceeds its reserved size | [resize()](../../../libex2/extk/excanvas.cpp) changes the logical size within the reserved bounds. `ensureSize()` can grow a buffer owned by the canvas. For borrowed storage, the owner supplies a larger buffer. |
| The region cannot hold all damaged rectangles | The [renderer](09_ExRender_With_ExImage_And_EXGL.md) repaints the full frame if external `canvas->update` storage overflows and returns the full extent if external `painted` storage overflows. If rendering fails because the shared pool runs out, skip presentation and [redraw on the next call](../../refdoc/en/api/ExWindow.md#render). |

---
## 5. Migrating an existing project

| Migration area | Action |
| --- | --- |
| Core initialization and paths | Use [ExModule](../../refdoc/en/api/ExModule.md) to register the Main Watch and query the executable path. Join file paths with [ExPath](../../refdoc/en/api/ExPath.md). GUI apps that manage their own Main Watch initialize the app with [ExHost::init()](../../refdoc/en/api/ExHost.md#init). |
| Shared widgets | Change the link name from `libextk` to `libexux`. For static linking, put `libexux` before `libex2`. Use [ExLabel](../../refdoc/en/api/ExLabel.md#setwrap) for wrapping, [ExTextField](../../refdoc/en/api/ExTextField.md#setmultiline) for multiline input, and [ExTextEditor](../../refdoc/en/api/ExTextEditor.md) for document editing. |
| EXGL | Outside EXGL, include [`<exgl.h>`](../../../libex2/exgl/exgl.h). List `exglctx.cpp` once and remove the former `exgl.cpp` entry. Use the type names `ExglRect`, `ExglColor`, `ExglPattern`, and `ExImage` directly. |
| Cairo | In app code, guard both [`<appgl.h>`](../../../appcommon/appgl.h) and `cairo_*` calls with `#if CONF_CAIRO`. Draw with `ExglCtx` in EXGL-only builds. |
| Pixels | Convert straight ARGB colors once with [`ExImage::premultiplyArgb()`](../../refdoc/en/api/ExImage.md#premultiplyargb) before writing pixels directly. Use decoded images as stored. |

1. Match the headers and link order to the table above. Classes start with `Ex`. Filenames and standalone toolkit functions start with `ex`. Check `EX_FONT` in launch scripts that specify a default font path.
2. Use `ExBasic*` for common widgets and `ExLabel*` for image properties. Regenerate screen code with the [builder](../../../extkbldr/README.en.md) and update callback declarations and definitions in preserved user files.
3. `CONF_CAIRO` controls Cairo use in each app. The default is `n` for `appdemo` and `apptetris` and `y` for `appdemo2`, `appcai`, `appkodi`, and `extkbldr`. Run `make -C appdemo both` to build both `appdemo` executables. `CONF_X11` selects the display backend.
4. Public type layouts have changed. Rebuild libraries and apps with matching headers and settings. The [widget tests](../../../libex2/exux/tests/test.cpp) check empty images and text. The [generated code tests](../../../extkbldr/test/gen_main.cpp) check the type and events for each tag.

Run these commands in `extk-1.2/` on a Linux x86-64 host. `CONF_X11=n` tests the fb0 configuration on a memory canvas. `CONF_X11=y` tests the X11 configuration.

```sh
make test-core
make test-appcore
for mode in n y; do
    make -C libex2/exux CONF_X11="$mode" test
    make -C extkbldr CONF_X11="$mode" test
    make -C apptetris CONF_X11="$mode" test test-ui
done
make -C appdemo2 CONF_X11=n test
xvfb-run -a make -C appdemo2 CONF_X11=y test
xvfb-run -a make -C libex2/exux CONF_X11=y test-x11
xvfb-run -a -s '-screen 0 1600x1200x24' make -C extkbldr CONF_X11=y test-x11
xvfb-run -a make -C appcai CONF_X11=y test
make -C appkodi CONF_X11=n test
```

Build the [source SDK](../../../libex2/SDK.en.md) with `make sdk-core`. Record host memory canvas and Xvfb results, i.MX8 cross-builds, display and touch tests on the board, and Windows runs separately.
