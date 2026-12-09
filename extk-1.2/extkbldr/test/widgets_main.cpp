//
// Copyright (C) 2026 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//
// Loads ui/widgets.xml at run time and drives the input paths of the interactive widgets
// (RadioButton, SpinBox, ListBox, ComboBox, TabBar) with synthetic pointer callbacks.
// usage: widgets_test <ui/widgets.xml> <out.png>
//

#include <et.h>
#include "ethost_p.h"

#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>

class TestWatch : public ExWatch {
public:
    TestWatch() noexcept : ExWatch("WidgetsTest") {}
    bool cleanup() { tid = 0U; return ExWatch::fini(); }
};

static TestWatch gWatch;
static int failures = 0;

static void expect(bool cond, const char* what) {
    if (!cond) {
        fprintf(stderr, "widgets_test: FAILED: %s\n", what);
        ++failures;
    }
}

// window position of a widget-local point (the screen sits at 0,0 in the window)
static ExPoint toWindow(EtWidget* w, int32 lx, int32 ly) {
    int32 x = lx;
    int32 y = ly;
    for (ExWidget* p = w; p != nullptr && ExIsBase<EtWidget>(p); p = p->getParent()) {
        x += static_cast<EtWidget*>(p)->getX();
        y += static_cast<EtWidget*>(p)->getY();
    }
    return ExPoint(x, y);
}

static void send(EtWidget* w, uint32 type, int32 lx, int32 ly, uint32 sub = 0U) {
    ExMsg msg(static_cast<HWND>(0));
    msg.pt = toWindow(w, lx, ly);
    ExCbInfo cbinfo(type, sub, &msg);
    if (type == Ex_CbButPress) {
        (void)w->setFlags(Ex_ButPressed, Ex_ButPressed);
    } else if (type == Ex_CbButRelease) {
        (void)w->setFlags(Ex_ButPressed, 0U);
    }
    (void)w->invokeListener(Ex_CbActivate, &cbinfo);
}

static void tap(EtWidget* w, int32 lx, int32 ly) {
    send(w, Ex_CbButPress, lx, ly);
    send(w, Ex_CbButRelease, lx, ly);
    send(w, Ex_CbActivate, lx, ly);
}

static void testBackbuffer() {
    EtHost host;
    if (!host.open("resize_test", 600, 100, EtHost::Headless)) {
        expect(false, "open headless resize host");
        return;
    }
    auto* win = static_cast<EtHostWindow*>(host.window());
    EtScreen* screen = EtScreen::create(win);
    screen->setGeometry(0, 0, 600, 100);
    expect(win->resizeCanvas(500, 80) && win->width() == 500 && win->height() == 80 &&
           screen->getW() == 500 && screen->getH() == 80 &&
           win->canvas->gc.width == 600 && win->canvas->gc.height == 100,
           "a smaller client reuses the existing canvas");
    expect(win->resizeCanvas(100, 600) && win->width() == 100 && win->height() == 600 &&
           screen->getW() == 100 && screen->getH() == 600 && win->canvas->cr != nullptr &&
           win->canvas->gc.width == 100 && win->canvas->gc.height == 600,
           "aspect reversal allocates only the requested canvas size");
    (void)win->render();
    host.close();
}

static void testAnchorGeometry(ExWindow* win) {
    EtPanel* container = EtPanel::create(win);
    container->setGeometry(0, 0, 800, 480);
    EtLabel* legacy = EtLabel::create(container);
    auto* legacyBase = static_cast<ExWidget*>(legacy);
    legacyBase->setArea(ExRect(31, 72, 60, 24));
    EtLabel* pinned = EtLabel::create(container);
    pinned->setAnchor(EtAnchorRight | EtAnchorBottom);
    pinned->setGeometry(720, 420, 60, 40);

    container->setW(700);
    expect(legacy->getX() == 31 && legacy->getY() == 72, "default anchors preserve inherited setArea placement");
    expect(pinned->getX() == 620 && pinned->getY() == 420, "right and bottom anchors preserve existing margins");

    legacyBase->setPos(ExPoint(55, 82));
    auto* pinnedBase = static_cast<ExWidget*>(pinned);
    pinnedBase->setPos(ExPoint(600, 360));
    pinnedBase->setSize(ExSize(70, 45));
    container->setGeometry(0, 0, 650, 440);
    expect(legacy->getX() == 55 && legacy->getY() == 82, "default anchors preserve inherited setPos placement");
    expect(pinned->getX() == 550 && pinned->getY() == 320 && pinned->getW() == 70 && pinned->getH() == 45,
           "right and bottom anchors use margins from inherited geometry edits");

    EtLabel* stretch = EtLabel::create(container);
    stretch->setGeometry(50, 200, 450, 24);
    stretch->setAnchor(EtAnchorLeft | EtAnchorRight | EtAnchorTop);
    container->setW(150);
    expect(stretch->getW() == 0, "a stretched widget clamps to zero in a small parent");
    container->setW(650);
    expect(stretch->getX() == 50 && stretch->getW() == 450, "growing restores the original stretch margins");
    (void)container->destroy();
    ExApp::collect();
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "usage: widgets_test <ui/widgets.xml> <out.png>\n");
        return EXIT_FAILURE;
    }
    dprint_verbose = 0;
    ExApp::init(&gWatch, argc, argv);
    (void)gWatch.init(16UL, 0UL);

    testBackbuffer();
    ExWindow* win = new ExWindow;
    (void)win->init("widgets_test", 800, 480);
    win->canvas = new ExCanvas;
    (void)win->canvas->init(800, 480);
    ExApp::mainWnd = win;

    testAnchorGeometry(win);
    EtDoc doc;
    expect(doc.load(argv[1], win), "document loads");
    if (!doc.diagnostics().empty()) {
        fputs(doc.report().c_str(), stderr);
    }
    std::map<std::string, int32> last; // handler name -> last value
    std::map<std::string, int> count;
    for (const std::string& name : doc.handlerNames()) {
        (void)doc.bind(name, [&last, &count, name](EtWidget&, int32 v) { last[name] = v; ++count[name]; });
    }
    (void)win->render(); // computes the widget origins used by the input paths

    // RadioButton: a tap checks one and clears the rest of the group
    EtRadioButton* low = doc.get<EtRadioButton>("rdoLow");
    EtRadioButton* mid = doc.get<EtRadioButton>("rdoMid");
    EtRadioButton* high = doc.get<EtRadioButton>("rdoHigh");
    expect(low && mid && high, "radio buttons exist");
    if (low && mid && high) {
        expect(mid->getChecked() && !low->getChecked() && !high->getChecked(), "document radio state");
        tap(low, 10, 10);
        expect(low->getChecked() && !mid->getChecked() && !high->getChecked(), "radio tap is exclusive");
        expect(count["levelChanged"] == 1 && last["levelChanged"] == 1, "radio onChange value 1");
        tap(low, 10, 10);
        expect(count["levelChanged"] == 1, "tapping a checked radio does not change it");
        expect(high->getCheckedInGroup() == low, "getCheckedInGroup");
    }

    // SpinBox: press steps, repeat keeps stepping, clamps at max
    EtSpinBox* spn = doc.get<EtSpinBox>("spnTemp");
    expect(spn != nullptr, "spinbox exists");
    if (spn) {
        send(spn, Ex_CbButPress, 5, 20);
        send(spn, Ex_CbButRepeat, 5, 20, 1U);
        send(spn, Ex_CbButRelease, 5, 20);
        expect(spn->getValue() == 22 && last["tempChanged"] == 22, "minus press + repeat: 24 -> 22");
        spn->setValue(29);
        send(spn, Ex_CbButPress, spn->getW() - 5, 20);
        send(spn, Ex_CbButRepeat, spn->getW() - 5, 20, 1U);
        send(spn, Ex_CbButRelease, spn->getW() - 5, 20);
        expect(spn->getValue() == 30, "plus clamps at max");
        send(spn, Ex_CbButPress, spn->getW() / 2, 20);
        send(spn, Ex_CbButRelease, spn->getW() / 2, 20);
        expect(spn->getValue() == 30, "value area does not step");
    }

    // ListBox: tap selects, drag scrolls without selecting
    EtListBox* lst = doc.get<EtListBox>("lstFiles");
    expect(lst != nullptr, "listbox exists");
    if (lst) {
        expect(lst->getItemCount() == 8 && lst->getSelectedText() == "report.pdf", "list items and selection");
        tap(lst, 50, 5);
        expect(lst->getSelected() == 0 && last["fileChanged"] == 0, "tap row 0");
        const int before = count["fileChanged"];
        send(lst, Ex_CbButPress, 50, 150);
        send(lst, Ex_CbPtrMove, 50, 100);
        send(lst, Ex_CbPtrMove, 50, 50);
        send(lst, Ex_CbButRelease, 50, 50);
        expect(count["fileChanged"] == before && lst->getSelected() == 0, "drag does not select");
        tap(lst, 50, 5); // first visible row is now further down
        expect(lst->getSelected() > 0, "drag scrolled the list");
    }

    // TabBar: tap in the third tab
    EtTabBar* tab = doc.get<EtTabBar>("tabMode");
    expect(tab != nullptr, "tabbar exists");
    if (tab) {
        tap(tab, tab->getW() - 10, 10);
        expect(tab->getSelected() == 2 && last["modeChanged"] == 2, "tab 2 selected");
    }

    // ComboBox: open, pick from the popup list, reopen and dismiss outside
    EtComboBox* cmb = doc.get<EtComboBox>("cmbLang");
    expect(cmb != nullptr, "combobox exists");
    if (cmb) {
        tap(cmb, 20, 20);
        expect(cmb->isOpen(), "tap opens the popup");
        (void)win->render();
        EtComboPopup* pop = nullptr;
        for (ExWidget* c = doc.screen()->getChildHead(); c != nullptr; c = c->getBroNext()) {
            if (ExIsBase<EtComboPopup>(c)) {
                pop = static_cast<EtComboPopup*>(c);
            }
        }
        expect(pop != nullptr && pop->getList() != nullptr, "popup is a child of the screen");
        if (pop != nullptr && pop->getList() != nullptr) {
            EtListBox* pl = pop->getList();
            expect(pl->getItemCount() == 7, "popup lists the items");
            tap(pl, 20, 3 * pl->getItemHeight() + 10); // row 3
            expect(!cmb->isOpen(), "choosing closes the popup");
            expect(cmb->getSelected() == 3 && cmb->getSelectedText() == "中文" && last["langChanged"] == 3,
                   "combo selection from the popup");
        }
        ExApp::collect();
        tap(cmb, 20, 20);
        expect(cmb->isOpen(), "reopens");
        const int before = count["langChanged"];
        for (ExWidget* c = doc.screen()->getChildHead(); c != nullptr; c = c->getBroNext()) {
            if (ExIsBase<EtComboPopup>(c) && c->getFlags(Ex_Destroyed) == 0U) {
                tap(static_cast<EtWidget*>(c), 790, 470); // outside the list; detaches c
                break;
            }
        }
        expect(!cmb->isOpen() && count["langChanged"] == before, "tap outside closes without change");
        ExApp::collect();
        tap(cmb, 20, 20); // leave it open: unload must clean up both
        expect(cmb->isOpen(), "open before unload");
    }

    (void)win->render();
    expect(cr_surface_write_to_png(cr_get_target(win->canvas->cr), argv[2]) == CR_STATUS_SUCCESS, "png written");

    doc.unload();
    ExApp::collect();
    (void)win->destroy();
    ExApp::collect();
    ExApp::mainWnd = nullptr;
    EtRes::get().clear();
    delete win;

    printf("widgets_test: %s\n", failures == 0 ? "ok" : "FAILED");
    fflush(stdout);
    (void)gWatch.cleanup();
    ExApp::fini(failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
    return EXIT_FAILURE; // not reached
}
