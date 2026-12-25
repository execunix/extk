# EtHost API

[API index](README.md) · [App index](../app/README.md) · [Examples](#examples) · [한국어](../../ko/api/EtHost.md)

Open a desktop window and deliver keys and composition events to an editor. Select `Headless` to render without a display.

[libextk/ethost.h](../../../../libextk/ethost.h) · [libextk/ethost.cpp](../../../../libextk/ethost.cpp)

[`open`](#open) · [`renderPng`](#renderpng) · [`dispatchKey`](#dispatchkey) · [`dispatchTextInput`](#dispatchtextinput) · [`Input gates`](#input-gates) · [`run`](#run)

## open

**Synopsis**

```cpp
#include <ethost.h>

EtHost(int argc, char* argv[]);
EtHost();
enum Flags : uint32 { Resizable = 1U, Headless = 2U };
bool open(const std::string& title, int32 w, int32 h, uint32 flags = 0U);
ExWindow* window() const noexcept;
bool hasDisplay() const noexcept;
std::string displayName() const;
void setTitle(const std::string& title);
void setBackdrop(uint32 argb) noexcept;
uint32 getBackdrop() const noexcept;
```

**Arguments**

`argc` and `argv` are program arguments. `title` is a UTF-8 title without embedded NUL. `w` and `h` are positive pixel dimensions. `flags` controls window behavior. `argb` sets the backdrop color.

**Library**

`libextk` → `libex2`

**Description**

The argument-taking constructor initializes `ExApp`. Use the default constructor if the caller has already initialized it. `Resizable` permits resizing on X11 and Windows. The fb0 build requires `Headless`. Display windows forward title changes to [ExWindow::setTitle()](ExWindow.md#settitle).

**Returns**

`open()` returns `true` on success and `false` for an already open host, invalid arguments, or initialization failure. `window()` returns the host-owned window or `nullptr`. Other getters return display availability, display name, or backdrop color.

**Classification**

Call on the GUI thread.

**See also**

[`renderPng`](#renderpng) · [`run`](#run) · [Examples](#examples)

## renderPng

**Synopsis**

```cpp
#include <ethost.h>

bool resizeHeadless(int32 w, int32 h);
bool renderPng(const std::string& path);
ExGateOf<EtHost, EtHostSize> onResize;
```

**Arguments**

`w` and `h` specify the new size. `path` is the UTF-8 output path.

**Library**

`libextk` → `libex2`

**Description**

Open with `Headless`, arrange the widgets, and call `renderPng()`. A size change calls the receiver linked to [`onResize`](#input-gates) with the new size. The image uses the current viewport size.

Calling `resizeHeadless()` with the current size succeeds without calling that receiver. `renderPng()` renders pending changes and writes the current viewport. It rejects empty paths, invalid UTF-8, and embedded NULs. Create the parent directory first. See the [game snapshot example](../app/apptetris.md#examples).

**Returns**

Both functions return `true` on success and `false` if no headless window is open or if resizing or saving fails.

**Classification**

Call on the GUI thread.

**See also**

[`open`](#open) · [`buttons.cpp`](README.md#examples) · [Examples](#examples)

## dispatchKey

**Synopsis**

```cpp
#include <ethost.h>

bool dispatchKey(const EtKey& key);
static bool dispatchKeyTo(ExWidget& boundary, const EtKey& key);
ExGateOf<EtHost, EtHostKey> onKey;
```

**Arguments**

Use `EtKeyCode` in `key.code` and a combination of `EtModShift`, `EtModCtrl`, and `EtModAlt` in `key.mods`. `boundary` is the root of the input scope.

**Library**

`libextk` → `libex2`

**Description**

Routing stops when the receiver linked to [`onKey`](#input-gates) sets `consumed`. Use `key.ch` for shortcuts. A `Char` event can carry several committed UTF-8 characters in `key.text`. Set `consumed` after direct insertion to prevent duplicate input. Default handling forwards text to the input target and routes navigation within the focus scope. `dispatchKeyTo()` skips the host gates.

**Returns**

Returns `true` if the event was handled.

**Classification**

Call on the GUI thread.

**See also**

[`dispatchTextInput`](#dispatchtextinput) · [`ExFocusScope`](ExFocusScope.md) · [Examples](#examples)

## dispatchTextInput

**Synopsis**

```cpp
#include <ethost.h>

bool dispatchTextInput(const EtTextInput& input);
static bool dispatchTextInputTo(ExWidget& boundary, const EtTextInput& input);
std::function<EtTextInputTarget*()> textTarget;
```

**Arguments**

`input` is a [composition event](EtTextInput.md). `boundary` sets the root for target lookup.

**Library**

`libextk` → `libex2`

**Description**

Return a custom editor from `textTarget` to receive text independently of widget focus. Returning `nullptr` requests normal focus lookup. A custom target’s rejection ends routing. `dispatchTextInputTo()` looks up the focus target in the active dialog or supplied subtree.

**Returns**

Returns `true` when the input target handles the event.

**Classification**

Call on the GUI thread.

**See also**

[`EtTextInputTarget`](EtTextInput.md#ettextinputtarget) · [`EtTextField`](EtTextField.md) · [Examples](#examples)

## Input gates

Link receivers for keys, mouse buttons, close requests, frames, and size changes.

**Synopsis**

```cpp
#include <ethost.h>

struct EtHostKey    { const EtKey& key; bool consumed; };
struct EtHostButton { int button; int32 x; int32 y; };
struct EtHostPoint  { int32 x; int32 y; };
struct EtHostClose  { bool allow; };
struct EtHostFrame  {};
struct EtHostSize   { int32 width; int32 height; };

ExGateOf<EtHost, EtHostKey> onKey;
ExGateOf<EtHost, EtHostButton> onButton;
ExGateOf<EtHost, EtHostPoint> onPointerDown;
ExGateOf<EtHost, EtHostClose> onCloseRequest;
ExGateOf<EtHost, EtHostFrame> onFrame;
ExGateOf<EtHost, EtHostSize> onResize;
ExWeakLife lifetime() const;
```

**Library**

`libextk` → `libex2`

**Description**

Each gate is an [ExGateOf](ExGate.md#exgateof) with one receiver. Link a member function, or a lambda bound to the lifetime of what it uses. The link ends when that lifetime ends, so the host never calls a destroyed view. A receiver takes the host and the argument, and answers through the out fields.

```cpp
host.onKey.link(view.lifetime(), [&view](EtHost*, EtHostKey* e) {
    e->consumed = view.key(e->key);
});
```

- `onKey` gets each key first. Set `consumed` to end the routing. See [dispatchKey](#dispatchkey).
- `onButton` gets the mouse buttons other than the left one: 2 middle, 3 right, 4 and 5 wheel up and down.
- `onPointerDown` runs before a left press is dispatched.
- `onCloseRequest` runs when the window manager asks to close the window. Set `allow` to `false` to keep it open.
- `onFrame` runs before each render.
- `onResize` runs after the canvas was resized, with the new size.

`lifetime()` ends with the host. Bind lambdas that use only the host, or what outlives it, to it. [block()](ExGate.md#block) stops a gate for a while without dropping the link.

**Returns**

`lifetime()` returns a token that expires when the host is destroyed.

**Classification**

Call on the GUI thread.

**See also**

[`ExGate`](ExGate.md) · [`dispatchKey`](#dispatchkey) · [`renderPng`](#renderpng)

## run

**Synopsis**

```cpp
#include <ethost.h>

static int mainLoop();
int run();
void quit(int rc = 0);
void close();
int finish(int rc);
```

**Arguments**

`rc` is the exit code.

**Library**

`libextk` → `libex2`

**Description**

Run a display window with `run()` and request loop exit with `quit()`. Call `finish()` after headless work or initialization failure. `close()` releases the input method and window. Callers using `mainLoop()` directly handle cleanup.

**Returns**

`mainLoop()` returns the loop result. With the default constructor, `run()` and `finish()` return the exit code. With `EtHost(argc, argv)`, both end the process through `ExApp::fini()`.

**Classification**

Call on the GUI thread.

**See also**

[`open`](#open) · [`ExMainLoop`](Global.md#exmainloop) · [Examples](#examples)

## Examples

![The original selection survives preedit. Committing 한 replaces it. Cancellation restores the selection.](img/EtTextInput.svg)

Call after placing and focusing a field in an open window. The provisional text stays out of the stored value and only “한” is inserted.

```cpp
#include <ethost.h>

bool sendSyllable(EtHost& host) {
    if (!host.dispatchTextInput({EtTextInput::Preedit, "하", 3})) return false;
    return host.dispatchTextInput({EtTextInput::Commit, "한"});
}
```

[libextk/ethost.cpp](../../../../libextk/ethost.cpp) · [Back to top](#ethost-api) · [API index](README.md)
