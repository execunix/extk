/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "gui.h"
#include "windows.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <functional>

#include <sys/stat.h>

// GuiWindow
//
GuiWindow::GuiWindow(App& a, WinId id, const char* skinFile) noexcept
    : app(a), wid(id), skin(skinFile) {
}

bool GuiWindow::load(const std::string& skinDir, ExWidget* parent, std::string& report) {
    const std::string path = exuiJoinPath(skinDir, skin);
    const bool ok = doc.load(path, parent);
    report = doc.report();
    if (!ok) {
        return false;
    }
    doc.screen()->setVisible(false);
    onInit();
    return true;
}

void GuiWindow::show(bool on) {
    if (doc.screen() != nullptr) {
        doc.screen()->setVisible(on);
    }
}

bool GuiWindow::isShown() const {
    return doc.screen() != nullptr && doc.screen()->getVisible();
}

void GuiWindow::bind(const char* handler, ExUiWidget::Handler fn) {
    if (doc.bind(handler, std::move(fn)) == 0) {
        missing.push_back(std::string("handler ") + handler);
    }
}

// Gui helpers
//
namespace Gui {

namespace {

cr_t* measureContext() {
    static cr_surface_t* surface = nullptr;
    static cr_t* cr = nullptr;
    if (cr == nullptr) {
        surface = cr_image_surface_create(CR_FORMAT_ARGB32, 1, 1);
        cr = cr_create(surface);
    }
    return cr;
}

size_t prevCodepoint(const std::string& s, size_t end) {
    size_t i = end;
    while (i > 0U) {
        --i;
        if ((static_cast<unsigned char>(s[i]) & 0xC0U) != 0x80U) {
            break;
        }
    }
    return i;
}

} // namespace

std::string fit(const ExUiWidget* w, const std::string& text, int32 width) {
    if (width <= 0) {
        width = w->getW() - 2 * w->getBorderWidth();
    }
    cr_font_face_t* face = ExUiRes::get().font(w->getFont());
    if (face == nullptr || width <= 0 || text.empty()) {
        return text;
    }
    cr_t* cr = measureContext();
    cr_set_font_face(cr, face);
    cr_set_font_size(cr, static_cast<float64>((w->getFontSize() > 0) ? w->getFontSize() : ExUiTheme::get().fontSize));
    cr_text_extents_t te;
    cr_text_extents(cr, text.c_str(), &te);
    if (te.x_advance <= width) {
        return text;
    }
    static const std::string ell = "…";
    size_t end = text.size();
    while (end > 0U) {
        end = prevCodepoint(text, end);
        const std::string t = text.substr(0, end) + ell;
        cr_text_extents(cr, t.c_str(), &te);
        if (te.x_advance <= width) {
            return t;
        }
    }
    return ell;
}

std::string items(const ExUiListBox* list, const std::vector<std::string>& rows) {
    const int32 width = list->getW() - 2 * list->getBorderWidth() - 28; // row padding + scroll bar
    std::string out;
    for (size_t i = 0; i < rows.size(); ++i) {
        std::string r = rows[i];
        std::replace(r.begin(), r.end(), '|', '/'); // '|' separates the rows
        if (i > 0U) {
            out += '|';
        }
        out += fit(list, r, width);
    }
    return out;
}

void setText(ExUiLabel* label, const std::string& text) {
    const std::string t = fit(label, text);
    if (label->getText() != t) {
        label->setText(t);
    }
}

bool listKey(ExUiListBox* list, const ExUiKey& key) {
    const int32 n = list->getItemCount();
    if (n <= 0) {
        return false;
    }
    const int32 rh = std::max(1, list->getItemHeight());
    const int32 page = std::max(1, list->getH() / rh - 1);
    int32 sel = list->getSelected();
    switch (key.code) {
        case ExUiKeyCode::Up: sel = (sel <= 0) ? n - 1 : sel - 1; break; // wraps like Kodi lists
        case ExUiKeyCode::Down: sel = (sel < 0 || sel >= n - 1) ? 0 : sel + 1; break;
        case ExUiKeyCode::PageUp: sel = std::max(0, sel - page); break;
        case ExUiKeyCode::PageDown: sel = std::min(n - 1, sel + page); break;
        case ExUiKeyCode::Home: sel = 0; break;
        case ExUiKeyCode::End: sel = n - 1; break;
        default: return false;
    }
    if (sel != list->getSelected()) {
        list->setSelected(sel);
        list->emit(ExUiEvent::Change, sel);
    }
    return true;
}

void listWheel(ExUiListBox* list, int32 rows) {
    list->scrollTo(list->getScroll() + rows * std::max(1, list->getItemHeight()));
}

std::string entryRow(const MediaEntry& e) {
    switch (e.type) {
        case EntryType::Parent: return "..";
        case EntryType::Source: return "▤  " + e.name;
        case EntryType::Folder: return e.name + "/";
        default: return e.name;
    }
}

const char* entryGlyph(EntryType t) {
    switch (t) {
        case EntryType::Video: return "▶";
        case EntryType::Music: return "♪";
        case EntryType::Picture: return "■";
        case EntryType::Parent: return "↑";
        case EntryType::Source:
        case EntryType::Folder: return "▤";
        default: return "●";
    }
}

bool isKey(const ExUiKey& key, char c) {
    if (key.code != ExUiKeyCode::Char || (key.mods & (ExUiModCtrl | ExUiModAlt)) != 0U) {
        return false;
    }
    if (!key.text.empty()) {
        return key.text.size() == 1U && (key.text[0] == c || tolower(static_cast<unsigned char>(key.text[0])) == c);
    }
    return key.ch == static_cast<char32_t>(c);
}

} // namespace Gui

// App
//
App::App(ExUiHost& h) noexcept
    : host(h), toast(nullptr), toastTitle(nullptr), toastMsg(nullptr) {
}

App::~App() {
    shutdown();
}

HomeWindow& App::home() { return *static_cast<HomeWindow*>(windows[static_cast<int>(WinId::Home)].get()); }
MediaWindow& App::media() { return *static_cast<MediaWindow*>(windows[static_cast<int>(WinId::Media)].get()); }
NowPlayingWindow& App::nowPlaying() {
    return *static_cast<NowPlayingWindow*>(windows[static_cast<int>(WinId::NowPlaying)].get());
}
SlideshowWindow& App::slideshow() {
    return *static_cast<SlideshowWindow*>(windows[static_cast<int>(WinId::Slideshow)].get());
}
SettingsWindow& App::settingsWin() {
    return *static_cast<SettingsWindow*>(windows[static_cast<int>(WinId::Settings)].get());
}

bool App::init(const std::string& dir, const std::string& configFile, bool dryRun, std::string& err) {
    skinDir = dir;
    if (!settings.load(configFile)) {
        std::string e;
        (void)settings.save(e); // first run: write the defaults so they can be edited
    }

    // Kodi Estuary-like theme: dark blue surfaces, light blue accent
    ExUiTheme& th = ExUiTheme::get();
    th.text = 0xFFF2F5F8U;
    th.textDim = 0xFF5D6B78U;
    th.accent = 0xFF12A0D7U;
    th.accentText = 0xFFFFFFFFU;
    th.surface = 0xFF1C2A37U;
    th.border = 0xFF2E3F4EU;
    th.fontSize = 18;
    th.radius = 6;
    host.setBackdrop(0xFF0B1118U);

    windows[static_cast<int>(WinId::Home)].reset(new HomeWindow(*this));
    windows[static_cast<int>(WinId::Media)].reset(new MediaWindow(*this));
    windows[static_cast<int>(WinId::NowPlaying)].reset(new NowPlayingWindow(*this));
    windows[static_cast<int>(WinId::Slideshow)].reset(new SlideshowWindow(*this));
    windows[static_cast<int>(WinId::Settings)].reset(new SettingsWindow(*this));

    // Each document reloads the shared resources (ExUiDoc::build clears ExUiRes), so every
    // skin file declares the same fonts; dynamic images are registered after this loop.
    ExWindow* win = host.window();
    for (auto& w : windows) {
        std::string report;
        if (!w->load(skinDir, win, report)) {
            err = std::string("skin error: ") + w->skinFile() + "\n" + report;
            return false;
        }
        if (!report.empty()) {
            fputs(report.c_str(), stderr);
        }
        if (!w->missing.empty()) {
            err = std::string("skin ") + w->skinFile() + " lacks:";
            for (const std::string& m : w->missing) {
                err += "\n  " + m;
            }
            return false;
        }
    }

    // notification toast, above every window (Kodi: top right)
    toast = ExUiPanel::create(win);
    const int32 screenW = windows[static_cast<int>(WinId::Home)]->doc.screen()->getW();
    toast->setGeometry(screenW - 440, 24, 416, 84);
    toast->setBg(0xF01C2A37U);
    toast->setBorderColor(0xFF12A0D7U);
    toast->setBorderWidth(2);
    toast->setRadius(10);
    toastTitle = ExUiLabel::create(toast);
    toastTitle->setGeometry(20, 10, 376, 34);
    toastTitle->setFont("bold");
    toastTitle->setFontSize(18);
    toastMsg = ExUiLabel::create(toast);
    toastMsg->setGeometry(20, 44, 376, 28);
    toastMsg->setFontSize(15);
    toastMsg->setFg(0xFFA9B8C6U);
    toast->setVisible(false);

    player.setup(&settings, host.displayName());
    player.setDryRun(dryRun);
    player.onChanged = [this]() { dispatchPlayer(); };
    player.onError = [this](const std::string& msg) { notify("재생 오류", msg); };

    tickTimer.init(exWatchDisp, this, &App::onTickTimer);
    toastTimer.init(exWatchDisp, this, &App::onToastTimer);
    tickTimer.start(500U, 500U);

    activate(WinId::Home);
    dispatchPlayer();
    return true;
}

void App::shutdown() {
    tickTimer.stop();
    toastTimer.stop();
    player.shutdown();
}

void App::activate(WinId id) {
    if (!stack.empty() && stack.back() == id) {
        return;
    }
    if (!stack.empty()) {
        GuiWindow* cur = windows[static_cast<int>(stack.back())].get();
        cur->onDeactivate();
        cur->show(false);
    }
    // a window already in the stack: return to it instead of stacking it twice
    auto it = std::find(stack.begin(), stack.end(), id);
    if (it != stack.end()) {
        stack.erase(it, stack.end());
    }
    stack.push_back(id);
    GuiWindow* w = windows[static_cast<int>(id)].get();
    w->onActivate();
    w->show(true);
}

void App::back() {
    if (stack.size() <= 1U) {
        return; // home stays
    }
    GuiWindow* cur = windows[static_cast<int>(stack.back())].get();
    cur->onDeactivate();
    cur->show(false);
    stack.pop_back();
    GuiWindow* w = windows[static_cast<int>(stack.back())].get();
    w->onActivate();
    w->show(true);
}

void App::quit() {
    player.shutdown();
    host.quit(0);
}

bool App::onKey(const ExUiKey& key) {
    GuiWindow* w = windows[static_cast<int>(active())].get();
    if (w->onKey(key)) {
        return true;
    }
    // global key map (Kodi keyboard.xml defaults)
    if (key.code == ExUiKeyCode::Escape || key.code == ExUiKeyCode::BackSpace) {
        back();
        return true;
    }
    if (key.code == ExUiKeyCode::Tab) { // Kodi: fullscreen/visualisation of what plays
        if (player.active() || !player.playlist().empty()) {
            activate(WinId::NowPlaying);
        }
        return true;
    }
    if (Gui::isKey(key, ' ') || Gui::isKey(key, 'p')) {
        player.togglePause();
        return true;
    }
    if (Gui::isKey(key, 'x')) {
        player.stop();
        return true;
    }
    if (Gui::isKey(key, '.')) {
        player.next();
        return true;
    }
    if (Gui::isKey(key, ',')) {
        player.prev();
        return true;
    }
    if (Gui::isKey(key, '+') || Gui::isKey(key, '=')) {
        changeVolume(5);
        return true;
    }
    if (Gui::isKey(key, '-')) {
        changeVolume(-5);
        return true;
    }
    if (Gui::isKey(key, 's')) {
        activate(WinId::Settings);
        return true;
    }
    return false;
}

bool App::onButton(int button, int32 x, int32 y) {
    GuiWindow* w = windows[static_cast<int>(active())].get();
    if (button == 4 || button == 5) {
        return w->onWheel((button == 4) ? -3 : 3);
    }
    if (button == 3) { // right click: back, like Kodi
        back();
        return true;
    }
    return false;
}

void App::changeVolume(int32 delta) {
    const int32 v = std::max(0, std::min(100, settings.volume + delta));
    if (v == settings.volume) {
        return;
    }
    settings.volume = v;
    settingsChanged();
    notify("음량 " + std::to_string(v), player.active() ? "다음 곡부터 적용됩니다" : "");
}

void App::settingsChanged() {
    std::string err;
    if (!settings.save(err)) {
        notify("설정을 저장하지 못했습니다", err);
    }
    for (auto& w : windows) {
        w->onSettingsChanged();
    }
}

void App::notify(const std::string& title, const std::string& msg) {
    if (toast == nullptr) {
        return;
    }
    Gui::setText(toastTitle, title);
    Gui::setText(toastMsg, msg);
    toastTitle->setGeometry(20, msg.empty() ? 25 : 10, 376, 34);
    toast->setVisible(true);
    toastTimer.start(3500U);
}

uint32 App::onToastTimer(ExTimer* timer, ExCbInfo* cbinfo) {
    if (toast != nullptr) {
        toast->setVisible(false);
    }
    return Ex_Continue;
}

uint32 App::onTickTimer(ExTimer* timer, ExCbInfo* cbinfo) {
    windows[static_cast<int>(active())]->onTick();
    return Ex_Continue;
}

void App::dispatchPlayer() {
    for (auto& w : windows) {
        if (w) {
            w->onPlayerChanged();
        }
    }
}

bool App::setImage(const std::string& id, const std::string& file) {
    auto it = imageFiles.find(id);
    if (it != imageFiles.end() && it->second == file) {
        return !file.empty();
    }
    imageFiles[id] = file;
    if (file.empty()) {
        return false;
    }
    std::string err;
    if (!ExUiRes::get().loadImage(id, file, err)) {
        imageFiles[id].clear();
        return false;
    }
    return true;
}

bool App::render(const std::string& file) {
    ExWindow* win = host.window();
    (void)win->render();
    return cr_surface_write_to_png(cr_get_target(win->canvas->cr), file.c_str()) == CR_STATUS_SUCCESS;
}

bool App::snapshot(const std::string& dir, std::string& err) {
    struct Shot { const char* file; std::function<void()> prepare; };
    const std::vector<Shot> shots = {
        { "home.png", [this]() { activate(WinId::Home); } },
        { "media.png", [this]() {
              media().open(MediaKind::Music);
              media().selectFirstFile();
          } },
        { "nowplaying.png", [this]() { media().playSelected(); activate(WinId::NowPlaying); } },
        { "home-playing.png", [this]() { activate(WinId::Home); } },
        { "pictures.png", [this]() {
              media().open(MediaKind::Pictures);
              media().selectFirstFile();
          } },
        { "slideshow.png", [this]() { media().playSelected(); } },
        { "settings.png", [this]() { activate(WinId::Settings); } },
    };
    (void)mkdir(dir.c_str(), 0755); // the parent must exist
    for (const Shot& s : shots) {
        s.prepare();
        toastTimer.stop();
        toast->setVisible(false); // notifications of the previous step
        const std::string path = exuiJoinPath(dir, s.file);
        if (!render(path)) {
            err = "cannot write " + path;
            return false;
        }
        printf("wrote %s\n", path.c_str());
    }
    return true;
}
