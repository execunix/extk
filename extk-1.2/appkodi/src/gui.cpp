/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "gui.h"
#include "windows.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>

namespace {

constexpr uint32 kRgbMask = 0xFFFFFFU;

bool paletteRgb(const std::string& token, uint32& rgb) {
    uint32 color;
    if (token.size() != 7U || token.front() != '#' || !etParseColor(token, color)) {
        return false;
    }
    rgb = color & kRgbMask;
    return true;
}

} // namespace

// GuiWindow
//
GuiWindow::GuiWindow(App& a, WinId id, const char* skinFile) noexcept
    : app(a), wid(id), skin(skinFile) {
}

bool GuiWindow::load(const std::string& skinDir, ExWidget* parent, std::string& report) {
    const std::string path = etJoinPath(skinDir, skin);
    const bool ok = doc.load(path, parent);
    report = doc.report();
    if (!ok) {
        return false;
    }
    doc.screen()->setVisible(false);
    bindNavigation();
    onInit();
    return true;
}

void GuiWindow::show(bool on) {
    if (doc.screen() != nullptr) {
        if (navBack != nullptr) navBack->setVisible(on && app.canGoBack());
        doc.screen()->setVisible(on);
    }
}

bool GuiWindow::isShown() const {
    return doc.screen() != nullptr && doc.screen()->getVisible();
}

void GuiWindow::bind(const char* id, EtEvent event, const char* handler, EtWidget::Handler fn) {
    EtWidget* widget = doc.find(id);
    if (widget == nullptr || widget->getHandlerName(event) != handler) {
        missing.push_back(std::string(id) + "." + etEventAttr(event) + "=\"" + handler + "\"");
    } else {
        widget->on(event, std::move(fn));
    }
}

void GuiWindow::bindNavigation() {
    // Existing custom layouts can omit header navigation. If one button is present,
    // validate both, including their handlers, before enabling the screen.
    if (doc.find("btnNavHome") == nullptr && doc.find("btnNavBack") == nullptr) return;
    navHome = req<EtXmlButton>("btnNavHome");
    navBack = req<EtXmlButton>("btnNavBack");
    bind("btnNavHome", EtEvent::Click, "navHomeClicked", [this](EtWidget&, int32) { app.goHome(); });
    bind("btnNavBack", EtEvent::Click, "navBackClicked", [this](EtWidget&, int32) { app.back(); });
}

void GuiWindow::prepareNavigation() {
    if (EtRes::get().hasFont("navIcons")) return;
    // For deployed skins without the optional icon font, use standard text labels.
    const auto fallback = [](EtXmlButton* button, const char* text) {
        if (button == nullptr || button->getFont() != "navIcons") return;
        button->setFont("bold");
        button->setFontSize(18);
        button->setText(text);
    };
    fallback(navHome, "홈");
    fallback(navBack, "←");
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

std::string fit(const EtWidget* w, const std::string& text, int32 width) {
    if (width <= 0) {
        width = w->getW() - 2 * w->getBorderWidth();
    }
    cr_font_face_t* face = EtRes::get().font(w->getFont());
    if (face == nullptr || width <= 0 || text.empty()) {
        return text;
    }
    cr_t* cr = measureContext();
    cr_set_font_face(cr, face);
    cr_set_font_size(cr, static_cast<float64>((w->getFontSize() > 0) ? w->getFontSize() : EtTheme::get().fontSize));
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

std::string items(const EtListBox* list, const std::vector<std::string>& rows) {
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

void setText(EtLabel* label, const std::string& text) {
    const std::string t = fit(label, text);
    if (label->getText() != t) {
        label->setText(t);
    }
}

bool listKey(EtListBox* list, const EtKey& key) {
    const int32 n = list->getItemCount();
    if (n <= 0) {
        return false;
    }
    const int32 rh = std::max(1, list->getItemHeight());
    const int32 page = std::max(1, list->getH() / rh - 1);
    int32 sel = list->getSelected();
    switch (key.code) {
        case EtKeyCode::Up: sel = (sel <= 0) ? n - 1 : sel - 1; break; // wraps like Kodi lists
        case EtKeyCode::Down: sel = (sel < 0 || sel >= n - 1) ? 0 : sel + 1; break;
        case EtKeyCode::PageUp: sel = std::max(0, sel - page); break;
        case EtKeyCode::PageDown: sel = std::min(n - 1, sel + page); break;
        case EtKeyCode::Home: sel = 0; break;
        case EtKeyCode::End: sel = n - 1; break;
        default: return false;
    }
    if (sel != list->getSelected()) {
        list->setSelected(sel);
        list->emit(EtEvent::Change, sel);
    }
    return true;
}

void listWheel(EtListBox* list, int32 rows) {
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

bool isKey(const EtKey& key, char c) {
    if (key.code != EtKeyCode::Char || (key.mods & (EtModCtrl | EtModAlt)) != 0U) {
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
App::App(EtHost& h) noexcept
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

bool App::loadDayPalette(const std::string& dir, std::string& err) {
    const std::string path = etJoinPath(dir, "day.palette");
    std::error_code ec;
    dayPalette.clear();
    if (!std::filesystem::exists(path, ec) && !ec) {
        return true; // custom skins can omit Day and keep their authored appearance
    }
    std::ifstream input(path);
    if (!input) {
        err = "cannot read Day palette " + path;
        return false;
    }
    size_t lineNo = 0;
    for (std::string line; std::getline(input, line);) {
        ++lineNo;
        const size_t comment = line.find(';');
        if (comment != std::string::npos) line.resize(comment);
        std::istringstream words(line);
        std::string from, to, extra;
        if (!(words >> from)) continue;
        uint32 night, day;
        if (!(words >> to) || (words >> extra) || !paletteRgb(from, night) || !paletteRgb(to, day)) {
            err = path + ":" + std::to_string(lineNo) + ": expected #RRGGBB #RRGGBB (Night, Day)";
            return false;
        }
        if (!dayPalette.emplace(night, day).second) {
            err = path + ":" + std::to_string(lineNo) + ": duplicate Night swatch " + from;
            return false;
        }
    }
    if (input.bad() || dayPalette.empty()) {
        err = "cannot read any Day swatches from " + path;
        return false;
    }
    return true;
}

uint32 App::themeColor(uint32 nightColor) const {
    // Zero is libextk's sentinel for a widget that inherits the theme default.
    if (settings.theme == SkinTheme::Day && nightColor != 0U) {
        const auto it = dayPalette.find(nightColor & kRgbMask);
        if (it != dayPalette.end()) return (nightColor & ~kRgbMask) | it->second;
    }
    return nightColor;
}

void App::captureSkinColors(EtWidget& widget) {
    skinColors.push_back({&widget, widget.getBg(), widget.getFg(), widget.getBorderColor()});
    for (ExWidget* child = widget.getChildHead(); child != nullptr; child = child->getBroNext()) {
        if (ExIsBase<EtWidget>(child)) captureSkinColors(*static_cast<EtWidget*>(child));
    }
}

void App::applyTheme() {
    EtTheme::get() = {
        themeColor(0xFFE0E6EBU), themeColor(0xFF8B949EU), themeColor(0xFFB6EF62U),
        themeColor(0xFF182116U), themeColor(0xFF252C35U), themeColor(0xFF3D4752U), 18, 6
    };
    host.setBackdrop(themeColor(0xFF16191DU));

    // Recolor the existing screen trees, not the documents or shared image resources.
    // Keep the authored baseline so repeated switches cannot accumulate palette changes.
    for (const SkinColors& original : skinColors) {
        EtWidget& widget = *original.widget;
        const uint32 bg = themeColor(original.bg);
        const uint32 fg = themeColor(original.fg);
        const uint32 border = themeColor(original.border);
        if (widget.getBg() != bg) widget.setBg(bg);
        if (widget.getFg() != fg) widget.setFg(fg);
        if (widget.getBorderColor() != border) widget.setBorderColor(border);
    }
    toast->setBg(themeColor(0xF0252C34U));
    toast->setBorderColor(EtTheme::get().accent);
    toastMsg->setFg(themeColor(0xFFBCC8D2U));

    // Controls using theme defaults (and uncovered backdrop) also need repainting.
    ExWindow* window = host.window();
    (void)window->damage(window->getBox());
}

bool App::loadSkin(const std::string& dir, std::string& err) {
    skinDir = dir;
    if (!loadDayPalette(dir, err)) return false;
    windows[static_cast<int>(WinId::Home)].reset(new HomeWindow(*this));
    windows[static_cast<int>(WinId::Media)].reset(new MediaWindow(*this));
    windows[static_cast<int>(WinId::NowPlaying)].reset(new NowPlayingWindow(*this));
    windows[static_cast<int>(WinId::Slideshow)].reset(new SlideshowWindow(*this));
    windows[static_cast<int>(WinId::Settings)].reset(new SettingsWindow(*this));

    // Each document reloads the shared resources (EtDoc::build clears EtRes), so every
    // skin file declares the same fonts; dynamic images are registered after this loop.
    err.clear();
    for (auto& w : windows) {
        std::string report;
        if (!w->load(skinDir, host.window(), report)) {
            err += "\nskin error: " + etJoinPath(skinDir, w->skinFile()) + "\n" + report;
            continue;
        }
        if (!report.empty()) {
            fputs(report.c_str(), stderr);
        }
        if (!w->missing.empty()) {
            err += "\nskin " + etJoinPath(skinDir, w->skinFile()) + " lacks:";
            for (const std::string& m : w->missing) {
                err += "\n  " + m;
            }
        }
    }
    if (err.empty()) {
        return true;
    }
    err.erase(0, 1); // first report needs no leading newline
    return false;
}

bool App::checkSkin(const std::string& dir, std::string& err) {
    return loadSkin(dir, err);
}

bool App::init(const std::string& dir, const std::string& configFile, bool dryRun, std::string& err) {
    if (!loadSkin(dir, err)) {
        return false;
    }
    std::string configError;
    if (!settings.load(configFile) && !dryRun) {
        (void)settings.save(configError); // first run: make the defaults available for editing
    }
    displayedSettings = settings;
    for (auto& w : windows) {
        if (hasDayTheme()) captureSkinColors(*w->doc.screen());
        w->prepareNavigation();
        w->onReady();
    }

    // notification toast, above every window (Kodi: top right)
    toast = EtPanel::create(host.window());
    const int32 screenW = windows[static_cast<int>(WinId::Home)]->doc.screen()->getW();
    toast->setGeometry(screenW - 440, 24, 416, 84);
    toast->setBorderWidth(2);
    toast->setRadius(10);
    toastTitle = EtLabel::create(toast);
    toastTitle->setGeometry(20, 10, 376, 34);
    toastTitle->setFont("bold");
    toastTitle->setFontSize(18);
    toastMsg = EtLabel::create(toast);
    toastMsg->setGeometry(20, 44, 376, 28);
    toastMsg->setFontSize(15);
    toast->setVisible(false);
    applyTheme();

    player.setup(&settings, host.displayName());
    player.setDryRun(dryRun);
    if (!player.onChanged.bind<Player, const void>([this](Player*, const void*) { dispatchPlayer(); }) ||
        !player.onError.bind<Player, const std::string>([this](Player*, const std::string* msg) {
            notify("재생 오류", *msg);
        })) {
        err = "Cannot bind player callbacks";
        return false;
    }

    tickTimer.init(exWatchDisp, this, &App::onTickTimer);
    toastTimer.init(exWatchDisp, this, &App::onToastTimer);
    tickTimer.start(500U, 500U);

    activate(WinId::Home);
    dispatchPlayer();
    if (!configError.empty()) {
        notify("설정을 저장하지 못했습니다", configError);
    }
    return true;
}

uint32 App::hostKey(EtHost*, EtHostKey* offer) {
    offer->consumed = onKey(offer->key);
    return Ex_Continue;
}

uint32 App::hostButton(EtHost*, EtHostButton* event) {
    (void)onButton(event->button, event->x, event->y);
    return Ex_Continue;
}

uint32 App::hostClose(EtHost*, EtHostClose* request) {
    shutdown();
    request->allow = true;
    return Ex_Continue;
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

void App::goHome() {
    activate(WinId::Home); // unwind to the root, running the current view's deactivation
}

void App::back() {
    if (!canGoBack()) {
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

bool App::onKey(const EtKey& key) {
    GuiWindow* w = windows[static_cast<int>(active())].get();
    if (w->onKey(key)) {
        return true;
    }
    // global key map (Kodi keyboard.xml defaults)
    if (key.code == EtKeyCode::Escape || key.code == EtKeyCode::BackSpace) {
        back();
        return true;
    }
    if (key.code == EtKeyCode::Tab) { // Kodi: fullscreen/visualisation of what plays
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
        EtKey escape;
        escape.code = EtKeyCode::Escape;
        if (!w->onKey(escape)) back();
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
    if (settingsChanged()) {
        notify("음량 " + std::to_string(v), player.active() ? "다음 곡부터 적용됩니다" : "");
    }
}

bool App::settingsChanged() {
    const SettingsChange change = {
        settings.player != displayedSettings.player || settings.customCommand != displayedSettings.customCommand,
        settings.volume != displayedSettings.volume,
        settings.slideshowSec != displayedSettings.slideshowSec,
        settings.showHidden != displayedSettings.showHidden,
        settings.repeat != displayedSettings.repeat || settings.shuffle != displayedSettings.shuffle,
        settings.sort != displayedSettings.sort,
        !std::equal(std::begin(settings.sources), std::end(settings.sources), std::begin(displayedSettings.sources)),
        settings.theme != displayedSettings.theme
    };
    displayedSettings = settings;
    if (change.theme) applyTheme();
    player.settingsChanged();
    std::string err;
    const bool saved = settings.save(err);
    if (!saved) {
        notify("설정을 저장하지 못했습니다", err);
    }
    for (auto& w : windows) {
        w->onSettingsChanged(change);
    }
    return saved;
}

void App::reloadLibrary() {
    imageFiles.clear(); // re-read bytes even when a cover kept the same file name
    home().invalidate();
    media().invalidate();
    dispatchPlayer();
    notify("라이브러리", "미디어 목록을 다시 읽습니다");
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
    if (!EtRes::get().loadImage(id, file, err)) {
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
    std::error_code ec;
    (void)std::filesystem::create_directories(dir, ec);
    if (ec) {
        err = "cannot create snapshot directory " + dir + ": " + ec.message();
        return false;
    }
    const auto capture = [this, &dir, &err](WinId window, const char* name) {
        if (active() != window) {
            err = std::string("cannot capture ") + name + ": expected screen is not active";
            return false;
        }
        toastTimer.stop();
        toast->setVisible(false); // notifications of the previous step
        const std::string path = etJoinPath(dir, name);
        if (!render(path)) {
            err = "cannot write " + path;
            return false;
        }
        printf("wrote %s\n", path.c_str());
        return true;
    };

    activate(WinId::Home);
    if (!capture(WinId::Home, "home.png")) return false;

    media().open(MediaKind::Music);
    if (!media().selectFirstFile()) {
        err = "cannot capture media.png or nowplaying.png: snapshot needs a music file in source.music";
        return false;
    }
    if (!capture(WinId::Media, "media.png")) return false;
    media().playSelected();
    if (!player.active()) {
        err = "cannot capture nowplaying.png: the selected music file did not enter playback";
        return false;
    }
    activate(WinId::NowPlaying);
    if (!capture(WinId::NowPlaying, "nowplaying.png")) return false;
    activate(WinId::Home);
    if (!capture(WinId::Home, "home-playing.png")) return false;

    media().open(MediaKind::Pictures);
    if (!media().selectFirstFile()) {
        err = "cannot capture slideshow.png: snapshot needs a picture in source.pictures";
        return false;
    }
    if (!capture(WinId::Media, "pictures.png")) return false;
    media().playSelected();
    if (active() != WinId::Slideshow || !slideshow().hasLoadedPicture()) {
        err = "cannot capture slideshow.png: the selected file must be a readable PNG, baseline JPEG or BMP";
        return false;
    }
    if (!capture(WinId::Slideshow, "slideshow.png")) return false;
    activate(WinId::Settings);
    return capture(WinId::Settings, "settings.png");
}
