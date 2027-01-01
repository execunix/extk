/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

// Exercise the gallery through the runtime, keyboard and pointer input paths.
// usage: widgets_test <ui/widgets.xml> <out.png>
//

#include "widgets_ui.h" // generated from the gallery by test/run.sh
#include <explat.h>

#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>

static int failures = 0;

static void expect(bool cond, const char* what) {
    if (!cond) {
        fprintf(stderr, "widgets_test: FAILED: %s\n", what);
        ++failures;
    }
}

// window position of a widget-local point (the screen sits at 0,0 in the window)
static ExPoint toWindow(ExBasic* w, int32 lx, int32 ly) {
    int32 x = lx;
    int32 y = ly;
    for (ExWidget* p = w; p != nullptr && ExIsBase<ExBasic>(p); p = p->getParent()) {
        x += static_cast<ExBasic*>(p)->getX();
        y += static_cast<ExBasic*>(p)->getY();
    }
    return ExPoint(x, y);
}

static void send(ExBasic* w, uint32 type, int32 lx, int32 ly, uint32 sub = 0U, uint32 flags = 0U) {
    ExMsg msg(static_cast<HWND>(0));
    msg.pt = toWindow(w, lx, ly);
    msg.flag = flags;
    ExCbInfo cbinfo(type, sub, &msg);
    if (type == Ex_CbButPress) {
        (void)w->setFlags(Ex_ButPressed, Ex_ButPressed);
    } else if (type == Ex_CbButRelease) {
        (void)w->setFlags(Ex_ButPressed, 0U);
    }
    (void)w->invokeListener(Ex_CbActivate, &cbinfo);
}

static void tap(ExBasic* w, int32 lx, int32 ly) {
    send(w, Ex_CbButPress, lx, ly);
    send(w, Ex_CbButRelease, lx, ly);
    send(w, Ex_CbActivate, lx, ly);
}

static void testBackbuffer(const std::string& path) {
    ExHost host;
    if (!host.open("resize_test", 600, 100, ExHost::Headless)) {
        expect(false, "open headless resize host");
        return;
    }
    auto* win = host.window();
    int resized = 0;
    (void)host.onResize.link(host.lifetime(), [&](ExHost*, const ExHostSize*) { ++resized; });
    ExScreen* screen = ExScreen::create(win);
    screen->setGeometry(0, 0, 600, 100);
    expect(host.resizeHeadless(500, 80) && win->area.w == 500 && win->area.h == 80 &&
           screen->getW() == 500 && screen->getH() == 80 &&
           win->canvas->fbo.width == 600 && win->canvas->fbo.height == 100,
           "a smaller client reuses the existing canvas");
    expect(!host.resizeHeadless(0, 100) && host.resizeHeadless(500, 80) && resized == 1,
           "invalid and unchanged sizes do not trigger resize callbacks");
    ExImage snapshot;
    expect(host.renderPng(path) && snapshot.load(path.c_str(), true) &&
           snapshot.width == 500 && snapshot.height == 80, "PNG contains only the current viewport");
    screen->setBg(0xffcc2233U);
    expect(host.renderPng(path), "prepare a complete frame");
    for (int i = 0; i <= 256; ++i) {
        const int x = 2 * (i % 200), y = 2 * (i / 200);
        win->damage(ExBox(x, y, x + 1, y + 1));
    }
    screen->setBg(0xff33cc22U);
    expect(!host.renderPng(path), "a failed frame is not saved");
    ExImage previous, restored;
    uint32 pixel = 0;
    expect(previous.load(path.c_str()) && previous.getPixel(4, 4, pixel) && pixel == 0xffcc2233U,
           "the previous PNG is intact");
    expect(host.renderPng(path) && restored.load(path.c_str()) &&
           restored.getPixel(4, 4, pixel) && pixel == 0xff33cc22U,
           "retry reconstructs all pixels, including those outside the last damage");
    expect(host.resizeHeadless(100, 600) && win->area.w == 100 && win->area.h == 600 &&
           screen->getW() == 100 && screen->getH() == 600 && win->canvas->isReady() &&
           win->canvas->fbo.width == 100 && win->canvas->fbo.height == 600,
           "aspect reversal allocates only the requested canvas size");
    host.close();
    expect(!host.renderPng(path) && !host.resizeHeadless(200, 100), "closed host rejects canvas operations");
}

static void testAnchorGeometry(ExWindow* win) {
    ExPanel* container = ExPanel::create(win);
    container->setGeometry(0, 0, 800, 480);
    ExLabel* legacy = ExLabel::create(container);
    auto* legacyBase = static_cast<ExWidget*>(legacy);
    legacyBase->setArea(ExRect(31, 72, 60, 24));
    ExLabel* pinned = ExLabel::create(container);
    pinned->setAnchor(ExAnchorRight | ExAnchorBottom);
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

    ExLabel* stretch = ExLabel::create(container);
    stretch->setGeometry(50, 200, 450, 24);
    stretch->setAnchor(ExAnchorLeft | ExAnchorRight | ExAnchorTop);
    container->setW(150);
    expect(stretch->getW() == 0, "a stretched widget clamps to zero in a small parent");
    container->setW(650);
    expect(stretch->getX() == 50 && stretch->getW() == 450, "growing restores the original stretch margins");
    (void)container->destroy();
    ExApp::collect();
}

static bool pixelsDiffer(const ExImage& a, const ExImage& b, const ExRect& rect) {
    for (int32 y = rect.y; y < rect.y + rect.h; ++y) {
        for (int32 x = rect.x; x < rect.x + rect.w; ++x) {
            uint32 before, after;
            if (a.getPixel(x, y, before) && b.getPixel(x, y, after) && before != after) return true;
        }
    }
    return false;
}

static void testListText(ExWindow* win, ExXmlListView& view, const std::string& path) {
    // Both the generated gallery and CLI render use isolated resources. The two
    // PNGs can match even when both omit the text, so compare against blank labels.
    ExImage original;
    if (!original.load(path.c_str())) {
        expect(false, "load the generated gallery for ListView comparison");
        return;
    }
    expect(!ExRes::get().font(""), "the isolated gallery leaves the global font unset");
    auto& list = view.view();
    const auto checkStyle = [&](bool different, const char* what) {
        expect(win->render() == 0U, "render list style");
        const auto& image = win->canvas->fbo;
        const auto* const row = list.getChildHead();
        expect(row && pixelsDiffer(original, image, row->getRect()) == different, what);
        for (auto* child = list.getChildHead(); child; child = child->getBroNext()) {
            if (ExIsBase<ExButton>(child))
                expect(!pixelsDiffer(original, image, child->getRect()), "button style is independent");
        }
    };
    view.setFont("bold");
    checkStyle(true, "row uses the explicit font in its document");
    view.setFont("");
    checkStyle(false, "row reverts to the default font");
    view.setFontSize(22);
    checkStyle(true, "row uses the explicit size");
    view.setFontSize(0);
    checkStyle(false, "row reverts to the native baseline");
    view.setFg(0xffff0000U);
    checkStyle(true, "row uses the explicit color");
    view.setFg(0U);
    checkStyle(false, "row reverts to the native color");
    view.setItems("||||||||"); // nine empty labels preserve the selection and scrollbar
    for (auto* child = list.getChildHead(); child; child = child->getBroNext()) {
        if (ExIsBase<ExButton>(child)) static_cast<ExButton*>(child)->setText("");
    }
    (void)win->render();
    int rows = 0, buttons = 0;
    for (const auto* child = list.getChildHead(); child; child = child->getBroNext()) {
        if (!pixelsDiffer(original, win->canvas->fbo, child->getRect())) continue;
        if (ExIsBase<ExButton>(child)) ++buttons;
        else if (std::string(child->getName()).compare(0, 4, "row_") == 0) ++rows;
    }
    expect(rows == 7, "isolated ListView draws the text of all seven visible rows");
    expect(buttons == 2, "isolated ListView draws both scroll button labels");
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "usage: widgets_test <ui/widgets.xml> <out.png>\n");
        return EXIT_FAILURE;
    }
    ExHost host(argc, argv);
    testBackbuffer(std::string(argv[2]) + ".small.png");
    if (!host.open("widgets_test", WidgetsUi::screenWidth, WidgetsUi::screenHeight, ExHost::Headless)) {
        return host.finish(EXIT_FAILURE);
    }
    ExWindow* win = host.window();
    WidgetsUi generated;
    const std::string gallery = std::string(argv[2]) + ".generated.png";
    const bool rendered = generated.build(win, std::string(ExPath::dirName(argv[1]))) && host.renderPng(gallery);
    expect(rendered, "render the generated gallery");
    if (rendered) testListText(win, *generated.viewFiles, gallery);
    generated.galleryScreen->destroy();
    ExApp::collect();

    testAnchorGeometry(win);
    ExDoc doc;
    expect(doc.load(argv[1], win), "document loads");
    if (!doc.diagnostics().empty()) {
        fputs(doc.report().c_str(), stderr);
    }
    std::map<std::string, int32> last; // handler name -> last value
    std::map<std::string, int> count;
    for (const std::string& name : doc.handlerNames()) {
        (void)doc.bind(name, [&last, &count, name](ExBasic&, int32 v) { last[name] = v; ++count[name]; });
    }
    (void)win->render(); // computes the widget origins used by the input paths

    auto* view = doc.get<ExXmlListView>("viewFiles");
    expect(view && view->view().getCount() == 9 && view->getSelected() == 1,
           "ListView handles selected before items");
    if (view) {
        win->giveFocus(view);
        ExKey key;
        key.code = ExKeyCode::Down;
        expect(host.dispatchKey(key) && view->getSelected() == 2 &&
               count["selectionChanged"] == 1 && last["selectionChanged"] == 2,
               "native ListView selection reaches the XML handler once");
    }

    auto* surface = doc.get<ExXmlSurface>("previewSurface");
    expect(surface && surface->getPlaceholder() == "프레임 대기 중" && !surface->present(),
           "Surface shows the XML placeholder until the first frame");
    const auto producer = surface ? surface->producer() : ExSurface::Producer{};
    const auto paint = [](ExImage* image) {
        ExglCtx* const gc = ExglCtx::create(image);
        if (!gc) return false;
        gc->setSourceRgb(0., 1., 0.);
        gc->paint();
        ExglCtx::destroy(gc);
        return true;
    };
    if (surface) {
        expect(producer.publish(8, 8, paint) && surface->present() && !surface->present(),
               "Surface presents each completed frame once");
        (void)win->render();
        const ExPoint center = surface->getRect().center();
        uint32 color = 0;
        expect(win->canvas->fbo.getPixel(center.x, center.y, color) && color == 0xff00ff00U,
               "Surface draws the published frame over the placeholder");
    }

    auto* dialog = doc.get<ExXmlDialog>("sampleDialog");
    auto* apply = doc.get<ExXmlButton>("btnApply");
    expect(dialog && apply && dialog->getTitle() == "카메라 설정" &&
           !dialog->isActive() && apply->getParent() == dialog, "Dialog starts as editable inline content");
    if (dialog && apply) {
        dialog->setVisible(false);
        expect(dialog->open(apply) && !dialog->open() && dialog->isActive() && win->getFocused() == apply,
               "Dialog acquires focus for a single modal session");
        expect(doc.screen()->findById("btnApply") == apply &&
               doc.bind("applyClicked", [dialog](ExBasic&, int32) { dialog->accept(); }) == 1,
               "open Dialog remains searchable and bindable");
        expect(host.resizeHeadless(820, 690) && dialog->getX() == 560 && dialog->getY() == 490 &&
               dialog->getParent()->area == ExRect(0, 0, 820, 690) && host.resizeHeadless(800, 680),
               "modal backdrop and child anchors follow the parent");
        ExKey key;
        key.code = ExKeyCode::Return;
        expect(host.dispatchKey(key) && !dialog->getVisible() && !dialog->isActive() &&
               dialog->getParent() == doc.screen() && win->getFocused() == view &&
               count["dialogFinished"] == 1 && last["dialogFinished"] == 1,
               "accept restores focus, parent and result");
        key.code = ExKeyCode::Escape;
        expect(dialog->open() && host.dispatchKey(key) && !dialog->isActive() &&
               count["dialogFinished"] == 2 && last["dialogFinished"] == 0,
               "Escape cancels a reopened Dialog");
        expect(dialog->open(), "reopen before hiding");
        dialog->setVisible(false);
        expect(!ExDialog::active(*win) && count["dialogFinished"] == 3 && last["dialogFinished"] == 0,
               "hiding an open dialog cancels its session exactly once");
        dialog->setVisible(true);
        ExApp::collect();
        (void)win->render();
    }

    auto* notes = doc.get<ExTextEditor>("txtNotes");
    expect(notes && notes->getWrap() && notes->getTabWidth() == 2 && notes->text() == "Camera 01\nReady",
           "XML document editor reads multiline text and display settings");
    if (notes) {
        notes->setSelection(10, notes->text().size());
        expect(notes->textInput({ExTextInput::Commit, "OK"}) && notes->text() == "Camera 01\nOK" &&
               count["notesChanged"] == 1, "document edit notifies the XML handler once");
    }

    auto* field = doc.get<ExTextField>("txtName");
    expect(field && field->getPlaceholder() == "이름 입력", "XML text field is registered and configured");
    if (field) {
        tap(field, 10, 10);
        expect(field->isFocused(), "tapping the field gives it keyboard focus");
        field->insert("한글");
        field->moveCaret(-1);
        field->insert("A");
        win->giveFocus(nullptr);
        expect(field->getText() == "한A글" && count["nameChanged"] == 1,
               "leaving the field commits the UTF-8 text once");
        field->onCommit = [](const std::string&) { return false; };
        field->insert("!");
        expect(!field->commit() && field->getText() == "한A글" && count["nameChanged"] == 1,
               "rejected input restores the last accepted value without a change event");
    }

    // RadioButton: a tap checks one and clears the rest of the group
    ExRadioButton* low = doc.get<ExRadioButton>("rdoLow");
    ExRadioButton* mid = doc.get<ExRadioButton>("rdoMid");
    ExRadioButton* high = doc.get<ExRadioButton>("rdoHigh");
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
    ExSpinBox* spn = doc.get<ExSpinBox>("spnTemp");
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

    const auto listKey = [win](uint32 code, bool repeat = false) {
        ExMsg message(static_cast<HWND>(0), WM_KEYDOWN, code, repeat ? 0x40000000LL : 0LL);
        return ExFocusScope(*win).dispatchKey(message);
    };
    // ListBox: tap selects, drag scrolls without selecting
    ExListBox* lst = doc.get<ExListBox>("lstFiles");
    expect(lst != nullptr, "listbox exists");
    if (lst) {
        expect(lst->getItemCount() == 8 && lst->getSelectedText() == "report.pdf", "list items and selection");
        int clicks = 0;
        lst->on(ExEvent::Click, [&clicks](ExBasic&, int32) { ++clicks; });
        send(lst, Ex_CbButPress, 50, 5);
        send(lst, Ex_CbButRelease, 50, 5, 0U, Ex_PtrCancelled);
        expect(win->getCapture() == nullptr && lst->getSelected() == 2 &&
               count["fileChanged"] == 0 && clicks == 0, "cancel releases capture without selecting or clicking");
        tap(lst, 50, 5);
        expect(lst->getSelected() == 0 && last["fileChanged"] == 0 && clicks == 1, "tap row 0");
        const int before = count["fileChanged"];
        send(lst, Ex_CbButPress, 50, 150);
        send(lst, Ex_CbPtrMove, 50, 100);
        send(lst, Ex_CbPtrMove, 50, 50);
        send(lst, Ex_CbButRelease, 50, 50);
        expect(count["fileChanged"] == before && lst->getSelected() == 0, "drag does not select");
        tap(lst, 50, 5); // first visible row is now further down
        expect(lst->getSelected() > 0, "drag scrolled the list");
        lst->setItemHeight(32);
        lst->setSelected(0);
        send(lst, Ex_CbButPress, 50, 150);
        send(lst, Ex_CbButRelease, 50, 50);
        expect(lst->getScroll() == 42 && lst->getSelected() == 0 && win->getCapture() == nullptr,
               "release without motion still detects a drag");
        lst->setSelected(-5);
        expect(lst->getSelected() == -1 && listKey(VK_DOWN) && lst->getSelected() == 1,
               "first navigation chooses the first visible row");
        expect(listKey(VK_HOME) && lst->getSelected() == 0 && lst->getScroll() == 0 &&
               listKey(VK_NEXT) && lst->getSelected() == 6 && lst->getScroll() == 10,
               "page navigation reveals the selected row");
        expect(listKey(VK_UP, true) && lst->getSelected() == 5 &&
               listKey(VK_PRIOR) && lst->getSelected() == 0 && listKey(VK_END) &&
               lst->getSelected() == 7 && lst->getScroll() == 42, "repeat, page up and end");
        const int keyChanges = count["fileChanged"];
        const int keyClicks = clicks;
        expect(listKey(VK_DOWN) && count["fileChanged"] == keyChanges && !listKey(VK_ESCAPE),
               "the last row does not emit another change and unhandled keys bubble");
        expect(listKey(VK_RETURN) && listKey(VK_RETURN, true) && clicks == keyClicks + 1,
               "keyboard activation clicks the current row only once");
        const std::string items = lst->getItems();
        lst->setSelected(999);
        expect(lst->getSelected() == 7, "list selection is bounded");
        lst->setItems("only");
        expect(lst->getSelected() == 0 && lst->getSelectedText() == "only" && lst->getScroll() == 0,
               "shrinking a list keeps its selection and scroll in range");
        lst->setItems("");
        expect(listKey(VK_END) && lst->getSelected() == -1, "an empty list has no selection");
        lst->setSelected(7);
        expect(lst->getSelected() == -1, "selection is pending while the list is empty");
        lst->setItems(items);
        expect(lst->getSelected() == 7 && lst->getScroll() == 42, "selected before items reveals the row");
        lst->setItemHeight(0);
        lst->setSelected(2);
        lst->scrollTo(0);
        lst->on(ExEvent::Click, {});
    }

    // TabBar: tap in the third tab
    ExTabBar* tab = doc.get<ExTabBar>("tabMode");
    expect(tab != nullptr, "tabbar exists");
    if (tab) {
        tap(tab, tab->getW() - 10, 10);
        expect(tab->getSelected() == 2 && last["modeChanged"] == 2, "tab 2 selected");
    }

    // ComboBox: open, pick from the popup list, reopen and dismiss outside
    ExComboBox* cmb = doc.get<ExComboBox>("cmbLang");
    expect(cmb != nullptr, "combobox exists");
    if (cmb) {
        tap(cmb, 20, 20);
        expect(cmb->isOpen(), "tap opens the popup");
        (void)win->render();
        ExComboPopup* pop = nullptr;
        for (ExWidget* c = doc.screen()->getChildHead(); c != nullptr; c = c->getBroNext()) {
            if (ExIsBase<ExComboPopup>(c)) {
                pop = static_cast<ExComboPopup*>(c);
            }
        }
        expect(pop != nullptr && pop->getList() != nullptr, "popup is a child of the screen");
        if (pop != nullptr && pop->getList() != nullptr) {
            ExListBox* pl = pop->getList();
            expect(pl->getItemCount() == 7, "popup lists the items");
            send(pl, Ex_CbButPress, 20, 3 * pl->getItemHeight() + 10);
            send(pl, Ex_CbButRelease, 20, 3 * pl->getItemHeight() + 10, 0U, Ex_PtrCancelled);
            expect(cmb->isOpen() && cmb->getSelected() == 0 && count["langChanged"] == 0 &&
                   win->getFocused() == cmb, "cancelled popup input preserves combo selection and focus");
            expect(listKey(VK_END) && pl->getSelected() == 6 && pl->getScroll() > 0 &&
                   cmb->getSelected() == 0 && listKey(VK_HOME) && pl->getScroll() == 0,
                   "popup navigation scrolls the preview while keeping the old selection");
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
            if (ExIsBase<ExComboPopup>(c) && c->getFlags(Ex_Destroyed) == 0U) {
                tap(static_cast<ExBasic*>(c), 790, 470); // outside the list; detaches c
                break;
            }
        }
        expect(!cmb->isOpen() && count["langChanged"] == before, "tap outside closes without change");
        ExApp::collect();
        expect(win->getFocused() == cmb && listKey(VK_RETURN) && cmb->isOpen() &&
               listKey(VK_END) && cmb->getSelected() == 3 && listKey(VK_ESCAPE) && !cmb->isOpen() &&
               count["langChanged"] == before, "escape discards the popup preview");
        expect(listKey(VK_SPACE) && listKey(VK_HOME) && listKey(VK_DOWN, true) &&
               listKey(VK_RETURN) && !cmb->isOpen() && cmb->getSelected() == 1 &&
               count["langChanged"] == before + 1, "keyboard confirms a single combo change");
        expect(listKey(VK_RETURN) && listKey(VK_END) && !listKey(VK_TAB) && !cmb->isOpen() &&
               cmb->getSelected() == 1, "tab closes the popup and allows focus traversal");
        expect(listKey(VK_DOWN) && cmb->getSelected() == 2, "closed combo navigates directly");
        const std::string choices = cmb->getItems();
        cmb->open();
        cmb->setItems("only");
        expect(!cmb->isOpen() && cmb->getSelected() == 0, "changing choices closes the stale popup and clamps");
        cmb->setItems("");
        cmb->setSelected(3);
        expect(cmb->getSelected() == -1, "an empty combo has no selection");
        cmb->setItems(choices);
        expect(cmb->getSelected() == 3, "combo accepts selected before items");
        ExApp::collect();
        tap(cmb, 20, 20); // leave it open: unload must clean up both
        expect(cmb->isOpen(), "open before unload");
    }

    expect(host.renderPng(argv[2]), "png written");
    if (dialog) expect(dialog->open(), "open a dialog before unloading the document");
    doc.unload();
    expect(!ExDialog::active(*win) && !producer.publish(8, 8, paint),
           "unloading the gallery retires the active dialog and producer");
    printf("widgets_test: %s\n", failures == 0 ? "ok" : "FAILED");
    return host.finish(failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
}
