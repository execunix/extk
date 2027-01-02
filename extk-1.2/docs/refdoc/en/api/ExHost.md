# ExHost class

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/ExHost.md)

Open a desktop window and forward key and composition events to the editor. Select `Headless` to render without a display.

[libex2/exux/exhost.h](../../../../libex2/exux/exhost.h) · [libex2/exux/exhost.cpp](../../../../libex2/exux/exhost.cpp)

[`init`](#init) · [`open`](#open) · [`renderPng`](#renderpng) · [`dispatchKey`](#dispatchkey) · [`dispatchTextInput`](#dispatchtextinput) · [`Input gates`](#input-gates) · [`onX11Event`](#onx11event) · [`runGui`](#rungui) · [`run`](#run)

## init

**Synopsis**

```cpp
#include <exhost.h>

static void init(ExWatch* watch, int argc, char* argv[]);
```

**Arguments**

- `watch` — Main Watch to register on the main thread. Pass `nullptr` to use the default watch.
- `argc`, `argv` — Argument count and array from `main()`. On Linux, keep the array and strings alive until shutdown.

**Library**

`libexux` → `libex2`

**Description**

Calls [`ExApp::init()`](ExApp.md#init) with platform-specific arguments. On Linux, the function passes `argc` and `argv`. On Windows, the function ignores both arguments, converts the command line from `GetCommandLineW()` to UTF-8, and passes it with the module handle.

[`ExHost(argc, argv)`](#open) calls this function and then initializes the Main Watch. If you use this constructor, skip the separate call to `ExHost::init()`. If you call the function directly, also call [`init()`](ExWatch.md#init) on the registered watch.

**Returns**

No return value. `ExApp::init()` aborts the process if process initialization fails.

**Classification**

Static member of `ExHost`. Call once on the main thread.

**See also**

[`ExApp::init`](ExApp.md#init) · [`ExHost::open`](#open) · [`ExWatch::init`](ExWatch.md#init) · [Examples](#examples)

## open

**Synopsis**

```cpp
#include <exhost.h>

ExHost(int argc, char* argv[]);
ExHost();
virtual ~ExHost();
enum Flags : uint32 { Resizable = 1U, Headless = 2U };
bool open(const std::string& title, int32 w, int32 h, uint32 flags = 0U);
ExWindow* window() const noexcept;
bool hasDisplay() const noexcept;
std::string displayName() const;
void setTitle(const std::string& title);
void setBackdrop(uint32 argb);
uint32 getBackdrop() const noexcept;
```

**Arguments**

`argc` and `argv` are program arguments. `title` is a UTF-8 title without embedded NUL. `w` and `h` are positive pixel dimensions. `flags` controls window behavior. `argb` sets the backdrop color.

**Library**

`libexux` → `libex2`

**Description**

`ExHost(argc, argv)` calls [`ExHost::init()`](#init) and then initializes the Main Watch. Use the default constructor in an initialized application or in the [`runGui()`](#rungui) callback. `Resizable` permits resizing on X11 and Windows. The fb0 build requires `Headless`. Display windows forward title changes to [ExWindow::setTitle()](ExWindow.md#settitle).

Call `setBackdrop()` before opening the host to set the initial background color. Changing the color after opening requests a full redraw. Setting the same color skips the request.

The default backdrop is `0xFF101010`. The [backdrop draw callback](../../../../libex2/exux/exhost_p.h) fills the area opaquely with the stored RGB components. A `Headless` host still provides an `ExWindow` via `window()`. Its `hasDisplay()` returns `false` and `displayName()` returns an empty string.

**Returns**

`open()` returns `true` on success and `false` for an already open host, invalid arguments, or initialization failure. `window()` returns the host-owned window or `nullptr`. Other getters return display availability, display name, or backdrop color.

**Classification**

Call `ExHost(argc, argv)` once on the main thread. Open the window on the GUI thread. Run headless operations on the thread that created the host.

**See also**

[`renderPng`](#renderpng) · [`run`](#run) · [Examples](#examples)

## renderPng

**Synopsis**

```cpp
#include <exhost.h>

bool resizeHeadless(int32 w, int32 h);
bool renderPng(const std::string& path);
ExGateOf<ExHost, ExHostSize> onResize;
```

**Arguments**

`w` and `h` specify the new size. `path` is the UTF-8 output path.

**Library**

`libexux` → `libex2`

**Description**

For PNG input and output in an EXGL-only build, set `CONF_IMM_PNG=y`.

Open with `Headless`, arrange the widgets, and call `renderPng()`. A size change calls the receiver linked to [`onResize`](#input-gates) with the new size. The PNG matches the current viewport size.

Resizing preserves the application’s `ExCanvas::dc` pointer even if the host reallocates the canvas. The application manages the lifetime of the object it points to.

Calling `resizeHeadless()` with the current size returns `true` without calling that receiver. `renderPng()` calls [`ExWindow::render()`](ExWindow.md#render) directly to render pending changes and writes the current viewport. Since `renderPng()` skips [`onFrame`](#input-gates), update the state you want to capture before calling `renderPng()`. The function rejects empty paths, invalid UTF-8, and embedded NULs. Create the parent directory before saving the image. See the [game snapshot example](../app/apptetris.md#save-the-initial-screen-without-an-x-server).

**Returns**

Both functions return `true` on success and `false` if no headless window is open or if resizing or saving fails. If rendering fails, `renderPng()` returns `false` before opening the output file, preserving any existing file. The next call repaints the full frame.

**Classification**

Call on the thread that created the headless host. A separate GUI thread is unnecessary.

**See also**

[`open`](#open) · [`buttons.cpp`](README.md#examples) · [Examples](#examples)

## dispatchKey

**Synopsis**

```cpp
#include <exhost.h>

bool dispatchKey(const ExKey& key);
static bool dispatchKeyTo(ExWidget& boundary, const ExKey& key);
ExGateOf<ExHost, ExHostKey> onKey;
```

**Arguments**

Use `ExKeyCode` in `key.code` and a combination of `ExModShift`, `ExModCtrl`, and `ExModAlt` in `key.mods`. `boundary` is the root of the input scope.

**Library**

`libexux` → `libex2`

**Description**

Routing stops when the receiver linked to [`onKey`](#input-gates) sets `consumed`. Use `key.ch` for shortcuts. A `Char` event can carry several committed UTF-8 characters in `key.text`. Set `consumed` after direct insertion to prevent duplicate input. Default handling forwards text to the input target and routes navigation within the focus scope. `dispatchKeyTo()` skips the host gates.

On X11, the host processes the focus change from a pointer event before routing the next key. If the message queue is full, the host keeps the pointer message and retries when space is available.

When a [dialog is active](ExDialog.md#active), `dispatchKeyTo()` restricts focus to that dialog in place of `boundary`. `Ctrl+A` selects all text in a focused [ExTextField](ExTextField.md) or [ExTextEditor](ExTextEditor.md). Outside a dialog, Tab and Shift+Tab move focus, while Enter and Space activate the focused widget. Keys handled by the widget skip these default actions.

A focused [ExTextEditor](ExTextEditor.md) handles navigation, indentation, undo, and clipboard commands. When `onButton` has no receiver, the editor under the pointer scrolls three lines per wheel step. [ExTextField](ExTextField.md#movecaret) also handles `Ctrl+C`, `Ctrl+X`, and `Ctrl+V`.

**Returns**

Returns `true` if the event was handled.

**Classification**

Call on the GUI thread.

**See also**

[`dispatchTextInput`](#dispatchtextinput) · [`ExFocusScope`](ExFocusScope.md) · [Examples](#examples)

## dispatchTextInput

**Synopsis**

```cpp
#include <exhost.h>

bool dispatchTextInput(const ExTextInput& input);
static bool dispatchTextInputTo(ExWidget& boundary, const ExTextInput& input);
std::function<ExTextInputTarget*()> textTarget;
```

**Arguments**

`input` is a [composition event](ExTextInput.md). `boundary` sets the root for target lookup.

**Library**

`libexux` → `libex2`

**Description**

Return a custom editor from `textTarget` to receive text independently of widget focus. Returning `nullptr` requests normal focus lookup. A custom target’s rejection ends routing. `dispatchTextInputTo()` looks up the focus target in the active dialog or supplied subtree.

**Returns**

Returns `true` when the input target handles the event.

**Classification**

Call on the GUI thread.

**See also**

[`ExTextInputTarget`](ExTextInput.md#extextinputtarget) · [`ExTextField`](ExTextField.md) · [Examples](#examples)

## Input gates

Link receivers for keys, mouse buttons, close requests, frames, and size changes.

**Synopsis**

```cpp
#include <exhost.h>

struct ExHostKey    { const ExKey& key; bool consumed; };
struct ExHostButton { int button; int32 x; int32 y; };
struct ExHostPoint  { int32 x; int32 y; };
struct ExHostClose  { bool allow; };
struct ExHostFrame  {};
struct ExHostSize   { int32 width; int32 height; };

ExGateOf<ExHost, ExHostKey> onKey;
ExGateOf<ExHost, ExHostButton> onButton;
ExGateOf<ExHost, ExHostPoint> onPointerDown;
ExGateOf<ExHost, ExHostClose> onCloseRequest;
ExGateOf<ExHost, ExHostFrame> onFrame;
ExGateOf<ExHost, ExHostSize> onResize;
ExWeakLife lifetime() const;
```

**Library**

`libexux` → `libex2`

**Description**

Each gate is an [ExGateOf](ExGate.md#exgateof) with one receiver. Link a member function, or a lambda bound to the lifetime of what it uses. The link ends when that lifetime ends, so the host never calls a destroyed view. A receiver takes the host and the argument, and answers in the out fields.

```cpp
host.onKey.link(view.lifetime(), [&view](ExHost*, ExHostKey* e) {
    e->consumed = view.key(e->key);
});
```

- `onKey` gets each key first. Set `consumed` to end the routing. See [dispatchKey](#dispatchkey) for the dispatch order.
- A connected `onButton` handler receives middle clicks (2), right clicks (3), and wheel events (4 up, 5 down). Without a handler, the [ExTextEditor](ExTextEditor.md) under the pointer scrolls three lines per wheel step if it can receive input. When a modal dialog is open, only editors inside it respond.
- `onPointerDown` runs before a left press is dispatched.
- `onCloseRequest` runs when the window manager asks to close the window. Set `allow` to `false` to keep it open.
- During [`ExWindow::flush()`](ExWindow.md#flush), the host's [`onFlushHost()`](../../../../libex2/exux/exhost_p.h) invokes `onFrame` before calling `platPresent()`. [`renderPng()`](#renderpng) skips this gate.
- `onResize` runs after the canvas was resized, with the new size.

`lifetime()` ends with the host. Bind lambdas that use only the host, or what outlives it, to it. [block()](ExGate.md#block) stops a gate for a while without dropping the link.

**Returns**

`lifetime()` returns a token that expires when the host is destroyed.

**Classification**

Call on the GUI thread.

**See also**

[`ExGate`](ExGate.md) · [`dispatchKey`](#dispatchkey) · [`renderPng`](#renderpng)

## onX11Event

**Synopsis**

```cpp
#include <exhost.h>

virtual bool onX11Event(const void* event);
```

**Arguments**

`event` points to a `const XEvent` valid only during the call. Copy any values needed after the handler returns.

**Library**

`libexux` → `libex2`

**Description**

The [X11 backend](../../../../libex2/exux/exhost_x11.cpp) calls this protected virtual function immediately after `XNextEvent()` and before [XIM filtering](ExTextInput.md#character) and normal host processing. Override it in an `ExHost` subclass to inspect raw key and button presses and releases, pointer movement, entry, and exit. Return `false` after observing an event to preserve input composition and [key dispatch](#dispatchkey).

Windows and headless hosts do not call this hook.

**Returns**

Returning `true` skips further host processing for the event. The default implementation returns `false`.

**Classification**

Protected virtual function. Runs on the GUI thread on X11.

**See also**

[`ExHost::dispatchKey`](#dispatchkey) · [`ExInputMethod`](ExTextInput.md#exinputmethod) · [Examples](#examples)

## runGui

**Synopsis**

```cpp
#include <exhost.h>

static int runGui(std::function<int()> entry);
```

**Arguments**

`entry` creates the host, opens the window, runs the event loop on the GUI thread, and returns the exit code.

**Library**

`libexux` → `libex2`

**Description**

Initialize the application on the main thread with `ExHost app(argc, argv)`, then call `ExHost::runGui(entry)`. The Main Watch handles common I/O. On a separate GUI thread, [`ExApp::runGui()`](ExApp.md#rungui) calls `entry` while holding that thread’s `ExWatch` lock.

Inside `entry`, create the host with `ExHost host;` and call `open()` and [`run()`](#run). The GUI thread handles window input, drawing, and timers. Release the window and widgets before `entry` returns. Then `runGui()` releases shared resources on the GUI thread. After the GUI thread exits, the main thread ends the process with `app.finish(rc)`.

**Returns**

Returns the result of `entry` after the GUI thread exits. Returns `EXIT_FAILURE` if `entry` is empty, a precondition is unmet, or the GUI thread’s `ExWatch` fails to start. If `entry` throws an exception, `runGui()` rethrows it on the main thread after the GUI thread exits.

**Classification**

Call once on the main thread after initializing the Main Watch and before opening the window. Leave the Main Watch unlocked.

**See also**

[`open`](#open) · [`run`](#run) · [`ExWatch`](ExWatch.md) · [Examples](#examples)

## run

**Synopsis**

```cpp
#include <exhost.h>

static int mainLoop();
int run();
void quit(int rc = 0);
void close();
int finish(int rc);
```

**Arguments**

`rc` is the exit code.

**Library**

`libexux` → `libex2`

**Description**

After opening the window, start the event loop with `run()` and request loop exit with `quit()`. When the loop ends, `run()` calls `close()` to release the input method and window. Callers using `mainLoop()` directly handle cleanup. Inside the [`runGui()`](#rungui) callback, `mainLoop()` uses the `ExWatch` that the GUI thread has already locked. Call `finish()` after headless work or initialization failure.

`run()` starts the event loop only for a window with a display. Calling it on a `Headless` or unopened host invokes `finish(EXIT_FAILURE)`. `close()` stops input, destroys the widgets, and releases platform resources. Repeated calls are safe. Destroying a host created with `ExHost(argc, argv)` before finishing it invokes `finish(EXIT_FAILURE)`.

**Returns**

`mainLoop()` returns the loop result. With the default constructor, `run()` and `finish()` return the exit code. With `ExHost(argc, argv)`, both end the process with `ExApp::fini()`.

**Classification**

Run the event loop and release the window on the GUI thread. For a host created with `ExHost(argc, argv)`, call `finish()` on the main thread.

**See also**

[`open`](#open) · [`ExMainLoop`](Global.md#exmainloop) · [Examples](#examples)

## Examples

On X11 or Windows, closing the window ends the GUI thread and returns the exit code to the main thread.

```cpp
#include <exhost.h>

int main(int argc, char* argv[]) {
    ExHost app(argc, argv);
    const int rc = ExHost::runGui([] {
        ExHost host;
        if (!host.open("Demo", 800, 480, ExHost::Resizable)) return 1;
        return host.run();
    });
    return app.finish(rc);
}
```

![The original selection survives preedit. Committing 한 replaces it. Cancellation restores the selection.](img/ExTextInput.svg)

Call after placing and focusing a field in an open window. The provisional text stays out of the stored value and only “한” is inserted.

```cpp
#include <exhost.h>

bool sendSyllable(ExHost& host) {
    if (!host.dispatchTextInput({ExTextInput::Preedit, "하", 3})) return false;
    return host.dispatchTextInput({ExTextInput::Commit, "한"});
}
```

[libex2/exux/exhost.cpp](../../../../libex2/exux/exhost.cpp) · [Back to top](#exhost-class) · [API index](README.md)
