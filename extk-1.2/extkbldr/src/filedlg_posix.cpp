/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "filedlg.h"

#ifndef WIN32

#include "workfiles.h"
#include "worklist.h"
#include <explat.h>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <utility>

namespace {

namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

using namespace EditorStyle;

template <typename T>
T* control(ExPanel* panel, const char* id) {
    auto* widget = chrome(T::create(panel));
    widget->setId(id);
    widget->setFg(cText);
    widget->setRadius(2);
    return widget;
}

} // namespace

struct FileDialog::Impl {
    ExDialog* layer = nullptr;
    ExPanel* panel = nullptr;
    ExLabel* title = nullptr;
    ExXmlButton* up = nullptr;
    ExTextField* location = nullptr;
    WorkList* files = nullptr;
    ExLabel* caption = nullptr;
    ExTextField* name = nullptr;
    ExLabel* message = nullptr;
    ExXmlButton* submit = nullptr;
    ExXmlButton* cancel = nullptr;

    std::vector<WorkEntry> entries;
    std::string directory;
    std::string extension;
    std::string overwrite;
    std::string chosen;
    Clock::time_point lastClick;
    bool saving = false;
    int32 fontOffset = 0;
    Done done;

    void build(ExWindow* window);
    void layout(int32 w, int32 h);
    void notify(const std::string& text, bool error = false);
    void browse(const std::string& path);
    void select(int32 index);
    void submitName();
    void choose(std::string path);
    void complete(bool accepted);
};

void FileDialog::Impl::build(ExWindow* window) {
    layer = ExDialog::createBackdrop(window, 0x88000000U);
    if (!layer) return;
    panel = ExPanel::create(layer);
    panel->setBg(cPanel);
    panel->setBorderWidth(1);
    panel->setBorderColor(0xFF555555U);
    title = control<ExLabel>(panel, "fileTitle");
    title->setText(saving ? "다른 이름으로 저장" : "파일 열기");
    title->setFontSize(16);
    title->setFg(0xFFFFFFFFU);
    up = control<ExXmlButton>(panel, "fileUp");
    up->setBg(cButton);
    up->setText("상위 폴더");
    up->on(ExEvent::Click, [this](ExBasic&, int32) { browse(std::string(ExPath::dirName(directory))); });
    location = control<ExTextField>(panel, "fileLocation");
    location->setBg(cField);
    files = control<WorkList>(panel, "fileList");
    files->setBg(cDesign);
    files->setItemHeight(26);
    files->on(ExEvent::Change, [this](ExBasic&, int32 index) { select(index); });
    files->on(ExEvent::Click, [this](ExBasic&, int32 index) {
        if (index < 0 || static_cast<size_t>(index) >= entries.size()) return;
        const auto& entry = entries[static_cast<size_t>(index)];
        if (entry.directory) {
            browse(entry.path);
            return;
        }
        const auto now = Clock::now();
        const bool activate = now - lastClick < std::chrono::milliseconds(450);
        select(index);
        lastClick = now;
        if (activate) choose(entry.path);
    });
    caption = control<ExLabel>(panel, "fileCaption");
    caption->setText("파일 이름");
    name = control<ExTextField>(panel, "fileName");
    name->setBg(cField);
    name->setPlaceholder("이름 또는 전체 경로");
    message = control<ExLabel>(panel, "fileMessage");
    message->setFontSize(12);
    submit = control<ExXmlButton>(panel, "fileSubmit");
    submit->setBg(cAccent);
    submit->setFg(0xFFFFFFFFU);
    submit->on(ExEvent::Click, [this](ExBasic&, int32) { submitName(); });
    cancel = control<ExXmlButton>(panel, "fileCancel");
    cancel->setText("취소");
    cancel->setBg(cButton);
    cancel->on(ExEvent::Click, [this](ExBasic&, int32) { layer->reject(); });
    shiftFonts(panel, fontOffset);
    layout(window->area.w, window->area.h);
}

void FileDialog::Impl::layout(int32 w, int32 h) {
    layer->setArea(ExRect(0, 0, w, h));
    const int32 pw = std::min(680, std::max(220, w - 24));
    const int32 ph = std::min(500, std::max(216, h - 24));
    panel->setGeometry((w - pw) / 2, (h - ph) / 2, pw, ph);
    title->setGeometry(12, 6, pw - 24, 32);
    up->setGeometry(16, 44, 80, 28);
    location->setGeometry(104, 44, pw - 120, 28);
    files->setGeometry(16, 82, pw - 32, ph - 186);
    caption->setGeometry(12, ph - 94, 74, 28);
    name->setGeometry(88, ph - 94, pw - 104, 28);
    message->setGeometry(12, ph - 62, pw - 24, 18);
    submit->setGeometry(pw - 208, ph - 40, 92, 28);
    cancel->setGeometry(pw - 108, ph - 40, 92, 28);
}

void FileDialog::Impl::notify(const std::string& text, bool error) {
    overwrite.clear();
    submit->setText(saving ? "저장" : "열기");
    message->setText(text);
    message->setFg(error ? cError : cDim);
}

void FileDialog::Impl::browse(const std::string& path) {
    const std::string target = ExPath::absolute(path);
    std::vector<WorkEntry> next;
    std::string error;
    if (!listWorkFiles(target, next, error)) {
        notify(error, true);
        return;
    }
    directory = target;
    entries = std::move(next);
    lastClick = {};
    files->populateFiles(entries);
    location->setText(directory);
    location->setPlaceholder(directory);
    up->setEnabled(directory != "/");
    if (!saving) name->setText("");
    if (!error.empty()) notify(error, true);
    else notify(entries.empty() ? "빈 폴더입니다." : "Ctrl+L  경로 입력     Alt+↑  상위 폴더");
}

void FileDialog::Impl::select(int32 index) {
    if (index < 0 || static_cast<size_t>(index) >= entries.size()) return;
    const auto& entry = entries[static_cast<size_t>(index)];
    lastClick = {};
    if (!entry.directory) name->setText(entry.name);
    else if (!saving) name->setText("");
    notify(entry.directory ? "Enter 키로 폴더를 엽니다." : "");
}

void FileDialog::Impl::submitName() {
    if (!location->getText().empty() && location->getText() != directory) {
        choose(location->getText());
    } else if (name->getText().empty() && files->getSelected() >= 0) {
        choose(entries[static_cast<size_t>(files->getSelected())].path);
    } else {
        choose(name->getText());
    }
}

void FileDialog::Impl::choose(std::string path) {
    if (path.empty() || !isWorkText(path)) {
        notify("파일 이름을 입력하거나 항목을 선택하세요.", true);
        return;
    }
    path = ExPath::join(directory, path);
    std::error_code ec;
    if (fs::is_directory(path, ec)) {
        browse(path);
        return;
    }
    if (saving && !extension.empty() && ExPath::baseName(path).find('.') == std::string_view::npos) {
        path += "." + extension;
    }
    const auto type = fs::status(path, ec);
    if (type.type() == fs::file_type::not_found) {
        overwrite.clear();
        if (!saving) {
            notify("파일을 찾을 수 없습니다.", true);
            return;
        }
        if (!fs::is_directory(ExPath::dirName(path), ec) || fs::is_symlink(fs::symlink_status(path, ec))) {
            notify("저장 경로를 확인하세요.", true);
            return;
        }
    } else if (!fs::is_regular_file(type)) {
        notify("일반 파일을 선택하세요.", true);
        return;
    } else if (saving && overwrite != path) {
        notify("같은 이름의 파일이 있습니다. 덮어쓰려면 한 번 더 확인하세요.", true);
        overwrite = path;
        submit->setText("덮어쓰기");
        return;
    }
    chosen = path;
    layer->accept();
}

void FileDialog::Impl::complete(bool accepted) {
    auto* dialog = std::exchange(layer, nullptr);
    auto callback = std::move(done);
    const std::string path = std::exchange(chosen, {});
    const Result result = !accepted || path.empty() ? Result::Cancel :
                          saving && overwrite == path ? Result::Overwrite : Result::Select;
    entries.clear();
    if (dialog->getFlags(Ex_Destroyed)) return; // the host is closing
    dialog->destroy();
    // A completion may reopen the dialog or destroy the editor.
    if (callback) callback(result, path);
}

FileDialog::FileDialog(ExHost& h) : host(h), impl(std::make_unique<Impl>()) {}

FileDialog::~FileDialog() {
    cancel();
}

bool FileDialog::available() const {
    return host.window() != nullptr;
}

bool FileDialog::isOpen() const noexcept {
    return impl->layer != nullptr;
}

void FileDialog::setFontOffset(int32 offset) {
    if (isOpen()) shiftFonts(impl->panel, offset - impl->fontOffset);
    impl->fontOffset = offset;
}

void FileDialog::cancel() {
    if (!isOpen()) return;
    impl->done = {};
    impl->layer->setVisible(false);
}

bool FileDialog::start(bool save, const std::string& initial, Done done, const std::string& defaultExtension) {
    if (!available() || isOpen() || !isWorkText(initial)) return false;
    impl->saving = save;
    impl->extension = defaultExtension;
    impl->build(host.window());
    if (!impl->layer) return false;
    std::error_code ec;
    const bool dir = fs::is_directory(initial, ec);
    // Keep the requested parent even if it cannot be listed. A failed lookup
    // must never redirect a save to a file in the working directory.
    std::string cwd(".");
    (void)ExPath::currentDirectory(cwd);
    impl->directory = ExPath::join(cwd, dir ? std::string_view(initial) : ExPath::dirName(initial));
    impl->location->setText(impl->directory);
    impl->browse(impl->directory);
    impl->name->setText(dir ? std::string() : std::string(ExPath::baseName(initial)));
    impl->done = std::move(done);
    if (impl->layer->openInline(impl->name, [this](bool accepted) { impl->complete(accepted); })) return true;
    impl->done = {};
    impl->complete(false);
    return false;
}

bool FileDialog::key(const ExKey& k) {
    if (!isOpen() || !impl->layer->isActive()) return false;
    auto* win = host.window();
    auto* focus = win->getFocused();
    if (!impl->overwrite.empty() &&
        (k.code == ExKeyCode::Char || k.code == ExKeyCode::BackSpace || k.code == ExKeyCode::Delete)) {
        impl->notify("");
    }
    if (k.code == ExKeyCode::Escape) {
        impl->layer->reject();
    } else if (k.code == ExKeyCode::Up && (k.mods & ExModAlt)) {
        impl->browse(std::string(ExPath::dirName(impl->directory)));
    } else if (k.code == ExKeyCode::Char && (k.mods & ExModCtrl) && k.ch == U'l') {
        impl->location->setText("");
        win->giveFocus(impl->location);
    } else if (k.code == ExKeyCode::Char && (k.mods & ExModCtrl) && k.ch == U'u' &&
               (focus == impl->location || focus == impl->name)) {
        static_cast<ExTextField*>(focus)->setText("");
    } else if (k.code == ExKeyCode::Return) {
        if (focus == impl->location) impl->choose(impl->location->getText());
        else if (focus == impl->name) impl->submitName();
        else if (focus == impl->files && impl->files->getSelected() >= 0) {
            impl->choose(impl->entries[static_cast<size_t>(impl->files->getSelected())].path);
        } else return false;
    } else if (k.code == ExKeyCode::Down && (focus == impl->name || focus == impl->location)) {
        win->giveFocus(impl->files);
        return false; // let ExHost deliver the same Down key to the list
    } else {
        return false;
    }
    return true;
}

bool FileDialog::button(int b, int32 x, int32 y) {
    if (!isOpen() || !impl->layer->isActive() || (b != 4 && b != 5)) return false;
    if (impl->files->getRect().contain(x, y)) {
        const int32 rows = b == 4 ? -3 : 3;
        impl->files->scrollTo(impl->files->getScroll() + impl->files->getItemHeight() * rows);
    }
    return true;
}

void FileDialog::resize(int32 w, int32 h) {
    if (isOpen()) impl->layout(w, h);
}

#endif // !WIN32
