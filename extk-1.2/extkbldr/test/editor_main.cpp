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
        ExUiKey bs;
        bs.code = ExUiKeyCode::End;
        (void)view.key(bs);
        bs.code = ExUiKeyCode::BackSpace;
        (void)view.key(bs);
    }
    ExUiKey k;
    k.code = ExUiKeyCode::Char;
    k.text = text;
    (void)view.key(k);
    ExUiKey ret;
    ret.code = ExUiKeyCode::Return;
    (void)view.key(ret);
    view.frame();
}

static void testModel() {
    UiEditor ed;
    std::string err;
    UiPath btn;
    expect(ed.addWidget(UiPath(), &ExUiButton::klass, 10, 20, 100, 40, btn, err), "addWidget");
    expect(UiEditor::attr(ed.node(btn), "id") == "button1" && UiEditor::attr(ed.node(btn), "text") == "Button",
           "new widget gets an id and defaults");
    expect(!ed.setAttr(btn, "x", "abc", err), "non-integer x rejected");
    expect(!ed.setAttr(btn, "bg", "#12", err), "bad color rejected");
    expect(!ed.setAttr(btn, "id", "class", err), "keyword id rejected");
    expect(!ed.setAttr(btn, "onChange", "f", err), "unsupported event rejected");
    expect(!ed.setAttr(btn, "onClick", "1abc", err), "bad handler rejected");
    expect(ed.setAttr(btn, "onClick", "okClicked", err), "handler accepted");
    UiPath lbl;
    expect(!ed.addWidget(btn, &ExUiLabel::klass, 0, 0, 10, 10, lbl, err), "button is not a container");
    expect(!ed.setAttr(btn, "id", "mainScreen", err), "duplicate id rejected");
    UiPath dup;
    expect(ed.duplicate(btn, dup, err) && UiEditor::attr(ed.node(dup), "id") == "button2", "duplicate gets a new id");
    UiPath moved;
    expect(ed.reorder(dup, -1, moved) && moved == UiPath{ 0 }, "send to back");
    expect(ed.undo() && ed.undo() && ed.children(ed.root()).size() == 1U, "undo twice");
    expect(ed.redo() && ed.children(ed.root()).size() == 2U, "redo");
    expect(ed.handlerNames().size() == 1U && ed.handlerNames()[0] == "okClicked", "handler list");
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

    UiEditor ed;
    int32 w = 0, h = 0;
    EditorView::windowSizeFor(800, 480, w, h);
    ExUiHost host;
    expect(host.open("editor_test", w, h, ExUiHost::Headless), "headless host");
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
        view.arm(&ExUiPanel::klass);
        view.canvasPress(40, 40);
        view.canvasMove(200, 150);
        view.canvasMove(301, 241);
        view.canvasRelease(301, 241);
        view.frame();
        ExUiXmlNode* panel = ed.node(UiPath{ 0 });
        expect(panel != nullptr && panel->name == "Panel", "panel placed");
        expect(UiEditor::intAttr(panel, "x") == 40 && UiEditor::intAttr(panel, "w") == 260 &&
               UiEditor::intAttr(panel, "h") == 200, "panel rectangle (snapped)");
        expect(view.armed() == nullptr && view.selection() == UiPath{ 0 }, "placing selects and disarms");
        expect(view.toolButton("복제")->getEnabled() && view.toolButton("삭제")->getEnabled() &&
               view.toolButton("실행 취소")->getEnabled(), "widget selected: duplicate/delete/undo enabled");
        expect(!view.toolButton("앞으로")->getEnabled() && !view.toolButton("뒤로")->getEnabled(),
               "only child: no z-order change");

        view.arm(&ExUiButton::klass);
        view.canvasPress(60, 60); // click without drag: default size, inside the panel
        view.canvasRelease(60, 60);
        view.frame();
        ExUiXmlNode* b = ed.node(UiPath{ 0, 0 });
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
        ExUiButton* liveBtn = view.design().get<ExUiButton>("btnOk");
        expect(liveBtn != nullptr && liveBtn->getText() == "확인" && liveBtn->getBg() == 0xFF2E7D32U,
               "design shows the edited properties");

        // boolean via the switch editor
        ExUiSwitch* sw = dynamic_cast<ExUiSwitch*>(view.rowEditor("enabled"));
        expect(sw != nullptr, "bool editor is a switch");
        if (sw != nullptr) {
            sw->emit(ExUiEvent::Change, 0);
            view.frame();
            expect(UiEditor::attr(ed.node(UiPath{ 0, 0 }), "enabled") == "false", "switch edits the bool");
        }

        // callbacks: + fills a suggested name, typing sets another
        view.setTab(1);
        view.frame();
        ExUiWidget* plus = view.rowEditor("onClick+");
        expect(plus != nullptr, "+ button for onClick");
        if (plus != nullptr) {
            plus->emit(ExUiEvent::Click, 0);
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
        ExUiKey right;
        right.code = ExUiKeyCode::Right;
        right.mods = ExUiModShift;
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
        view.tree()->emit(ExUiEvent::Click, 0);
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
        expect(readAll(work + "/panel_main.cpp").find("ExUiHost host") != std::string::npos, "main written");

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
        expect(hdr.find("void okReleased(ExUiWidget& sender, int32 value) override;") != std::string::npos,
               "new handler declared in the stub header");
        expect(view.statusText().find("okReleased") != std::string::npos, "status reports the added handler");

        // a reloaded document matches what was saved
        UiEditor again;
        std::string err;
        expect(again.load(doc, err) && again.toXml() == ed.toXml(), "save/load round trip");

        // test mode routes widget events to the status line
        view.cmdTest(true);
        view.frame();
        ExUiButton* tb = view.design().get<ExUiButton>("btnOk");
        if (tb != nullptr) {
            tb->emit(ExUiEvent::Click, 0);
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
