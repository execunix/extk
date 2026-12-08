/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// appkodi - a Kodi-style media center on libex2 + libexui.
//
// usage: appkodi [--skin DIR] [--config FILE] [--snapshot DIR]
//
//   --skin DIR       skin documents (default: skin/ next to the executable, ../appkodi/skin, ./skin)
//   --config FILE    settings file (default: $XDG_CONFIG_HOME/appkodi/appkodi.ini)
//   --snapshot DIR   no display: render every window to DIR/*.png and exit (no playback)

#include "gui.h"

#include <cstdio>
#include <cstring>
#include <string>

static void usage(FILE* out) {
    fputs("usage: appkodi [--skin DIR] [--config FILE] [--snapshot DIR]\n"
          "  --skin DIR       skin documents (home.xml, media.xml, ...)\n"
          "  --config FILE    settings file (default: $XDG_CONFIG_HOME/appkodi/appkodi.ini)\n"
          "  --snapshot DIR   render every window to DIR/*.png without a display and exit\n",
          out);
}

static std::string findSkin(const std::string& given) {
    if (!given.empty()) {
        return given;
    }
    const std::string exe = exuiExeDir();
    const std::string cands[] = {
        exuiJoinPath(exe, "skin"),
        exuiJoinPath(exe, "../appkodi/skin"),
        "skin",
        "appkodi/skin",
    };
    for (const std::string& c : cands) {
        if (exuiFileExists(exuiJoinPath(c, "home.xml"))) {
            return exuiAbsolutePath(c);
        }
    }
    return "skin";
}

int main(int argc, char* argv[]) {
    std::string skin;
    std::string config;
    std::string snapshot;
    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
        if ((strcmp(a, "--skin") == 0 || strcmp(a, "--config") == 0 || strcmp(a, "--snapshot") == 0) && i + 1 < argc) {
            std::string& v = (a[2] == 's' && a[3] == 'k') ? skin : (a[2] == 'c') ? config : snapshot;
            v = argv[++i];
        } else if (strcmp(a, "-h") == 0 || strcmp(a, "--help") == 0) {
            usage(stdout);
            return 0;
        } else {
            fprintf(stderr, "appkodi: unknown argument '%s'\n", a);
            usage(stderr);
            return 2;
        }
    }
    if (config.empty()) {
        config = Settings::defaultPath();
    }

    ExUiHost host(argc, argv);
    const bool headless = !snapshot.empty();
    if (!host.open("appkodi", 1280, 720, headless ? ExUiHost::Headless : 0U)) {
        fprintf(stderr, "appkodi: cannot open a window (X11 build with DISPLAY needed; try --snapshot DIR)\n");
        return host.finish(1);
    }

    App app(host);
    std::string err;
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

    host.onKey = [&app](const ExUiKey& key) { return app.onKey(key); };
    host.onButton = [&app](int button, int32 x, int32 y) { return app.onButton(button, x, y); };
    host.onCloseRequest = [&app]() {
        app.shutdown(); // stop the player process with the window
        return true;
    };
    return host.run(); // until the window is closed or "종료" is chosen
}
