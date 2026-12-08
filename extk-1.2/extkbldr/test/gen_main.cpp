//
// Copyright (C) 2026 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//
// Compiles against the code that "extkbldr gen ui/demo.xml" writes and checks that the
// generated class builds the widget tree and routes events to the handler overrides.
// usage: gen_test <resource dir> <out.png>
//

#include "demo.h" // generated stub, includes demo_ui.h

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
    void applyClicked(ExUiWidget& sender, int32 value) override { ++applyCount; }
    void wifiChanged(ExUiWidget& sender, int32 value) override { wifiLast = value; }
};

static int failures = 0;

static void expect(bool cond, const char* what) {
    if (!cond) {
        fprintf(stderr, "gen_test: FAILED: %s\n", what);
        ++failures;
    }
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

    TestDemo demo;
    expect(demo.build(win, argv[1]), "build() loads every resource");
    expect(demo.mainScreen != nullptr && demo.btnApply != nullptr && demo.sldBright != nullptr,
           "members for widgets with an id");
    expect(demo.sldBright != nullptr && demo.sldBright->getValue() == 70, "slider value from the document");
    expect(demo.chkWifi != nullptr && demo.chkWifi->getChecked(), "checkbox state from the document");
    expect(demo.btnStop != nullptr && !demo.btnStop->getEnabled(), "enabled=false applied");

    // event routed through the generated on() binding
    demo.btnApply->emit(ExUiEvent::Click, 0);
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
    ExUiRes::get().clear();
    delete win;

    printf("gen_test: %s\n", failures == 0 ? "ok" : "FAILED");
    fflush(stdout);
    (void)gWatch.cleanup();
    ExApp::fini(failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
    return EXIT_FAILURE; // not reached
}
