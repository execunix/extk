//
// Copyright (C) 2026 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//
// Drives the GUI builder headlessly: places widgets from the palette, edits properties by
// typing into the inspector, adds callbacks, moves/resizes on the canvas, undoes, saves and
// generates code (twice, to check that new handlers are merged into the user stub).
// usage: editor_test <work dir>
//

#include "editwin.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

class TestWatch : public ExWatch {
public:
    TestWatch() noexcept : ExWatch("EditorTest") {}
    bool cleanup() { tid = 0U; return ExWatch::fini(); }
};

static TestWatch gWatch;
static int failures = 0;

static void expect(bool cond, const char* what) {
    if (!cond) {
        fprintf(stderr, "editor_test: FAILED: %s\n", what);
        ++failures;
    }
}

static std::string readAll(const std::string& f) {
    std::ifstream in(f);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

static void typeInto(EditorView& view, const std::string& key, const std::string& text) {
    EdField* f = dynamic_cast<EdField*>(view.rowEditor(key));
    if (f == nullptr) {
        fprintf(stderr, "editor_test: no field '%s'\n", key.c_str());
        ++failures;
        return;
    }
    view.focusField(f);
    for (size_t i = 0; i < 64 && !f->getText().empty(); ++i) {
        EtKey bs;
        bs.code = EtKeyCode::End;
        (void)view.key(bs);
        bs.code = EtKeyCode::BackSpace;
        (void)view.key(bs);
    }
    EtKey k;
    k.code = EtKeyCode::Char;
    k.text = text;
    (void)view.key(k);
    EtKey ret;
    ret.code = EtKeyCode::Return;
    (void)view.key(ret);
    view.frame();
}

static void testModel() {
    UiEditor ed;
    std::string err;
    UiPath btn;
    expect(ed.addWidget(UiPath(), &EtButton::klass, 10, 20, 100, 40, btn, err), "addWidget");
    expect(UiEditor::attr(ed.node(btn), "id") == "button1" && UiEditor::attr(ed.node(btn), "text") == "Button",
           "new widget gets an id and defaults");
    expect(!ed.setAttr(btn, "x", "abc", err), "non-integer x rejected");
    expect(!ed.setAttr(btn, "bg", "#12", err), "bad color rejected");
    expect(!ed.setAttr(btn, "id", "class", err), "keyword id rejected");
    expect(!ed.setAttr(btn, "onChange", "f", err), "unsupported event rejected");
    expect(!ed.setAttr(btn, "onClick", "1abc", err), "bad handler rejected");
    expect(ed.setAttr(btn, "onClick", "okClicked", err), "handler accepted");
    UiPath lbl;
    expect(!ed.addWidget(btn, &EtLabel::klass, 0, 0, 10, 10, lbl, err), "button is not a container");
    expect(!ed.setAttr(btn, "id", "mainScreen", err), "duplicate id rejected");
    UiPath dup;
    expect(ed.duplicate(btn, dup, err) && UiEditor::attr(ed.node(dup), "id") == "button2", "duplicate gets a new id");
    UiPath moved;
    expect(ed.reorder(dup, -1, moved) && moved == UiPath{ 0 }, "send to back");
    expect(ed.undo() && ed.undo() && ed.children(ed.root()).size() == 1U, "undo twice");
    expect(ed.redo() && ed.children(ed.root()).size() == 2U, "redo");
    expect(ed.handlerNames().size() == 1U && ed.handlerNames()[0] == "okClicked", "handler list");
}

static void testReparenting() {
    UiEditor ed;
    std::string err;
    UiPath a, b, panel, group, label;
    if (!ed.addWidget({}, &EtButton::klass, 8, 8, 80, 32, a, err) ||
        !ed.addWidget({}, &EtButton::klass, 8, 48, 80, 32, b, err) ||
        !ed.addWidget({}, &EtPanel::klass, 100, 8, 200, 160, panel, err) ||
        !ed.addWidget(panel, &EtGroup::klass, 8, 8, 160, 120, group, err) ||
        !ed.addWidget(group, &EtLabel::klass, 8, 8, 80, 24, label, err)) {
        expect(false, "set up reparenting document");
        return;
    }
    const std::string before = ed.toXml();
    std::vector<UiPath> moved;
    expect(!ed.moveMany({panel}, panel, {{panel, 4, 4, 200, 160}}, moved, err) && moved.empty() &&
           ed.toXml() == before, "cannot reparent a panel into itself");
    expect(!ed.moveMany({panel}, group, {{panel, 4, 4, 200, 160}}, moved, err) && moved.empty() &&
           ed.toXml() == before, "cannot reparent a panel into a descendant");
    const std::string aId = UiEditor::attr(ed.node(a), "id");
    const std::string bId = UiEditor::attr(ed.node(b), "id");
    expect(ed.moveMany({b, a}, group, {{b, 24, 52, 80, 32}, {a, 24, 16, 80, 32}}, moved, err),
           "move selected siblings into a later branch");
    expect(moved == std::vector<UiPath>{{0, 0, 1}, {0, 0, 2}} &&
           UiEditor::attr(ed.node(moved[0]), "id") == aId && UiEditor::attr(ed.node(moved[1]), "id") == bId &&
           UiEditor::intAttr(ed.node(moved[1]), "y") == 52, "return shifted paths in sibling order");
    expect(ed.undo() && ed.toXml() == before, "reparenting is one undo step");
    expect(ed.setAttr(a, "w", "0", err) &&
           ed.moveMany({a}, group, {{a, 24, 16, 0, 32}}, moved, err) && moved.size() == 1U &&
           UiEditor::intAttr(ed.node(moved.front()), "w", -1) == 0,
           "reparenting preserves a widget's authored zero width");
}

static void testDefaultFonts(const std::string& work) {
    const std::string file = work + "/resources.xml";
    {
        std::ofstream out(file);
        out << "<Screen w=\"100\" h=\"100\">\n"
               "  <Resources><Font id=\"body\" file=\"body.ttf\" default=\"true\"/></Resources>\n"
               "  <Resources><Font id=\"title\" file=\"title.ttf\"/></Resources>\n"
               "</Screen>\n";
    }
    UiEditor ed;
    std::string err;
    if (!ed.load(file, err)) {
        expect(false, "load multiple Resources blocks");
        return;
    }
    auto defaults = [&ed] {
        std::vector<std::string> ids;
        for (const UiResource& r : ed.resources()) {
            if (r.font && r.isDefault) ids.push_back(r.id);
        }
        return ids;
    };
    expect(ed.setDefaultFont("title", err) && defaults() == std::vector<std::string>{"title"},
           "select a default font from the second Resources block");
    expect(ed.setDefaultFont("body", err) && defaults() == std::vector<std::string>{"body"},
           "clear a previous default in the second Resources block");
    expect(ed.setDefaultFont("title", err) && ed.addResource(true, "mono", "mono.ttf", true, err) &&
           defaults() == std::vector<std::string>{"mono"}, "adding a default font clears defaults in all blocks");
    expect(ed.undo() && defaults() == std::vector<std::string>{"title"}, "undo restores the previous default");
}

static void choosePreview(EditorView& view, ExWindow& win, int32 index) {
    EtComboBox* combo = view.previewControl();
    expect(combo != nullptr, "preview control exists");
    if (combo == nullptr) return;
    combo->open();
    (void)win.render();
    ExWidget* root = combo;
    while (root->getParent() != nullptr && ExIsBase<EtWidget>(root->getParent())) root = root->getParent();
    EtListBox* list = nullptr;
    for (ExWidget* c = root->getChildHead(); c != nullptr; c = c->getBroNext()) {
        if (ExIsBase<EtComboPopup>(c)) list = static_cast<EtComboPopup*>(c)->getList();
    }
    expect(list != nullptr, "preview dropdown opens");
    if (list == nullptr) return;

    int32 x = list->getW() / 2;
    int32 y = 1 + index * list->getItemHeight() + list->getItemHeight() / 2;
    for (ExWidget* p = list; p != nullptr && ExIsBase<EtWidget>(p); p = p->getParent()) {
        EtWidget* widget = static_cast<EtWidget*>(p);
        x += widget->getX();
        y += widget->getY();
    }
    const ExPoint pt(x, y);
    ExWidget* hit = win.getSelectable(pt);
    expect(hit == list, "preview options below the toolbar accept pointer input");
    if (hit != list) return;
    ExMsg msg(static_cast<HWND>(0));
    msg.pt = pt;
    ExCbInfo press(Ex_CbButPress, 0, &msg);
    (void)hit->invokeListener(Ex_CbActivate, &press);
    ExCbInfo release(Ex_CbButRelease, 0, &msg);
    (void)hit->invokeListener(Ex_CbActivate, &release);
    expect(!combo->isOpen() && combo->getSelected() == index, "clicking a preview option applies it");
    view.frame();
}

static void testViewRegressions() {
    UiEditor ed;
    std::string err;
    UiPath panel, child, a, b;
    if (!ed.addWidget({}, &EtPanel::klass, 40, 40, 180, 120, panel, err) ||
        !ed.addWidget(panel, &EtGroup::klass, 8, 8, 40, 32, child, err) ||
        !ed.addWidget({}, &EtButton::klass, 24, 200, 80, 32, a, err) ||
        !ed.addWidget({}, &EtButton::klass, 680, 200, 80, 32, b, err) ||
        !ed.setAttr(a, "anchor", "left", err) || !ed.setAttr(b, "anchor", "right", err)) {
        expect(false, "set up editor regression document");
        return;
    }
    int32 w, h;
    EditorView::windowSizeFor(800, 480, w, h);
    EtHost host;
    if (!host.open("editor_regressions", w, h, EtHost::Headless)) {
        expect(false, "open editor regression host");
        return;
    }
    {
        EditorView view(ed, host);
        view.frame();
        view.canvasPress(100, 80);
        view.canvasMove(108, 80);
        view.canvasRelease(108, 80);
        view.frame();
        expect(ed.children(ed.root()).size() == 3 && ed.node(child) != nullptr &&
               UiEditor::intAttr(ed.node(panel), "x") == 48 && view.selection() == panel,
               "dragging a panel within its old bounds moves the panel without losing its subtree");

        const std::string bText = UiEditor::attr(ed.node(b), "text");
        view.select(a);
        view.select(b, true);
        view.select(b, true);
        view.frame();
        expect(view.selection() == a && view.selections() == std::vector<UiPath>{a},
               "toggling off the primary widget leaves the other widget primary");
        typeInto(view, "text", "changed");
        expect(UiEditor::attr(ed.node(a), "text") == "changed" && UiEditor::attr(ed.node(b), "text") == bText,
               "property edits apply only to the remaining selection");

        EtWidget* chip = view.rowEditor("anchor");
        expect(chip != nullptr, "anchor edge editor exists");
        if (chip != nullptr) {
            chip->emit(EtEvent::Click, 0);
            view.frame();
            expect(UiEditor::attr(ed.node(a), "anchor") == "none", "turning off the last anchor stores none");
            chip = view.rowEditor("anchor");
            expect(chip != nullptr, "anchor editor remains available for none");
            if (chip != nullptr) {
                chip->emit(EtEvent::Click, 0);
                view.frame();
                expect(UiEditor::attr(ed.node(a), "anchor") == "left", "an anchor can be added to none");
            }
        }

        expect(ed.setAttr(a, "anchor", "bottom", err), "set a different anchor on the first widget");
        view.select(b, true);
        view.frame();
        const std::string beforeToggle = ed.toXml();
        chip = view.rowEditor("anchor"); // first chip is left
        expect(chip != nullptr, "multi-selection anchor editor exists");
        if (chip != nullptr) {
            chip->emit(EtEvent::Click, 0);
            view.frame();
            expect(UiEditor::attr(ed.node(a), "anchor") == "left,bottom" &&
                   UiEditor::attr(ed.node(b), "anchor") == "left,right",
                   "adding one common edge preserves each widget's other anchors");
            view.cmdUndo();
            view.frame();
            expect(ed.toXml() == beforeToggle, "changing one edge for the selection is one undo step");
        }

        const std::string authored = ed.toXml();
        const std::string bId = UiEditor::attr(ed.node(b), "id");
        auto previewMatches = [&view, &bId](int32 width, int32 height, int32 x) {
            const EtScreen* screen = view.design().screen();
            const EtWidget* widget = view.design().find(bId);
            return screen != nullptr && widget != nullptr &&
                   screen->getW() == width && screen->getH() == height && widget->getX() == x;
        };
        choosePreview(view, *host.window(), 1);
        expect(previewMatches(600, 360, 480), "75% preview resizes the screen and updates its anchors");
        choosePreview(view, *host.window(), 2);
        expect(previewMatches(400, 240, 280) && ed.toXml() == authored, "50% preview reflows without editing the XML");
        view.shutdown();
    }
    host.close();
}

static ExPoint widgetPoint(ExWidget* widget, int32 x, int32 y) {
    for (ExWidget* w = widget; w != nullptr && ExIsBase<EtWidget>(w); w = w->getParent()) {
        x += w->area.x;
        y += w->area.y;
    }
    return ExPoint(x, y);
}

static void dispatchPointer(ExWidget& widget, const ExPoint& point, uint32 event, uint32 modifiers) {
    ExMsg msg(static_cast<HWND>(0), 0, modifiers);
    msg.pt = point;
    ExCbInfo input(event, 0, &msg);
    (void)widget.invokeListener(Ex_CbActivate, &input);
}

static void testCanvasAndTreeSelection() {
    UiEditor ed;
    UiPath a, b, hidden, inner;
    std::string err;
    if (!ed.addWidget({}, &EtButton::klass, 40, 40, 80, 40, a, err) ||
        !ed.addWidget({}, &EtButton::klass, 170, 40, 80, 40, b, err) ||
        !ed.addWidget({}, &EtPanel::klass, 320, 100, 200, 120, hidden, err) ||
        !ed.addWidget(hidden, &EtGroup::klass, 0, 0, 200, 120, inner, err) ||
        !ed.setAttr(hidden, "visible", "false", err)) {
        expect(false, "set up pointer selection and hidden drop target");
        return;
    }
    int32 w, h;
    EditorView::windowSizeFor(800, 480, w, h);
    EtHost host;
    if (!host.open("editor_pointer_selection", w, h, EtHost::Headless)) {
        expect(false, "open pointer-selection editor");
        return;
    }
    {
        EditorView view(ed, host);
        view.frame();
        view.select(a);
        (void)host.window()->render();
        const ExPoint button = widgetPoint(view.design().screen(), 214, 60);
        ExWidget* overlay = host.window()->getSelectable(button);
        expect(overlay != nullptr && ExIsBase<DesignOverlay>(overlay), "canvas receives the design pointer event");
        if (overlay != nullptr && ExIsBase<DesignOverlay>(overlay)) {
            dispatchPointer(*overlay, button, Ex_CbButPress, Ex_PtrModShift);
            dispatchPointer(*overlay, button, Ex_CbButRelease, 0);
            expect(view.selections() == std::vector<UiPath>{a, b},
                   "canvas uses the queued press modifiers, not the release's");
        }
        view.select(a);
        view.frame();
        (void)host.window()->render();
        EtListBox& tree = *view.tree();
        const ExPoint row = widgetPoint(&tree, 15, 1 + 2 * tree.getItemHeight() + tree.getItemHeight() / 2);
        expect(host.window()->getSelectable(row) == &tree, "tree receives the pointer event");
        dispatchPointer(tree, row, Ex_CbButPress, Ex_PtrModCtrl);
        dispatchPointer(tree, row, Ex_CbButRelease, 0);
        expect(view.selections() == std::vector<UiPath>{a, b}, "tree uses the click's own press modifiers");
        dispatchPointer(tree, row, Ex_CbButPress, 0);
        dispatchPointer(tree, row, Ex_CbButRelease, 0);
        expect(view.selections() == std::vector<UiPath>{b}, "the next plain click does not inherit modifiers");

        view.select(a);
        view.frame();
        view.canvasPress(80, 60);
        view.canvasMove(364, 140);
        view.canvasRelease(364, 140);
        view.frame();
        expect(ed.children(ed.root()).size() == 3U && view.selection() == a &&
               UiEditor::intAttr(ed.node(a), "x") == 324 && view.design().find("button1")->isVisible(),
               "a hidden container and its descendants cannot take a drop");

        expect(ed.setAttr(a, "w", "0", err), "author a zero-width widget");
        view.select(b, true);
        view.frame();
        EtKey nudge;
        nudge.code = EtKeyCode::Right;
        (void)view.key(nudge);
        view.frame();
        expect(UiEditor::intAttr(ed.node(a), "x") == 325 && UiEditor::intAttr(ed.node(b), "x") == 171 &&
               UiEditor::intAttr(ed.node(a), "w", -1) == 0,
               "group move preserves a zero width without blocking other selected widgets");
        view.shutdown();
    }
    host.close();
}

static bool pointAtMenu(EditorView& view, ExWindow& win, int32 x, int32 y, bool click = true) {
    if (click) view.pointerDown(x, y);
    const ExPoint pt(x, y);
    ExWidget* hit = win.getSelectable(pt);
    if (hit == nullptr || hit != view.menuBar()) return false;

    ExMsg msg(static_cast<HWND>(0));
    msg.pt = pt;
    if (!click) {
        ExCbInfo move(Ex_CbPtrMove, 0, &msg);
        (void)hit->invokeListener(Ex_CbActivate, &move);
        view.frame();
        return true;
    }
    (void)hit->setFlags(Ex_ButPressed, Ex_ButPressed);
    ExCbInfo press(Ex_CbButPress, 0, &msg);
    (void)hit->invokeListener(Ex_CbActivate, &press);
    (void)hit->setFlags(Ex_ButPressed, 0U);
    ExCbInfo release(Ex_CbButRelease, 0, &msg);
    (void)hit->invokeListener(Ex_CbActivate, &release);
    view.frame();
    return true;
}

static bool editorKey(EditorView& view, EtKeyCode code, uint32 mods = 0U, char32_t ch = 0) {
    EtKey key;
    key.code = code;
    key.mods = mods;
    key.ch = ch;
    const bool handled = view.key(key);
    view.frame();
    return handled;
}

static void testCommandMenus(const std::string& work) {
    UiEditor ed;
    std::string err;
    UiPath a, b, c;
    if (!ed.addWidget({}, &EtButton::klass, 20, 20, 116, 31, a, err) ||
        !ed.addWidget({}, &EtButton::klass, 200, 80, 73, 57, b, err) ||
        !ed.addWidget({}, &EtLabel::klass, 240, 140, 61, 60, c, err)) {
        expect(false, "set up menu test widgets");
        return;
    }
    int32 w, h;
    EditorView::windowSizeFor(800, 480, w, h);
    EtHost host;
    if (!host.open("editor_menu_test", w, h, EtHost::Headless)) {
        expect(false, "open menu test host");
        return;
    }
    {
        EditorView view(ed, host);
        ExWindow& win = *host.window();
        view.frame();
        (void)win.render();
        constexpr int32 fileX = 42, editX = 110, viewX = 178, widgetX = 246, barY = 15;
        expect(pointAtMenu(view, win, fileX, barY) && view.menuIsOpen(), "menu bar is hit-testable above the toolbar");
        expect(win.getSelectable(ExPoint(fileX, 47)) == view.menuBar(), "an opened popup receives input before the next paint");
        expect(editorKey(view, EtKeyCode::Escape) && !view.menuIsOpen(), "Esc closes the menu without changing selection");

        view.select(a);
        view.select(b, true);
        view.frame();
        expect(!view.toolButton("수평분배")->getEnabled(), "two widgets cannot be distributed by the toolbar");
        view.select(c, true);
        view.frame();
        expect(view.toolButton("수평분배")->getEnabled(), "three widgets can be distributed by the toolbar");

        const std::string before = ed.toXml();
        expect(pointAtMenu(view, win, fileX, barY) && pointAtMenu(view, win, widgetX, barY, false) && view.menuIsOpen(),
               "moving over another menu title switches an open popup");
        (void)win.render();
        expect(cr_surface_write_to_png(cr_get_target(win.canvas->cr), (work + "/editor_menu.png").c_str()) ==
               CR_STATUS_SUCCESS, "open menu snapshot written");
        (void)editorKey(view, EtKeyCode::Home);
        expect(editorKey(view, EtKeyCode::Return) && !view.menuIsOpen(), "Return runs the highlighted menu command");
        expect(win.getSelectable(ExPoint(widgetX, 73)) != view.menuBar(), "a dismissed popup stops receiving input before repaint");
        expect(UiEditor::intAttr(ed.node(a), "w") == 116 && UiEditor::intAttr(ed.node(b), "w") == 116 &&
               UiEditor::intAttr(ed.node(c), "w") == 116 && UiEditor::intAttr(ed.node(b), "h") == 57 &&
               UiEditor::intAttr(ed.node(c), "x") == 240, "match width uses first selection and preserves positions and heights");
        const std::string matchedWidth = ed.toXml();

        expect(pointAtMenu(view, win, widgetX, barY) && view.menuIsOpen(), "widget menu can be reopened");
        expect(pointAtMenu(view, win, widgetX, 73) && !view.menuIsOpen(), "the second popup row can be clicked over the toolbar");
        expect(UiEditor::intAttr(ed.node(a), "h") == 31 && UiEditor::intAttr(ed.node(b), "h") == 31 &&
               UiEditor::intAttr(ed.node(c), "h") == 31 && UiEditor::intAttr(ed.node(c), "w") == 116 &&
               UiEditor::intAttr(ed.node(c), "y") == 140, "match height preserves widths and positions");

        expect(pointAtMenu(view, win, editX, barY) && view.menuIsOpen(), "open Edit menu to undo a match");
        (void)editorKey(view, EtKeyCode::Home);
        (void)editorKey(view, EtKeyCode::Return);
        expect(ed.toXml() == matchedWidth, "menu undo restores all changed heights in one step");
        view.cmdUndo();
        view.frame();
        expect(ed.toXml() == before, "all matched widths form one undo step");

        expect(pointAtMenu(view, win, fileX, barY) && pointAtMenu(view, win, w - 10, h - 10) && !view.menuIsOpen() &&
               ed.toXml() == before, "clicking outside dismisses the menu without editing the document");

        expect(pointAtMenu(view, win, viewX, barY) && view.menuIsOpen(), "open View menu to resize the preview");
        (void)editorKey(view, EtKeyCode::Home);
        (void)editorKey(view, EtKeyCode::Down);
        (void)editorKey(view, EtKeyCode::Down);
        (void)editorKey(view, EtKeyCode::Return);
        expect(view.previewControl()->getSelected() == 1 && view.design().screen()->getW() == 600 &&
               ed.toXml() == before, "menu preview reflows the design and updates the toolbar control");

        view.cmdTest(true);
        view.frame();
        expect(pointAtMenu(view, win, widgetX, barY) && pointAtMenu(view, win, widgetX, 47) &&
               view.menuIsOpen() && ed.toXml() == before, "disabled menu commands do not modify the design");
        (void)editorKey(view, EtKeyCode::Escape);
        (void)editorKey(view, EtKeyCode::Delete);
        (void)editorKey(view, EtKeyCode::Char, EtModCtrl, 'd');
        expect(ed.toXml() == before, "edit shortcuts do not change the document in test mode");
        const std::string testStatus = view.statusText();
        view.toolButton("저장")->emit(EtEvent::Press, 0);
        expect(view.statusText() == testStatus, "editor chrome does not produce document test logs");
        view.cmdTest(false);
        view.frame();
        view.shutdown();
    }
    host.close();
}

static void testProjectEditing(const std::string& work) {
    const std::string manifest = work + "/project-edit.xml";
    const std::string dialogFile = work + "/project-dialog.xml";
    const std::string original =
        "<Project startup=\"main\">\n"
        "  <Window id=\"main\" file=\"project-main.xml\"/>\n"
        "  <Dialog id=\"settings\" file=\"project-dialog.xml\"/>\n"
        "  <Link module=\"main\" widget=\"btnOpen\" event=\"onClick\" action=\"open\" target=\"settings\"/>\n"
        "</Project>\n";
    std::ofstream(manifest) << original;
    std::ofstream(work + "/project-main.xml") <<
        "<Screen id=\"mainScreen\" w=\"800\" h=\"480\">"
        "<Button id=\"btnOpen\" x=\"12\" y=\"12\" w=\"120\" h=\"44\" text=\"Open\"/></Screen>\n";
    const std::string originalDialog =
        "<Screen id=\"dialogScreen\" w=\"360\" h=\"200\">"
        "<Button id=\"btnClose\" x=\"20\" y=\"12\" w=\"120\" h=\"44\" text=\"Close\"/></Screen>\n";
    std::ofstream(dialogFile) << originalDialog;

    UiEditor ed;
    EtHost host;
    int32 w = 0, h = 0;
    EditorView::windowSizeFor(800, 480, w, h);
    if (!host.open("editor_project_test", w, h, EtHost::Headless)) {
        expect(false, "open headless project editor");
        return;
    }
    {
        EditorView view(ed, host);
        view.frame();
        view.pathField()->setValue(manifest);
        view.cmdOpen();
        view.frame();
        expect(view.hasProject() && view.activeModuleId() == "main" && view.design().find("btnOpen") != nullptr,
               "opening a project selects and displays its startup module");
        view.cmdSwitchModule("settings");
        view.frame();
        if (view.activeModuleId() != "settings" || !view.selectById("btnClose")) {
            expect(false, "project module switch displays its editable Screen");
        } else {
            view.setTab(0);
            view.frame();
            typeInto(view, "id", "btnFinish");
            view.setTab(1);
            view.frame();
            auto* action = dynamic_cast<EtComboBox*>(view.rowEditor("projectLink"));
            expect(action != nullptr && action->getSelected() == 0, "unlinked dialog button has a project link editor");
            if (action != nullptr) action->emit(EtEvent::Change, 1);
            view.frame();
            const std::string renamed = ed.toXml();
            view.cmdUndo();
            view.frame();
            expect(view.statusIsError() && ed.toXml() == renamed && view.selectById("btnFinish"),
                   "undo cannot leave a project link pointing to a removed id");
            view.setTab(0);
            view.frame();
            typeInto(view, "text", "Finish");
            expect(readAll(manifest) == original && readAll(dialogFile) == originalDialog,
                   "editing a module and its link does not write files before Save");

            view.cmdTest(true);
            view.frame();
            EtProjectView* runtime = view.projectTestView();
            EtWidget* launch = runtime != nullptr ? runtime->find("main", "btnOpen") : nullptr;
            expect(launch != nullptr, "project test starts with the Window even when editing a Dialog");
            if (launch != nullptr) {
                launch->emit(EtEvent::Click, 0);
                EtButton* close = dynamic_cast<EtButton*>(runtime->find("settings", "btnFinish"));
                expect(runtime->dialogId() == "settings" && close != nullptr && close->getText() == "Finish",
                       "test open link uses the unsaved dialog screen");
                if (close != nullptr) {
                    close->setText("Live preview value");
                    view.resize(w - 12, h - 12);
                    view.frame();
                    EtProjectView* mounted = view.projectTestView();
                    auto* after = mounted != nullptr ? dynamic_cast<EtButton*>(mounted->find("settings", "btnFinish"))
                                                    : nullptr;
                    expect(mounted == runtime && after == close && after != nullptr &&
                           after->getText() == "Live preview value", "resizing preserves live modal state and controls");
                    if (after != nullptr) after->emit(EtEvent::Click, 0);
                    expect(mounted != nullptr && mounted->dialogId().empty(), "unsaved close link works in project test");
                    EtWidget* reopen = mounted != nullptr ? mounted->find("main", "btnOpen") : nullptr;
                    if (reopen != nullptr) {
                        reopen->emit(EtEvent::Click, 0);
                        (void)editorKey(view, EtKeyCode::Tab);
                        expect(view.focusedField() == nullptr, "test mode does not focus disabled inspector rows");
                        (void)editorKey(view, EtKeyCode::Escape);
                        expect(mounted->dialogId().empty(), "the first Escape after Tab closes the project dialog");
                    }
                }
            }
            view.cmdTest(false);
            view.frame();
            expect(view.design().find("btnFinish") != nullptr && view.activeModuleId() == "settings",
                   "exiting project test returns to the edited Dialog");
            view.cmdSave();
            view.frame();
            EtProject read;
            std::string err;
            expect(EtProject::load(manifest, read, err) && read.links.size() == 2U &&
                   readAll(dialogFile).find("Finish") != std::string::npos && !ed.isModified(),
                   "project save persists both the staged link and edited module");
        }
        view.shutdown();
    }
    host.close();
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        fprintf(stderr, "usage: editor_test <work dir>\n");
        return EXIT_FAILURE;
    }
    dprint_verbose = 0;
    ExApp::init(&gWatch, argc, argv);
    (void)gWatch.init(16UL, 0UL);
    const std::string work = argv[1];

    testModel();
    testReparenting();
    testDefaultFonts(work);
    testViewRegressions();
    testCanvasAndTreeSelection();
    testCommandMenus(work);
    testProjectEditing(work);

    UiEditor ed;
    int32 w = 0, h = 0;
    EditorView::windowSizeFor(800, 480, w, h);
    EtHost host;
    expect(host.open("editor_test", w, h, EtHost::Headless), "headless host");
    {
        EditorView view(ed, host);
        view.frame();
        expect(view.design().screen() != nullptr, "design built");

        // a new document has a default name and the toolbar reflects what can be done
        expect(view.isUntitled() && ed.getPath().find("/untitled") != std::string::npos &&
               view.pathField()->getText() == ed.getPath(), "new document is named untitled*.xml");
        expect(!view.dialogAvailable(), "no file dialog without a display");
        expect(!view.toolButton("복제")->getEnabled() && !view.toolButton("삭제")->getEnabled() &&
               !view.toolButton("실행 취소")->getEnabled(), "screen selected: duplicate/delete/undo disabled");

        // palette -> drag on the canvas: a Panel, then a Button inside it
        view.arm(&EtPanel::klass);
        view.canvasPress(40, 40);
        view.canvasMove(200, 150);
        view.canvasMove(301, 241);
        view.canvasRelease(301, 241);
        view.frame();
        EtXmlNode* panel = ed.node(UiPath{ 0 });
        expect(panel != nullptr && panel->name == "Panel", "panel placed");
        expect(UiEditor::intAttr(panel, "x") == 40 && UiEditor::intAttr(panel, "w") == 260 &&
               UiEditor::intAttr(panel, "h") == 200, "panel rectangle (snapped)");
        expect(view.armed() == nullptr && view.selection() == UiPath{ 0 }, "placing selects and disarms");
        expect(view.toolButton("복제")->getEnabled() && view.toolButton("삭제")->getEnabled() &&
               view.toolButton("실행 취소")->getEnabled(), "widget selected: duplicate/delete/undo enabled");
        expect(!view.toolButton("앞으로")->getEnabled() && !view.toolButton("뒤로")->getEnabled(),
               "only child: no z-order change");

        view.arm(&EtButton::klass);
        view.canvasPress(60, 60); // click without drag: default size, inside the panel
        view.canvasRelease(60, 60);
        view.frame();
        EtXmlNode* b = ed.node(UiPath{ 0, 0 });
        expect(b != nullptr && b->name == "Button", "button placed in the panel");
        expect(UiEditor::intAttr(b, "x") == 20 && UiEditor::intAttr(b, "y") == 20 &&
               UiEditor::intAttr(b, "w") == 120, "button position relative to the panel, default size");
        expect(view.design().find("button1") != nullptr, "live widget exists");

        // properties: type into the inspector (Korean text, id, color)
        typeInto(view, "text", "확인");
        expect(UiEditor::attr(ed.node(UiPath{ 0, 0 }), "text") == "확인", "text typed");
        typeInto(view, "id", "btnOk");
        expect(UiEditor::attr(ed.node(UiPath{ 0, 0 }), "id") == "btnOk", "id renamed");
        typeInto(view, "x", "oops");
        expect(view.statusIsError() && UiEditor::intAttr(ed.node(UiPath{ 0, 0 }), "x") == 20, "bad value rejected");
        typeInto(view, "bg", "#2E7D32");
        EtButton* liveBtn = view.design().get<EtButton>("btnOk");
        expect(liveBtn != nullptr && liveBtn->getText() == "확인" && liveBtn->getBg() == 0xFF2E7D32U,
               "design shows the edited properties");

        // boolean via the switch editor
        EtSwitch* sw = dynamic_cast<EtSwitch*>(view.rowEditor("enabled"));
        expect(sw != nullptr, "bool editor is a switch");
        if (sw != nullptr) {
            sw->emit(EtEvent::Change, 0);
            view.frame();
            expect(UiEditor::attr(ed.node(UiPath{ 0, 0 }), "enabled") == "false", "switch edits the bool");
        }

        // callbacks: + fills a suggested name, typing sets another
        view.setTab(1);
        view.frame();
        EtWidget* plus = view.rowEditor("onClick+");
        expect(plus != nullptr, "+ button for onClick");
        if (plus != nullptr) {
            plus->emit(EtEvent::Click, 0);
            view.frame();
        }
        expect(UiEditor::attr(ed.node(UiPath{ 0, 0 }), "onClick") == "btnOkClicked", "callback added with +");
        typeInto(view, "onPress", "okPressed");
        expect(UiEditor::attr(ed.node(UiPath{ 0, 0 }), "onPress") == "okPressed", "callback typed");

        // move by drag (inside the panel: the button is at 60,60 on screen) and resize by handle
        view.canvasPress(70, 70);
        view.canvasMove(90, 82);
        view.canvasRelease(90, 82);
        view.frame();
        expect(UiEditor::intAttr(ed.node(UiPath{ 0, 0 }), "x") == 40 &&
               UiEditor::intAttr(ed.node(UiPath{ 0, 0 }), "y") == 32, "moved by drag (snapped)");
        // bottom-right handle at screen (40+40+120, 40+32+44)
        view.canvasPress(200, 116);
        view.canvasMove(240, 136);
        view.canvasRelease(240, 136);
        view.frame();
        expect(UiEditor::intAttr(ed.node(UiPath{ 0, 0 }), "w") == 160 &&
               UiEditor::intAttr(ed.node(UiPath{ 0, 0 }), "h") == 64, "resized by handle");

        // keyboard nudge, undo/redo
        EtKey right;
        right.code = EtKeyCode::Right;
        right.mods = EtModShift;
        (void)view.key(right);
        view.frame();
        expect(UiEditor::intAttr(ed.node(UiPath{ 0, 0 }), "x") == 50, "shift+right nudges by 10");
        view.cmdUndo();
        view.frame();
        expect(UiEditor::intAttr(ed.node(UiPath{ 0, 0 }), "x") == 40, "undo");
        view.cmdRedo();
        view.frame();
        expect(UiEditor::intAttr(ed.node(UiPath{ 0, 0 }), "x") == 50, "redo");

        // tree selection
        view.tree()->emit(EtEvent::Click, 0);
        view.frame();
        expect(view.selection().empty(), "tree selects the screen");

        // save, generate, add a handler, generate again
        const std::string doc = work + "/panel.xml";
        view.pathField()->setValue(doc);
        view.cmdSave();
        expect(!ed.isModified() && ed.getPath() == doc, "saved");
        expect(!view.isUntitled(), "saved document is no longer untitled");
        view.cmdGenerate();
        expect(!view.statusIsError(), "generate");
        expect(readAll(work + "/panel.cpp").find("Panel::btnOkClicked") != std::string::npos, "stub has the handler");
        expect(readAll(work + "/panel_main.cpp").find("EtHost host") != std::string::npos, "main written");

        // user edits the stub, then a new callback is added in the builder
        {
            std::ofstream app(work + "/panel.cpp", std::ios::app);
            app << "// user code stays\n";
        }
        expect(view.selectById("btnOk"), "select by id");
        view.frame();
        typeInto(view, "onRelease", "okReleased");
        view.cmdGenerate();
        const std::string src = readAll(work + "/panel.cpp");
        const std::string hdr = readAll(work + "/panel.h");
        expect(src.find("// user code stays") != std::string::npos, "user code kept");
        expect(src.find("Panel::okReleased(") != std::string::npos, "new handler appended to the stub");
        expect(hdr.find("void okReleased(EtWidget& sender, int32 value) override;") != std::string::npos,
               "new handler declared in the stub header");
        expect(view.statusText().find("okReleased") != std::string::npos, "status reports the added handler");

        // a reloaded document matches what was saved
        UiEditor again;
        std::string err;
        expect(again.load(doc, err) && again.toXml() == ed.toXml(), "save/load round trip");

        // test mode routes widget events to the status line
        view.cmdTest(true);
        view.frame();
        EtButton* tb = view.design().get<EtButton>("btnOk");
        if (tb != nullptr) {
            tb->emit(EtEvent::Click, 0);
        }
        expect(view.statusText().find("btnOkClicked") != std::string::npos, "test mode logs the handler");
        view.cmdTest(false);
        view.frame();

        (void)host.window()->render();
        expect(cr_surface_write_to_png(cr_get_target(host.window()->canvas->cr), (work + "/editor.png").c_str()) ==
               CR_STATUS_SUCCESS, "png written");
        view.shutdown();
    }
    host.close();

    printf("editor_test: %s\n", failures == 0 ? "ok" : "FAILED");
    fflush(stdout);
    (void)gWatch.cleanup();
    ExApp::fini(failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
    return EXIT_FAILURE; // not reached
}
