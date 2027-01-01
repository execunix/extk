/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <exclipboard.h>
#include <exhost.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>

namespace {

// A second X connection, independent of the toolkit, takes both roles.
struct Peer {
    ExHost& host;
    Display* dpy = XOpenDisplay(nullptr);
    Window window = XCreateSimpleWindow(dpy, DefaultRootWindow(dpy), 0, 0, 1, 1, 0, 0, 0);
    Atom selection = XInternAtom(dpy, "CLIPBOARD", False);
    Atom targets = XInternAtom(dpy, "TARGETS", False);
    Atom utf8 = XInternAtom(dpy, "UTF8_STRING", False);
    Atom incr = XInternAtom(dpy, "INCR", False);
    Atom property = XInternAtom(dpy, "_PEER_TEXT", False);
    std::string sample = std::string(600000, 'a') + u8"\ud55c\uae00";
    std::string result;
    bool reading = false;
    Window requestor = None;
    Atom target = None;
    size_t sent = 0;

    explicit Peer(ExHost& host) : host(host) {
        XSelectInput(dpy, window, PropertyChangeMask);
        assert(ExClipboard::writeText(*host.window(), sample));
        XConvertSelection(dpy, selection, targets, property, window, CurrentTime);
        XFlush(dpy);
    }

    void read(Atom expected) {
        Atom type = None;
        int format = 0;
        unsigned long count = 0, rest = 0;
        unsigned char* bytes = nullptr;
        assert(XGetWindowProperty(dpy, window, property, 0, 200000, True, AnyPropertyType,
                                  &type, &format, &count, &rest, &bytes) == Success && !rest);
        if (expected == targets) {
            assert(type == XA_ATOM && format == 32 && count >= 2);
            const auto* atoms = reinterpret_cast<Atom*>(bytes);
            assert(atoms[0] == targets && atoms[1] == utf8);
            XConvertSelection(dpy, selection, utf8, property, window, CurrentTime);
        } else if (type == incr) {
            assert(format == 32 && count == 1 && !reading);
            reading = true;
        } else {
            assert(reading && type == utf8 && format == 8);
            if (count) result.append(reinterpret_cast<const char*>(bytes), count);
            else {
                reading = false;
                assert(result == sample);
                XSetSelectionOwner(dpy, selection, window, CurrentTime);
                assert(XGetSelectionOwner(dpy, selection) == window);
                assert(ExClipboard::readText(*host.window(), [this](const auto& text) {
                    assert(text == sample);
                    XCloseDisplay(dpy);
                    dpy = nullptr;
                    std::puts("X11 clipboard TARGETS, UTF-8 and incremental transfers passed");
                    host.quit(EXIT_SUCCESS);
                }));
            }
        }
        XFree(bytes);
    }

    uint32 next(ExTimer*, ExCbInfo*) {
        while (dpy && XPending(dpy)) {
            XEvent e{};
            XNextEvent(dpy, &e);
            if (e.type == SelectionNotify) {
                assert(e.xselection.property == property);
                read(e.xselection.target);
            } else if (e.type == SelectionRequest) {
                const auto& q = e.xselectionrequest;
                assert(q.target == utf8 && q.selection == selection);
                requestor = q.requestor;
                target = q.property;
                const unsigned long length = sample.size();
                XSelectInput(dpy, requestor, PropertyChangeMask);
                XChangeProperty(dpy, requestor, target, incr, 32, PropModeReplace,
                                reinterpret_cast<const unsigned char*>(&length), 1);
                XEvent reply{};
                reply.xselection = {SelectionNotify, 0, True, dpy, requestor, selection, utf8, target, q.time};
                XSendEvent(dpy, requestor, False, NoEventMask, &reply);
            } else if (e.type == PropertyNotify) {
                const auto& p = e.xproperty;
                if (p.window == window && reading && p.state == PropertyNewValue) read(utf8);
                if (p.window == requestor && p.state == PropertyDelete && p.atom == target) {
                    const size_t n = std::min<size_t>(120000, sample.size() - sent);
                    XChangeProperty(dpy, requestor, target, utf8, 8, PropModeReplace,
                                    reinterpret_cast<const unsigned char*>(sample.data() + sent), static_cast<int>(n));
                    sent += n;
                    if (!n) requestor = None;
                }
            }
        }
        if (dpy) XFlush(dpy);
        return Ex_Continue;
    }
};

} // namespace

int main(int argc, char* argv[]) {
    ExHost host(argc, argv);
    assert(host.open("Clipboard", 320, 200));
    Peer peer(host);
    ExTimer timer;
    timer.init(exWatchDisp, &peer, &Peer::next);
    timer.start(1, 5);
    alarm(12);
    return host.run();
}
