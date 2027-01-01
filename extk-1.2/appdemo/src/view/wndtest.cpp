/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "../../../appcommon/appgl.h"
#include "osal/osal.h"
#include "wndmain.h"
#include "wndtest.h"
#include "message.h"
#include "watch.h"
#include "env.h"
#include "res.h"

void WndTest::onDrawBkgd(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    if (wgtres == this) {
        const uint32 rgb = static_cast<uint32>(reinterpret_cast<uintptr_t>(wgtres)) & 0xffffffU;
        for (int i = 0; i < damage->n_boxes; i++)
            exglBitmapFill(canvas->fbo, localBox(*canvas, damage->boxes[i]), rgb, ExglFillMode::Rgb);
    }
}

void WndTest::onDrawBtns(ExCanvas* canvas, const ExWgtRes* wgtres, const ExRegion* damage) {
    if (!canvas->prepare<AppGl>()) return;
    AppGl& gl = canvas->gc<AppGl>();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
    AppGl::Rect rc(wgtres->calcRect());
    AppGl::Point p2(rc.p2());

    gl.new_path();
    gl.move_to(rc.x + 4, rc.y + 1);
    gl.line_to(p2.x - 4, rc.y + 1);
    gl.line_to(p2.x - 1, rc.y + 4);
    gl.line_to(p2.x - 1, p2.y - 4);
    gl.line_to(p2.x - 4, p2.y - 1);
    gl.line_to(rc.x + 4, p2.y - 1);
    gl.line_to(rc.x + 1, p2.y - 4);
    gl.line_to(rc.x + 1, rc.y + 4);
    gl.close_path();

    AppGl::Color pc0; // pattern color offset 0.f
    AppGl::Color pc1; // pattern color offset 1.f
    if (wgtres->getFlags(Ex_PtrEntered)) {
        pc0.setv(112, 224, 224, 255);
        pc1.setv(64, 128, 128, 128);
    } else {
        pc0.setv(64, 128, 128, 255);
        pc1.setv(16, 64, 64, 128);
    }
    ExglPattern pattern(rc.x, rc.y, p2.x, p2.y);
    pattern.addColorStop(0.f, pc0.r, pc0.g, pc0.b, pc0.a);
    pattern.addColorStop(1.f, pc1.r, pc1.g, pc1.b, pc1.a);
    gl.set_source(pattern);
    gl.fill_preserve();

    AppGl::Color lc; // line color
    if (wgtres->getFlags(Ex_Focused)) {
        lc.setv(64, 255, 64, 255);
    } else if (wgtres->getFlags(Ex_ButPressed)) {
        lc.setv(255, 255, 255, 255);
    } else {
        uint32 c = ((uint64)wgtres) & 0xffffff;
        lc.setv(ExRValue(c), ExGValue(c), ExBValue(c), 255);
    }
    gl.set_line_width(wgtres->getFlags(Ex_Focused) ? 3.6f : 1.2f);
    gl.round_stroke();
    gl.set_source_rgba(lc.r, lc.g, lc.b, lc.a);
    gl.stroke();

    const char* text = wgtres == &btns0[4] ? "Close" : wgtres->getName();
    gl.set_font(res.f.gothic.crf, 12.f);
    exDrawText(gl, text, AppGl::Color(0.f), rc);
    gl.restoreDraw();
}

uint32 WndTest::onLayout(WndTest* widget, ExCbInfo* cbinfo) {
    dprint("%s(%s) %d (%d,%d-%dx%d)\n", _func_, widget->getName(),
           cbinfo->subtype, widget->area.x, widget->area.y, widget->area.w, widget->area.h);
    ExRect ar(0, 0, widget->area.w, widget->area.h);
    if (widget == this) {
        ar.y = ar.h - 50;
        ar.h = 45;
        float margin_w = ar.w * 2 / 100.f; // 2 %
        float margin_h = ar.h * 8 / 100.f; // 8 %
        ar.inset((int)margin_w, (int)margin_h);
        float gap_x = ar.w * 3 / 100.f; // 3 %
        float grid_x = (ar.w + gap_x) / 5;
        float p_x = (float)ar.x;
        ExSize sz((int)(grid_x - gap_x), ar.h);
        for (int i = 0; i < 5; i++) {
            ExRect layout(ExPoint((int)p_x, ar.y), sz);
            btns0[i].layout(layout);
            p_x += grid_x;
        }
    }
    cbinfo->subtype = Ex_LayoutDone;
    return Ex_Continue;
}

uint32 WndTest::onActMain(WndTest* widget, ExCbInfo* cbinfo) {
    if (widget == this) {
        return Ex_Continue;
    }
    return Ex_Continue;
}

uint32 WndTest::onActBtns(ExWidget* widget, ExCbInfo* cbinfo) {
    dprint0("WndTest::onActBtns %s %d %d\n",
            widget->getName(), cbinfo->type, cbinfo->subtype);
    if (cbinfo->type == Ex_CbButPress) {
        giveFocus(widget);
    }
    if (widget == &btns0[0]) {
        if (cbinfo->type == Ex_CbActivate) {
            return Ex_Continue;
        }
    }
    if (widget == &btns0[1]) {
        if (cbinfo->type == Ex_CbActivate) {
            return Ex_Continue;
        }
    }
    if (widget == &btns0[2]) {
        if (cbinfo->type == Ex_CbActivate) {
            return Ex_Continue;
        }
    }
    if (widget == &btns0[3]) {
        if (cbinfo->type == Ex_CbActivate) {
            return Ex_Continue;
        }
    }
    if (widget == &btns0[4]) {
        if (cbinfo->type == Ex_CbActivate) {
            destroy();
            return Ex_Continue;
        }
    }
    return Ex_Continue;
}

uint32 WndTest::onTimer(ExTimer*, ExCbInfo*)
{
    dprint("wndtest: %s\n", getName());
    return Ex_Continue;
}

bool WndTest::initBtn(ExWidget* parent, ExWidget* btn, const char* name) {
    btn->init(parent, name, NULL);
    //btn->setFlags(Ex_Opaque); // test
    btn->setFlags(Ex_FocusRender);
    btn->setFlags(Ex_Selectable | Ex_AutoHighlight);
    btn->drawFunc = ExDrawFunc(this, &WndTest::onDrawBtns);
    return bool(btn->tryAddListenerCopy(gWatchGui.cbpool,
                                          ExCallback(this, &WndTest::onActBtns), Ex_CbActivate));
}

uint32 WndTest::onDestroyed(WndTest* w, ExCbInfo* cbinfo) {
    dprint("%s()\n", _func_);
    exassert(w == this);
    timer.stop();
    return Ex_Continue;
}

uint32 WndTest::onFilter(WndTest* w, ExCbInfo* cbinfo) {
    dprint("filter WM_0x%04x\n", cbinfo->exmsg->message);
    #ifdef WIN32
    if (cbinfo->exmsg->message == WM_KEYDOWN) {
        switch (cbinfo->exmsg->wParam) {
            case VK_UP:
                dprint("0x%04x %s\n", cbinfo->exmsg->message, "VK_UP");
                break;
        }
        return Ex_Continue;
    }
    #endif // WIN32
    return Ex_Continue;
}

#define ID_EDITCHILD 1001

void WndTest::initEdit(int x, int y, int w, int h)
{
    #ifdef WIN32
    static constexpr wchar_t lpszLatin[] = L"Lorem ipsum dolor sit amet, consectetur "
        "adipisicing elit, sed do eiusmod tempor "
        "incididunt ut labore et dolore magna "
        "aliqua. Ut enim ad minim veniam, quis "
        "nostrud exercitation ullamco laboris nisi "
        "ut aliquip ex ea commodo consequat. Duis "
        "aute irure dolor in reprehenderit in "
        "voluptate velit esse cillum dolore eu "
        "fugiat nulla pariatur. Excepteur sint "
        "occaecat cupidatat non proident, sunt "
        "in culpa qui officia deserunt mollit "
        "anim id est laborum.";

    hwndEdit = CreateWindowExW(0, L"EDIT",   // predefined class
                              NULL,         // no window title
                              WS_CHILD | WS_VISIBLE | WS_VSCROLL |
                              ES_LEFT | ES_MULTILINE | ES_AUTOVSCROLL,
                              x, y, w, h,   // set size in WM_SIZE message
                              hwnd,         // parent window
                              (HMENU)ID_EDITCHILD,   // edit control ID
                              (HINSTANCE)GetWindowLongPtr(hwnd, GWLP_HINSTANCE),
                              NULL);        // pointer not needed

    // Add text to the window.
    SendMessageW(hwndEdit, WM_SETTEXT, 0, reinterpret_cast<LPARAM>(lpszLatin));
    #endif // WIN32
}

int WndTest::start() {
    this->init("WndTest", 1280, 720);

#if CONF_CAIRO
    // On Linux this timer demo has no native window or drawing callbacks
    // dispatched to a display. EXGL does not create a late, unused surface.
    canvas = new ExCanvas;
    canvas->init(ExApp::smSize.w, ExApp::smSize.h);
#endif

    drawFunc = ExDrawFunc(this, &WndTest::onDrawBkgd);

    flushFunc = ExFlushFunc((ExWindow*)this, &ExWindow::onExFlush);
    paintFunc = ExFlushFunc((ExWindow*)this, &ExWindow::onWmPaint);

    if (!tryAddListenerCopy(gWatchGui.cbpool, ExCallback(this, &WndTest::onDestroyed), Ex_CbDestroyed)) return -1;
    if (!tryAddListenerCopy(gWatchGui.cbpool, ExCallback(this, &WndTest::onLayout), Ex_CbLayout)) return -1;
    if (!tryAddListenerCopy(gWatchGui.cbpool, ExCallback(this, &WndTest::onActMain), Ex_CbActivate)) return -1;

    if (!tryAddFilterCopy(gWatchGui.cbpool, ExCallback(this, &WndTest::onFilter))) return -1;

    if (!tryAddFilterCopy(gWatchGui.cbpool, ExCallback(+[](void* data, ExWindow* window, ExCbInfo* cbinfo)->uint32 {
        dprint("[%s] WM_0x%04x\n", window->getName(), cbinfo->exmsg->message);
        if (cbinfo->exmsg->message == WM_CREATE) {
            cbinfo->exmsg->lResult = 0;
            #ifdef WIN32
            RECT r;
            // The right and bottom members contain the width and height of the window.
            GetClientRect(cbinfo->exmsg->hwnd, &r);
            ExRect rc(r);
            #else // linux - tbd
            ExRect rc(0, 0, env.wnd.w, env.wnd.h);
            #endif // WIN32
            dprint("GetClientRect %d,%d-%dx%d\n",
                   rc.x, rc.y, rc.w, rc.h);
            window->layout(rc);
            exassert(data == window);
            WndTest* w = (WndTest*)data;
            w->initEdit(rc.x + 20, rc.y + 20, 640, 480);
            // To remove an anonymous callback, simply return Ex_Remove.
            return Ex_Break | Ex_Remove;
        }
        return Ex_Continue; }, static_cast<void*>(this)))) return -1;

    if (!initBtn(this, &btns0[0], "btns0-0")) return -1;
    if (!initBtn(this, &btns0[1], "btns0-1")) return -1;
    if (!initBtn(this, &btns0[2], "btns0-2")) return -1;
    if (!initBtn(this, &btns0[3], "btns0-3")) return -1;
    if (!initBtn(this, &btns0[4], "btns0-4")) return -1;

    // Access the widget only on the GUI thread.
    timer.init(exWatchDisp, this, &WndTest::onTimer);
    timer.start(1U, 1000U);

    #ifdef WIN32
    //showWindow(0, WS_POPUP | WS_VISIBLE);
    showWindow(0, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
    #endif // WIN32
    return 0;
}
