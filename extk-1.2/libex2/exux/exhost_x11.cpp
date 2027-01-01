/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

// ExHost backend: X11 (Linux, CONF_X11).

#include "exhost_p.h"
#include "exclipboard_p.h"

#if defined(CONF_X11) && !defined(WIN32)

#include <cstdio>
#include <sys/eventfd.h>
#include <unistd.h>

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

static uint32 pointerModifiers(unsigned int state) {
    return ((state & ShiftMask) ? Ex_PtrModShift : 0U) |
           ((state & ControlMask) ? Ex_PtrModCtrl : 0U);
}

struct ExHost::Platform {
    ExHost* host = nullptr;
    ExWatch* const watch = exWatchDisp;
    XImage* ximg = nullptr;
    Pixmap backing = None;
    GC gc = nullptr;
    uint32 onInput(ExWatch*, const epoll_event* ev);
    ExCallback input{this, &Platform::onInput};
    uint32 skipInitialSize(ExWindow*, ExCbInfo* info) {
        return info->exmsg->message == WM_SIZE ? (Ex_Break | Ex_Remove) : Ex_Continue;
    }
    ExCallback sizeFilter{this, &Platform::skipInitialSize};
    int xfd = -1;
    int kickfd = -1; // wakes the loop for events Xlib already read off the socket
    bool ownsDisplay = false;
    bool fullPut = true;
    ExMsg pendingPointer;
    bool pointerQueued = false;

    bool postPointer(int32 type, int x, int y, unsigned state, Time time) {
        ExMsg msg(None, type, pointerModifiers(state), MAKELPARAM(x, y));
        msg.pt.set(x, y);
        msg.time = static_cast<uint32>(time ? time : ExGetTickCount() / 1000U);
        if (!ExPostMessage(msg)) {
            pendingPointer = msg;
            return false;
        }
        pointerQueued = true;
        return true;
    }

    // Xlib reads incoming events into its own queue whenever it waits on the
    // connection, e.g. while XFlush sends a large image. Those events no longer
    // make xfd readable, so the loop would sleep on them until unrelated X input
    // arrives. Call this before the loop blocks.
    void kickIfQueued() const {
        if (kickfd >= 0 && (pendingPointer.message || XEventsQueued(ExApp::x11.display, QueuedAlready) > 0)) {
            const uint64_t one = 1U;
            (void)!write(kickfd, &one, sizeof(one));
        }
    }

    bool createImage() {
        ExApp::EnvX11& x11 = ExApp::x11;
        destroyImage();
        ExHostWindow* w = host->win;
        ximg = XCreateImage(x11.display, x11.visual, static_cast<uint32>(x11.depth), ZPixmap, 0,
                            reinterpret_cast<char*>(w->canvas->fbo.bits), static_cast<uint32>(w->canvas->fbo.width),
                            static_cast<uint32>(w->canvas->fbo.height), 32, w->canvas->fbo.bpl);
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
        return ximg != nullptr && backing != None && gc != nullptr;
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

    ExKey translateKey(XKeyEvent* ke);
    void pump();
};

ExKey ExHost::Platform::translateKey(XKeyEvent* ke) {
    ExKey k;
    KeySym ks = NoSymbol;
    const std::string text = host->inputMethod.lookupX11(ke, ks);
    if (ke->state & ShiftMask) k.mods |= ExModShift;
    if (ke->state & ControlMask) k.mods |= ExModCtrl;
    if (ke->state & Mod1Mask) k.mods |= ExModAlt;
    switch (ks) {
        case XK_Left: case XK_KP_Left: k.code = ExKeyCode::Left; return k;
        case XK_Right: case XK_KP_Right: k.code = ExKeyCode::Right; return k;
        case XK_Up: case XK_KP_Up: k.code = ExKeyCode::Up; return k;
        case XK_Down: case XK_KP_Down: k.code = ExKeyCode::Down; return k;
        case XK_Home: case XK_KP_Home: k.code = ExKeyCode::Home; return k;
        case XK_End: case XK_KP_End: k.code = ExKeyCode::End; return k;
        case XK_Prior: case XK_KP_Prior: k.code = ExKeyCode::PageUp; return k;
        case XK_Next: case XK_KP_Next: k.code = ExKeyCode::PageDown; return k;
        case XK_BackSpace: k.code = ExKeyCode::BackSpace; return k;
        case XK_Delete: case XK_KP_Delete: k.code = ExKeyCode::Delete; return k;
        case XK_Return: case XK_KP_Enter: k.code = ExKeyCode::Return; return k;
        case XK_Escape: k.code = ExKeyCode::Escape; return k;
        case XK_Tab: case XK_ISO_Left_Tab: k.code = ExKeyCode::Tab; return k;
        default: break;
    }
    const KeySym base = XLookupKeysym(ke, 0);
    // The keypad sends non-ASCII keysyms. Keep normal text input and Ctrl+Alt
    // on the existing input-method path, and leave KP_Insert alone.
    if ((k.mods & (ExModCtrl | ExModAlt)) == ExModCtrl) {
        switch (ks) {
            case XK_KP_Add: k.ch = U'+'; break;
            case XK_KP_Subtract: k.ch = U'-'; break;
            case XK_KP_Equal: k.ch = U'='; break;
            case XK_KP_0: k.ch = U'0'; break;
            default: break;
        }
    }
    if (ks != NoSymbol && base >= 0x20 && base < 0x7F) {
        k.ch = static_cast<char32_t>((base >= 'A' && base <= 'Z') ? base - 'A' + 'a' : base);
    }
    if (k.ch == 0 && text.empty()) {
        return k; // modifier or unmapped key
    }
    k.code = ExKeyCode::Char;
    if ((k.mods & (ExModCtrl | ExModAlt)) == 0U || ks == NoSymbol) {
        k.text = text;
    }
    return k;
}

void ExHost::Platform::pump() {
    ExApp::EnvX11& x11 = ExApp::x11;
    // Retry the translated message without repeating the raw hook or XIM filtering.
    if (pendingPointer.message) {
        if (!ExPostMessage(pendingPointer)) return;
        pendingPointer.clear();
        pointerQueued = true;
    }
    // A callback may close the host, releasing this Platform and its display.
    const auto alive = host->win->lifetime();
    while (!alive.expired() && XPending(x11.display)) {
        XEvent e;
        // Pointer messages run in dispatch(). Leave subsequent keys and other
        // direct callbacks in Xlib until that dispatch has established focus.
        if (pointerQueued) {
            XPeekEvent(x11.display, &e);
            if (e.type != MotionNotify && e.type != ButtonRelease) {
                // Other producers can keep the FIFO nonempty indefinitely.
                ExMsg queued;
                for (size_t i = 0; exMsgList.seekMessage(queued, i); ++i) {
                    if (queued.message == WM_LBUTTONDOWN || queued.message == WM_LBUTTONUP ||
                        queued.message == WM_MOUSEMOVE) return;
                }
                pointerQueued = false;
            }
        }
        XNextEvent(x11.display, &e);
        if (host->onX11Event(&e)) {
            continue;
        }
        if (alive.expired()) return;
        if (exClipboardEvent(e)) continue;
        if (host->inputMethod.filterX11(&e)) {
            continue; // consumed by the input method
        }
        if (alive.expired()) return;
        switch (e.type) {
            case ClientMessage:
                if (e.xclient.message_type == x11.wm_atom[ExApp::WM_PROTOCOLS] &&
                    static_cast<Atom>(e.xclient.data.l[0]) == x11.wm_atom[ExApp::WM_DELETE_WINDOW]) {
                    ExHost* const owner = host;
                    ExHostClose request{true};
                    if (!owner->onCloseRequest.invoke(owner, &request)) return; // host destroyed
                    if (request.allow) {
                        owner->quit(0);
                    }
                }
                break;
            case ButtonPress:
                if (e.xbutton.button == Button1) {
                    if (host->onPointerDown.linked()) {
                        ExHostPoint point{e.xbutton.x, e.xbutton.y};
                        if (!host->onPointerDown.invoke(host, &point) || alive.expired()) return;
                    }
                    if (!postPointer(WM_LBUTTONDOWN, e.xbutton.x, e.xbutton.y, e.xbutton.state, e.xbutton.time)) return;
                } else {
                    ExHostButton button{static_cast<int>(e.xbutton.button), e.xbutton.x, e.xbutton.y};
                    if (!host->dispatchButton(button)) return; // host destroyed
                }
                break;
            case ButtonRelease:
                if (e.xbutton.button == Button1) {
                    if (!postPointer(WM_LBUTTONUP, e.xbutton.x, e.xbutton.y, e.xbutton.state, e.xbutton.time)) return;
                }
                break;
            case MotionNotify:
                if (!postPointer(WM_MOUSEMOVE, e.xmotion.x, e.xmotion.y, e.xmotion.state, e.xmotion.time)) return;
                break;
            case KeyPress: {
                const ExKey k = translateKey(&e.xkey);
                if (!alive.expired() && k.code != ExKeyCode::NoKey) {
                    (void)host->dispatchKey(k);
                }
                break;
            }
            case ConfigureNotify:
                if ((host->flags & ExHost::Resizable) != 0U && e.xconfigure.window == host->win->getHwnd()) {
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

uint32 ExHost::Platform::onInput(ExWatch*, const epoll_event* ev) {
    if (ev->data.fd == kickfd) {
        uint64_t count = 0U;
        (void)!read(kickfd, &count, sizeof(count));
    }
    pump();
    return Ex_Continue;
}

bool ExHost::platOpen() {
    if (exWatchDisp == nullptr || ExApp::mainWnd != nullptr) {
        fprintf(stderr, "ExHost: an initialized watch without a main window is required\n");
        return false;
    }
    // open() calls close() on every failure, including partial registration.
    plat = new Platform();
    plat->host = this;
    plat->ownsDisplay = ExApp::x11.display == nullptr;
    if (plat->ownsDisplay && !ExApp::initX11(plat->watch)) {
        fprintf(stderr, "ExHost: cannot open the X display (is DISPLAY set?)\n");
        return false;
    }
    ExApp::mainWnd = win;
    // Give the WM control of resizable clients before mapping the window. Redirecting
    // its request can resize only the frame while leaving the client unchanged.
    const bool legacyResize = (flags & Resizable) == 0U;
    if (legacyResize) {
        // A fixed client needs ResizeRedirectMask, but its canvas already has
        // the requested size. The legacy initial WM_SIZE applies a 640x360 minimum.
        if (!win->addFilter(plat->sizeFilter)) return false;
    }
    if (!win->showWindow(0UL, 0, 0, legacyResize)) {
        fprintf(stderr, "ExHost: cannot create the window\n");
        return false;
    }
    if (!plat->createImage()) {
        fprintf(stderr, "ExHost: cannot allocate the X11 backing image\n");
        return false;
    }
    plat->xfd = ConnectionNumber(ExApp::x11.display);
    if (!plat->watch->ioAdd(plat->input, plat->xfd)) {
        fprintf(stderr, "ExHost: cannot register the X11 connection\n");
        return false;
    }
    plat->kickfd = eventfd(0U, EFD_NONBLOCK | EFD_CLOEXEC);
    if (plat->kickfd < 0 || !plat->watch->ioAdd(plat->input, plat->kickfd)) {
        fprintf(stderr, "ExHost: cannot register the X11 queue wakeup\n");
        return false;
    }
    inputMethod.open(*win);
    plat->kickIfQueued(); // XGetWindowAttributes in open() may have read MapNotify/Expose
    return true;
}

void ExHost::platClose() {
    exClipboardClose(win->getHwnd());
    if (plat->xfd >= 0) {
        (void)plat->watch->ioDel(plat->xfd);
    }
    if (plat->kickfd >= 0) {
        (void)plat->watch->ioDel(plat->kickfd);
        ::close(plat->kickfd);
        plat->kickfd = -1;
    }
    plat->destroyImage();
    if (plat->gc != nullptr) {
        XFreeGC(ExApp::x11.display, plat->gc);
        plat->gc = nullptr;
    }
}

void ExHost::platFinish() {
    if (plat->ownsDisplay) {
        (void)ExApp::finiX11(plat->watch);
    }
    delete plat;
    plat = nullptr;
}

std::string ExHost::platDisplayName() const {
    return std::string(DisplayString(ExApp::x11.display));
}

void ExHost::platResized() {
    if (plat != nullptr && !plat->createImage()) {
        fprintf(stderr, "ExHost: cannot resize the X11 backing image\n");
        quit(EXIT_FAILURE);
    }
}

void ExHost::platPresent(const ExRegion* updateRgn) {
    ExRegion painted;
    const bool complete = win->render(painted) == 0U;
    inputMethod.update();
    // Presenting is the last step before the loop blocks; check the Xlib queue on every path.
    struct KickOnExit {
        const Platform* plat;
        ~KickOnExit() {
            if (plat != nullptr) plat->kickIfQueued();
        }
    } kick{plat};
    if (!complete || plat == nullptr || win->getHwnd() == None || plat->ximg == nullptr || plat->backing == None ||
        plat->gc == nullptr || (painted.empty() && !plat->fullPut)) {
        return;
    }

    const ExBox bounds(0, 0, win->width(), win->height());
    if (plat->fullPut) {
        painted.setRect(bounds);
    } else if (!bounds.contain(painted.extent)) {
        painted.intersect(bounds);
        if (painted.empty()) return;
    }

    Display* dpy = ExApp::x11.display;
    // Keep unchanged pixels in the pixmap. Transfer only the dirty rectangles
    // over X11, then expose the complete result with one server-side copy.
    for (int32 i = 0; i < painted.n_boxes; ++i) {
        const ExBox& box = painted.boxes[i];
        XPutImage(dpy, plat->backing, plat->gc, plat->ximg, box.l, box.t, box.l, box.t,
                  static_cast<uint32>(box.width()), static_cast<uint32>(box.height()));
    }
    const ExBox& box = painted.extent;
    XCopyArea(dpy, plat->backing, win->getHwnd(), plat->gc, box.l, box.t,
              static_cast<uint32>(box.width()), static_cast<uint32>(box.height()), box.l, box.t);
    plat->fullPut = false;
    XFlush(dpy);
}

#endif // CONF_X11 && !WIN32
