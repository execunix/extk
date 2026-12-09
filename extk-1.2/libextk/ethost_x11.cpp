/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// EtHost backend: X11 (Linux, CONF_X11).

#include "ethost_p.h"

#if defined(CONF_X11) && !defined(WIN32)

#include <cstdio>
#include <sys/eventfd.h>
#include <unistd.h>

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <cairo/cairo.h>

static uint32 pointerModifiers(unsigned int state) {
    return ((state & ShiftMask) ? Ex_PtrModShift : 0U) |
           ((state & ControlMask) ? Ex_PtrModCtrl : 0U);
}

struct EtHost::Platform {
    EtHost* host = nullptr;
    XIM xim = nullptr;
    XIC xic = nullptr;
    XImage* ximg = nullptr;
    Pixmap backing = None;
    GC gc = nullptr;
    int xfd = -1;
    int kickfd = -1; // wakes the loop for events Xlib already read off the socket
    bool fullPut = true;

    // Xlib reads incoming events into its own queue whenever it waits on the
    // connection, e.g. while XFlush sends a large image. Those events no longer
    // make xfd readable, so the loop would sleep on them until unrelated X input
    // arrives. Call this before the loop blocks.
    void kickIfQueued() const {
        if (kickfd >= 0 && XEventsQueued(ExApp::x11.display, QueuedAlready) > 0) {
            const uint64_t one = 1U;
            (void)!write(kickfd, &one, sizeof(one));
        }
    }

    void createImage() {
        ExApp::EnvX11& x11 = ExApp::x11;
        destroyImage();
        EtHostWindow* w = host->win;
        ximg = XCreateImage(x11.display, x11.visual, static_cast<uint32>(x11.depth), ZPixmap, 0,
                            reinterpret_cast<char*>(w->canvas->gc.bits), static_cast<uint32>(w->canvas->gc.width),
                            static_cast<uint32>(w->canvas->gc.height), 32, w->canvas->gc.bpl);
        if (ximg != nullptr) {
            const Window wnd = w->getHwnd();
            backing = XCreatePixmap(x11.display, wnd, static_cast<uint32>(w->width()),
                                    static_cast<uint32>(w->height()), static_cast<uint32>(x11.depth));
            if (gc == nullptr) {
                XGCValues values{};
                values.graphics_exposures = False;
                gc = XCreateGC(x11.display, wnd, GCGraphicsExposures, &values);
            }
        }
        fullPut = true;
    }

    void destroyImage() {
        if (ximg != nullptr) {
            ximg->data = nullptr; // the pixels belong to the canvas
            XDestroyImage(ximg);
            ximg = nullptr;
        }
        if (backing != None) {
            XFreePixmap(ExApp::x11.display, backing);
            backing = None;
        }
    }

    void initInput() {
        Display* dpy = ExApp::x11.display;
        const Window wnd = host->win->getHwnd();
        if (XSupportsLocale() && XSetLocaleModifiers("") != nullptr) {
            xim = XOpenIM(dpy, nullptr, nullptr, nullptr);
        }
        if (xim == nullptr) {
            (void)XSetLocaleModifiers("@im=none");
            xim = XOpenIM(dpy, nullptr, nullptr, nullptr);
        }
        if (xim != nullptr) {
            xic = XCreateIC(xim, XNInputStyle, XIMPreeditNothing | XIMStatusNothing, XNClientWindow, wnd,
                            XNFocusWindow, wnd, nullptr);
        }
        if (xic != nullptr) {
            long imMask = 0L;
            (void)XGetICValues(xic, XNFilterEvents, &imMask, nullptr);
            XWindowAttributes wa;
            if (XGetWindowAttributes(dpy, wnd, &wa)) {
                long mask = wa.your_event_mask | imMask;
                if ((host->flags & EtHost::Resizable) != 0U) mask &= ~ResizeRedirectMask;
                XSelectInput(dpy, wnd, mask);
            }
            XSetICFocus(xic);
        }
    }

    void finiInput() {
        if (xic != nullptr) {
            XDestroyIC(xic);
            xic = nullptr;
        }
        if (xim != nullptr) {
            XCloseIM(xim);
            xim = nullptr;
        }
    }

    static EtKey translateKey(XKeyEvent* ke, XIC xic);
    void pump();
};

EtKey EtHost::Platform::translateKey(XKeyEvent* ke, XIC xic) {
    EtKey k;
    char buf[64];
    KeySym ks = NoSymbol;
    int n = 0;
    if (xic != nullptr) {
        Status st = 0;
        n = Xutf8LookupString(xic, ke, buf, static_cast<int>(sizeof(buf)) - 1, &ks, &st);
        if (st == XBufferOverflow || st == XLookupNone) {
            n = 0;
        }
        if (st == XLookupChars) {
            ks = NoSymbol;
        }
    } else {
        n = XLookupString(ke, buf, static_cast<int>(sizeof(buf)) - 1, &ks, nullptr);
    }
    if (n < 0) {
        n = 0;
    }
    if (ke->state & ShiftMask) k.mods |= EtModShift;
    if (ke->state & ControlMask) k.mods |= EtModCtrl;
    if (ke->state & Mod1Mask) k.mods |= EtModAlt;
    switch (ks) {
        case XK_Left: case XK_KP_Left: k.code = EtKeyCode::Left; return k;
        case XK_Right: case XK_KP_Right: k.code = EtKeyCode::Right; return k;
        case XK_Up: case XK_KP_Up: k.code = EtKeyCode::Up; return k;
        case XK_Down: case XK_KP_Down: k.code = EtKeyCode::Down; return k;
        case XK_Home: case XK_KP_Home: k.code = EtKeyCode::Home; return k;
        case XK_End: case XK_KP_End: k.code = EtKeyCode::End; return k;
        case XK_Prior: case XK_KP_Prior: k.code = EtKeyCode::PageUp; return k;
        case XK_Next: case XK_KP_Next: k.code = EtKeyCode::PageDown; return k;
        case XK_BackSpace: k.code = EtKeyCode::BackSpace; return k;
        case XK_Delete: case XK_KP_Delete: k.code = EtKeyCode::Delete; return k;
        case XK_Return: case XK_KP_Enter: k.code = EtKeyCode::Return; return k;
        case XK_Escape: k.code = EtKeyCode::Escape; return k;
        case XK_Tab: case XK_ISO_Left_Tab: k.code = EtKeyCode::Tab; return k;
        default: break;
    }
    const KeySym base = XLookupKeysym(ke, 0);
    std::string clean;
    for (int i = 0; i < n; ++i) {
        const unsigned char c = static_cast<unsigned char>(buf[i]);
        if (c >= 0x20U && c != 0x7FU) {
            clean += static_cast<char>(c);
        }
    }
    if (ks != NoSymbol && base >= 0x20 && base < 0x7F) {
        k.ch = static_cast<char32_t>((base >= 'A' && base <= 'Z') ? base - 'A' + 'a' : base);
    }
    if (k.ch == 0 && clean.empty()) {
        return k; // modifier or unmapped key
    }
    k.code = EtKeyCode::Char;
    if ((k.mods & (EtModCtrl | EtModAlt)) == 0U) {
        k.text = clean;
    }
    return k;
}

void EtHost::Platform::pump() {
    ExApp::EnvX11& x11 = ExApp::x11;
    while (host->win != nullptr && XPending(x11.display)) {
        XEvent e;
        XNextEvent(x11.display, &e);
        if (host->onX11Event(&e)) {
            continue;
        }
        if (XFilterEvent(&e, None)) {
            continue; // consumed by the input method
        }
        switch (e.type) {
            case ClientMessage:
                if (e.xclient.message_type == x11.wm_atom[ExApp::WM_PROTOCOLS] &&
                    static_cast<Atom>(e.xclient.data.l[0]) == x11.wm_atom[ExApp::WM_DELETE_WINDOW]) {
                    if (!host->onCloseRequest || host->onCloseRequest()) {
                        host->quit(0);
                    }
                }
                break;
            case ButtonPress:
                if (e.xbutton.button == Button1) {
                    if (host->onPointerDown) {
                        host->onPointerDown(e.xbutton.x, e.xbutton.y);
                    }
                    (void)ExEmitPtrMsg(WM_LBUTTONDOWN, e.xbutton.x, e.xbutton.y, pointerModifiers(e.xbutton.state));
                } else if (host->onButton) {
                    (void)host->onButton(static_cast<int>(e.xbutton.button), e.xbutton.x, e.xbutton.y);
                }
                break;
            case ButtonRelease:
                if (e.xbutton.button == Button1) {
                    (void)ExEmitPtrMsg(WM_LBUTTONUP, e.xbutton.x, e.xbutton.y, pointerModifiers(e.xbutton.state));
                }
                break;
            case MotionNotify:
                (void)ExEmitPtrMsg(WM_MOUSEMOVE, e.xmotion.x, e.xmotion.y, pointerModifiers(e.xmotion.state));
                break;
            case KeyPress: {
                const EtKey k = translateKey(&e.xkey, xic);
                if (k.code != EtKeyCode::NoKey && host->onKey) {
                    (void)host->onKey(k);
                }
                break;
            }
            case FocusIn:
                if (xic != nullptr) {
                    XSetICFocus(xic);
                }
                break;
            case FocusOut:
                if (xic != nullptr) {
                    XUnsetICFocus(xic);
                }
                break;
            case ConfigureNotify:
                if ((host->flags & EtHost::Resizable) != 0U && e.xconfigure.window == host->win->getHwnd()) {
                    host->resizeTo(e.xconfigure.width, e.xconfigure.height);
                }
                break;
            case Expose:
                if (e.xexpose.count == 0) {
                    fullPut = true;
                }
                break;
            default:
                break;
        }
    }
}

static uint32 onHostXevent(void* data, const epoll_event* const ev) {
    static_cast<EtHost::Platform*>(data)->pump();
    return 0U;
}

static uint32 onHostKick(void* data, const epoll_event* const ev) {
    EtHost::Platform* plat = static_cast<EtHost::Platform*>(data);
    uint64_t count = 0U;
    (void)!read(plat->kickfd, &count, sizeof(count));
    plat->pump();
    return 0U;
}

bool EtHost::platOpen(const std::string& title, int32 w, int32 h) {
    if (ExApp::x11.display == nullptr && !ExApp::initX11(exWatchMain)) {
        fprintf(stderr, "EtHost: cannot open the X display (is DISPLAY set?)\n");
        return false;
    }
    ExApp::mainWnd = win;
    // Give the WM control of resizable clients before mapping the window. Redirecting
    // its request can resize only the frame while leaving the client unchanged.
    const bool legacyResize = (flags & Resizable) == 0U;
    if (!win->showWindow(0UL, 0, 0, legacyResize)) {
        fprintf(stderr, "EtHost: cannot create the window\n");
        return false;
    }
    XStoreName(ExApp::x11.display, win->getHwnd(), title.c_str());
    plat = new Platform();
    plat->host = this;
    plat->createImage();
    plat->xfd = ConnectionNumber(ExApp::x11.display);
    (void)exWatchMain->ioAdd(&onHostXevent, plat, plat->xfd);
    plat->kickfd = eventfd(0U, EFD_NONBLOCK | EFD_CLOEXEC);
    if (plat->kickfd >= 0) {
        (void)exWatchMain->ioAdd(&onHostKick, plat, plat->kickfd);
    }
    plat->initInput();
    plat->kickIfQueued(); // XGetWindowAttributes in initInput() may have read MapNotify/Expose
    return true;
}

void EtHost::platClose() {
    (void)exWatchMain->ioDel(plat->xfd);
    if (plat->kickfd >= 0) {
        (void)exWatchMain->ioDel(plat->kickfd);
        ::close(plat->kickfd);
        plat->kickfd = -1;
    }
    plat->finiInput();
    plat->destroyImage();
    if (plat->gc != nullptr) {
        XFreeGC(ExApp::x11.display, plat->gc);
        plat->gc = nullptr;
    }
}

void EtHost::platFinish() {
    delete plat;
    plat = nullptr;
    (void)ExApp::finiX11(exWatchMain);
}

void EtHost::platSetTitle(const std::string& title) {
    XStoreName(ExApp::x11.display, win->getHwnd(), title.c_str());
    XFlush(ExApp::x11.display);
}

std::string EtHost::platDisplayName() const {
    return std::string(DisplayString(ExApp::x11.display));
}

void EtHost::platResized() {
    if (plat != nullptr) {
        plat->createImage();
    }
}

void EtHost::platPresent(const ExRegion* updateRgn) {
    const bool dirty = !win->canvas->update.empty() || (win->getFlags(Ex_Rebuild) != 0U);
    (void)win->render();
    // Presenting is the last step before the loop blocks; check the Xlib queue on every path.
    struct KickOnExit {
        const Platform* plat;
        ~KickOnExit() {
            if (plat != nullptr) plat->kickIfQueued();
        }
    } kick{plat};
    if (plat == nullptr || win->getHwnd() == None || plat->ximg == nullptr || plat->backing == None ||
        plat->gc == nullptr || !(dirty || plat->fullPut)) {
        return;
    }

    const ExBox bounds(0, 0, win->width(), win->height());
    // render() consumes the update region but keeps its extent. On Expose or
    // resize, upload the full Cairo frame even if no damage is pending.
    ExBox box = plat->fullPut ? bounds : win->canvas->update.extent;
    if (!box.intersect(bounds)) {
        return;
    }

    Display* dpy = ExApp::x11.display;
    // Xlib splits large PutImage requests into bands. Stage the uploads offscreen,
    // then make the finished area visible with a single server-side copy.
    const auto width = static_cast<uint32>(box.width());
    const auto height = static_cast<uint32>(box.height());
    cairo_surface_flush(win->canvas->gc.crs);
    XPutImage(dpy, plat->backing, plat->gc, plat->ximg, box.l, box.t, box.l, box.t, width, height);
    XCopyArea(dpy, plat->backing, win->getHwnd(), plat->gc, box.l, box.t, width, height, box.l, box.t);
    plat->fullPut = false;
    XFlush(dpy);
}

#endif // CONF_X11 && !WIN32
