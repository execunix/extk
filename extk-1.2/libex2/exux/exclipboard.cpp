/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exclipboard.h"
#include "exclipboard_p.h"
#include <exiconv.h>

#include <algorithm>
#include <memory>
#include <utility>

#if defined(CONF_X11) && !defined(WIN32)
#include <X11/Xatom.h>
#endif

namespace {

using Receiver = std::function<void(const std::string&)>;
constexpr size_t maxText = 16U * 1024U * 1024U;
std::string local;
bool hasLocal = false;

bool valid(std::string_view text) noexcept {
    return text.size() <= maxText && text.find('\0') == text.npos && exValidUtf8(text);
}

#ifdef WIN32

bool writeSystem(HWND window, const std::string& text) {
    std::wstring wide;
    if (!exUtf8ToWide(text, wide)) return false;
    const size_t bytes = (wide.size() + 1) * sizeof(wchar_t);
    HGLOBAL block = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!block) return false;
    auto* const dest = static_cast<wchar_t*>(GlobalLock(block));
    if (dest) {
        std::copy_n(wide.c_str(), wide.size() + 1, dest);
        GlobalUnlock(block);
        if (OpenClipboard(window)) {
            const bool ok = EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, block);
            CloseClipboard();
            if (ok) return true; // ownership transferred to Windows
        }
    }
    GlobalFree(block);
    return false;
}

bool readSystem(HWND window, std::string& text) {
    if (!OpenClipboard(window)) return false;
    bool ok = false;
    const auto block = GetClipboardData(CF_UNICODETEXT);
    if (block) {
        const auto* const start = static_cast<const wchar_t*>(GlobalLock(block));
        if (start) {
            const size_t n = std::min<size_t>(maxText + 1, GlobalSize(block) / sizeof(wchar_t));
            const auto* const end = std::find(start, start + n, L'\0');
            ok = end != start + n && exWideToUtf8({start, static_cast<size_t>(end - start)}, text);
            GlobalUnlock(block);
        }
    }
    CloseClipboard();
    return ok && valid(text);
}

#elif defined(CONF_X11)

// One native X11 host is active at a time. Use a new request window for each
// paste so an expired owner's late reply cannot complete a later request.
class Selection {
    Display* display = nullptr;
    Window window = None;
    Atom clipboard = None, utf8 = None, targets = None, incr = None, property = None;
    std::string owned;
    bool owns = false;

    Window request = None;
    Atom target = None;
    Receiver receive;
    ExWeakLife life;
    bool incremental = false;
    std::string incoming;
    ExTimer timeout;

    // INCR sends one chunk per property deletion by the receiving client.
    Window reader = None;
    Atom destination = None;
    long previousMask = 0;
    size_t sent = 0, chunk = 0;
    std::string outgoing;
    Atom outputType = None;

    void resetRead() {
        if (request) XDestroyWindow(display, request);
        request = None;
        receive = {};
        incoming.clear();
        incremental = false;
    }

    void resetWrite() {
        if (reader) XSelectInput(display, reader, previousMask);
        reader = None;
        outgoing.clear();
        sent = 0;
    }

    uint32 expired(ExTimer*, ExCbInfo*) {
        resetRead();
        resetWrite();
        XFlush(display);
        return Ex_Continue;
    }

    bool offer(const XSelectionRequestEvent& event, Atom prop) {
        const auto client = event.requestor;
        if (!owns || !prop || !client) return false;
        if (event.target == targets) {
            const Atom types[] = {targets, utf8, XA_STRING};
            const int count = std::all_of(owned.begin(), owned.end(), [](unsigned char ch) { return ch < 128; }) ? 3 : 2;
            XChangeProperty(display, client, prop, XA_ATOM, 32, PropModeReplace,
                            reinterpret_cast<const unsigned char*>(types), count);
            return true;
        }
        if (event.target != utf8 && (event.target != XA_STRING ||
            std::any_of(owned.begin(), owned.end(), [](unsigned char ch) { return ch >= 128; }))) return false;
        if (owned.size() <= chunk) {
            XChangeProperty(display, client, prop, event.target, 8, PropModeReplace,
                            reinterpret_cast<const unsigned char*>(owned.data()), static_cast<int>(owned.size()));
            return true;
        }
        XWindowAttributes info{};
        if (reader || !XGetWindowAttributes(display, client, &info)) return false;
        previousMask = info.your_event_mask;
        reader = client;
        destination = prop;
        outputType = event.target;
        outgoing = owned;
        XSelectInput(display, reader, previousMask | PropertyChangeMask | StructureNotifyMask);
        const unsigned long length = owned.size();
        XChangeProperty(display, reader, prop, incr, 32, PropModeReplace,
                        reinterpret_cast<const unsigned char*>(&length), 1);
        timeout.start(10000);
        return true;
    }

    void sendChunk() {
        const size_t length = std::min(chunk, outgoing.size() - sent);
        XChangeProperty(display, reader, destination, outputType, 8, PropModeReplace,
                        reinterpret_cast<const unsigned char*>(outgoing.data() + sent), static_cast<int>(length));
        sent += length;
        if (!length) resetWrite();
        else timeout.start(10000);
        XFlush(display);
    }

    void readChunk() {
        Atom type = None;
        int format = 0;
        unsigned long length = 0, remaining = 0;
        unsigned char* bytes = nullptr;
        const int rc = XGetWindowProperty(display, request, property, 0, maxText / 4, True,
                                           AnyPropertyType, &type, &format, &length, &remaining, &bytes);
        std::unique_ptr<unsigned char, decltype(&XFree)> buffer(bytes, XFree);
        if (rc != Success || remaining || life.expired()) {
            resetRead();
            return;
        }
        if (!incremental && type == incr && format == 32 && length == 1 &&
            *reinterpret_cast<const unsigned long*>(bytes) <= maxText) {
            incremental = true;
            timeout.start(10000);
            XFlush(display);
            return;
        }
        if (format != 8 || type != target || length > maxText - incoming.size()) {
            resetRead();
            return;
        }
        if (length) incoming.append(reinterpret_cast<const char*>(bytes), length);
        if (incremental && length) {
            timeout.start(10000);
            XFlush(display);
            return;
        }
        auto receiver = std::move(receive);
        std::string text = std::move(incoming);
        resetRead();
        if (type == XA_STRING) {
            std::string latin;
            for (const unsigned char ch : text) {
                if (ch < 128) latin += static_cast<char>(ch);
                else {
                    latin += static_cast<char>(0xc0 | (ch >> 6));
                    latin += static_cast<char>(0x80 | (ch & 63));
                }
                if (latin.size() > maxText) return;
            }
            text.swap(latin);
        }
        if (valid(text)) receiver(text); // the receiver can close its host
    }

    void convert(Atom type) {
        target = type;
        timeout.start(10000);
        XConvertSelection(display, clipboard, target, property, request, CurrentTime);
        XFlush(display);
    }

public:
    void open(Window owner) {
        if (window == owner && display == ExApp::x11.display) return;
        window = owner;
        display = ExApp::x11.display;
        clipboard = XInternAtom(display, "CLIPBOARD", False);
        utf8 = XInternAtom(display, "UTF8_STRING", False);
        targets = XInternAtom(display, "TARGETS", False);
        incr = XInternAtom(display, "INCR", False);
        property = XInternAtom(display, "_EXTK_CLIPBOARD", False);
        chunk = static_cast<size_t>(XMaxRequestSize(display) - 64) * 4;
        timeout.init(exWatchDisp, this, &Selection::expired);
    }

    void close(Window owner) {
        if (!window || window != owner) return;
        timeout.fini();
        resetRead();
        resetWrite();
        owned.clear();
        owns = false;
        window = None;
        display = nullptr;
    }

    bool write(const std::string& text) {
        XSetSelectionOwner(display, clipboard, window, CurrentTime);
        owns = XGetSelectionOwner(display, clipboard) == window;
        if (owns) owned = text;
        return owns;
    }

    bool read(ExWindow& owner, Receiver receiver) {
        const Window source = XGetSelectionOwner(display, clipboard);
        if (!source || request) return false;
        if (source == window) {
            if (!owns) return false;
            const auto snapshot = owned;
            receiver(snapshot);
            return true;
        }
        request = XCreateSimpleWindow(display, DefaultRootWindow(display), 0, 0, 1, 1, 0, 0, 0);
        if (!request) return false;
        XSelectInput(display, request, PropertyChangeMask);
        life = owner.lifetime();
        receive = std::move(receiver);
        convert(utf8);
        return true;
    }

    bool event(const XEvent& e) {
        if (!display || e.xany.display != display) return false;
        if (e.type == SelectionRequest && e.xselectionrequest.owner == window &&
            e.xselectionrequest.selection == clipboard) {
            const auto& q = e.xselectionrequest;
            const Atom prop = q.property ? q.property : q.target;
            XEvent reply{};
            reply.xselection = {SelectionNotify, 0, True, display, q.requestor, q.selection, q.target,
                                offer(q, prop) ? prop : None, q.time};
            XSendEvent(display, q.requestor, False, NoEventMask, &reply);
            XFlush(display);
            return true;
        }
        if (e.type == SelectionClear && e.xselectionclear.window == window && e.xselectionclear.selection == clipboard) {
            if (XGetSelectionOwner(display, clipboard) != window) {
                owned.clear();
                owns = false;
            }
            return true;
        }
        if (request && e.type == SelectionNotify && e.xselection.requestor == request &&
            e.xselection.selection == clipboard && e.xselection.target == target && !incremental) {
            if (e.xselection.property == property) readChunk();
            else if (!e.xselection.property && target == utf8) convert(XA_STRING);
            else resetRead();
            return true;
        }
        if (request && e.type == PropertyNotify && e.xproperty.window == request && e.xproperty.atom == property) {
            if (incremental && e.xproperty.state == PropertyNewValue) readChunk();
            return true;
        }
        if (reader && e.type == PropertyNotify && e.xproperty.window == reader && e.xproperty.atom == destination) {
            if (e.xproperty.state == PropertyDelete) sendChunk();
            return true;
        }
        if (reader && e.type == DestroyNotify && e.xdestroywindow.window == reader) {
            reader = None;
            resetWrite();
            return true;
        }
        return false;
    }
};

Selection selection;

#endif

} // namespace

#if defined(CONF_X11) && !defined(WIN32)
bool exClipboardEvent(const XEvent& event) { return selection.event(event); }
void exClipboardClose(Window window) { selection.close(window); }
#endif

bool ExClipboard::writeText(ExWindow& owner, const std::string& text) {
    if (!valid(text) || owner.getFlags(Ex_Destroyed)) return false;
#ifdef WIN32
    if (owner.getHwnd()) return writeSystem(owner.getHwnd(), text);
#elif defined(CONF_X11)
    if (owner.getHwnd() && ExApp::x11.display) {
        selection.open(owner.getHwnd());
        return selection.write(text);
    }
#endif
    local = text;
    hasLocal = true;
    return true;
}

bool ExClipboard::readText(ExWindow& owner, Receiver receive) {
    if (!receive || owner.getFlags(Ex_Destroyed)) return false;
#ifdef WIN32
    if (owner.getHwnd()) {
        std::string text;
        if (!readSystem(owner.getHwnd(), text)) return false;
        receive(text);
        return true;
    }
#elif defined(CONF_X11)
    if (owner.getHwnd() && ExApp::x11.display) {
        selection.open(owner.getHwnd());
        return selection.read(owner, std::move(receive));
    }
#endif
    if (!hasLocal) return false;
    const auto text = local;
    receive(text);
    return true;
}
