/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

// Exercise the Linux file picker without a display or desktop helpers.
#include "filedlg.h"
#include <explat.h>

#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>

namespace {

template<typename T>
T* find(ExWindow& window, const char* id) {
    auto* layer = ExDialog::active(window);
    assert(layer);
    auto* panel = dynamic_cast<ExPanel*>(layer->getChildHead());
    assert(panel);
    auto* widget = dynamic_cast<T*>(panel->findById(id));
    assert(widget);
    return widget;
}

void press(ExHost& host, ExKeyCode code, uint32 mods = 0U, char32_t ch = 0) {
    ExKey key;
    key.code = code;
    key.mods = mods;
    key.ch = ch;
    assert(host.dispatchKey(key));
}

void click(ExWindow& window, ExBasic& widget, int32 y) {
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
    const std::string root = ExPath::join(argv[1], "files");
    std::filesystem::create_directories(ExPath::join(root, "documents"));
    const std::string folder = ExPath::absolute(root);
    const std::string sample = ExPath::join(folder, "한 글|파일.xml");
    std::ofstream(sample) << "<Screen/>";
    for (int i = 0; i < 25; ++i) std::ofstream(ExPath::join(folder, "demo" + std::to_string(i) + ".cpp")) << i;

    ExHost host(argc, argv);
    FileDialog dialog(host);
    assert(!dialog.available());
    assert(host.open("file_dialog", 800, 600, ExHost::Headless));
    assert(dialog.available());
    (void)host.onResize.link(host.lifetime(), [&](ExHost*, const ExHostSize* s) { dialog.resize(s->width, s->height); });
    (void)host.onKey.link(host.lifetime(), [&](ExHost*, ExHostKey* e) { e->consumed = dialog.key(e->key); });
    ExRes::get().ensureDefaultFont("..");
    auto& win = *host.window();
    auto* previous = ExTextField::create(&win);
    previous->setGeometry(0, 0, 60, 30);
    win.giveFocus(previous);
    std::string path;
    int calls = 0;
    using Result = FileDialog::Result;
    Result lastResult = Result::Cancel;
    const auto done = [&](Result result, const std::string& file) {
        assert(!dialog.isOpen() && (result == Result::Cancel) == file.empty());
        lastResult = result;
        path = file;
        ++calls;
    };

    dialog.setFontOffset(2);
    assert(dialog.start(false, folder, done) && !dialog.start(false, folder, done));
    assert(find<ExLabel>(win, "fileTitle")->getFontSize() == 18);
    dialog.setFontOffset(0);
    assert(find<ExLabel>(win, "fileTitle")->getFontSize() == 16);
    assert(host.renderPng(ExPath::join(argv[1], "file_dialog.png")));
    auto* list = find<ExListBox>(win, "fileList");
    assert(list->getItemCount() == 27 && list->getItem(26) == "한 글|파일.xml");
    const auto center = list->getRect().center();
    assert(dialog.button(5, center.x, center.y) && list->getScroll() > 0);
    assert(dialog.button(4, center.x, center.y) && list->getScroll() == 0);
    click(win, *list, 12);
    assert(find<ExTextField>(win, "fileLocation")->getText() == ExPath::join(folder, "documents"));
    press(host, ExKeyCode::Up, ExModAlt);
    assert(host.resizeHeadless(460, 295));
    assert(find<ExTextField>(win, "fileLocation")->getText() == folder);
    assert(ExDialog::active(win)->area == ExRect(0, 0, 460, 295));
    press(host, ExKeyCode::End);
    assert(find<ExTextField>(win, "fileName")->getText() == "한 글|파일.xml");
    click(win, *find<ExXmlButton>(win, "fileSubmit"), 12);
    assert(calls == 1 && path == sample && win.getFocused() == previous);

    assert(dialog.start(false, folder + "/", done));
    press(host, ExKeyCode::Char, ExModCtrl, U'l');
    auto* location = find<ExTextField>(win, "fileLocation");
    assert(win.getFocused() == location && location->getText().empty());
    ExKey text;
    text.code = ExKeyCode::Char;
    text.text = "missing";
    assert(host.dispatchKey(text));
    press(host, ExKeyCode::Return);
    assert(calls == 1 && dialog.isOpen() && !find<ExLabel>(win, "fileMessage")->getText().empty());
    press(host, ExKeyCode::Char, ExModCtrl, U'u');
    text.text = sample;
    assert(host.dispatchKey(text) && location->getText() == sample);
    press(host, ExKeyCode::Return);
    assert(calls == 2 && path == sample);

    assert(dialog.start(true, ExPath::join(folder, "한 글|파일"), done));
    press(host, ExKeyCode::Return);
    assert(calls == 2 && dialog.isOpen() && find<ExXmlButton>(win, "fileSubmit")->getText() == "덮어쓰기");
    press(host, ExKeyCode::Return);
    assert(calls == 3 && path == sample && lastResult == Result::Overwrite);
    assert(dialog.start(true, ExPath::join(folder, "README"), done, ""));
    press(host, ExKeyCode::Return);
    assert(calls == 4 && path == ExPath::join(folder, "README") && !exFileExists(path) && lastResult == Result::Select);

    assert(dialog.start(false, folder, done));
    press(host, ExKeyCode::Escape);
    assert(calls == 5 && path.empty() && !ExDialog::active(win));
    assert(dialog.start(false, folder, done));
    dialog.cancel();
    assert(calls == 5 && !dialog.isOpen() && !ExDialog::active(win));

    // A failed initial directory must not silently save in the working directory.
    assert(dialog.start(true, ExPath::join(folder, "missing/file.xml"), done));
    press(host, ExKeyCode::Return);
    assert(dialog.isOpen() && calls == 5);
    dialog.cancel();

    // The first completion may immediately open a second dialog.
    assert(dialog.start(false, sample, [&](Result result, const std::string& file) {
        done(result, file);
        assert(dialog.start(false, folder, done));
    }));
    press(host, ExKeyCode::Return);
    assert(calls == 6 && path == sample && dialog.isOpen());
    host.close();
    assert(!dialog.isOpen() && calls == 6);
    std::puts("filedlg_test: ok");
    return host.finish(EXIT_SUCCESS);
}
