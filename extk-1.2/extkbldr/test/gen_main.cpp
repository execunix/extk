/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// Compiles against the code that "extkbldr gen ui/demo.xml" writes and checks that the
// generated class builds the widget tree and routes events to the handler overrides.
// usage: gen_test <resource dir> <out.png>
//

#include <et.h>
#include "demo.h" // generated stub, includes demo_ui.h and etbuilder.h

#include <cstdio>
#include <cstdlib>

class TestWatch : public ExWatch {
public:
    TestWatch() noexcept : ExWatch("GenTest") {}
    bool cleanup() { tid = 0U; return ExWatch::fini(); }
};

static TestWatch gWatch;

// Count what the generated wiring delivers.
class TestDemo : public Demo {
public:
    int applyCount = 0;
    int wifiLast = -1;
protected:
    void applyClicked(EtWidget& sender, int32 value) override { ++applyCount; }
    void wifiChanged(EtWidget& sender, int32 value) override { wifiLast = value; }
};

static int failures = 0;

static void expect(bool cond, const char* what) {
    if (!cond) {
        fprintf(stderr, "gen_test: FAILED: %s\n", what);
        ++failures;
    }
}

class FontProbe final : public EtWidget {
public:
    static bool hasDefault(EtWidget* parent, const std::string& id) {
        if (!parent) return false;
        FontProbe probe;
        probe.uiInit(parent);
        const bool found = probe.resources().getDefaultFont() == id && probe.fontFace() != nullptr;
        (void)probe.destroy();
        return found;
    }
};

static void testFontFallback(ExWindow* win, const std::string& resDir) {
    const std::string file = etJoinPath(resDir, "demo.xml");
    EtModel source;
    expect(EtModel::parseFile(file, source), "read the sample's declared font");
    std::string font;
    for (const auto& r : source.resources) {
        if (r.kind == EtResDecl::Font && r.isDefault) font = EtModel::resolve(resDir, r.file);
    }
    expect(!font.empty() && etSetEnv("ET_FONT", font, true), "use the sample font for fallback");

    EtModel model;
    EtDoc doc;
    expect(EtModel::parseString("<Screen w=\"80\" h=\"40\"/>", resDir, model) &&
           doc.buildIsolated(model, win) && doc.report().find(font) != std::string::npos &&
           FontProbe::hasDefault(doc.screen(), "__fallback"), "a fontless document reports the ET_FONT path");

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
    ExCairo::Face::initFtLib();
    EtButton button;
    button.init(win, "native", "Native");
    EtRes& shared = EtRes::get();
    shared.setDefaultFont("hostFont");
    testFontFallback(win, argv[1]);
    ExApp::collect();
    TestDemo demo;
    expect(demo.build(win, argv[1]), "build() loads every resource");
    expect(FontProbe::hasDefault(demo.mainScreen, "body"), "a loaded default takes precedence over ET_FONT");
    expect(shared.getDefaultFont() == "hostFont" && !shared.hasFont("body") && !shared.hasImage("photo"),
           "generated screens keep their resources separate from the host");
    ExCairo::Face::finiFtLib(); // the generated widgets still use their own font references
    expect(demo.mainScreen != nullptr && demo.btnApply != nullptr && demo.sldBright != nullptr,
           "members for widgets with an id");
    expect(ExIsType<EtButton>(&button) && ExIsType<EtXmlButton>(demo.btnApply),
           "the toolkit button and generated XML button coexist");
    expect(demo.sldBright != nullptr && demo.sldBright->getValue() == 70, "slider value from the document");
    expect(demo.chkWifi != nullptr && demo.chkWifi->getChecked(), "checkbox state from the document");
    expect(demo.btnStop != nullptr && !demo.btnStop->getEnabled(), "enabled=false applied");

    // event routed through the generated on() binding
    demo.btnApply->emit(EtEvent::Click, 0);
    expect(demo.applyCount == 1, "onClick reaches the applyClicked override");

    // input path: Activate listener -> CheckBox toggles -> onChange handler
    ExCbInfo cbinfo(Ex_CbActivate);
    (void)demo.chkWifi->invokeListener(Ex_CbActivate, &cbinfo);
    expect(!demo.chkWifi->getChecked() && demo.wifiLast == 0, "checkbox toggles and reports 0");

    (void)win->render();
    expect(cr_surface_write_to_png(cr_get_target(win->canvas->cr), argv[2]) == CR_STATUS_SUCCESS, "png written");

    (void)win->destroy();
    ExApp::collect();
    ExApp::mainWnd = nullptr;
    EtRes::get().clear();
    delete win;

    printf("gen_test: %s\n", failures == 0 ? "ok" : "FAILED");
    fflush(stdout);
    (void)gWatch.cleanup();
    ExApp::fini(failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
    return EXIT_FAILURE; // not reached
}
