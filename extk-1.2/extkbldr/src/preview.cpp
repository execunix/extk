/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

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

#include <X11/Xlib.h>

namespace {

// Use the same input queue, backing pixmap and damage handling as the editor.
class PreviewWindow final : public EtHost {
public:
    bool start(const std::string& file, const std::vector<PropOverride>& overrides);

private:
    uint32 resized(EtHost*, const EtHostSize* size);
    uint32 pressed(EtHost*, const EtHostButton* press);
    uint32 keyOffered(EtHost*, EtHostKey* offer);
    void reload(bool force);
    void inspect(int32 x, int32 y);
    bool handleKey(const EtKey& key); // true: consumed
    void showBanner(const std::string& text);
    uint32 onPollTimer(ExTimer* timer, ExCbInfo* cbinfo);

    std::string path;
    std::vector<PropOverride> sets;
    EtDoc doc;
    ExTimer pollTimer;
    int64 stamp = 0;
    int64 stampSize = -1;
    EtLabel* banner = nullptr;
};

void PreviewWindow::showBanner(const std::string& text) {
    if (banner == nullptr) {
        return;
    }
    banner->setText(text);
    banner->setGeometry(0, window()->area.h - 28, window()->area.w, 28);
    banner->setVisible(!text.empty());
    banner->toFront();
}

bool PreviewWindow::start(const std::string& file, const std::vector<PropOverride>& overrides) {
    path = file;
    sets = overrides;
    EtModel model;
    (void)EtModel::parseFile(path, model);
    fputs(model.report().c_str(), stderr);
    if (!model.ok()) {
        return false;
    }
    const int32 w = model.root->intProp("w", 0);
    const int32 h = model.root->intProp("h", 0);
    const std::string title = "extkbldr - " + path;
    setBackdrop(0xFF1A1A1AU);
    if (!open(title, w, h, Resizable)) return false;

    banner = EtLabel::create(window());
    banner->setId("__banner");
    banner->setBg(0xE0B00020U);
    banner->setFg(0xFFFFFFFFU);
    banner->setFontSize(14);
    banner->setVisible(false);

    if (!onResize.link(this, &PreviewWindow::resized).linked() ||
        !onButton.link(this, &PreviewWindow::pressed).linked() ||
        !onKey.link(this, &PreviewWindow::keyOffered).linked()) return false;

    reload(true);
    pollTimer.init(exWatchDisp, this, &PreviewWindow::onPollTimer);
    pollTimer.start(300U, 300U);
    return true;
}

uint32 PreviewWindow::resized(EtHost*, const EtHostSize* size) {
    banner->setGeometry(0, size->height - 28, size->width, 28);
    return Ex_Continue;
}

uint32 PreviewWindow::pressed(EtHost*, const EtHostButton* press) {
    if (press->button == Button3) inspect(press->x, press->y);
    return Ex_Continue;
}

uint32 PreviewWindow::keyOffered(EtHost*, EtHostKey* offer) {
    offer->consumed = handleKey(offer->key);
    return Ex_Continue;
}

bool PreviewWindow::handleKey(const EtKey& key) {
    auto* focused = window()->getFocused();
    if (key.code == EtKeyCode::Char && !key.text.empty() &&
        ExFocusScope::available(*window(), focused) && ExIsBase<EtTextField>(focused)) {
        return false; // plain 'o' and 'r' belong to the text field
    }
    if (key.code == EtKeyCode::Escape) {
        if (!dispatchKeyTo(*window(), key)) quit();
    } else if (key.ch == U'o' || key.text == "o") {
        EtWidget::debugOutline = !EtWidget::debugOutline;
        reload(true);
    } else if (key.ch == U'r' || key.text == "r") {
        reload(true);
    } else {
        return false;
    }
    return true;
}

void PreviewWindow::reload(bool force) {
    int64 size = 0;
    const int64 now = etFileStamp(path, size);
    if (!force && now == stamp && size == stampSize) {
        return;
    }
    stamp = now;
    stampSize = size;

    EtModel model;
    (void)EtModel::parseFile(path, model);
    fputs(model.report().c_str(), stderr);
    if (!model.ok()) {
        for (const EtDiag& d : model.diags) {
            if (d.level == EtDiag::Error) {
                showBanner("line " + std::to_string(d.line) + ": " + d.message);
                break;
            }
        }
        return; // keep the last good UI
    }
    const int32 w = model.root->intProp("w", 0);
    const int32 h = model.root->intProp("h", 0);
    if (w != window()->area.w || h != window()->area.h) {
        // EtHost resizes the canvas when the server confirms the new size.
        XResizeWindow(ExApp::x11.display, window()->getHwnd(), static_cast<uint32>(w), static_cast<uint32>(h));
    }
    if (!doc.build(model, window())) {
        fputs(doc.report().c_str(), stderr);
        showBanner("build failed");
        return;
    }
    for (const EtDiag& d : doc.diagnostics()) {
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
    printf("[reload] %s: %zu warning(s), handlers:", path.c_str(), model.count(EtDiag::Warning));
    for (const std::string& hn : handlers) {
        printf(" %s", hn.c_str());
    }
    printf("%s\n", handlers.empty() ? " (none)" : "");
    fflush(stdout);
}

void PreviewWindow::inspect(int32 x, int32 y) {
    ExWidget* w = window()->getPointOwner(ExPoint(x, y));
    while (w != nullptr && !ExIsBase<EtWidget>(w)) {
        w = w->getParent();
    }
    if (w == nullptr) {
        printf("[inspect] %d,%d: (no widget)\n", x, y);
        fflush(stdout);
        return;
    }
    EtWidget* uw = static_cast<EtWidget*>(w);
    const EtClass* k = uw->uiClass();
    printf("[inspect] %d,%d: <%s id=%s>\n", x, y, k->tag, uw->getId().c_str());
    std::vector<const EtProp*> props;
    k->collectProps(props);
    for (const EtProp* p : props) {
        std::string v;
        (void)uw->getProp(p->name, v);
        printf("    %-12s = %s\n", p->name, v.c_str());
    }
    for (int e = 0; e < static_cast<int>(EtEvent::Max); ++e) {
        const EtEvent ev = static_cast<EtEvent>(e);
        if (!uw->getHandlerName(ev).empty()) {
            printf("    %-12s -> %s\n", etEventAttr(ev), uw->getHandlerName(ev).c_str());
        }
    }
    fflush(stdout);
}

uint32 PreviewWindow::onPollTimer(ExTimer* timer, ExCbInfo* cbinfo) {
    reload(false);
    return Ex_Continue;
}

void logEvent(EtWidget& w, EtEvent ev, int32 value) {
    const std::string& h = w.getHandlerName(ev);
    printf("[event] %s.%s value=%d -> %s\n", w.getId().c_str(), etEventAttr(ev), value,
           h.empty() ? "(no handler)" : h.c_str());
    fflush(stdout);
}

} // namespace

int cmdPreview(const std::string& file, bool outline, const std::vector<PropOverride>& sets) {
    EtWidget::debugOutline = outline;
    EtWidget::globalHook = &logEvent;
    PreviewWindow preview;
    int rc = EXIT_FAILURE;
    if (preview.start(file, sets)) {
        printf("[preview] %s  (Esc quit, o outlines, r reload, right click inspect)\n", file.c_str());
        fflush(stdout);
        rc = EtHost::mainLoop();
    }
    EtWidget::globalHook = nullptr;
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
