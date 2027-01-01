/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "extextinput.h"
#include "exdialog.h"
#include "extextfield.h"
#include "extexteditor.h"

#include <algorithm>
#include <utility>

#ifdef WIN32
#include <imm.h>
#elif defined(CONF_X11)
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <climits>
#include <cstring>
#include <cwchar>
#endif

ExTextInputTarget* ExTextInputTarget::focused(ExWidget& boundary) {
    ExWindow* const window = boundary.getWindow();
    if (!window) return nullptr;
    const ExDialog* const modal = ExDialog::active(*window);
    const ExWidget& root = modal ? static_cast<const ExWidget&>(*modal) : boundary;
    ExWidget* const widget = window->getFocused();
    if (!ExFocusScope::available(root, widget, Ex_Selectable | Ex_FocusRender)) return nullptr;
#if defined(__cpp_rtti) || defined(_CPPRTTI)
    auto* const target = dynamic_cast<ExTextInputTarget*>(widget);
#else
    ExTextInputTarget* target = nullptr;
    if (ExIsBase<ExTextField>(widget)) target = static_cast<ExTextField*>(widget);
    else if (ExIsBase<ExTextEditor>(widget)) target = static_cast<ExTextEditor*>(widget);
#endif
    return target && target->acceptsHostInput() ? target : nullptr;
}

struct ExInputMethod::State {
    ExWindow* window = nullptr;
    ExWeakLife windowLife;
    ExTextInputTarget* active = nullptr;
    ExWeakLife activeLife;
    bool composing = false;
    bool resetting = false;
    ExRect cursor{0};

#ifdef WIN32
    wchar_t surrogate = 0;
    void position(const ExRect& rect);
#elif defined(CONF_X11)
    XIM im = nullptr;
    XIC ic = nullptr;
    XFontSet font = nullptr;
    XIMStyle style = 0;
    bool discardCommit = false;
    std::wstring preedit;
    size_t caret = 0;
    void initX11();
    void position(const ExRect& rect);
    void publish();
    static int start(XIC, XPointer client, XPointer);
    static void draw(XIM, XPointer client, XPointer data);
    static void move(XIM, XPointer client, XPointer data);
    static void done(XIM, XPointer client, XPointer);
#endif

    bool valid() const noexcept {
        return active && !windowLife.expired() && !activeLife.expired();
    }

    void cancel() {
#if defined(CONF_X11) && !defined(WIN32)
        preedit.clear();
        caret = 0;
#endif
        if (std::exchange(composing, false) && valid()) {
            (void)active->textInput({ExTextInput::Cancel, {}});
        }
    }

    void reset() {
        if (resetting) return;
        resetting = true;
#ifdef WIN32
        surrogate = 0;
        if (composing && !windowLife.expired()) {
            const HWND handle = window->getHwnd();
            if (const HIMC context = ImmGetContext(handle)) {
                (void)ImmNotifyIME(context, NI_COMPOSITIONSTR, CPS_CANCEL, 0);
                (void)ImmReleaseContext(handle, context);
            }
        }
#elif defined(CONF_X11)
        // Some servers also queue the old preedit as an asynchronous commit
        // after Xutf8ResetIC. Drain it without inserting it in the next field.
        if (composing) discardCommit = true;
        if (ic) {
            if (char* pending = Xutf8ResetIC(ic)) XFree(pending);
        }
#endif
        cancel();
        cursor = ExRect(0);
        resetting = false;
    }
};

ExInputMethod::ExInputMethod() : state(std::make_unique<State>()) {}

ExInputMethod::~ExInputMethod() {
    close();
}

void ExInputMethod::open(ExWindow& window) {
    close();
    state->window = &window;
    state->windowLife = window.lifetime();
#if defined(CONF_X11) && !defined(WIN32)
    state->initX11();
#endif
}

void ExInputMethod::close() {
    State& s = *state;
    if (!s.window) return;
    s.reset();
#if defined(CONF_X11) && !defined(WIN32)
    if (s.ic) XDestroyIC(s.ic);
    if (s.font) XFreeFontSet(ExApp::x11.display, s.font);
    if (s.im) XCloseIM(s.im);
#endif
    s = State{};
}

void ExInputMethod::update() {
    State& s = *state;
    if (s.windowLife.expired() || s.resetting) return;
    auto* next = target ? target() : nullptr;
    if (s.windowLife.expired()) return; // a custom editor can close the input context
    if (!next) next = ExTextInputTarget::focused(*s.window);
    if (next != s.active || (s.active && s.activeLife.expired())) {
#if defined(__cpp_rtti) || defined(_CPPRTTI)
        auto* const widget = dynamic_cast<ExWidget*>(next);
        const auto life = widget ? widget->lifetime() : next ? next->inputLife.weak() : ExWeakLife{};
#else
        const auto life = next ? next->inputLife.weak() : ExWeakLife{};
#endif
        if (s.active || s.composing) s.reset();
        if (s.windowLife.expired()) return;
        s.active = next;
        s.activeLife = life;
    }
#if defined(CONF_X11) && !defined(WIN32)
    // Only XIMPreeditPosition accepts XNSpotLocation. A synchronous XSetICValues
    // during callback preedit can let a forwarded key overtake the XIM commit.
    if (!s.ic || s.style != XIMPreeditPosition) return;
#endif
#if defined(WIN32) || defined(CONF_X11)
    if (s.valid()) {
        const ExRect rect = s.active->textCursorRect();
        if (s.valid() && rect != s.cursor && rect.h > 0) {
            s.cursor = rect; // native calls may synchronously notify this window
            s.position(rect);
        }
    }
#endif
}

std::string ExInputMethod::character(uint32 value) {
#ifdef WIN32
    const wchar_t high = std::exchange(state->surrogate, 0);
    if (value >= 0xD800U && value <= 0xDBFFU) {
        state->surrogate = static_cast<wchar_t>(value);
        return {};
    }
    if (high && value >= 0xDC00U && value <= 0xDFFFU) {
        value = 0x10000U + ((high - 0xD800U) << 10U) + (value - 0xDC00U);
    }
#endif
    std::string result;
    if (value >= 0x20U && value != 0x7FU) {
        const char32_t scalar = static_cast<char32_t>(value);
        (void)exU32ToUtf8(std::u32string_view(&scalar, 1), result);
    }
    return result;
}

#if defined(CONF_X11) && !defined(WIN32)

void ExInputMethod::State::publish() {
    if (!valid() || resetting || discardCommit) return;
    ExTextInput input{ExTextInput::Preedit, {}};
    std::string before;
    if (!exWideToUtf8(preedit, input.text) ||
        !exWideToUtf8(std::wstring_view(preedit).substr(0, caret), before)) return;
    input.cursor = before.size();
    composing = true;
    (void)active->textInput(input);
}

int ExInputMethod::State::start(XIC, XPointer client, XPointer) {
    auto& s = *reinterpret_cast<State*>(client);
    s.preedit.clear();
    if (!s.resetting) s.discardCommit = false;
    s.caret = 0;
    s.composing = true;
    return -1; // no application-imposed preedit length limit
}

void ExInputMethod::State::draw(XIM, XPointer client, XPointer data) {
    auto& s = *reinterpret_cast<State*>(client);
    const auto* change = reinterpret_cast<const XIMPreeditDrawCallbackStruct*>(data);
    if (!change || s.resetting || change->chg_first < 0 || change->chg_length < 0) return;
    const size_t first = static_cast<size_t>(change->chg_first);
    if (first > s.preedit.size()) return;
    const XIMText* const text = change->text;
    // XIM indexes characters, not UTF-8 bytes. On X11 wchar_t is a Unicode scalar.
    // A null text removes the range. Feedback-only changes leave its text intact.
    if (!text || (text->encoding_is_wchar ? text->string.wide_char != nullptr : text->string.multi_byte != nullptr)) {
        std::wstring replacement;
        if (text && text->length) {
            if (text->encoding_is_wchar) {
                replacement.assign(text->string.wide_char, text->length);
            } else {
                // This buffer uses the XIM locale and has a character count.
                // Do not require a terminating NUL or treat length as bytes.
                std::mbstate_t state{};
                const char* from = text->string.multi_byte;
                for (size_t i = 0; i < text->length; ++i) {
                    wchar_t ch = 0;
                    const size_t n = std::mbrtowc(&ch, from, MB_CUR_MAX, &state);
                    if (!n || n > MB_CUR_MAX) return;
                    replacement.push_back(ch);
                    from += n;
                }
            }
        }
        s.preedit.replace(first, static_cast<size_t>(change->chg_length), replacement);
    }
    s.caret = std::min(s.preedit.size(), static_cast<size_t>(std::max(change->caret, 0)));
    s.publish();
}

void ExInputMethod::State::move(XIM, XPointer client, XPointer data) {
    auto& s = *reinterpret_cast<State*>(client);
    auto* const move = reinterpret_cast<XIMPreeditCaretCallbackStruct*>(data);
    if (!move || s.resetting) return;
    switch (move->direction) {
        case XIMAbsolutePosition: s.caret = static_cast<size_t>(std::max(move->position, 0)); break;
        case XIMForwardChar: ++s.caret; break;
        case XIMBackwardChar: if (s.caret) --s.caret; break;
        case XIMLineStart: s.caret = 0; break;
        case XIMLineEnd: s.caret = s.preedit.size(); break;
        default: break;
    }
    s.caret = std::min(s.caret, s.preedit.size());
    move->position = static_cast<int>(s.caret);
    s.publish();
}

void ExInputMethod::State::done(XIM, XPointer client, XPointer) {
    // XIM reports committed characters independently in Xutf8LookupString.
    reinterpret_cast<State*>(client)->cancel();
}

void ExInputMethod::State::initX11() {
    Display* const display = ExApp::x11.display;
    const Window handle = window->getHwnd();
    if (!display || handle == None) return;
    if (XSupportsLocale() && XSetLocaleModifiers("")) im = XOpenIM(display, nullptr, nullptr, nullptr);
    if (!im && XSetLocaleModifiers("@im=none")) im = XOpenIM(display, nullptr, nullptr, nullptr);
    if (!im) return;
    XIMStyles* styles = nullptr;
    (void)XGetIMValues(im, XNQueryInputStyle, &styles, nullptr);
    const auto supported = [styles](XIMStyle value) {
        if (!styles) return value == (XIMPreeditNothing | XIMStatusNothing);
        for (unsigned i = 0; i < styles->count_styles; ++i) {
            if (styles->supported_styles[i] == value) return true;
        }
        return false;
    };

    // Xlib uses XIMCallback for all four functions even though Start returns int.
    XPointer client = reinterpret_cast<XPointer>(this);
    XICProc startProc = &start;
    XIMCallback onStart{client, nullptr};
    static_assert(sizeof(onStart.callback) == sizeof(startProc));
    std::memcpy(&onStart.callback, &startProc, sizeof(startProc));
    XIMCallback onDone{client, &done}, onDraw{client, &draw}, onCaret{client, &move};
    for (const XIMStyle method : {XIMPreeditCallbacks, XIMPreeditPosition, XIMPreeditNothing, XIMPreeditNone}) {
        for (const XIMStyle status : {XIMStatusNothing, XIMStatusNone}) {
            if (!supported(method | status)) continue;
            XVaNestedList attributes = nullptr;
            XPoint origin{};
            if (method == XIMPreeditCallbacks) {
                attributes = XVaCreateNestedList(0, XNPreeditStartCallback, &onStart,
                    XNPreeditDoneCallback, &onDone, XNPreeditDrawCallback, &onDraw,
                    XNPreeditCaretCallback, &onCaret, nullptr);
                if (!attributes) continue;
            } else if (method == XIMPreeditPosition) {
                if (!font) {
                    char** missing = nullptr;
                    char* def = nullptr;
                    int count = 0;
                    font = XCreateFontSet(display, "-*-*-medium-r-normal--16-*-*-*-*-*-*-*,fixed",
                                          &missing, &count, &def);
                    if (missing) XFreeStringList(missing);
                }
                if (!font) continue;
                attributes = XVaCreateNestedList(0, XNSpotLocation, &origin, XNFontSet, font, nullptr);
                if (!attributes) continue;
            }
            ic = XCreateIC(im, XNInputStyle, method | status, XNClientWindow, handle, XNFocusWindow,
                           handle, attributes ? XNPreeditAttributes : nullptr, attributes, nullptr);
            if (attributes) XFree(attributes);
            if (ic) {
                style = method;
                break;
            }
        }
        if (ic) break;
    }
    if (styles) XFree(styles);
    if (!ic) return;
    long mask = 0;
    (void)XGetICValues(ic, XNFilterEvents, &mask, nullptr);
    XWindowAttributes attr{};
    if (XGetWindowAttributes(display, handle, &attr)) {
        XSelectInput(display, handle, attr.your_event_mask | mask | FocusChangeMask);
    }
    XSetICFocus(ic);
}

void ExInputMethod::State::position(const ExRect& rect) {
    XPoint point{static_cast<short>(std::clamp(rect.x, 0, SHRT_MAX)),
                 static_cast<short>(std::clamp(rect.bottom(), 0, SHRT_MAX))};
    if (XVaNestedList attrs = XVaCreateNestedList(0, XNSpotLocation, &point, nullptr)) {
        (void)XSetICValues(ic, XNPreeditAttributes, attrs, nullptr);
        XFree(attrs);
    }
}

bool ExInputMethod::filterX11(void* event) {
    auto* const e = static_cast<XEvent*>(event);
    State& s = *state;
    if (!e || s.windowLife.expired()) return false;
    update();
    if (s.windowLife.expired()) return false;
    if (s.ic && e->xany.window == s.window->getHwnd()) {
        if (e->type == KeyPress && e->xkey.keycode != 0) {
            s.discardCommit = false;
        } else if (e->type == FocusOut) {
            s.reset();
            if (!s.ic || s.windowLife.expired()) return false;
            XUnsetICFocus(s.ic);
        } else if (e->type == FocusIn) {
            XSetICFocus(s.ic);
        }
    }
    return XFilterEvent(e, None) != False;
}

std::string ExInputMethod::lookupX11(void* event, unsigned long& keysym) {
    auto* const key = static_cast<XKeyEvent*>(event);
    keysym = NoSymbol;
    if (!key) return {};
    if (key->type != KeyPress) {
        keysym = XLookupKeysym(key, 0);
        return {};
    }
    std::string text(64, '\0');
    int size = 0;
    if (state->ic) {
        Status status = 0;
        do {
            size = Xutf8LookupString(state->ic, key, text.data(), static_cast<int>(text.size()), &keysym, &status);
            if (status != XBufferOverflow) break;
            if (size <= 0 || static_cast<size_t>(size) <= text.size()) return {};
            text.resize(static_cast<size_t>(size));
        } while (true);
        if (state->discardCommit && key->keycode == 0) {
            keysym = NoSymbol;
            return {};
        }
        if (status == XLookupChars || status == XLookupNone) keysym = NoSymbol;
        if (status != XLookupChars && status != XLookupBoth) return {};
    } else {
        size = XLookupString(key, text.data(), static_cast<int>(text.size()), &keysym, nullptr);
    }
    if (size <= 0 || static_cast<size_t>(size) > text.size()) return {};
    text.resize(static_cast<size_t>(size));
    if (!exValidUtf8(text)) return {};
    text.erase(std::remove_if(text.begin(), text.end(), [](unsigned char c) {
        return c < 0x20U || c == 0x7FU;
    }), text.end());
    return text;
}
#endif

#ifdef WIN32

namespace {

class InputContext {
public:
    explicit InputContext(HWND hwnd) : window(hwnd), handle(ImmGetContext(hwnd)) {}
    ~InputContext() {
        if (handle) (void)ImmReleaseContext(window, handle);
    }

    bool read(DWORD kind, std::string& text, size_t* cursor = nullptr) const {
        const LONG bytes = ImmGetCompositionStringW(handle, kind, nullptr, 0);
        if (bytes < 0 || bytes % sizeof(wchar_t) != 0) return false;
        std::wstring wide(static_cast<size_t>(bytes) / sizeof(wchar_t), L'\0');
        if (bytes && ImmGetCompositionStringW(handle, kind, wide.data(), bytes) != bytes) return false;
        if (!exWideToUtf8(wide, text)) return false;
        if (cursor) {
            const LONG units = ImmGetCompositionStringW(handle, GCS_CURSORPOS, nullptr, 0);
            std::string prefix;
            *cursor = units >= 0 && exWideToUtf8(std::wstring_view(wide).substr(0, units), prefix)
                ? prefix.size() : text.size();
        }
        return true;
    }

    const HWND window;
    const HIMC handle;
};

} // namespace

void ExInputMethod::State::position(const ExRect& rect) {
    const InputContext context(window->getHwnd());
    if (!context.handle) return;
    COMPOSITIONFORM composition{};
    composition.dwStyle = CFS_POINT;
    composition.ptCurrentPos = {rect.x, rect.y};
    (void)ImmSetCompositionWindow(context.handle, &composition);
    CANDIDATEFORM candidate{};
    candidate.dwStyle = CFS_EXCLUDE;
    candidate.ptCurrentPos = {rect.x, rect.bottom()};
    candidate.rcArea = {rect.x, rect.y, rect.right(), rect.bottom()};
    (void)ImmSetCandidateWindow(context.handle, &candidate);
}

bool ExInputMethod::filterWin32(uint32 message, WPARAM wp, LPARAM& lp) {
    State& s = *state;
    if (s.windowLife.expired()) return false;
    if (s.resetting) return message == WM_IME_COMPOSITION || message == WM_IME_ENDCOMPOSITION;
    switch (message) {
        case WM_KILLFOCUS:
            s.reset();
            return false;
        case WM_SETFOCUS:
        case WM_IME_STARTCOMPOSITION:
            s.cursor = ExRect(0);
            break;
        case WM_IME_NOTIFY:
            if (wp != IMN_OPENCANDIDATE) return false;
            s.cursor = ExRect(0);
            break;
        case WM_IME_SETCONTEXT:
        case WM_IME_COMPOSITION:
        case WM_IME_ENDCOMPOSITION:
        case WM_CHAR:
        case WM_KEYDOWN:
            break;
        default:
            return false;
    }
    update();
    if (!s.valid()) return false; // legacy receiver gets standard WM_CHAR messages
    switch (message) {
        case WM_IME_SETCONTEXT:
            if (wp) lp &= ~static_cast<LPARAM>(ISC_SHOWUICOMPOSITIONWINDOW);
            return false; // forward the other UI flags to DefWindowProcW
        case WM_IME_STARTCOMPOSITION:
            s.composing = true;
            return true;
        case WM_IME_ENDCOMPOSITION:
            s.cancel();
            return true;
        case WM_IME_COMPOSITION:
            break;
        default:
            return false;
    }

    ExTextInput commit{ExTextInput::Commit, {}};
    ExTextInput preedit{ExTextInput::Preedit, {}};
    const bool result = (lp & GCS_RESULTSTR) != 0;
    const bool reading = (lp & (GCS_COMPSTR | GCS_CURSORPOS)) != 0;
    {
        const InputContext context(s.window->getHwnd());
        if (!context.handle || (result && !context.read(GCS_RESULTSTR, commit.text))) {
            s.cancel();
            return false; // let Windows recover the result as WM_CHAR
        }
        if (reading) (void)context.read(GCS_COMPSTR, preedit.text, &preedit.cursor);
    }
    auto* const owner = s.active;
    if (result && !commit.text.empty()) {
        s.composing = false;
        (void)owner->textInput(commit);
        // Korean IMEs can commit the previous syllable and start the next
        // one in the same message. A commit callback may change the focus.
        update();
        if (!s.valid() || s.active != owner) return true;
    }
    if (reading && !preedit.text.empty()) {
        s.composing = true;
        (void)owner->textInput(preedit);
    } else if (reading || !lp || result) {
        s.cancel();
    }
    // A handled result must not reach DefWindowProcW: that would synthesize
    // WM_IME_CHAR followed by a second insertion through WM_CHAR.
    return true;
}
#endif
