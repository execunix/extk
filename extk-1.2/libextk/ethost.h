/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __ethost_h__
#define __ethost_h__

#include "etcore.h"

#include <functional>
#include <string>

// Keys delivered by EtHost. Text input arrives as Char with UTF-8 text (composed by the
// input method when one is running, e.g. Korean).
//
enum class EtKeyCode : uint8 {
    NoKey = 0,
    Char,       // a character key; see EtKey::ch and EtKey::text
    Left, Right, Up, Down, Home, End, PageUp, PageDown,
    BackSpace, Delete, Return, Escape, Tab,
};

enum : uint32 {
    EtModShift = 1U,
    EtModCtrl  = 2U,
    EtModAlt   = 4U,
};

struct EtKey {
    EtKeyCode code = EtKeyCode::NoKey;
    uint32      mods = 0U;
    char32_t    ch = 0;    // Char: unshifted key, lower case ('z' for Ctrl+Z); 0 for IME text
    std::string text;      // Char: UTF-8 text to insert; empty when Ctrl or Alt is held
};

class EtHostWindow;

// EtHost - runs an extk window on the desktop.
//
// Backends (one is compiled; see the files):
//   ethost_x11.cpp    Linux with CONF_X11: X11 window, XIM text input
//   ethost_w32.cpp    Windows (WIN32): Win32 window, IME text input through WM_CHAR
//   ethost_none.cpp   Linux framebuffer build: no display (Headless only)
//
// It owns the window and its canvas, copies rendered pixels to the display, turns mouse
// input into extk pointer messages, and hands keys, extra mouse buttons, resize and close
// requests to optional callbacks. Typical use (generated <name>_main.cpp):
//
//     int main(int argc, char* argv[]) {
//         EtHost host(argc, argv);              // initializes ExApp
//         if (!host.open("demo", 800, 480)) return host.finish(1);
//         Demo ui;
//         ui.build(host.window(), "ui");
//         return host.run();                      // until the window is closed
//     }
//
// Without a display backend (framebuffer build) open() fails unless Headless is given.
//
class EtHost {
public:
    enum Flags : uint32 {
        Resizable = 1U, // follow window manager resizes (see onResize)
        Headless  = 2U, // canvas only, no display (rendering to files, tests)
    };

    EtHost(int argc, char* argv[]); // initializes ExApp; run()/finish() end the process
    EtHost();                       // ExApp already initialized by the caller; run() returns
    virtual ~EtHost();              // owning host not finished yet: finish(1)

    bool open(const std::string& title, int32 w, int32 h, uint32 flags = 0U);
    ExWindow* window() const;
    bool hasDisplay() const;
    std::string displayName() const; // e.g. ":0" (for child processes); "" without a display
    void setTitle(const std::string& title);
    void setBackdrop(uint32 argb) { backdrop = argb; }
    uint32 getBackdrop() const { return backdrop; }

    // Main loop. Returns the exit code given to quit() (0 when the window was closed).
    // With the (argc, argv) constructor the process ends here through ExApp::fini().
    int run();
    void quit(int rc = 0);
    void close(); // destroy the window (run() calls it)
    // Closes the window and, for the (argc, argv) host, shuts ExApp down and ends the process
    // with rc (does not return). Otherwise returns rc.
    int finish(int rc);

    std::function<bool(const EtKey& key)> onKey;               // true: consumed
    std::function<bool(int button, int32 x, int32 y)> onButton;  // 2 middle, 3 right, 4/5 wheel up/down
    std::function<void(int32 x, int32 y)> onPointerDown;         // before a left press is dispatched
    std::function<bool()> onCloseRequest;                        // false keeps the window open
    std::function<void()> onFrame;                               // before each render
    std::function<void(int32 w, int32 h)> onResize;              // after the canvas was resized
    struct Platform; // backend state, defined by the backend file

protected:
    // X11 builds call this for every native XEvent before XIM filtering or EtHost dispatch.
    // The pointer is a const XEvent* and is valid only for the duration of this call.
    // Return true to consume it; false preserves the normal input/window handling.
    // Override this in an EtHost subclass when raw keyboard, pointer, or other X11 events
    // are needed. Other backends don't call this hook.
    virtual bool onX11Event(const void* event) { (void)event; return false; }

private:
    void resizeTo(int32 w, int32 h);
    // backend
    bool platOpen(const std::string& title, int32 w, int32 h);
    void platClose();   // before the window is destroyed: stop input
    void platFinish();  // after the window is destroyed: release the backend
    void platSetTitle(const std::string& title);
    std::string platDisplayName() const;
    void platPresent(const ExRegion* updateRgn); // render and copy to the display
    void platResized();

    bool ownsApp;
    bool finished;
    uint32 flags;
    uint32 backdrop;
    int exitCode;
    EtHostWindow* win;
    Platform* plat;
    friend class EtHostWindow;
};

#endif//__ethost_h__
