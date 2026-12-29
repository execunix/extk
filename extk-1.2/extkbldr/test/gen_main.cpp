/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

// Compiles against the code that "extkbldr gen ui/demo.xml" writes and checks that the
// generated class builds the widget tree and routes events to the handler overrides.
// usage: gen_test <resource dir> <out.png>
//

#include <exux2.h>
#include "demo.h" // generated stub, includes demo_ui.h and exbuilder.h

#include <cstdio>
#include <cstdlib>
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

#ifdef __linux__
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

static void testFontFallback(ExWindow* win, const std::string& resDir) {
    const std::string file = exJoinPath(resDir, "demo.xml");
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
    if (argc != 3) {
        fprintf(stderr, "usage: gen_test <resource dir> <out.png>\n");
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
    expect(exgl_surface_write_to_png(exgl_get_target(win->canvas->cr), argv[2]) == EXGL_STATUS_SUCCESS, "png written");

    testDocument(win);
#ifdef __linux__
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
