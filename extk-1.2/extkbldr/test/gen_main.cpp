/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

// Compiles against the code that "extkbldr gen ui/demo.xml" writes and checks that the
// generated class builds the widget tree and routes events to the handler overrides.
// usage: gen_test <resource dir> <out.png> <selection.xml>
//

#include <exux2.h>
#include <explat.h>
#include <exproject.h>
#include "demo.h" // generated stub, includes demo_ui.h and exbuilder.h
#include "selection_ui.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#ifdef __linux__
#include <csignal>
#include <fstream>
#include <iterator>
#include <sys/resource.h>
#endif

class TestWatch : public ExWatch {
public:
    TestWatch() noexcept : ExWatch("GenTest") {}
    bool cleanup() { return ExWatch::fini(); }
};

static TestWatch gWatch;

// Count what the generated wiring delivers.
class TestDemo : public Demo {
public:
    int applyCount = 0;
    int wifiLast = -1;
protected:
    void applyClicked(ExBasic& sender, int32 value) override { ++applyCount; }
    void wifiChanged(ExBasic& sender, int32 value) override { wifiLast = value; }
};

static int failures = 0;

static void expect(bool cond, const char* what) {
    if (!cond) {
        fprintf(stderr, "gen_test: FAILED: %s\n", what);
        ++failures;
    }
}

static void testStubNames() {
    ExModel model;
    expect(ExModel::parseString(R"(<Screen w="80" h="60"><Button w="40" h="20" onClick="save"/></Screen>)",
                                "", model), "parse handler name fixture");
    std::vector<ExCodegenFile> files;
    ExCodegenOptions opt;
    opt.mainFile = true;
    std::string err;
    for (const char* name : {"screen", "window", "status", "keyPress", "focusIn", "expose", "xImage", "xEvent"}) {
        opt.baseName = name;
        const std::string cls = ExCodegen::pascalCase(name) + "Form";
        expect(ExCodegen::generate(model, opt, files, err) && files.size() == 5 &&
               files[2].content.find("class " + cls + " : public " + cls + "Ui") != std::string::npos &&
               files[3].content.find("void " + cls + "::save(") != std::string::npos &&
               files[4].content.find("class " + cls + " ui;") != std::string::npos,
               "default screen names avoid X11 symbols in all outputs");
        opt.stub = false;
        std::vector<ExCodegenFile> ui;
        expect(ExCodegen::generate(model, opt, ui, err) && ui.size() == 3 && files.size() == 5 &&
               ui[0].content == files[0].content && ui[1].content == files[1].content &&
               ui[2].content.find("class " + cls + "Ui ui;") != std::string::npos,
               "regenerating without stubs keeps the same UI class and uses it in main");
        opt.stub = true;
    }
    opt.stub = false;
    opt.className = "Screen";
    expect(ExCodegen::generate(model, opt, files, err) && files.size() == 3 &&
           files[0].content.find("class ScreenUi {") != std::string::npos,
           "an explicit name without a stub only declares the suffixed UI class");
    opt.stub = true;
    for (const char* name : {"Screen", "Window", "Status", "KeyPress", "FocusIn", "Expose", "XImage", "XEvent", "save"}) {
        opt.className = name;
        expect(!ExCodegen::generate(model, opt, files, err) && files.empty() && !err.empty(),
               "reject explicit class conflicts before writing");
    }
    opt.className = "Form";
    expect(ExModel::parseString(R"(<Screen w="80" h="60"><Button w="40" h="20" onClick="FormUi"/></Screen>)",
                                "", model) && !ExCodegen::generate(model, opt, files, err) && files.empty(),
           "a handler cannot be named after the generated UI class");
    expect(ExModel::parseString(R"(<Screen w="80" h="60"><Button w="40" h="20" onClick="Status"/></Screen>)",
                                "", model) && !ExCodegen::generate(model, opt, files, err) && files.empty(),
           "a handler cannot be named after an X11 macro");
    expect(ExModel::parseString(R"(<Screen w="80" h="60"><Button id="None" w="40" h="20"/></Screen>)",
                                "", model) && !ExCodegen::generate(model, opt, files, err) && files.empty(),
           "a member cannot be named after an X11 macro");
    expect(ExModel::parseString(R"(<Screen w="80" h="60"><Button id="Expose" w="40" h="20"/></Screen>)",
                                "", model) && !ExCodegen::generate(model, opt, files, err) && files.empty(),
           "an X11 event macro cannot be a widget id");
    expect(ExModel::parseString(R"(<Screen w="80" h="60"><Button onClick="FocusIn" w="40" h="20"/></Screen>)",
                                "", model) && !ExCodegen::generate(model, opt, files, err) && files.empty(),
           "an X11 event macro cannot be a handler");
}

static void testStubMerge() {
    const ExCodegenFile source{"form.cpp", "", true, ExCodegenFile::StubSource, "Form", {"save", "load"}};
    const std::string custom = R"cpp(// Next, define Form::save()
/* void Form::save(ExBasic&, int32) {} */
const char* example = "void Form::save(ExBasic&, int32) {}";
const char* raw = R"ex("void Form::save(ExBasic&, int32) {}")ex";
void Other::save(ExBasic&, int32) {}
void Form::save() {}
void Form::save(ExBasic&&, int32) {}
void Form::save(ExBasic&, int32&) {}
void Form::save(ExBasic&, const int32&) {}
void Form::save(ExBasic&, int32*) {}
void Form::save(ExBasic&, int unsigned) {}
void Form::save(ExBasic&, [[maybe_unused]] int32* value) {}
void Form::load(ExBasic& widget, int32 number) {
    Form::save(widget, number);
}
)cpp";
    std::string text = custom;
    const auto added = ExCodegen::mergeStub(source, text);
    expect(added == std::vector<std::string>{"save"} && text.compare(0, custom.size(), custom) == 0 &&
           text.find("void Form::save(ExBasic& sender, int32 value) {", custom.size()) != std::string::npos,
           "comments, strings, other classes, overloads and calls are not handler implementations");
    const std::string merged = text;
    expect(ExCodegen::mergeStub(source, text).empty() && text == merged,
           "a repeated merge preserves the existing definitions");

    const ExCodegenFile header{"form.h", "", true, ExCodegenFile::StubHeader, "Form", {"save", "load"}};
    for (const char* args : {"ExBasic&, int32 const value", "ExBasic&, const int32 value",
                             "ExBasic&, int32 const", "ExBasic&, const int32",
                             "ExBasic&, std::int32_t const number", "ExBasic&, const ::int32 value",
                             "ExBasic& sender, [[maybe_unused]] int32 value",
                             "[[maybe_unused]] ExBasic& sender, int32 value [[maybe_unused]]",
                             "[[maybe_unused]] ExBasic&, [[maybe_unused]] const int32",
                             R"(ExBasic&, [[custom::attr("]]", a[1])]] [[maybe_unused]] int32 value)"}) {
        const std::string params = std::string("(") + args + ")";
        const std::string declarations = "class Form : public FormUi { void save" + params +
                                         " override; void load(ExBasic&, int32) override; };";
        const std::string definitions = "void Form::save" + params + " {}\nvoid Form::load(ExBasic&, int32) {}\n";
        std::string h = declarations, cpp = definitions;
        expect(ExCodegen::mergeStub(header, h).empty() && h == declarations &&
               ExCodegen::mergeStub(source, cpp).empty() && cpp == definitions,
               "parameter attributes and top-level const preserve declarations and definitions");
    }
}

#ifdef __linux__
static void testStubOwnership(const std::string& path) {
    const std::string file = ExPath::join(ExPath::dirName(path), "stub_sync");
    const std::string header = file + ".h", source = file + ".cpp";
    const auto read = [](const std::string& name) {
        std::ifstream in(name);
        return std::string(std::istreambuf_iterator<char>(in), {});
    };
    ExModel model;
    std::vector<ExCodegenFile> files;
    ExCodegenResult result;
    ExCodegenOptions opt;
    opt.outDir = ExPath::dirName(path);
    opt.baseName = "stub_sync";
    std::string err;
    expect(ExModel::parseString(R"(<Screen w="80" h="60"><Button w="40" h="20" onClick="save"/></Screen>)",
                                "", model) && ExCodegen::generate(model, opt, files, err),
           "prepare output ownership fixture");
    const std::string unrelated = "int app_state = 0;\n// void StubSync::save(ExBasic&, int32) {}\n";
    const std::string original = read(file + "_ui.h");
    expect(exWriteTextFile(source, unrelated, err) && !ExCodegen::write(files, opt, result, err) &&
           err.find("output conflict") != std::string::npos && read(source) == unrelated &&
           result.written.empty() && read(file + "_ui.h") == original,
           "a same-named unrelated source stops the whole write");
    const std::string include = "#include \"stub_sync.h\"\n";
    const std::string wrongClass = "// class StubSync : public StubSyncUi {};\nclass StubSyncOther {};\n";
    expect(exWriteTextFile(header, wrongClass, err) && exWriteTextFile(source, include, err) &&
           !ExCodegen::write(files, opt, result, err) && read(header) == wrongClass && read(source) == include,
           "an unrelated header cannot authorize a legacy stub");
    const std::string legacy = "#include \"stub_sync_ui.h\"\nclass StubSync : public StubSyncUi {\n"
                               "    // void save(ExBasic&, int32);\n    int state = 4;\n};\n";
    expect(exWriteTextFile(header, legacy, err) && ExCodegen::write(files, opt, result, err) &&
           result.updated.size() == 2 && read(header).find("int state = 4;") != std::string::npos &&
           read(header).find("void save(ExBasic& sender, int32 value) override;") != std::string::npos &&
           read(source).find("void StubSync::save(") != std::string::npos,
           "merge a matching markerless source and header without losing custom code");
    opt.force = true;
    expect(exWriteTextFile(source, unrelated, err) && ExCodegen::write(files, opt, result, err) &&
           read(source) == files[3].content, "force can replace an unrelated source");
    opt.force = false;
    opt.className = "Changed";
    const std::string ui = read(file + "_ui.h");
    expect(ExCodegen::generate(model, opt, files, err) && !ExCodegen::write(files, opt, result, err) &&
           err.find("Changed") != std::string::npos && read(file + "_ui.h") == ui,
           "a matching document marker cannot authorize an incompatible class change");

    // An explicit name recreates the UI-only files produced before X11 name adjustment.
    opt.baseName = "screen";
    opt.className = "Screen";
    opt.stub = false;
    opt.mainFile = true;
    opt.force = true;
    expect(ExCodegen::generate(model, opt, files, err) && ExCodegen::write(files, opt, result, err),
           "create a legacy UI-only screen");
    const auto entry = ExPath::join(opt.outDir, "screen_main.cpp");
    const auto oldEntry = read(entry);
    expect(oldEntry.find("class ScreenUi ui;") != std::string::npos, "legacy entry uses an elaborated class name");
    opt.className.clear();
    opt.force = false;
    for (const bool mainFile : {true, false}) {
        opt.mainFile = mainFile;
        expect(ExCodegen::generate(model, opt, files, err) && ExCodegen::write(files, opt, result, err) &&
               files[0].content.find("class ScreenUi ") == std::string::npos &&
               read(files[0].path).find("class ScreenUi : public ScreenFormUi {};") != std::string::npos &&
               read(entry) == oldEntry, "keep the old UI type for the preserved entry across regenerations");
    }
}

static void testWriteFailure(const std::string& path) {
    const std::string code = "void Demo::myCustomerCode() { /* keep this code */ }\n";
    std::string err;
    expect(exWriteTextFile(path, code, err), "create user source");
    struct rlimit saved{};
    if (getrlimit(RLIMIT_FSIZE, &saved) != 0) {
        expect(false, "read file size limit");
        return;
    }
    const auto previous = std::signal(SIGXFSZ, SIG_IGN);
    const struct rlimit small{32, saved.rlim_max};
    expect(setrlimit(RLIMIT_FSIZE, &small) == 0, "limit the staged file size");
    const ExCodegenFile first{path + ".h", "short\n", false};
    const ExCodegenFile stub{path, "", true, ExCodegenFile::StubSource, "Demo", {"clicked"}};
    ExCodegenResult result;
    const bool ok = ExCodegen::write({first, stub}, {}, result, err);
    expect(setrlimit(RLIMIT_FSIZE, &saved) == 0, "restore the file size limit");
    std::signal(SIGXFSZ, previous);
    expect(!ok && !err.empty() && result.written.empty() && result.updated.empty(),
           "failed save does not report any generated files");
    std::ifstream in(path);
    const std::string contents(std::istreambuf_iterator<char>(in), {});
    expect(contents == code && !exFileExists(first.path), "failed save preserves the entire output set");
}
#endif

static void testDocument(ExWindow* window) {
    ExModel model;
    expect(ExModel::parseString(R"(<Screen w="80" h="80">
        <RadioButton id="one" w="70" h="30" checked="true"/>
        <RadioButton id="two" w="70" h="30" y="35" checked="true" group="other"/>
        </Screen>)", "", model), "parse radio groups");
    ExDoc doc;
    for (const bool isolated : {false, true}) {
        ExWidget parent;
        const ExRect area(0, 0, 80, 80);
        (void)parent.init(window, "parent", &area);
        expect(isolated ? doc.buildIsolated(model, &parent) : doc.build(model, &parent), "build document");
        const auto* one = doc.get<ExRadioButton>("one");
        const auto* two = doc.get<ExRadioButton>("two");
        expect(one && two && one->getChecked() && two->getChecked(), "radio group precedes selection");
        (void)parent.destroy();
        ExApp::collect();
        expect(!doc.screen() && !doc.find("two"), "destroying the parent invalidates document lookups");
    }
    std::vector<ExCodegenFile> files;
    std::string error;
    expect(ExCodegen::generate(model, {}, files, error) && files.size() >= 2 &&
           files[1].content.find("two->setChecked(") != std::string::npos &&
           files[1].content.find("two->setGroup(") < files[1].content.find("two->setChecked("),
           "generated code assigns radio group first");
}

class FontProbe final : public ExBasic {
public:
    static bool hasDefault(ExBasic* parent, const std::string& id) {
        if (!parent) return false;
        FontProbe probe;
        probe.uiInit(parent);
        const bool found = probe.resources().getDefaultFont() == id && probe.fontFace() != nullptr;
        (void)probe.destroy();
        return found;
    }
};

static void testSelection(const std::string& path) {
    ExWindow xml, cpp;
    const auto init = [](ExWindow& w) {
        (void)w.init("selection", SelectionUi::screenWidth, SelectionUi::screenHeight);
        w.canvas = new ExCanvas;
        return w.canvas->init(SelectionUi::screenWidth, SelectionUi::screenHeight);
    };
    ExDoc doc;
    ExModel model;
    SelectionUi ui;
    const bool ok = init(xml) && init(cpp) && ExModel::parseFile(path, model) &&
                    doc.buildIsolated(model, &xml) && ui.build(&cpp, model.baseDir);
    expect(ok, "build selection fixture");
    if (ok) {
        for (const auto* list : { ui.list, ui.reversed, ui.fixed, ui.other }) {
            const auto* other = doc.get<ExListBox>(list->getId());
            const int32 offset = list == ui.list || list == ui.reversed ? 380 : 264;
            expect(other && other->getSelected() == 7 && list->getSelected() == 7 &&
                   other->getScroll() == offset && list->getScroll() == offset,
                   "first layout uses the final row height, border and selection");
        }
        const auto& a = xml.canvas->fbo;
        const auto& b = cpp.canvas->fbo;
        expect(!xml.render() && !cpp.render() && a.bpl == b.bpl &&
               !std::memcmp(a.bits, b.bits, static_cast<size_t>(a.bpl) * SelectionUi::screenHeight),
               "XML and generated ListBox pixels match");
    }
    (void)xml.destroy();
    (void)cpp.destroy();
    ExApp::collect();
}

static void testLiveIds(ExWindow* window) {
    ExModel model;
    expect(ExModel::parseString(R"(<Screen w="80" h="80">
        <Label w="60" h="20"/><Label id="label1" w="60" h="20"/>
        <Dialog id="box" w="70" h="70"><Label id="text" w="50" h="15"/></Dialog>
        </Screen>)", "", model), "parse dynamic ID fixture");
    ExDoc doc;
    expect(doc.buildIsolated(model, window), "build dynamic ID fixture");
    auto* root = doc.screen();
    auto* first = doc.get<ExLabel>("label2");
    auto* second = doc.get<ExLabel>("label1");
    expect(root && doc.find("screen1") == root && first && second && first != second,
           "automatic ids skip explicit ids");
    if (!root || !first || !second) return;
    expect(first->setId("renamed") && !doc.find("label2") && doc.find("renamed") == first,
           "rename changes live lookups");
    first->detachParent();
    expect(!doc.find("renamed"), "a detached child leaves the document");
    root->attachTail(first);
    expect(doc.find("renamed") == first, "a reattached child is visible again");
    auto* added = ExLabel::create(root);
    std::string why;
    expect(!doc.find("") && added->setId("extra") && !added->setId("label1") &&
           !added->setProp("id", "renamed", why) && !why.empty() &&
           !added->setId(root->getId()) && !root->setId("extra") &&
           added->getId() == "extra" && !std::strcmp(added->getName(), "extra") &&
           doc.find("extra") == added && doc.find("label1") == second,
           "reject duplicate ids without changing either widget");
    added->detachParent();
    expect(added->setId("label1"), "a detached widget has a separate id scope");
    root->attachTail(added);
    added->toBack();
    expect(doc.find("label1") == added, "sibling order breaks ties after reattachment");
    added->destroy();
    first->destroy();
    expect(!doc.find("renamed") && doc.find("label1") == second, "destroy invalidates lookups immediately");
    ExApp::collect();
    expect(!doc.get<ExLabel>("renamed"), "a collected widget stays absent");
    auto* next = ExLabel::create(root);
    expect(next->setId("renamed") && doc.get<ExLabel>("renamed") == next, "reuse a deleted id");
    auto* box = doc.get<ExXmlDialog>("box");
    auto* text = doc.find("text");
    expect(box && text && box->open() && doc.find("text") == text, "traverse the modal backdrop");
    if (text) expect(!text->setId("renamed"), "modal content keeps its screen id scope");
    if (box) box->reject();
    expect(doc.find("text") == text, "closing a modal preserves the document lookup");

    char name[8];
    ExLabel local;
    std::string err;
    expect(local.bindNameBuffer(name, sizeof(name)) && local.setId("short") &&
           !local.setId("longer-id") && !local.setProp("id", "longer-id", err) &&
           !local.setId(std::string("a\0b", 3)) && local.getId() == "short" &&
           !std::strcmp(local.getName(), "short"), "failed name updates preserve the old id and name");
}

static void testReplacement(ExWindow* window) {
    ExModel model, invalid, replacement;
    expect(ExModel::parseString(R"(<Screen id="one" w="80" h="80">
        <Panel id="inside" w="60" h="60"/></Screen>)", "", model) &&
           !ExModel::parseString("<invalid/>", "", invalid) &&
           ExModel::parseString(R"(<Screen id="two" w="80" h="80">
        <Label w="60" h="20"/><Label id="last" w="60" h="20"/></Screen>)", "", replacement),
           "parse replacement fixtures");
    model.path = "first.xml";
    replacement.path = "second.xml";
    replacement.resources.push_back({ ExResDecl::Image, "missing", "not-an-existing-image.png", false, 5 });
    for (const bool isolated : {false, true}) {
        ExDoc doc;
        ExWidget parent;
        (void)parent.init(window, "parent");
        const auto build = [&](const ExModel& m, ExWidget* p) {
            return isolated ? doc.buildIsolated(m, p) : doc.build(m, p);
        };
        expect(build(model, &parent), "build first screen");
        auto* const original = doc.screen();
        expect(!build(invalid, &parent) && !build(model, nullptr) && !build(model, doc.find("inside")) &&
               doc.screen() == original, "invalid model or parent preserves the original tree");
        ExRes::get().setDefaultFont("host");
        ExClass failing = ExLabel::klass;
        failing.create = [](ExWidget*) -> ExBasic* { return nullptr; };
        replacement.root->children.back()->klass = &failing;
        expect(!build(replacement, &parent) && doc.screen() == original &&
               parent.getChildHead() == original && parent.getChildTail() == original &&
               ExRes::get().getDefaultFont() == "host" &&
               doc.report().find("second.xml:5:") != std::string::npos &&
               doc.report().find("cannot create widget 'last'") != std::string::npos,
               "failed child factory rolls back the candidate and shared resources");
        replacement.root->children.back()->klass = &ExLabel::klass;
        struct Hook {
            std::function<void()> action;
            uint32 destroyed(ExScreen*, ExCbInfo*) { action(); return Ex_Continue; }
        } hook;
        hook.action = [&] { expect(build(model, &parent), "replacement from a destruction callback"); };
        original->addListener(&hook, &Hook::destroyed, Ex_CbDestroyed);
        expect(!build(replacement, &parent) && doc.find("one") && !doc.find("two") &&
               parent.getChildHead() == parent.getChildTail(), "the nested build supersedes the outer build");
        expect(build(replacement, &parent) && doc.find("two") &&
               doc.report().find("second.xml:5:") != std::string::npos, "the latest model owns diagnostics");
        failing.create = [](ExWidget* screen) -> ExBasic* {
            auto* const widget = ExLabel::create(screen);
            static_cast<ExDoc*>(screen->getParent()->userdata.ptr[0])->unload();
            return widget;
        };
        parent.userdata.ptr[0] = &doc;
        replacement.root->children.back()->klass = &failing;
        expect(!build(replacement, &parent) && !doc.screen() && !parent.getChildHead(),
               "unload from a child factory cancels the candidate and the old screen");
        replacement.root->children.back()->klass = &ExLabel::klass;
        expect(build(model, &parent), "build again after cancellation");
        const auto alive = doc.screen()->lifetime();
        parent.detachParent();
        if (isolated) expect(!build(model, &parent) && !alive.expired(), "reject a detached isolated parent");
        doc.unload();
        expect(!parent.getChildHead() && alive.expired(), "release a tree whose parent lost its window");
        if (!isolated) {
            expect(build(model, &parent), "legacy build accepts a live detached parent");
            doc.unload();
            expect(!parent.getChildHead(), "unload also releases a detached legacy tree");
        }
        parent.destroy();
        expect(!build(model, &parent), "reject a destroyed parent");
        ExApp::collect();
    }
}

static void testFontFallback(ExWindow* win, const std::string& resDir) {
    const std::string file = ExPath::join(resDir, "demo.xml");
    ExModel source;
    expect(ExModel::parseFile(file, source), "read the sample's declared font");
    std::string font;
    for (const auto& r : source.resources) {
        if (r.kind == ExResDecl::Font && r.isDefault) font = ExModel::resolve(resDir, r.file);
    }
    expect(!font.empty() && exSetEnv("EX_FONT", font, true), "use the sample font for fallback");

    ExModel model;
    ExDoc doc;
    expect(ExModel::parseString("<Screen w=\"80\" h=\"40\"/>", resDir, model) &&
           doc.buildIsolated(model, win) && doc.report().find(font) != std::string::npos &&
           FontProbe::hasDefault(doc.screen(), "__fallback"), "a fontless document reports the EX_FONT path");

    // Use a file instead of a resource directory so the generated declarations fail.
    TestDemo missing;
    expect(!missing.build(win, file), "missing declared resources still make build() return false");
    expect(FontProbe::hasDefault(missing.mainScreen, "__fallback"),
           "generated widgets can still draw with the fallback font");
    if (missing.mainScreen) (void)missing.mainScreen->destroy();
}

int main(int argc, char* argv[]) {
    if (argc != 4) {
        fprintf(stderr, "usage: gen_test <resource dir> <out.png> <selection.xml>\n");
        return EXIT_FAILURE;
    }
    dprint_verbose = 0;
    ExApp::init(&gWatch, argc, argv);
    (void)gWatch.init(16UL, 0UL);

    ExWindow* win = new ExWindow;
    (void)win->init("gen_test", TestDemo::screenWidth, TestDemo::screenHeight);
    win->canvas = new ExCanvas;
    (void)win->canvas->init(TestDemo::screenWidth, TestDemo::screenHeight);
    ExApp::mainWnd = win;

    // An existing application can already own FreeType, widgets and shared resources.
    ExButton button;
    button.init(win, "native", "Native");
    ExRes& shared = ExRes::get();
    shared.setDefaultFont("hostFont");
    testFontFallback(win, argv[1]);
    ExApp::collect();
    TestDemo demo;
    expect(demo.build(win, argv[1]), "build() loads every resource");
    expect(FontProbe::hasDefault(demo.mainScreen, "body"), "a loaded default takes precedence over EX_FONT");
    expect(shared.getDefaultFont() == "hostFont" && !shared.hasFont("body") && !shared.hasImage("photo"),
           "generated screens keep their resources separate from the host");
    expect(demo.mainScreen != nullptr && demo.btnApply != nullptr && demo.sldBright != nullptr,
           "members for widgets with an id");
    expect(ExIsType<ExButton>(&button) && ExIsType<ExXmlButton>(demo.btnApply),
           "the toolkit button and generated XML button coexist");
    expect(ExIsType<ExLabel>(demo.preview) && demo.preview->getSrc() == "photo" &&
           demo.preview->uiClass() == ExRegistry::find("Image") &&
           ExIsType<ExLabel>(demo.title) && demo.title->uiClass() == ExRegistry::find("Label"),
           "generated Image and Label use ExLabel and retain their XML properties");
    expect(demo.sldBright != nullptr && demo.sldBright->getValue() == 70, "slider value from the document");
    expect(demo.chkWifi != nullptr && demo.chkWifi->getChecked(), "checkbox state from the document");
    expect(demo.btnStop != nullptr && !demo.btnStop->getEnabled(), "enabled=false applied");

    // event routed through the generated on() binding
    demo.btnApply->emit(ExEvent::Click, 0);
    expect(demo.applyCount == 1, "onClick reaches the applyClicked override");

    // input path: Activate listener -> CheckBox toggles -> onChange handler
    ExCbInfo cbinfo(Ex_CbActivate);
    (void)demo.chkWifi->invokeListener(Ex_CbActivate, &cbinfo);
    expect(!demo.chkWifi->getChecked() && demo.wifiLast == 0, "checkbox toggles and reports 0");

    (void)win->render();
    expect(win->canvas->fbo.savePng(argv[2]), "png written");

    testDocument(win);
    testSelection(argv[3]);
    testLiveIds(win);
    testReplacement(win);
    testStubNames();
    testStubMerge();
#ifdef __linux__
    testStubOwnership(argv[2]);
    testWriteFailure(std::string(argv[2]) + ".cpp");
#endif
    (void)win->destroy();
    ExApp::collect();
    ExApp::mainWnd = nullptr;
    ExRes::get().clear();
    delete win;

    printf("gen_test: %s\n", failures == 0 ? "ok" : "FAILED");
    fflush(stdout);
    (void)gWatch.cleanup();
    ExApp::fini(failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
    return EXIT_FAILURE; // not reached
}
