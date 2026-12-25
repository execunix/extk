/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// Exercise the Linux file picker without a display or desktop helpers.
#include "filedlg.h"

#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>

namespace {

template<typename T>
T* find(ExWindow& window, const char* id) {
    auto* layer = EtDialog::active(window);
    assert(layer);
    auto* panel = dynamic_cast<EtPanel*>(layer->getChildHead());
    assert(panel);
    auto* widget = dynamic_cast<T*>(panel->findById(id));
    assert(widget);
    return widget;
}

void press(EtHost& host, EtKeyCode code, uint32 mods = 0U, char32_t ch = 0) {
    EtKey key;
    key.code = code;
    key.mods = mods;
    key.ch = ch;
    assert(host.dispatchKey(key));
}

void click(ExWindow& window, EtWidget& widget, int32 y) {
    window.render();
    ExMsg msg(static_cast<HWND>(0));
    const auto rect = widget.getRect();
    msg.pt = ExPoint(rect.x + 10, rect.y + y);
    assert(window.getSelectable(msg.pt) == &widget);
    for (const auto event : { Ex_CbButPress, Ex_CbButRelease, Ex_CbActivate }) {
        ExCbInfo info(event, 0U, &msg);
        widget.invokeListener(Ex_CbActivate, &info);
    }
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) return EXIT_FAILURE;
    const std::string root = etJoinPath(argv[1], "files");
    std::filesystem::create_directories(etJoinPath(root, "documents"));
    const std::string folder = etAbsolutePath(root);
    const std::string sample = etJoinPath(folder, "한 글|파일.xml");
    std::ofstream(sample) << "<Screen/>";
    for (int i = 0; i < 25; ++i) std::ofstream(etJoinPath(folder, "demo" + std::to_string(i) + ".cpp")) << i;

    EtHost host(argc, argv);
    FileDialog dialog(host);
    assert(!dialog.available());
    assert(host.open("file_dialog", 800, 600, EtHost::Headless));
    assert(dialog.available());
    (void)host.onResize.link(host.lifetime(), [&](EtHost*, const EtHostSize* s) { dialog.resize(s->width, s->height); });
    (void)host.onKey.link(host.lifetime(), [&](EtHost*, EtHostKey* e) { e->consumed = dialog.key(e->key); });
    EtRes::get().ensureDefaultFont("..");
    auto& win = *host.window();
    auto* previous = EtTextField::create(&win);
    previous->setGeometry(0, 0, 60, 30);
    win.giveFocus(previous);
    std::string path;
    int calls = 0;
    const auto done = [&](bool chosen, const std::string& file) {
        assert(!dialog.isOpen() && chosen == !file.empty());
        path = file;
        ++calls;
    };

    dialog.setFontOffset(2);
    assert(dialog.start(false, folder, done) && !dialog.start(false, folder, done));
    assert(find<EtLabel>(win, "fileTitle")->getFontSize() == 18);
    dialog.setFontOffset(0);
    assert(find<EtLabel>(win, "fileTitle")->getFontSize() == 16);
    assert(host.renderPng(etJoinPath(argv[1], "file_dialog.png")));
    auto* list = find<EtListBox>(win, "fileList");
    assert(list->getItemCount() == 27 && list->getItem(26) == "한 글|파일.xml");
    const auto center = list->getRect().center();
    assert(dialog.button(5, center.x, center.y) && list->getScroll() > 0);
    assert(dialog.button(4, center.x, center.y) && list->getScroll() == 0);
    click(win, *list, 12);
    assert(find<EtTextField>(win, "fileLocation")->getText() == etJoinPath(folder, "documents"));
    press(host, EtKeyCode::Up, EtModAlt);
    assert(host.resizeHeadless(460, 295));
    assert(find<EtTextField>(win, "fileLocation")->getText() == folder);
    assert(EtDialog::active(win)->area == ExRect(0, 0, 460, 295));
    press(host, EtKeyCode::End);
    assert(find<EtTextField>(win, "fileName")->getText() == "한 글|파일.xml");
    click(win, *find<EtXmlButton>(win, "fileSubmit"), 12);
    assert(calls == 1 && path == sample && win.getFocused() == previous);

    assert(dialog.start(false, folder + "/", done));
    press(host, EtKeyCode::Char, EtModCtrl, U'l');
    auto* location = find<EtTextField>(win, "fileLocation");
    assert(win.getFocused() == location && location->getText().empty());
    EtKey text;
    text.code = EtKeyCode::Char;
    text.text = "missing";
    assert(host.dispatchKey(text));
    press(host, EtKeyCode::Return);
    assert(calls == 1 && dialog.isOpen() && !find<EtLabel>(win, "fileMessage")->getText().empty());
    press(host, EtKeyCode::Char, EtModCtrl, U'u');
    text.text = sample;
    assert(host.dispatchKey(text) && location->getText() == sample);
    press(host, EtKeyCode::Return);
    assert(calls == 2 && path == sample);

    assert(dialog.start(true, etJoinPath(folder, "한 글|파일"), done));
    press(host, EtKeyCode::Return);
    assert(calls == 2 && dialog.isOpen() && find<EtXmlButton>(win, "fileSubmit")->getText() == "덮어쓰기");
    press(host, EtKeyCode::Return);
    assert(calls == 3 && path == sample);
    assert(dialog.start(true, etJoinPath(folder, "README"), done, ""));
    press(host, EtKeyCode::Return);
    assert(calls == 4 && path == etJoinPath(folder, "README") && !etFileExists(path));

    assert(dialog.start(false, folder, done));
    press(host, EtKeyCode::Escape);
    assert(calls == 5 && path.empty() && !EtDialog::active(win));
    assert(dialog.start(false, folder, done));
    dialog.cancel();
    assert(calls == 5 && !dialog.isOpen() && !EtDialog::active(win));

    // A failed initial directory must not silently save in the working directory.
    assert(dialog.start(true, etJoinPath(folder, "missing/file.xml"), done));
    press(host, EtKeyCode::Return);
    assert(dialog.isOpen() && calls == 5);
    dialog.cancel();

    // The first completion may immediately open a second dialog.
    assert(dialog.start(false, sample, [&](bool chosen, const std::string& file) {
        done(chosen, file);
        assert(dialog.start(false, folder, done));
    }));
    press(host, EtKeyCode::Return);
    assert(calls == 6 && path == sample && dialog.isOpen());
    host.close();
    assert(!dialog.isOpen() && calls == 6);
    std::puts("filedlg_test: ok");
    return host.finish(EXIT_SUCCESS);
}
