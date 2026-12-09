//
// Copyright (C) 2026 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//
// Exercises the compiled project output, without opening a native window.

#include "settings_demo_project.h"
#include <ethost.h>
#include <etprojectview.h>

#include <cstdio>
#include <cstdlib>

namespace {

int failures = 0;

class FontProbe final : public EtWidget {
public:
    static cr_font_face_t* read(EtWidget* parent) {
        if (parent == nullptr) return nullptr;
        auto* probe = new FontProbe;
        (void)probe->setFlags(Ex_FreeMemory);
        probe->uiInit(parent);
        auto* face = probe->resources().font("body");
        (void)probe->destroy();
        return face;
    }
};

void expect(bool ok, const char* message) {
    if (!ok) {
        ++failures;
        fprintf(stderr, "project_test: %s\n", message);
    }
}

struct DestroyHook {
    std::function<void()> action;
    uint32 destroyed(EtScreen*, ExCbInfo*) {
        if (action) action();
        return Ex_Continue;
    }
};

void testModalLifecycle(ExWindow* win) {
    static const char manifest[] =
        "<Project startup=\"main\"><Window id=\"main\" file=\"main.xml\"/>"
        "<Dialog id=\"a\" file=\"a.xml\"/><Dialog id=\"b\" file=\"b.xml\"/>"
        "<Dialog id=\"c\" file=\"c.xml\"/></Project>";
    EtProject fixture;
    std::string err;
    const bool parsed = EtProject::parse(manifest, "modal-test.xml", fixture, err,
        [](const std::string& file, std::string& xml) {
            xml = file == "main.xml"
                ? "<Screen w=\"360\" h=\"180\"><Button id=\"inside\" x=\"10\" y=\"10\" w=\"60\" h=\"35\"/></Screen>"
                : "<Screen w=\"80\" h=\"60\"/>";
            return true;
        });
    expect(parsed, "create the modal lifecycle fixture");
    if (!parsed) return;

    EtButton* outside = EtButton::create(win);
    outside->setGeometry(175, 35, 100, 40);
    EtPanel* clip = EtPanel::create(win);
    clip->setGeometry(10, 10, 100, 100);
    {
        DestroyHook hook;
        EtProjectView view;
        view.onModule = [&hook](const std::string& module, EtDoc& doc) {
            if (module == "a") doc.screen()->addListener(&hook, &DestroyHook::destroyed, Ex_CbDestroyed);
        };
        const auto mount = [&] { return view.build(fixture, clip, err, 360, 180); };
        expect(mount(), "mount the project in a smaller parent");
        (void)win->render();
        EtWidget* inside = view.find("main", "inside");
        expect(inside != nullptr && win->getSelectable(ExPoint(32, 30)) == inside &&
               win->getSelectable(ExPoint(200, 55)) == outside, "both buttons receive input before the modal opens");
        expect(view.openDialog("a", err), "open the first modal");
        expect(win->getSelectable(ExPoint(32, 30)) != inside &&
               win->getSelectable(ExPoint(200, 55)) == outside,
               "modal immediately blocks its clipped area but not a neighboring control");
        (void)win->render();
        expect(win->getSelectable(ExPoint(200, 55)) == outside, "rendering does not extend the modal's hit area");

        hook.action = [&view] { view.reset(); };
        expect(!view.openDialog("b", err) && view.dialogId().empty() && view.find("main", "inside") == nullptr,
               "resetting from the old dialog's destruction callback cancels replacement");

        expect(mount() && view.openDialog("a", err), "mount the view again after a reentrant reset");
        hook.action = [&] {
            std::string nestedError;
            expect(view.openDialog("c", nestedError), "destruction callback can open a different dialog");
        };
        expect(!view.openDialog("b", err) && view.dialogId() == "c",
               "replacement does not overwrite the dialog selected by a destruction callback");
        view.closeDialog();

        expect(view.openDialog("a", err), "reopen the first dialog before tearing down the view");
        hook.action = [&] {
            expect(mount(), "a destruction callback can rebuild the view");
        };
        view.reset();
        expect(view.dialogId().empty() && view.find("main", "inside") != nullptr,
               "retiring the old stage does not clear a stage built by its destruction callback");
        hook.action = {};
    }
    (void)clip->destroy();
    (void)outside->destroy();
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) return EXIT_FAILURE;
    EtHost host(argc, argv);
    EtProject project;
    std::string err;
    using extkbldr_generated::SettingsDemoProject;
    if (!SettingsDemoProject::load(project, SettingsDemoProject::resourceDir(), err)) {
        fprintf(stderr, "%s\n", err.c_str());
        return host.finish(EXIT_FAILURE);
    }
    const std::string original = project.toXml();
    expect(!project.setLink("main", "btnSettings", "open", "missing", err) && project.toXml() == original &&
           err.find("unknown open link target") != std::string::npos, "reject a missing target without changing the link");
    expect(!project.setLink("main", "btnAction", "open", "settings", err) && project.toXml() == original &&
           err.find("already has an onClick handler") != std::string::npos, "reject mixing a code callback and a link");
    expect(!project.replaceScreen("main", "<Screen w=\"800\" h=\"480\"/>", err) &&
           project.module("main")->model.root->id == "mainScreen", "reject a screen edit that leaves a dangling link");
    if (!host.open("project_test", 800, 480, EtHost::Headless)) return host.finish(EXIT_FAILURE);
    {
        EtProjectView app;
        int codeCalls = 0;
        int linkCalls = 0;
        app.onModule = [&codeCalls](const std::string& module, EtDoc& doc) {
            if (module == "main") {
                (void)doc.bind("showMessage", [&codeCalls](EtWidget&, int32) { ++codeCalls; });
            }
        };
        app.onLink = [&linkCalls](const EtProjectLink&) { ++linkCalls; };
        app.onError = [](const std::string& message) { expect(false, message.c_str()); };
        if (!app.build(project, host.window(), err)) {
            fprintf(stderr, "%s\n", err.c_str());
            app.reset();
            return host.finish(EXIT_FAILURE);
        }
        EtWidget* launcher = app.find("main", "btnSettings");
        EtWidget* ordinary = app.find("main", "btnAction");
        expect(launcher != nullptr && ordinary != nullptr && app.dialogId().empty(), "mount just the startup screen");
        if (ordinary != nullptr) ordinary->emit(EtEvent::Click, 0);
        expect(codeCalls == 1, "authored C++ callbacks can still be bound alongside project links");
        cr_font_face_t* startupFont = FontProbe::read(launcher);
        if (launcher != nullptr) launcher->emit(EtEvent::Click, 0);
        EtWidget* close = app.find("settings", "btnClose");
        expect(close != nullptr && app.dialogId() == "settings" && linkCalls == 1, "declarative link opens dialog");
        if (close != nullptr) {
            cr_font_face_t* dialogFont = FontProbe::read(close);
            expect(startupFont != nullptr && FontProbe::read(launcher) == startupFont && dialogFont != nullptr &&
                   dialogFont != startupFont,
                   "the same resource ID in two modules resolves to independent fonts");
            (void)host.window()->render();
            const ExPoint background(695, 37);
            ExWidget* hit = host.window()->getSelectable(background);
            expect(hit != nullptr && hit != launcher, "modal layer blocks pointer input on the startup screen");
            expect(cr_surface_write_to_png(cr_get_target(host.window()->canvas->cr), argv[1]) == CR_STATUS_SUCCESS,
                   "render generated application's open dialog");
            close->emit(EtEvent::Click, 0);
        }
        expect(app.dialogId().empty() && app.find("settings", "btnClose") == nullptr && linkCalls == 2,
               "declarative link closes dialog");
        expect(app.find("main", "btnSettings") == launcher, "closing the dialog leaves startup state intact");
        if (launcher != nullptr) launcher->emit(EtEvent::Click, 0);
        expect(app.dialogId() == "settings", "dialog can be reopened");
        app.resize(600, 340);
        EtWidget* screen = app.find("settings", "settingsScreen");
        expect(screen != nullptr && screen->getW() > 0, "dialog survives a viewport resize");
    }
    testModalLifecycle(host.window());
    printf("project_test: %s\n", failures == 0 ? "ok" : "FAILED");
    return host.finish(failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
}
