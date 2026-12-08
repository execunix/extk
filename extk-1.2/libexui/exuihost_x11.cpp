/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// ExUiHost backend: X11 (Linux, CONF_X11).

#include "exuihost_p.h"

#if defined(CONF_X11) && !defined(WIN32)

#include <cstdio>

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

struct ExUiHost::Platform {
    ExUiHost* host = nullptr;
    XIM xim = nullptr;
    XIC xic = nullptr;
    XImage* ximg = nullptr;
    int xfd = -1;
    bool fullPut = true;

    void createImage() {
        ExApp::EnvX11& x11 = ExApp::x11;
        destroyImage();
        ExUiHostWindow* w = host->win;
        ximg = XCreateImage(x11.display, x11.visual, static_cast<uint32>(x11.depth), ZPixmap, 0,
                            reinterpret_cast<char*>(w->canvas->gc.bits), static_cast<uint32>(w->width()),
                            static_cast<uint32>(w->height()), 32, w->canvas->gc.bpl);
        fullPut = true;
    }

    void destroyImage() {
        if (ximg != nullptr) {
            ximg->data = nullptr; // the pixels belong to the canvas
            XDestroyImage(ximg);
            ximg = nullptr;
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
            XGetWindowAttributes(dpy, wnd, &wa);
            XSelectInput(dpy, wnd, wa.your_event_mask | imMask);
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

    static ExUiKey translateKey(XKeyEvent* ke, XIC xic);
    void pump();
};

ExUiKey ExUiHost::Platform::translateKey(XKeyEvent* ke, XIC xic) {
    ExUiKey k;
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
    if (ke->state & ShiftMask) k.mods |= ExUiModShift;
    if (ke->state & ControlMask) k.mods |= ExUiModCtrl;
    if (ke->state & Mod1Mask) k.mods |= ExUiModAlt;
    switch (ks) {
        case XK_Left: case XK_KP_Left: k.code = ExUiKeyCode::Left; return k;
        case XK_Right: case XK_KP_Right: k.code = ExUiKeyCode::Right; return k;
        case XK_Up: case XK_KP_Up: k.code = ExUiKeyCode::Up; return k;
        case XK_Down: case XK_KP_Down: k.code = ExUiKeyCode::Down; return k;
        case XK_Home: case XK_KP_Home: k.code = ExUiKeyCode::Home; return k;
        case XK_End: case XK_KP_End: k.code = ExUiKeyCode::End; return k;
        case XK_Prior: case XK_KP_Prior: k.code = ExUiKeyCode::PageUp; return k;
        case XK_Next: case XK_KP_Next: k.code = ExUiKeyCode::PageDown; return k;
        case XK_BackSpace: k.code = ExUiKeyCode::BackSpace; return k;
        case XK_Delete: case XK_KP_Delete: k.code = ExUiKeyCode::Delete; return k;
        case XK_Return: case XK_KP_Enter: k.code = ExUiKeyCode::Return; return k;
        case XK_Escape: k.code = ExUiKeyCode::Escape; return k;
        case XK_Tab: case XK_ISO_Left_Tab: k.code = ExUiKeyCode::Tab; return k;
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
    k.code = ExUiKeyCode::Char;
    if ((k.mods & (ExUiModCtrl | ExUiModAlt)) == 0U) {
        k.text = clean;
    }
    return k;
}

void ExUiHost::Platform::pump() {
    ExApp::EnvX11& x11 = ExApp::x11;
    while (host->win != nullptr && XPending(x11.display)) {
        XEvent e;
        XNextEvent(x11.display, &e);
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
                    (void)ExEmitPtrMsg(WM_LBUTTONDOWN, e.xbutton.x, e.xbutton.y);
                } else if (host->onButton) {
                    (void)host->onButton(static_cast<int>(e.xbutton.button), e.xbutton.x, e.xbutton.y);
                }
                break;
            case ButtonRelease:
                if (e.xbutton.button == Button1) {
                    (void)ExEmitPtrMsg(WM_LBUTTONUP, e.xbutton.x, e.xbutton.y);
                }
                break;
            case MotionNotify:
                (void)ExEmitPtrMsg(WM_MOUSEMOVE, e.xmotion.x, e.xmotion.y);
                break;
            case KeyPress: {
                const ExUiKey k = translateKey(&e.xkey, xic);
                if (k.code != ExUiKeyCode::NoKey && host->onKey) {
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
            case ResizeRequest:
                if ((host->flags & ExUiHost::Resizable) != 0U) {
                    XResizeWindow(x11.display, host->win->getHwnd(), static_cast<uint32>(e.xresizerequest.width),
                                  static_cast<uint32>(e.xresizerequest.height));
                }
                break;
            case ConfigureNotify:
                if ((host->flags & ExUiHost::Resizable) != 0U) {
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
    static_cast<ExUiHost::Platform*>(data)->pump();
    return 0U;
}

bool ExUiHost::platOpen(const std::string& title, int32 w, int32 h) {
    if (ExApp::x11.display == nullptr && !ExApp::initX11(exWatchMain)) {
        fprintf(stderr, "ExUiHost: cannot open the X display (is DISPLAY set?)\n");
        return false;
    }
    ExApp::mainWnd = win;
    if (!win->showWindow(0UL, 0, 0)) {
        fprintf(stderr, "ExUiHost: cannot create the window\n");
        return false;
    }
    XStoreName(ExApp::x11.display, win->getHwnd(), title.c_str());
    plat = new Platform();
    plat->host = this;
    plat->createImage();
    plat->xfd = ConnectionNumber(ExApp::x11.display);
    (void)exWatchMain->ioAdd(&onHostXevent, plat, plat->xfd);
    plat->initInput();
    return true;
}

void ExUiHost::platClose() {
    (void)exWatchMain->ioDel(plat->xfd);
    plat->finiInput();
    plat->destroyImage();
}

void ExUiHost::platFinish() {
    delete plat;
    plat = nullptr;
    (void)ExApp::finiX11(exWatchMain);
}

void ExUiHost::platSetTitle(const std::string& title) {
    XStoreName(ExApp::x11.display, win->getHwnd(), title.c_str());
    XFlush(ExApp::x11.display);
}

std::string ExUiHost::platDisplayName() const {
    return std::string(DisplayString(ExApp::x11.display));
}

void ExUiHost::platResized() {
    if (plat != nullptr) {
        plat->createImage();
    }
}

void ExUiHost::platPresent(const ExRegion* updateRgn) {
    const bool dirty = !win->canvas->update.empty() || (win->getFlags(Ex_Rebuild) != 0U);
    (void)win->render();
    if (plat == nullptr || win->getHwnd() == None || plat->ximg == nullptr || !(dirty || plat->fullPut)) {
        return;
    }
    ExBox bx = win->canvas->update.extent; // render() empties the region but keeps its extent
    if (plat->fullPut) {
        bx = ExBox(0, 0, win->width(), win->height());
        plat->fullPut = false;
    }
    if (bx.empty()) {
        return;
    }
    ExApp::EnvX11& x11 = ExApp::x11;
    GC gc = XCreateGC(x11.display, win->getHwnd(), 0, nullptr);
    XPutImage(x11.display, win->getHwnd(), gc, plat->ximg, bx.l, bx.t, bx.l, bx.t,
              static_cast<uint32>(bx.width()), static_cast<uint32>(bx.height()));
    XFreeGC(x11.display, gc);
    XFlush(x11.display);
}

#endif // CONF_X11 && !WIN32
