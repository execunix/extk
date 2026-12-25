/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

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
    expect(!ed.addWidget({}, &EtScreen::klass, 0, 0, 800, 480, btn, err), "Screen cannot be nested");
    expect(ed.addWidget(UiPath(), &EtXmlButton::klass, 10, 20, 100, 40, btn, err), "addWidget");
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
    if (!ed.addWidget({}, &EtXmlButton::klass, 8, 8, 80, 32, a, err) ||
        !ed.addWidget({}, &EtXmlButton::klass, 8, 48, 80, 32, b, err) ||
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
        !ed.addWidget({}, &EtXmlButton::klass, 24, 200, 80, 32, a, err) ||
        !ed.addWidget({}, &EtXmlButton::klass, 680, 200, 80, 32, b, err) ||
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

        // The host sends unhandled keys to the focused control after EditorView::key().
        (void)host.onKey.link(view.lifetime(), [&view](EtHost*, EtHostKey* e) { e->consumed = view.key(e->key); });
        int resized = 0;
        (void)host.onResize.link(view.lifetime(), [&](EtHost*, const EtHostSize* s) {
            ++resized;
            view.resize(s->width, s->height);
        });
        auto press = [&host](EtKeyCode code, const std::string& text = {}) {
            return host.dispatchKey(EtKey{code, 0U, 0, text});
        };
        auto* id = view.rowEditor("id");
        auto* x = view.rowEditor("x");
        auto* draft = dynamic_cast<EdField*>(view.rowEditor("text"));
        expect(id && x && draft, "inspector has text fields");
        if (id && x && draft) {
            host.window()->giveFocus(view.toolButton("테스트"));
            id->setEnabled(false);
            x->setVisible(false);
            expect(press(EtKeyCode::Tab) && view.focusedField() == view.rowEditor("y") &&
                   host.window()->getFocused() == view.focusedField(),
                   "Tab moves window focus past unavailable inspector fields");
            press(EtKeyCode::Escape);
            press(EtKeyCode::Return);
            expect(!view.inTestMode(), "Enter after cancelling a field cannot activate the old toolbar button");
            if (view.inTestMode()) view.cmdTest(false);
            id->setEnabled(true);
            x->setVisible(true);
            view.focusField(draft);
            press(EtKeyCode::Home);
            press(EtKeyCode::Char, "가나");
            press(EtKeyCode::Left);
            const auto* screen = view.design().screen();
            const int32 screenSize = screen->getFontSize();
            expect(host.dispatchKey({EtKeyCode::Char, EtModCtrl | EtModShift, U'=', {}}) &&
                   view.menuBar()->getFontSize() == 14 && draft->getFontSize() == 14 &&
                   screen->getFontSize() == screenSize && view.focusedField() == draft &&
                   UiEditor::attr(ed.node(a), "text") == "changed", "zoom keeps focus and leaves the design untouched");
            expect(host.dispatchKey({EtKeyCode::Char, EtModCtrl, U'0', {}}) &&
                   draft->getFontSize() == 13, "reset the builder font");
            const int32 pathWidth = view.pathField()->getW();
            const int32 treeHeight = view.tree()->getH();
            expect(host.resizeHeadless(w + 50, h + 30) && host.resizeHeadless(w + 50, h + 30) &&
                   resized == 1, "a changed viewport size notifies the editor once");
            view.frame();
            press(EtKeyCode::Char, "다");
            expect(view.focusedField() == draft && host.window()->getFocused() == draft &&
                   draft->getText() == "가다나changed", "resize preserves pending text, UTF-8 caret and focus");
            expect(view.pathField()->getW() == pathWidth + 50 && view.tree()->getH() == treeHeight + 30 &&
                   view.menuBar()->getW() == w + 50, "resizing stretches the toolbar, tree and menu");
            press(EtKeyCode::Escape);
            expect(UiEditor::attr(ed.node(a), "text") == "changed", "resizing does not commit the draft");
            expect(host.resizeHeadless(w, h) && resized == 2, "restore the editor viewport");
            view.frame();
        }
        const std::string beforePopup = ed.toXml();
        auto* combo = view.previewControl();
        host.window()->giveFocus(combo);
        press(EtKeyCode::Return);
        expect(combo->isOpen(), "Enter opens the preview scale list");
        press(EtKeyCode::Down);
        press(EtKeyCode::Escape);
        expect(!combo->isOpen() && combo->getSelected() == 0 && view.selection() == a && ed.toXml() == beforePopup,
               "preview list navigation and cancellation leave the selected design widget alone");
        host.onKey.unlink();
        host.onResize.unlink();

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

static void testPalette(const std::string& work) {
    EditOptions options;
    options.arm = "Screen";
    options.snapshot = work + "/invalid.png";
    expect(cmdEdit("", options) == EXIT_FAILURE, "--arm rejects the document root");

    std::vector<const EtClass*> classes;
    for (const EtClass* k : EtRegistry::all()) {
        if (k->create != nullptr && k != &EtScreen::klass) classes.push_back(k);
    }
    if (classes.size() < 19U) {
        expect(false, "all standard palette classes are registered");
        return;
    }
    int32 w, h;
    EditorView::windowSizeFor(800, 480, w, h);
    EtHost host;
    if (!host.open("editor_palette", w, h, EtHost::Headless)) {
        expect(false, "open palette editor");
        return;
    }
    UiEditor ed;
    {
        EditorView view(ed, host);
        (void)host.onResize.link(view.lifetime(), [&view](EtHost*, const EtHostSize* s) { view.resize(s->width, s->height); });
        view.frame();
        ExWindow& win = *host.window();
        ExWidget* left = view.tree()->getParent();
        const auto click = [&](int32 x, int32 y, const char* label) {
            (void)win.render();
            const ExPoint pt = widgetPoint(left, x, y);
            view.pointerDown(pt.x, pt.y);
            auto* button = dynamic_cast<EtXmlButton*>(win.getSelectable(pt));
            if (!button || button->getText() != label || !button->getEnabled()) return false;
            dispatchPointer(*button, pt, Ex_CbButPress, 0);
            dispatchPointer(*button, pt, Ex_CbButRelease, 0);
            dispatchPointer(*button, pt, Ex_CbActivate, 0);
            view.frame();
            return true;
        };
        const auto choose = [&](int32 slot, const EtClass* k) {
            return click(56 + 98 * (slot % 2), 49 + 36 * (slot / 2), k->tag);
        };
        view.arm(&EtScreen::klass);
        expect(!view.armed(), "Screen is never a placement tool");
        const int32 count = static_cast<int32>(classes.size());
        for (int32 i = 0; i < count; ++i) {
            const EtClass* k = classes[i];
            expect(choose(i, k) && view.armed() == k, k->tag);
            // Work right to left so new controls stay outside the preceding containers.
            const int32 x = 480 - i * 20;
            view.canvasPress(x, 32);
            view.canvasRelease(x, 32);
            view.frame();
            const EtXmlNode* node = ed.node({ i });
            const EtWidget* live = view.design().find(UiEditor::attr(node, "id"));
            expect(!view.armed() && UiEditor::classOf(node) == k && live && live->uiClass() == k,
                   "palette placement creates a live control and disarms");
        }
        std::string err;
        const std::string file = work + "/palette.xml";
        UiEditor loaded;
        expect(ed.save(file, err) && loaded.load(file, err) && loaded.toXml() == ed.toXml(),
               "save and reload the complete palette");
        view.cmdUndo();
        view.frame();
        expect(ed.children(ed.root()).size() + 1 == classes.size(), "undo removes just the last placement");

        // At this height the palette has one row per page, with room left for the tree.
        expect(host.resizeHeadless(w, 260), "shrink the palette");
        const ExPoint wheel = widgetPoint(left, 56, 49);
        expect(view.button(5, wheel.x, wheel.y) && choose(0, classes[2]) && view.armed() == classes[2] &&
               choose(0, classes[2]) && !view.armed(), "wheel changes pages and repeated clicks disarm");
        expect(click(22, 18, "<"), "return to the first palette page");
        for (int32 i = 0; i < count; ++i) {
            if (i && i % 2 == 0) expect(click(108, 18, ">"), "advance to the next palette page");
            expect(choose(i % 2, classes[i]) && view.armed() == classes[i], "every compact palette button works");
        }
        expect(win.getSelectable(widgetPoint(view.tree(), 15, 12)) == view.tree(), "tree remains accessible");
        expect(host.resizeHeadless(w, h) && choose(count - 1, classes.back()) && !view.armed(),
               "the full palette returns without losing the armed class");
        const std::string unsaved = ed.toXml();
        expect(choose(0, classes[0]) && click(154, 18, "+ Screen") && view.statusIsError() && ed.toXml() == unsaved,
               "new Screen protects unsaved work");
        expect(click(154, 18, "+ Screen") && view.isUntitled() && !view.armed() && !ed.canUndo() &&
               UiEditor::classOf(ed.root()) == &EtScreen::klass && ed.children(ed.root()).empty(),
               "confirmed new Screen starts a fresh document");
        host.onResize.unlink();
        view.shutdown();
    }
    host.close();
}

static void testCanvasAndTreeSelection() {
    UiEditor ed;
    UiPath a, b, hidden, inner;
    std::string err;
    if (!ed.addWidget({}, &EtXmlButton::klass, 40, 40, 80, 40, a, err) ||
        !ed.addWidget({}, &EtXmlButton::klass, 170, 40, 80, 40, b, err) ||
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

static void testDesignConflict(const std::string& work) {
    const std::string file = work + "/conflict.xml";
    const std::string copy = work + "/copy.xml";
    const std::string original = "<Screen id=\"one\" w=\"800\" h=\"480\"/>";
    const std::string external = "<Screen id=\"two\" w=\"800\" h=\"480\"/>";
    std::ofstream(file) << original;
    UiEditor ed;
    std::string err;
    expect(ed.load(file, err) && !ed.isModified(), "load a non-canonical screen");
    expect(ed.setAttr({}, "w", "600", err), "edit the screen");
    std::ofstream(file) << external;
    expect(!ed.save(work + "/./conflict.xml", err) && ed.isModified() && readAll(file) == external,
           "refuse to overwrite an external edit of the same size through a path alias");
    expect(ed.save(copy, err) && !ed.isModified() && readAll(copy) == ed.toXml(),
           "save the edited screen to a new path after a conflict");
    expect(ed.load(file, err) && ed.save("", err) && ed.save("", err),
           "track raw disk bytes across load and repeated saves");
    expect(std::remove(file.c_str()) == 0 && !ed.save("", err), "do not recreate a removed screen");
}

static void testWorkspace(const std::string& work) {
    const auto xml = work + "/workspace.xml";
    const auto text = work + "/builder.txt";
    std::ofstream(xml) << "<Screen id=\"sample\" w=\"800\" h=\"480\"/>";
    std::ofstream(text) << "first\n한글 needle42\nlast";
    UiEditor ed;
    std::string error;
    expect(ed.load(xml, error), "load workspace design");
    int32 w, h;
    EditorView::windowSizeFor(800, 480, w, h);
    EtHost host;
    if (!host.open("workspace", w, h, EtHost::Headless)) {
        expect(false, "open workspace");
        return;
    }
    {
        EditorView view(ed, host);
        (void)host.onKey.link(view.lifetime(), [&view](EtHost*, EtHostKey* e) { e->consumed = view.key(e->key); });
        (void)host.onResize.link(view.lifetime(), [&view](EtHost*, const EtHostSize* s) { view.resize(s->width, s->height); });
        view.frame();
        const auto click = [&](EtWidget* widget) {
            host.window()->render();
            const auto pt = widget->getRect().center();
            if (host.window()->getSelectable(pt) != widget) return false;
            view.pointerDown(pt.x, pt.y);
            dispatchPointer(*widget, pt, Ex_CbButPress, 0);
            dispatchPointer(*widget, pt, Ex_CbButRelease, 0);
            dispatchPointer(*widget, pt, Ex_CbActivate, 0);
            view.frame();
            return true;
        };
        const auto page = [&](SideView p) {
            return click(view.activityButton(p)) && view.sideView() == p;
        };
        const auto key = [&](EtKeyCode code, uint32 mods = 0U, char32_t ch = 0, const std::string& value = {}) {
            const bool consumed = host.dispatchKey(EtKey{code, mods, ch, value});
            view.frame();
            return consumed;
        };
        expect(page(SideView::Files) && view.sideList() && view.sideList()->getItemCount() >= 2,
               "explorer lists the screen directory");
        const auto* design = view.design().screen();
        expect(page(SideView::Search) && view.focusedField(), "search focuses the query");
        expect(host.dispatchTextInput({EtTextInput::Preedit, "한", 3}) &&
               view.focusedField()->getText().empty(), "search preedit is not part of the query");
        expect(host.dispatchTextInput({EtTextInput::Cancel, {}}), "cancel search composition");
        expect(host.dispatchTextInput({EtTextInput::Commit, "한글"}), "IME commit to inspector field");
        key(EtKeyCode::Char, EtModCtrl, 'a');
        key(EtKeyCode::Char, 0U, 0, "needle42");
        key(EtKeyCode::Return);
        expect(view.sideList() && view.sideList()->getItemCount() == 1, "one matching line");
        key(EtKeyCode::Return);
        expect(view.editingText() && view.textView()->line() == 2 && view.textView()->column() == 4 &&
               view.design().screen() == design, "search opens the UTF-8 match and retains the design");
        key(EtKeyCode::Char, 0U, 0, "A");
        expect(view.textView()->isDirty() && !ed.isModified(), "text undo history is separate");
        key(EtKeyCode::Char, EtModCtrl, U'+');
        key(EtKeyCode::Char, EtModCtrl, U'=');
        key(EtKeyCode::Char, EtModCtrl, U'-');
        expect(view.textView()->getFontSize() == 14 && view.menuBar()->getFontSize() == 13 &&
               view.textView()->column() == 5 && view.textView()->canUndo(), "zoom the source independently");
        key(EtKeyCode::Char, EtModCtrl, U'0');
        expect(view.textView()->getFontSize() == 13, "reset the source font");
        expect(page(SideView::Widgets) && !view.editingText(), "switch back to design without losing text");
        expect(!view.closeRequest(), "closing checks hidden dirty text");
        expect(view.openText(text) && view.textView()->isDirty(), "switch back to the edited buffer");
        key(EtKeyCode::Char, EtModCtrl, 's');
        expect(readAll(text) == "first\n한글 Aneedle42\nlast" && !view.textView()->isDirty(),
               "Ctrl+S writes the active buffer only");
        expect(page(SideView::Preview) && view.inTestMode(), "preview is interactive");
        expect(page(SideView::Settings) && !view.inTestMode(), "settings leave preview");
        expect(page(SideView::Widgets), "return to the palette");
        view.cmdOpen();
        expect(view.dialogOpen(), "Linux uses its own dialog without a display");
        expect(host.resizeHeadless(780, 430) && key(EtKeyCode::Escape) && !view.dialogOpen(),
               "modal Escape after resize returns to the editor");
        host.resizeHeadless(w, h);
        expect(view.openText(xml), "open XML source");
        key(EtKeyCode::Char, EtModCtrl, 'a');
        key(EtKeyCode::Char, 0U, 0, "<Screen id=\"other\" w=\"620\" h=\"320\"/>");
        view.showDesigner();
        expect(view.editingText(), "protect unsaved XML source");
        view.cmdSave();
        view.showDesigner();
        view.frame();
        expect(!view.editingText() && view.design().screen()->getId() == "other" &&
               view.design().screen()->getW() == 620, "saving valid XML refreshes the designer");
        expect(key(EtKeyCode::Char, EtModCtrl | EtModShift, 'n') && view.editingText() &&
               view.textView()->path().empty(), "new text document");
        key(EtKeyCode::Char, 0U, 0, "draft");
        view.cmdSave();
        expect(view.dialogOpen() && key(EtKeyCode::Escape) && view.textView()->text() == "draft" &&
               view.textView()->isDirty(), "cancel Save As preserves the new buffer");
        key(EtKeyCode::Char, EtModCtrl, 'w');
        expect(view.editingText() && view.statusIsError(), "first close warns");
        expect(host.dispatchTextInput({EtTextInput::Commit, "추가"}), "IME edits after close warning");
        key(EtKeyCode::Char, EtModCtrl, 'w');
        expect(view.editingText() && view.statusIsError(), "new IME edits invalidate the pending discard");
        key(EtKeyCode::Char, EtModCtrl, 'w');
        expect(!view.editingText() && view.closeRequest(), "second close discards the text only");
        view.newText();
        key(EtKeyCode::Char, 0U, 0, "keep draft");
        view.showSide(SideView::Search);
        view.search("needle42");
        auto* hits = view.sideList();
        host.window()->render();
        auto point = hits->getRect().center();
        point.y = hits->getRect().y + 12;
        const auto tapResult = [&] {
            view.pointerDown(point.x, point.y);
            dispatchPointer(*hits, point, Ex_CbButPress, 0);
            dispatchPointer(*hits, point, Ex_CbButRelease, 0);
            view.frame();
        };
        tapResult();
        tapResult();
        expect(view.statusIsError() && view.textView()->text() == "keep draft",
               "double-clicking a search result cannot discard unsaved text");
        key(EtKeyCode::Escape);
        expect(view.textView()->isDirty(), "Escape cancels the switch");
        tapResult();
        key(EtKeyCode::Return);
        expect(view.textView()->path() == text && !view.textView()->isDirty(),
               "Enter explicitly confirms the switch");
        host.onKey.unlink();
        host.onResize.unlink();
        view.shutdown();
    }
    host.close();
}

static void testCommandMenus(const std::string& work) {
    UiEditor ed;
    std::string err;
    UiPath a, b, c;
    if (!ed.addWidget({}, &EtXmlButton::klass, 20, 20, 116, 31, a, err) ||
        !ed.addWidget({}, &EtXmlButton::klass, 200, 80, 73, 57, b, err) ||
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
        constexpr int32 fileX = 94, editX = 162, viewX = 230, widgetX = 298, barY = 15;
        expect(pointAtMenu(view, win, 25, barY) && !view.menuIsOpen(), "the logo is outside the File menu");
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
                EtXmlButton* close = dynamic_cast<EtXmlButton*>(runtime->find("settings", "btnFinish"));
                expect(runtime->dialogId() == "settings" && close != nullptr && close->getText() == "Finish",
                       "test open link uses the unsaved dialog screen");
                if (close != nullptr) {
                    close->setText("Live preview value");
                    (void)host.onResize.link(view.lifetime(), [&view](EtHost*, const EtHostSize* s) { view.resize(s->width, s->height); });
                    expect(host.resizeHeadless(w - 12, h - 12), "shrink the project test viewport");
                    host.onResize.unlink();
                    view.frame();
                    EtProjectView* mounted = view.projectTestView();
                    auto* after = mounted != nullptr ? dynamic_cast<EtXmlButton*>(mounted->find("settings", "btnFinish"))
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
    testPalette(work);
    testCanvasAndTreeSelection();
    testDesignConflict(work);
    testWorkspace(work);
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
        expect(view.dialogAvailable(), "in-window file dialog works headlessly");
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

        view.arm(&EtXmlButton::klass);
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
        EtXmlButton* liveBtn = view.design().get<EtXmlButton>("btnOk");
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
        EtXmlButton* tb = view.design().get<EtXmlButton>("btnOk");
        if (tb != nullptr) {
            tb->emit(EtEvent::Click, 0);
        }
        expect(view.statusText().find("btnOkClicked") != std::string::npos, "test mode logs the handler");
        view.cmdTest(false);
        view.frame();

        expect(host.renderPng(work + "/editor.png"), "png written");
        view.shutdown();
    }
    host.close();

    printf("editor_test: %s\n", failures == 0 ? "ok" : "FAILED");
    fflush(stdout);
    (void)gWatch.cleanup();
    ExApp::fini(failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
    return EXIT_FAILURE; // not reached
}
