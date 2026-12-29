/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __extextinput_h__
#define __extextinput_h__

#include <extk2.h>

#include <functional>
#include <memory>
#include <string>

// Preedit replaces the entire provisional string. Only Commit changes the document.
struct ExTextInput {
    enum Type { Preedit, Commit, Cancel };
    Type type;
    std::string text;
    size_t cursor = 0; // UTF-8 byte offset in preedit text
};

class ExTextInputTarget {
public:
    virtual ~ExTextInputTarget() = default;
    virtual bool acceptsHostInput() const { return true; }
    virtual bool textInput(const ExTextInput& input) = 0;
    virtual ExRect textCursorRect() const = 0; // window client coordinates
    static ExTextInputTarget* focused(ExWidget& boundary);

protected:
    ExTextInputTarget() noexcept = default;
    // An editor's input lifetime stays with the object, even when its data is copied.
    ExTextInputTarget(const ExTextInputTarget&) noexcept {}
    ExTextInputTarget& operator=(const ExTextInputTarget&) noexcept { return *this; }

private:
    friend class ExInputMethod;
    ExLife inputLife;
};

// One input context per native window. Close it before destroying the display.
// Custom editors can supply a receiver. A null result uses the focused widget.
class ExInputMethod {
public:
    ExInputMethod();
    ~ExInputMethod();
    void open(ExWindow& window);
    void close();
    void update(); // refresh focus and the native candidate window position
    std::function<ExTextInputTarget*()> target;

    // WM_CHAR carries a UTF-16 unit on Windows and a Unicode scalar on Linux.
    std::string character(uint32 value);
#ifdef WIN32
    bool filterWin32(uint32 message, WPARAM wp, LPARAM& lp);
#elif defined(CONF_X11)
    bool filterX11(void* event); // XEvent*, before normal dispatch
    // KeyPress returns printable UTF-8 (including XIM commits) for normal dispatch.
    // KeyRelease only sets the keysym. The argument is an XKeyEvent*.
    std::string lookupX11(void* event, unsigned long& keysym);
#endif

private:
    struct State;
    std::unique_ptr<State> state;
};

#endif//__extextinput_h__
