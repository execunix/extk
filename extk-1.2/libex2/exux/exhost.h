/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exhost_h__
#define __exhost_h__

#include "excore.h"
#include "extextinput.h"

#include <functional>
#include <string>

// Keys delivered by ExHost. Text input arrives as Char with UTF-8 text (composed by the
// input method when one is running, e.g. Korean).
//
enum class ExKeyCode : uint8 {
    NoKey = 0,
    Char,       // a character key; see ExKey::ch and ExKey::text
    Left, Right, Up, Down, Home, End, PageUp, PageDown,
    BackSpace, Delete, Return, Escape, Tab,
};

enum : uint32 {
    ExModShift = 1U,
    ExModCtrl  = 2U,
    ExModAlt   = 4U,
};

struct ExKey {
    ExKeyCode code = ExKeyCode::NoKey;
    uint32      mods = 0U;
    char32_t    ch = 0;    // Char: unshifted key, lower case ('z' for Ctrl+Z); 0 for IME text
    std::string text;      // Char: UTF-8 text to insert; empty when Ctrl or Alt is held
};

class ExHostWindow;
class ExHost;

// Arguments of the ExHost input gates. A receiver answers through the out fields.
struct ExHostKey {
    const ExKey& key;
    bool consumed;      // out: true ends the routing of the key
};
struct ExHostButton {
    int button;         // 2 middle, 3 right, 4/5 wheel up/down
    int32 x;
    int32 y;
};
struct ExHostPoint {
    int32 x;
    int32 y;
};
struct ExHostClose {
    bool allow;         // out: false keeps the window open
};
struct ExHostFrame {
};
struct ExHostSize {
    int32 width;
    int32 height;
};

// ExHost - runs an extk window on the desktop.
//
// Backends (one is compiled; see the files):
//   exhost_x11.cpp    Linux with CONF_X11: X11 window, XIM text input
//   exhost_w32.cpp    Windows (WIN32): Win32 window, IMM32 composition and WM_CHAR
//   exhost_none.cpp   Linux framebuffer build: no display (Headless only)
//
// It owns the window and its canvas, copies rendered pixels to the display, turns mouse
// input into extk pointer messages, and hands keys, extra mouse buttons, resize and close
// requests to optional receivers linked to its gates. Typical use (generated <name>_main.cpp):
//
//     int main(int argc, char* argv[]) {
//         ExHost app(argc, argv);               // initializes ExApp on the main thread
//         return app.finish(ExHost::runGui([] {
//             ExHost host;                      // on the GUI thread
//             if (!host.open("demo", 800, 480)) return 1;
//             Demo ui;
//             ui.build(host.window(), "ui");
//             return host.run();
//         }));
//     }
//
// Without a display backend (framebuffer build) open() fails unless Headless is given.
//
class ExHost {
public:
    enum Flags : uint32 {
        Resizable = 1U, // follow window manager resizes (see onResize)
        Headless  = 2U, // canvas only, no display (rendering to files, tests)
    };

    // Initialize ExApp for callers that manage their own Main Watch.
    static void init(ExWatch* watch, int argc, char* argv[]);
    ExHost(int argc, char* argv[]); // initializes ExApp; run()/finish() end the process
    ExHost();                       // ExApp already initialized by the caller; run() returns
    virtual ~ExHost();              // owning host not finished yet: finish(1)

    bool open(const std::string& title, int32 w, int32 h, uint32 flags = 0U);
    // Headless hosts can resize without a native window. Notify onResize on a size change.
    bool resizeHeadless(int32 w, int32 h);
    // Render the current headless viewport, excluding any unused backbuffer area.
    bool renderPng(const std::string& path);
    ExWindow* window() const noexcept;
    bool hasDisplay() const noexcept;
    std::string displayName() const; // e.g. ":0" (for child processes); "" without a display
    void setTitle(const std::string& title);
    void setBackdrop(uint32 argb);
    uint32 getBackdrop() const noexcept { return backdrop; }

    // Call once from the initialized main thread without holding its watch lock.
    // The main watch processes I/O while entry opens, runs and closes its own
    // host on the GUI thread. Return the result after that thread has joined.
    static int runGui(std::function<int()> entry);
    // Run the GUI loop under the display watch lock. The caller owns teardown.
    static int mainLoop();
    // Returns the exit code given to quit() (0 when the window was closed).
    // With the (argc, argv) constructor the process ends here through ExApp::fini().
    int run();
    void quit(int rc = 0);
    void close(); // destroy the window (run() calls it)
    // Closes the window and, for the (argc, argv) host, shuts ExApp down and ends the process
    // with rc (does not return). Otherwise returns rc.
    int finish(int rc);

    // Offer keys to the application first, then to the active dialog or window.
    bool dispatchKey(const ExKey& key);
    bool dispatchTextInput(const ExTextInput& input);
    // A custom editor may own the input while the widget focus stays elsewhere.
    std::function<ExTextInputTarget*()> textTarget;
    // For embedded screens, keep navigation inside the given subtree.
    static bool dispatchKeyTo(ExWidget& boundary, const ExKey& key);
    static bool dispatchTextInputTo(ExWidget& boundary, const ExTextInput& input);

    // Input gates, one receiver each (exlink.h). Link a member function or a lambda bound
    // to the lifetime of what it uses; the link ends when that lifetime ends:
    //     host.onKey.link(view.lifetime(), [&view](ExHost*, ExHostKey* e) {
    //         e->consumed = view.key(e->key);
    //     });
    ExGateOf<ExHost, ExHostKey> onKey;              // first offer of each key
    ExGateOf<ExHost, ExHostButton> onButton;        // buttons other than the left one, wheel
    ExGateOf<ExHost, ExHostPoint> onPointerDown;    // before a left press is dispatched
    ExGateOf<ExHost, ExHostClose> onCloseRequest;   // the window manager asks to close
    ExGateOf<ExHost, ExHostFrame> onFrame;          // flush() invokes this before platPresent(). renderPng() skips it.
    ExGateOf<ExHost, ExHostSize> onResize;          // after the canvas was resized
    // Ends with the host. Bind lambdas that only use what outlives the host to it.
    ExWeakLife lifetime() const { return life.weak(); }
    struct Platform; // backend state, defined by the backend file

protected:
    // X11 builds call this for every native XEvent before XIM filtering or ExHost dispatch.
    // The pointer is a const XEvent* and is valid only for the duration of this call.
    // Return true to consume it; false preserves the normal input/window handling.
    // Override this in an ExHost subclass when raw keyboard, pointer, or other X11 events
    // are needed. Other backends don't call this hook.
    virtual bool onX11Event(const void* event) { (void)event; return false; }

private:
    bool dispatchButton(ExHostButton& event);
    bool resizeTo(int32 w, int32 h);
    // backend
    bool platOpen();
    void platClose();   // before the window is destroyed: stop input
    void platFinish();  // after the window is destroyed: release the backend
    std::string platDisplayName() const;
    void platPresent(const ExRegion* updateRgn); // render and copy to the display
    void platResized();

    ExInputMethod inputMethod;
    bool ownsApp;
    bool finished;
    bool closing = false;
    uint32 flags;
    uint32 backdrop;
    int exitCode;
    ExHostWindow* win;
    Platform* plat;
    ExLife life;
    friend class ExHostWindow;
};

#endif//__exhost_h__
