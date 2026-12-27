/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include <extk.h>
#include <ethost.h>

int main(int argc, char* argv[]) {
    EtHost host(argc, argv);
    host.setBackdrop(0xffe5edf3U);
    if (!host.open("Buttons", 232, 64, EtHost::Headless)) return host.finish(1);

    EtButton back, next;
    back.init(host.window(), "back", "Back");
    next.init(host.window(), "next", "Next");

    EtHBoxLayout row;
    row.setMargin(12);
    row.setSpacing(8);
    row.addWidget(&back, 1, 40);
    row.addWidget(&next, 2, 40);
    (void)host.onResize.link(host.lifetime(), [&row](EtHost*, const EtHostSize* size) {
        row.apply(ExRect(0, 0, size->width, size->height));
    });
    row.apply(ExRect(0, 0, 232, 64)); // the initial layout

    const bool ok = host.renderPng("buttons.png")
                 && host.resizeHeadless(352, 64)
                 && host.renderPng("buttons-wide.png");
    return host.finish(ok ? 0 : 1);
}
