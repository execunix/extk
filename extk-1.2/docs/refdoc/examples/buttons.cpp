/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exux2.h>
#include <exhost.h>
#include <cstdio>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::fprintf(stderr, "Usage: buttons FONT_FILE\n");
        return 1;
    }
    ExHost host(argc, argv);
    host.setBackdrop(0xffe5edf3U);
    if (!host.open("Buttons", 232, 64, ExHost::Headless)) return host.finish(1);

    ExRes& resources = ExRes::get();
    std::string error;
    if (!resources.loadFont("gothic", argv[1], error)) {
        std::fprintf(stderr, "%s\n", error.c_str());
        return host.finish(1);
    }
    resources.setDefaultFont("gothic");

    ExButton back, next;
    back.init(host.window(), "back", "Back");
    next.init(host.window(), "next", "Next");

    ExHBoxLayout row;
    row.setMargin(12);
    row.setSpacing(8);
    row.addWidget(&back, 1, 40);
    row.addWidget(&next, 2, 40);
    (void)host.onResize.link(host.lifetime(), [&row](ExHost*, const ExHostSize* size) {
        row.apply(ExRect(0, 0, size->width, size->height));
    });
    row.apply(ExRect(0, 0, 232, 64)); // the initial layout

    const bool ok = host.renderPng("buttons.png")
                 && host.resizeHeadless(352, 64)
                 && host.renderPng("buttons-wide.png");
    return host.finish(ok ? 0 : 1);
}
