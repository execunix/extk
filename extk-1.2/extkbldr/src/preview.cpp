//
// Copyright (C) 2026 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//
// Live preview: shows a UI document in an X11 window and reloads it whenever the file
// changes. A document with errors keeps the last good UI on screen and shows the first
// error in a banner. Every widget event is logged with the handler it would call.
//
// keys:  Esc quit   o toggle outlines   r reload
// mouse: right click prints the widget under the pointer and its properties
//

#include "builder.h"

#include <cstdio>
#include <cstdlib>

#if defined(CONF_X11) && !defined(WIN32) // X11 only (Windows: see the stub below)

#include <X11/Xutil.h>
#include <X11/keysym.h>

namespace {

class PreviewWindow : public HostWindow {
public:
    PreviewWindow() noexcept
        : HostWindow(), ximg(nullptr), fullPut(true), stamp(0), stampSize(-1), banner(nullptr) {}

    bool start(const std::string& file, const std::vector<PropOverride>& overrides);
    void reload(bool force);
    void inspect(int32 x, int32 y);
    void toggleOutline();
    void shutdown();
    void exposed() { fullPut = true; }

    void onFlushX(PreviewWindow* w, const ExRegion* updateRgn);
    uint32 onPollTimer(ExTimer* timer, ExCbInfo* cbinfo);

private:
    void createImage();
    void destroyImage();
    void showBanner(const std::string& text);

    std::string path;
    std::vector<PropOverride> sets;
    ExUiDoc doc;
    ExTimer pollTimer;
    XImage* ximg;
    bool fullPut;
    int64 stamp;
    int64 stampSize;
    ExUiLabel* banner;
};

PreviewWindow* gPreview = nullptr;

int64 fileStamp(const std::string& file, int64& size) {
    return exuiFileStamp(file, size);
}

void PreviewWindow::createImage() {
    ExApp::EnvX11& x11 = ExApp::x11;
    destroyImage();
    ximg = XCreateImage(x11.display, x11.visual, static_cast<uint32>(x11.depth), ZPixmap, 0,
                        reinterpret_cast<char*>(canvas->gc.bits), static_cast<uint32>(area.w),
                        static_cast<uint32>(area.h), 32, canvas->gc.bpl);
    fullPut = true;
}

void PreviewWindow::destroyImage() {
    if (ximg != nullptr) {
        ximg->data = nullptr; // the pixels belong to the canvas
        XDestroyImage(ximg);
        ximg = nullptr;
    }
}

void PreviewWindow::showBanner(const std::string& text) {
    if (banner == nullptr) {
        return;
    }
    banner->setText(text);
    banner->setGeometry(0, area.h - 28, area.w, 28);
    banner->setVisible(!text.empty());
    banner->toFront();
}

bool PreviewWindow::start(const std::string& file, const std::vector<PropOverride>& overrides) {
    path = file;
    sets = overrides;
    ExUiModel model;
    (void)ExUiModel::parseFile(path, model);
    fputs(model.report().c_str(), stderr);
    if (!model.ok()) {
        return false;
    }
    const int32 w = model.root->intProp("w", 0);
    const int32 h = model.root->intProp("h", 0);
    const std::string title = "extkbldr - " + path;
    initHost(title.c_str(), w, h);
    ExApp::mainWnd = this;
    flushFunc = ExFlushFunc(this, &PreviewWindow::onFlushX);

    banner = ExUiLabel::create(this);
    banner->setId("__banner");
    banner->setBg(0xE0B00020U);
    banner->setFg(0xFFFFFFFFU);
    banner->setFontSize(14);
    banner->setVisible(false);

    if (!showWindow(0UL, 0, 0)) {
        return false;
    }
    createImage();
    reload(true);
    pollTimer.init(exWatchDisp, this, &PreviewWindow::onPollTimer);
    pollTimer.start(300U, 300U);
    return true;
}

void PreviewWindow::reload(bool force) {
    int64 size = 0;
    const int64 now = fileStamp(path, size);
    if (!force && now == stamp && size == stampSize) {
        return;
    }
    stamp = now;
    stampSize = size;

    ExUiModel model;
    (void)ExUiModel::parseFile(path, model);
    fputs(model.report().c_str(), stderr);
    if (!model.ok()) {
        for (const ExUiDiag& d : model.diags) {
            if (d.level == ExUiDiag::Error) {
                showBanner("line " + std::to_string(d.line) + ": " + d.message);
                break;
            }
        }
        return; // keep the last good UI
    }
    const int32 w = model.root->intProp("w", 0);
    const int32 h = model.root->intProp("h", 0);
    if (w != area.w || h != area.h) {
        resizeHost(w, h);
        XResizeWindow(ExApp::x11.display, getHwnd(), static_cast<uint32>(w), static_cast<uint32>(h));
        createImage();
    }
    if (!doc.build(model, this)) {
        fputs(doc.report().c_str(), stderr);
        showBanner("build failed");
        return;
    }
    for (const ExUiDiag& d : doc.diagnostics()) {
        if (d.line == 0) {
            fprintf(stderr, "%s: warning: %s\n", path.c_str(), d.message.c_str());
        }
    }
    std::string err;
    if (!applyOverrides(doc, sets, err)) {
        fprintf(stderr, "%s\n", err.c_str());
    }
    showBanner(std::string());
    std::vector<std::string> handlers = doc.handlerNames();
    printf("[reload] %s: %zu warning(s), handlers:", path.c_str(), model.count(ExUiDiag::Warning));
    for (const std::string& hn : handlers) {
        printf(" %s", hn.c_str());
    }
    printf("%s\n", handlers.empty() ? " (none)" : "");
    fflush(stdout);
}

void PreviewWindow::inspect(int32 x, int32 y) {
    ExWidget* w = getPointOwner(ExPoint(x, y));
    while (w != nullptr && !ExIsBase<ExUiWidget>(w)) {
        w = w->getParent();
    }
    if (w == nullptr) {
        printf("[inspect] %d,%d: (no widget)\n", x, y);
        fflush(stdout);
        return;
    }
    ExUiWidget* uw = static_cast<ExUiWidget*>(w);
    const ExUiClass* k = uw->uiClass();
    printf("[inspect] %d,%d: <%s id=%s>\n", x, y, k->tag, uw->getId().c_str());
    std::vector<const ExUiProp*> props;
    k->collectProps(props);
    for (const ExUiProp* p : props) {
        std::string v;
        (void)uw->getProp(p->name, v);
        printf("    %-12s = %s\n", p->name, v.c_str());
    }
    for (int e = 0; e < static_cast<int>(ExUiEvent::Max); ++e) {
        const ExUiEvent ev = static_cast<ExUiEvent>(e);
        if (!uw->getHandlerName(ev).empty()) {
            printf("    %-12s -> %s\n", exuiEventAttr(ev), uw->getHandlerName(ev).c_str());
        }
    }
    fflush(stdout);
}

void PreviewWindow::toggleOutline() {
    ExUiWidget::debugOutline = !ExUiWidget::debugOutline;
    if (doc.screen() != nullptr) {
        reload(true);
    }
}

void PreviewWindow::shutdown() {
    pollTimer.stop();
    doc.unload();
    destroyImage();
}

uint32 PreviewWindow::onPollTimer(ExTimer* timer, ExCbInfo* cbinfo) {
    reload(false);
    return Ex_Continue;
}

void PreviewWindow::onFlushX(PreviewWindow* w, const ExRegion* updateRgn) {
    const bool dirty = !canvas->update.empty() || (getFlags(Ex_Rebuild) != 0U);
    (void)render();
    if (getHwnd() == None || ximg == nullptr || !(dirty || fullPut)) {
        return;
    }
    ExBox bx = canvas->update.extent; // render() empties the region but keeps its extent
    if (fullPut) {
        bx = ExBox(0, 0, area.w, area.h);
        fullPut = false;
    }
    if (bx.empty()) {
        return;
    }
    ExApp::EnvX11& x11 = ExApp::x11;
    GC gc = XCreateGC(x11.display, getHwnd(), 0, nullptr);
    XPutImage(x11.display, getHwnd(), gc, ximg, bx.l, bx.t, bx.l, bx.t,
              static_cast<uint32>(bx.width()), static_cast<uint32>(bx.height()));
    XFreeGC(x11.display, gc);
    XFlush(x11.display);
}

uint32 onXevent(void* data, const epoll_event* const ev) {
    ExApp::EnvX11& x11 = ExApp::x11;
    ExWatch* watch = static_cast<ExWatch*>(data);
    while (XPending(x11.display)) {
        XEvent e;
        XNextEvent(x11.display, &e);
        switch (e.type) {
            case ClientMessage:
                if (e.xclient.message_type == x11.wm_atom[ExApp::WM_PROTOCOLS] &&
                    static_cast<Atom>(e.xclient.data.l[0]) == x11.wm_atom[ExApp::WM_DELETE_WINDOW]) {
                    ExQuitMainLoop();
                    watch->setHalt();
                }
                break;
            case ButtonPress:
                if (e.xbutton.button == Button3) {
                    gPreview->inspect(e.xbutton.x, e.xbutton.y);
                } else if (e.xbutton.button == Button1) {
                    (void)ExEmitPtrMsg(WM_LBUTTONDOWN, e.xbutton.x, e.xbutton.y);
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
                const KeySym ks = XLookupKeysym(&e.xkey, 0);
                if (ks == XK_Escape) {
                    ExQuitMainLoop();
                    watch->setHalt();
                } else if (ks == XK_o) {
                    gPreview->toggleOutline();
                } else if (ks == XK_r) {
                    gPreview->reload(true);
                }
                break;
            }
            case Expose:
                if (e.xexpose.count == 0) {
                    gPreview->exposed();
                }
                break;
            default:
                break;
        }
    }
    return 0U;
}

void logEvent(ExUiWidget& w, ExUiEvent ev, int32 value) {
    const std::string& h = w.getHandlerName(ev);
    printf("[event] %s.%s value=%d -> %s\n", w.getId().c_str(), exuiEventAttr(ev), value,
           h.empty() ? "(no handler)" : h.c_str());
    fflush(stdout);
}

} // namespace

int cmdPreview(const std::string& file, bool outline, const std::vector<PropOverride>& sets) {
    if (!ExApp::initX11(&gBuilderWatch)) {
        fprintf(stderr, "preview: cannot open the X display (is DISPLAY set?)\n");
        return EXIT_FAILURE;
    }
    const int xfd = ConnectionNumber(ExApp::x11.display);
    (void)gBuilderWatch.ioAdd(&onXevent, &gBuilderWatch, xfd);
    ExUiWidget::debugOutline = outline;
    ExUiWidget::globalHook = &logEvent;

    gPreview = new PreviewWindow;
    int rc = EXIT_FAILURE;
    if (gPreview->start(file, sets)) {
        printf("[preview] %s  (Esc quit, o outlines, r reload, right click inspect)\n", file.c_str());
        fflush(stdout);
        rc = ExMainLoop();
    }
    gPreview->shutdown();
    if (ExApp::mainWnd != nullptr) {
        (void)ExApp::mainWnd->destroy();
    }
    ExApp::collect();
    ExApp::mainWnd = nullptr;
    (void)gBuilderWatch.ioDel(xfd);
    ExUiRes::get().clear();
    delete gPreview;
    gPreview = nullptr;
    (void)ExApp::finiX11(&gBuilderWatch);
    return rc;
}

#else // framebuffer build or Windows

int cmdPreview(const std::string& file, bool outline, const std::vector<PropOverride>& sets) {
    (void)file;
    (void)outline;
    (void)sets;
#ifdef WIN32
    fprintf(stderr, "preview is X11 only; on Windows use 'edit' (test mode) or 'render'\n");
#else
    fprintf(stderr, "preview needs an X11 build (make CONF_X11=y); use 'render' instead\n");
#endif
    return EXIT_FAILURE;
}

#endif // CONF_X11 && !WIN32
