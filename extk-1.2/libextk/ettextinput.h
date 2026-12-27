/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __ettextinput_h__
#define __ettextinput_h__

#include <ex2.h>

#include <functional>
#include <memory>
#include <string>

// Preedit replaces the entire provisional string. Only Commit changes the document.
struct EtTextInput {
    enum Type { Preedit, Commit, Cancel };
    Type type;
    std::string text;
    size_t cursor = 0; // UTF-8 byte offset in preedit text
};

class EtTextInputTarget {
public:
    virtual ~EtTextInputTarget() = default;
    virtual bool acceptsHostInput() const { return true; }
    virtual bool textInput(const EtTextInput& input) = 0;
    virtual ExRect textCursorRect() const = 0; // window client coordinates
    static EtTextInputTarget* focused(ExWidget& boundary);

protected:
    EtTextInputTarget() noexcept = default;
    // An editor's input lifetime stays with the object, even when its data is copied.
    EtTextInputTarget(const EtTextInputTarget&) noexcept {}
    EtTextInputTarget& operator=(const EtTextInputTarget&) noexcept { return *this; }

private:
    friend class EtInputMethod;
    ExLife inputLife;
};

// One input context per native window. Close it before destroying the display.
// Custom editors can supply a receiver. A null result uses the focused widget.
class EtInputMethod {
public:
    EtInputMethod();
    ~EtInputMethod();
    void open(ExWindow& window);
    void close();
    void update(); // refresh focus and the native candidate window position
    std::function<EtTextInputTarget*()> target;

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

#endif//__ettextinput_h__
