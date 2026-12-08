//
// Copyright (C) 2026 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//
// Loads ui/widgets.xml at run time and drives the input paths of the interactive widgets
// (RadioButton, SpinBox, ListBox, ComboBox, TabBar) with synthetic pointer callbacks.
// usage: widgets_test <ui/widgets.xml> <out.png>
//

#include <exui.h>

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
static ExPoint toWindow(ExUiWidget* w, int32 lx, int32 ly) {
    int32 x = lx;
    int32 y = ly;
    for (ExWidget* p = w; p != nullptr && ExIsBase<ExUiWidget>(p); p = p->getParent()) {
        x += static_cast<ExUiWidget*>(p)->getX();
        y += static_cast<ExUiWidget*>(p)->getY();
    }
    return ExPoint(x, y);
}

static void send(ExUiWidget* w, uint32 type, int32 lx, int32 ly, uint32 sub = 0U) {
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

static void tap(ExUiWidget* w, int32 lx, int32 ly) {
    send(w, Ex_CbButPress, lx, ly);
    send(w, Ex_CbButRelease, lx, ly);
    send(w, Ex_CbActivate, lx, ly);
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "usage: widgets_test <ui/widgets.xml> <out.png>\n");
        return EXIT_FAILURE;
    }
    dprint_verbose = 0;
    ExApp::init(&gWatch, argc, argv);
    (void)gWatch.init(16UL, 0UL);

    ExWindow* win = new ExWindow;
    (void)win->init("widgets_test", 800, 480);
    win->canvas = new ExCanvas;
    (void)win->canvas->init(800, 480);
    ExApp::mainWnd = win;

    ExUiDoc doc;
    expect(doc.load(argv[1], win), "document loads");
    if (!doc.diagnostics().empty()) {
        fputs(doc.report().c_str(), stderr);
    }
    std::map<std::string, int32> last; // handler name -> last value
    std::map<std::string, int> count;
    for (const std::string& name : doc.handlerNames()) {
        (void)doc.bind(name, [&last, &count, name](ExUiWidget&, int32 v) { last[name] = v; ++count[name]; });
    }
    (void)win->render(); // computes the widget origins used by the input paths

    // RadioButton: a tap checks one and clears the rest of the group
    ExUiRadioButton* low = doc.get<ExUiRadioButton>("rdoLow");
    ExUiRadioButton* mid = doc.get<ExUiRadioButton>("rdoMid");
    ExUiRadioButton* high = doc.get<ExUiRadioButton>("rdoHigh");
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
    ExUiSpinBox* spn = doc.get<ExUiSpinBox>("spnTemp");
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
    ExUiListBox* lst = doc.get<ExUiListBox>("lstFiles");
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
    ExUiTabBar* tab = doc.get<ExUiTabBar>("tabMode");
    expect(tab != nullptr, "tabbar exists");
    if (tab) {
        tap(tab, tab->getW() - 10, 10);
        expect(tab->getSelected() == 2 && last["modeChanged"] == 2, "tab 2 selected");
    }

    // ComboBox: open, pick from the popup list, reopen and dismiss outside
    ExUiComboBox* cmb = doc.get<ExUiComboBox>("cmbLang");
    expect(cmb != nullptr, "combobox exists");
    if (cmb) {
        tap(cmb, 20, 20);
        expect(cmb->isOpen(), "tap opens the popup");
        (void)win->render();
        ExUiComboPopup* pop = nullptr;
        for (ExWidget* c = doc.screen()->getChildHead(); c != nullptr; c = c->getBroNext()) {
            if (ExIsBase<ExUiComboPopup>(c)) {
                pop = static_cast<ExUiComboPopup*>(c);
            }
        }
        expect(pop != nullptr && pop->getList() != nullptr, "popup is a child of the screen");
        if (pop != nullptr && pop->getList() != nullptr) {
            ExUiListBox* pl = pop->getList();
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
            if (ExIsBase<ExUiComboPopup>(c) && c->getFlags(Ex_Destroyed) == 0U) {
                tap(static_cast<ExUiWidget*>(c), 790, 470); // outside the list; detaches c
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
    ExUiRes::get().clear();
    delete win;

    printf("widgets_test: %s\n", failures == 0 ? "ok" : "FAILED");
    fflush(stdout);
    (void)gWatch.cleanup();
    ExApp::fini(failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
    return EXIT_FAILURE; // not reached
}
