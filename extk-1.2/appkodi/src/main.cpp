/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

// appkodi - a Kodi-style media center on libex2 + libexux.
//
// usage: appkodi [--skin DIR] [--config FILE] [--snapshot DIR]
//        appkodi --check-skin DIR
//
//   --skin DIR       skin documents (default: skin/ next to the executable, ../appkodi/skin, ./skin)
//   --config FILE    settings file (default: $XDG_CONFIG_HOME/appkodi/appkodi.ini)
//   --snapshot DIR   no display: render every window to DIR/*.png and exit (no playback)

#include "gui.h"
#include <exmodule.h>
#include <explat.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>

static void usage(FILE* out) {
    fputs("usage: appkodi [--skin DIR] [--config FILE] [--snapshot DIR]\n"
          "  --skin DIR       skin documents (home.xml, media.xml, ...)\n"
          "  --config FILE    settings file (default: $XDG_CONFIG_HOME/appkodi/appkodi.ini)\n"
          "  --snapshot DIR   render every window to DIR/*.png without a display and exit\n"
          "       appkodi --check-skin DIR   validate skin widgets and event bindings without a display or settings\n",
          out);
}

static std::string findSkin(const std::string& given) {
    if (!given.empty()) {
        return given;
    }
    std::string_view exe = ExModule::getPath();
    if (exe.empty()) exe = ".";
    const std::string cands[] = {
        ExPath::join(exe, "skin"),
        ExPath::join(exe, "../appkodi/skin"),
        "skin",
        "appkodi/skin",
    };
    for (const std::string& c : cands) {
        if (exFileExists(ExPath::join(c, "home.xml"))) {
            return ExPath::absolute(c);
        }
    }
    return "skin";
}

static int runApp(ExHost& host, const std::string& skin, const std::string& config,
                  const std::string& snapshot, const std::string& checkSkin);

int main(int argc, char* argv[]) {
    std::string skin;
    std::string config;
    std::string snapshot;
    std::string checkSkin;
    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
        std::string* value = nullptr;
        if (strcmp(a, "--skin") == 0) value = &skin;
        if (strcmp(a, "--config") == 0) value = &config;
        if (strcmp(a, "--snapshot") == 0) value = &snapshot;
        if (strcmp(a, "--check-skin") == 0) value = &checkSkin;
        if (value != nullptr) {
            if (i + 1 >= argc || argv[i + 1][0] == '\0') {
                fprintf(stderr, "appkodi: %s needs a path\n", a);
                return 2;
            }
            *value = argv[++i];
        } else if (strcmp(a, "-h") == 0 || strcmp(a, "--help") == 0) {
            usage(stdout);
            return 0;
        } else {
            fprintf(stderr, "appkodi: unknown argument '%s'\n", a);
            usage(stderr);
            return 2;
        }
    }
    if (!checkSkin.empty() && (!skin.empty() || !snapshot.empty())) {
        fprintf(stderr, "appkodi: --check-skin cannot be combined with --skin or --snapshot\n");
        return 2;
    }
    if (checkSkin.empty() && config.empty()) {
        config = Settings::defaultPath();
    }

    ExHost process(argc, argv);
    if (!snapshot.empty() || !checkSkin.empty()) return runApp(process, skin, config, snapshot, checkSkin);
    return process.finish(ExHost::runGui([&] {
        ExHost host;
        return runApp(host, skin, config, snapshot, checkSkin);
    }));
}

static int runApp(ExHost& host, const std::string& skin, const std::string& config,
                  const std::string& snapshot, const std::string& checkSkin) {
    const bool headless = !snapshot.empty() || !checkSkin.empty();
    if (!host.open("appkodi", 1280, 720, headless ? ExHost::Headless : 0U)) {
        fprintf(stderr, "appkodi: cannot open a window (X11 build with DISPLAY needed; try --snapshot DIR)\n");
        return host.finish(1);
    }

    App app(host);
    std::string err;
    if (!checkSkin.empty()) {
        const bool ok = app.checkSkin(checkSkin, err);
        if (ok) {
            printf("appkodi: skin OK (%s)\n", checkSkin.c_str());
        } else {
            fprintf(stderr, "appkodi: %s\n", err.c_str());
        }
        return host.finish(ok ? 0 : 1);
    }
    if (!app.init(findSkin(skin), config, headless, err)) {
        fprintf(stderr, "appkodi: %s\n", err.c_str());
        app.shutdown();
        return host.finish(1);
    }

    if (headless) {
        const bool ok = app.snapshot(snapshot, err);
        if (!ok) {
            fprintf(stderr, "appkodi: %s\n", err.c_str());
        }
        app.shutdown();
        return host.finish(ok ? 0 : 1);
    }

    // Drop all three links before app goes out of scope.
    ExLife inputLife;
    if (!host.onKey.link(inputLife, &app, &App::hostKey).linked() ||
        !host.onButton.link(inputLife, &app, &App::hostButton).linked() ||
        !host.onCloseRequest.link(inputLife, &app, &App::hostClose).linked()) {
        app.shutdown();
        return host.finish(1);
    }
    return ExHost::mainLoop(); // Drop the input links and stop playback before closing the host.
}
