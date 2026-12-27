/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "osal/osal.h"
#include "wgtsetup.h"
#include "message.h"
#include "watch.h"
#include "res.h"

static void
fillRect(void* data, ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    ExCairo cr(canvas, damage);
    ExCairo::Rect rc(wgtres->calcRect());
    ExCairo::Color fc; // fill color
    double alpha = (uint64)data / 100.f;
    fc.set(.8f, .8f, .8f, alpha);
    cr.fill_rect_rgba(rc, fc);
}

static void
drawName(void* data, ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    ExCairo cr(canvas, damage);
    ExCairo::Rect rc(wgtres->calcRect());
    ExCairo::Color fc; // fill color
    fc.set(.5f, .5f, .5f, .8f);
    cr.fill_rect_rgba(rc, fc);
    const char* text = wgtres->getName();
    cr.set_font(res.f.gothic.crf, 12.f);
    cr.show_text(text, ExCairo::Color(1.f), rc);
}

void WgtPage1::fini() {

}

void WgtPage1::init(ExWidget* parent, ExRect& rc) {
    ExWidget::init(parent, "WgtPage1", &rc);
    //setFlags(Ex_Visible, Ex_BitTrue); // default
    drawFunc = ExDrawFunc(fillRect, (void*)30);
    label1.init(this, "label1", &rc.set(10, 10, 100, 30));
    label1.drawFunc = ExDrawFunc(drawName, (void*)30);
    button1.init(this, "button1", &rc.set(10, 50, 100, 30));
    button1.drawFunc = ExDrawFunc(drawName, (void*)30);
}

void WgtPage2::fini() {

}

void WgtPage2::init(ExWidget* parent, ExRect& rc) {
    ExWidget::init(parent, "WgtPage2", &rc);
    setFlags(Ex_Visible, Ex_BitFalse); // delay realize
    drawFunc = ExDrawFunc(fillRect, (void*)50);
    label1.init(this, "label1", &rc.set(10, 10, 100, 30));
    label1.drawFunc = ExDrawFunc(drawName, (void*)50);
    button1.init(this, "button1", &rc.set(10, 50, 100, 30));
    button1.drawFunc = ExDrawFunc(drawName, (void*)50);
}

void WgtPage3::fini() {

}

void WgtPage3::init(ExWidget* parent, ExRect& rc) {
    ExWidget::init(parent, "WgtPage3", &rc);
    setFlags(Ex_Visible, Ex_BitFalse); // delay realize
    drawFunc = ExDrawFunc(fillRect, (void*)50);
    label1.init(this, "label1", &rc.set(10, 10, 100, 30));
    label1.drawFunc = ExDrawFunc(drawName, (void*)50);
    button1.init(this, "button1", &rc.set(10, 50, 100, 30));
    button1.drawFunc = ExDrawFunc(drawName, (void*)50);
}

void WgtSetup::onDrawSetup(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    ExCairo cr(canvas, damage);
    ExCairo::Rect rc(wgtres->calcRect());
    ExCairo::Color fc; // fill color
    fc.set(0.f, 0.f, 0.f, .75f);
    cr.fill_rect_rgba(rc, fc);

    // tbd - border
}

uint32 WgtSetup::onTitleMove(ExWidget* widget, ExCbInfo* cbinfo) {
    ExWindow* window = getWindow();
    if (widget == &title && window) {
        static ExPoint but_pt(0);
        ExPoint msg_pt(cbinfo->exmsg->pt);
        if (cbinfo->type == Ex_CbButPress) {
            but_pt = msg_pt; // memory press point
            toFront();
            window->setCapture(widget);
        }
        else if (cbinfo->type == Ex_CbPtrMove &&
            widget->getFlags(Ex_ButPressed)) {
            ExPoint pt(this->area.u.pt);
            pt += (msg_pt - but_pt);
            but_pt = msg_pt;
            this->setPos(pt);
        }
        return Ex_Continue;
    }
    return Ex_Continue;
}

uint32 WgtSetup::onActivate(ExWidget* widget, ExCbInfo* cbinfo) {
    if (widget == &close) {
        if (cbinfo == nullptr ||
            cbinfo->type == Ex_CbActivate) {
            (void)gWatchGui.endModal(modal, reinterpret_cast<void*>(0x3f));
            return Ex_Continue;
        }
    }
    return Ex_Continue;
}

uint32 WgtSetup::onFocused(ExWidget* widget, ExCbInfo* cbinfo) {
    return Ex_Continue;
}

uint32 WgtSetup::onHandler(ExWidget* widget, ExCbInfo* cbinfo) {
    if (!modal) return Ex_Continue;
    if (cbinfo->exmsg->message == WM_COMMAND) {
        dprint("WM_COMMAND: %d\n", cbinfo->exmsg->wParam);
        return Ex_Continue;
    }
    return Ex_Continue;
}

uint32 WgtSetup::onFilter(ExWidget* widget, ExCbInfo* cbinfo) {
    if (!modal) return Ex_Continue;
    if (cbinfo->exmsg->message == WM_MOUSEMOVE) {
        return Ex_Continue;
    }
    if (cbinfo->exmsg->message == WM_LBUTTONDOWN) {
        return Ex_Continue;
    }
    if (cbinfo->exmsg->message == WM_KEYDOWN) {
        switch (cbinfo->exmsg->wParam) {
        case VK_UP:
            break;
        case VK_DOWN:
            break;
        case VK_LEFT:
            break;
        case VK_RIGHT:
            break;
        case VK_HOME:
            break;
        case VK_END:
            break;
        case VK_SPACE:
        case VK_RETURN: {
            (void)PostMessage(getWindow()->getHwnd(), WM_COMMAND, 12345, 0);
            break;
        }
        case VK_ESCAPE: {
            (void)onActivate(&close, nullptr);
            break;
        }
        case VK_TAB: {
            break;
        }
        }
        return Ex_Break;
    }
    return Ex_Continue;
}

uint32 WgtSetup::onLayout(ExWidget* /*widget*/, ExCbInfo* cbinfo) {
    cbinfo->subtype = Ex_LayoutDone;
    return Ex_Continue;
}

void WgtSetup::fini() {
    filter.unbind();
    handler.unbind();
    dprint("WgtSetup::%s\n", _func_);
}

void WgtSetup::onWidgetDestroyed() {
    (void)gWatchGui.cancelModal(modal);
    modal = {};
    fini();
}

void WgtSetup::showModal(ExWindow& window, int x, int y) {
    if (modal || getFlags(Ex_Destroyed)) return;
    ExModalCtrl ctrl;
    const auto handle = gWatchGui.beginModal(ctrl);
    if (!handle) return;

    const auto alive = lifetime();
    modal = handle;
    setPos(ExPoint(x, y));
    window.attachTail(this);
    setVisible(true);
    exMsgList.filter(WM_MOUSEFIRST, WM_MOUSELAST, window.getHwnd());
    const auto reply = gWatchGui.runModal(ctrl);
    // The window and its children may already have been collected.
    if (!alive.expired()) {
        setVisible(false);
        if (!alive.expired()) detachParent();
        if (!alive.expired()) modal = {};
    }
    dprint("runModal r:%p\n", reply.value);
}

bool WgtSetup::init(ExWindow& window) {
    ExRect rc;
    ExWidget::init(nullptr, "WgtSetup", &rc.set(0, 0, 450, 300));
    setFlags(Ex_Visible, Ex_BitFalse);
    (void)lifetime();
    // Register before entering the main loop. Adding a filter from the
    // keyboard activation callback would defer it until that callback returns.
    ExCallbackBatch<5> batch;
    filter = window.tryAddFilterCopy(gWatchGui.cbpool, ExCallback(this, &WgtSetup::onFilter), 4U);
    if (!batch.add(filter)) return false;
    handler = window.tryAddHandlerCopy(gWatchGui.cbpool, ExCallback(this, &WgtSetup::onHandler));
    if (!batch.add(handler)) return false;
    if (!batch.add(tryAddListenerCopy(gWatchGui.cbpool, ExCallback(this, &WgtSetup::onLayout),
                                      Ex_CbLayout))) return false;
    drawFunc = ExDrawFunc(fillRect, (void*)20);
    setFlags(Ex_Selectable);
    select = ExBox(9999);

    title.init(this, "Setup", &rc.set(2, 2, 386, 40));
    title.drawFunc = ExDrawFunc(drawName, (void*)NULL);
    title.setFlags(Ex_Selectable);
    if (!batch.add(title.tryAddListenerCopy(gWatchGui.cbpool,
            ExCallback(this, &WgtSetup::onTitleMove), Ex_CbActivate))) return false;
    close.init(this, "close", &rc.set(400, 2, 46, 40));
    close.drawFunc = ExDrawFunc(drawName, (void*)NULL);
    close.setFlags(Ex_Selectable);
    if (!batch.add(close.tryAddListenerCopy(gWatchGui.cbpool,
            ExCallback(this, &WgtSetup::onActivate), Ex_CbActivate))) return false;

    tab1.init(this, "tab1", &rc.set(10, 60, 80, 40));
    tab1.drawFunc = ExDrawFunc(drawName, (void*)NULL);
    tab2.init(this, "tab2", &rc.set(110, 60, 80, 40));
    tab2.drawFunc = ExDrawFunc(drawName, (void*)NULL);
    tab3.init(this, "tab3", &rc.set(210, 60, 80, 40));
    tab3.drawFunc = ExDrawFunc(drawName, (void*)NULL);

    rc.set(10, 100, 360, 180);
    page1.init(this, rc);
    page2.init(this, rc);
    page3.init(this, rc);
    return batch.commit();
}
