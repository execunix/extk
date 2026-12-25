/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// Exercise XIM callbacks and long commits on Xvfb without a running IM server.
#include <ethost.h>
#include <X11/Xlib.h>
#include <X11/keysym.h>

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

XIMCallback draw{}, caret{}, done{};
const std::string committed = "한글 조합 문자열이 고정 크기 버퍼보다 길어도 잘리지 않습니다.";
int lookups = 0;

struct Receiver : ExWidget, EtTextInputTarget {
    EtTextInput last{EtTextInput::Cancel, {}};
    int commits = 0;
    int cancels = 0;
    bool textInput(const EtTextInput& input) override {
        last = input;
        if (input.type == EtTextInput::Commit) ++commits;
        if (input.type == EtTextInput::Cancel) ++cancels;
        return true;
    }
    ExRect textCursorRect() const override { return ExRect(20, 40, 1, 18); }
};

bool exercise(EtHost& host) {
    auto* const window = host.window();
    Receiver first, second;
    first.init(window, "first");
    second.init(window, "second");
    first.setFlags(Ex_Selectable);
    second.setFlags(Ex_Selectable);
    window->giveFocus(&first);
    EtInputMethod input;
    input.open(*window);
    input.update();
    if (!draw.callback || !done.callback || !caret.callback) return false;

    // A non-terminated multibyte buffer contains two characters, then one
    // wide character overwrites the second one. Cursor positions are bytes.
    char bytes[] = {char(0xED), char(0x95), char(0x9C), 'x'};
    XIMText text{};
    text.length = 2;
    text.string.multi_byte = bytes;
    XIMPreeditDrawCallbackStruct change{1, 0, 0, &text};
    draw.callback(nullptr, draw.client_data, reinterpret_cast<XPointer>(&change));
    if (first.last.type != EtTextInput::Preedit || first.last.text != "한x" || first.last.cursor != 3) return false;
    wchar_t wide[] = L"글";
    text.length = 1;
    text.encoding_is_wchar = True;
    text.string.wide_char = wide;
    change = {2, 1, 1, &text};
    draw.callback(nullptr, draw.client_data, reinterpret_cast<XPointer>(&change));
    if (first.last.text != "한글" || first.last.cursor != 6) return false;
    XIMPreeditCaretCallbackStruct move{0, XIMBackwardChar, XIMIsPrimary};
    caret.callback(nullptr, caret.client_data, reinterpret_cast<XPointer>(&move));
    if (first.last.cursor != 3 || move.position != 1) return false;

    window->giveFocus(&second);
    input.update();
    if (first.cancels != 1 || second.cancels || first.commits) return false;
    XKeyEvent key{};
    key.type = KeyPress;
    key.display = ExApp::x11.display;
    key.window = window->getHwnd();
    KeySym symbol = XK_Return;
    if (!input.lookupX11(&key, symbol).empty() || symbol != NoSymbol || lookups != 2) return false;
    XEvent press{};
    press.xkey = key;
    press.xkey.keycode = XKeysymToKeycode(key.display, XK_g);
    (void)input.filterX11(&press);

    change = {1, 0, 0, &text};
    draw.callback(nullptr, draw.client_data, reinterpret_cast<XPointer>(&change));
    if (second.last.text != "글") return false;
    done.callback(nullptr, done.client_data, nullptr);
    if (second.cancels != 1) return false;

    lookups = 0;
    const auto utf8 = input.lookupX11(&key, symbol);
    if (symbol != NoSymbol || utf8 != committed || lookups != 2) return false;
    if (!host.dispatchKey({EtKeyCode::Char, 0, 0, utf8}) || second.last.text != committed ||
        second.commits != 1 || first.commits) return false;

    // A receiver destroyed while composing must not get a late cancel.
    draw.callback(nullptr, draw.client_data, reinterpret_cast<XPointer>(&change));
    second.destroy();
    input.update();
    first.destroy();
    return second.cancels == 1;
}

} // namespace

// Advertise callbacks but fail creation of the nested list. Capture the
// callbacks and let Xlib provide its real fallback context for key lookup.
extern "C" char* __wrap_XGetIMValues(XIM im, ...) {
    va_list args;
    va_start(args, im);
    const char* name = va_arg(args, const char*);
    auto** result = va_arg(args, XIMStyles**);
    va_end(args);
    if (std::strcmp(name, XNQueryInputStyle)) return const_cast<char*>(name);
    static XIMStyle styles[]{XIMPreeditCallbacks | XIMStatusNothing, XIMPreeditNothing | XIMStatusNothing};
    *result = static_cast<XIMStyles*>(std::malloc(sizeof(XIMStyles)));
    **result = {2, styles};
    return nullptr;
}

extern "C" XVaNestedList __wrap_XVaCreateNestedList(int unused, ...) {
    va_list args;
    va_start(args, unused);
    while (const char* name = va_arg(args, const char*)) {
        auto* callback = va_arg(args, XIMCallback*);
        if (!std::strcmp(name, XNPreeditDrawCallback)) draw = *callback;
        if (!std::strcmp(name, XNPreeditCaretCallback)) caret = *callback;
        if (!std::strcmp(name, XNPreeditDoneCallback)) done = *callback;
    }
    va_end(args);
    return nullptr;
}

extern "C" int __wrap_Xutf8LookupString(XIC, XKeyEvent*, char* text, int capacity, KeySym* sym, Status* status) {
    ++lookups;
    const int size = static_cast<int>(committed.size());
    if (capacity < size) {
        *status = XBufferOverflow;
    } else {
        *status = XLookupChars;
        *sym = XK_Return; // undefined for XLookupChars and must be ignored
        std::memcpy(text, committed.data(), committed.size());
    }
    return size;
}

int main(int argc, char* argv[]) {
    (void)setenv("XMODIFIERS", "@im=none", 1);
    (void)setenv("LC_ALL", "C.UTF-8", 1);
    EtHost host(argc, argv);
    const bool passed = host.open("입력기 테스트", 320, 200) && exercise(host);
    if (passed) std::puts("x11_input: preedit, focus, XIM fallback and long commit passed");
    else std::fprintf(stderr, "x11_input: XIM input checks failed\n");
    return host.finish(passed ? EXIT_SUCCESS : EXIT_FAILURE);
}
