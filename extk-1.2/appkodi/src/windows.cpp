/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "windows.h"

#include <algorithm>
#include <ctime>

#include <sys/stat.h>

namespace {

std::string stem(const std::string& name) { // file name without the extension
    const size_t dot = name.find_last_of('.');
    return (dot == std::string::npos || dot == 0U) ? name : name.substr(0, dot);
}

std::string joinSources(const std::vector<std::string>& srcs) {
    std::string out;
    for (const std::string& s : srcs) {
        out += (out.empty() ? "" : "  ·  ") + Library::displayPath(s);
    }
    return out.empty() ? std::string("(없음)") : out;
}

std::string onOff(bool v) { return v ? "켬" : "끔"; }

const char* playerStatus(Player::State state) {
    switch (state) {
        case Player::State::Playing: return "재생 중";
        case Player::State::Paused: return "일시정지";
        case Player::State::Starting: return "재생 준비 중";
        default: return "정지됨";
    }
}

// cover art of a playable file or a folder (Kodi: folder.jpg / cover.jpg next to the media)
std::string coverOf(const MediaEntry& e) {
    if (e.type == EntryType::Picture) {
        return e.path;
    }
    if (e.type == EntryType::Folder || e.type == EntryType::Source) {
        return Library::findCover(e.path);
    }
    if (e.isPlayable()) {
        return Library::findCover(Library::parentDir(e.path));
    }
    return std::string();
}

} // namespace

// HomeWindow
//
void HomeWindow::onInit() {
    lstMenu = req<EtListBox>("lstMenu");
    lstRecent = req<EtListBox>("lstRecent");
    lblClock = req<EtLabel>("lblClock");
    lblDate = req<EtLabel>("lblDate");
    lblSection = req<EtLabel>("lblSection");
    lblSourceInfo = req<EtLabel>("lblSourceInfo");
    lblEmpty = req<EtLabel>("lblEmpty");
    pnlNowPlaying = req<EtPanel>("pnlNowPlaying");
    lblNpGlyph = req<EtLabel>("lblNpGlyph");
    imgNpCover = req<EtImage>("imgNpCover");
    lblNpState = req<EtLabel>("lblNpState");
    lblNpTitle = req<EtLabel>("lblNpTitle");
    lblNpTime = req<EtLabel>("lblNpTime");
    prgNp = req<EtProgressBar>("prgNp");
    (void)req<EtXmlButton>("btnNpOpen");
    bind("lstMenu", EtEvent::Click, "menuClicked", [this](EtWidget&, int32 v) { setFocus(true); openItem(v); });
    bind("lstMenu", EtEvent::Change, "menuChanged", [this](EtWidget&, int32 v) { showSection(v); });
    bind("lstRecent", EtEvent::Click, "recentClicked", [this](EtWidget&, int32 v) { setFocus(false); openRecent(v); });
    bind("btnNpOpen", EtEvent::Click, "nowPlayingClicked", [this](EtWidget&, int32) { app.activate(WinId::NowPlaying); });
    if (lstMenu != nullptr && lstMenu->getItemCount() != ItQuit + 1) {
        missing.push_back("lstMenu needs six items (Video, Music, Pictures, Files, Settings, Quit)");
    }
}

void HomeWindow::onActivate() {
    if (lstMenu->getSelected() < 0) {
        lstMenu->setSelected(0);
    }
    showSection(lstMenu->getSelected());
    updateClock();
    updateNowPlaying();
}

void HomeWindow::invalidate() {
    for (bool& v : recentValid) {
        v = false;
    }
    section = -1;
    if (isShown()) {
        showSection(lstMenu->getSelected());
    }
}

void HomeWindow::showSection(int32 item) {
    if (item == section) {
        return;
    }
    section = item;
    const Settings& s = app.settings;
    std::vector<std::string> rows;
    std::string empty;
    recentItems.clear();
    switch (item) {
        case ItVideo:
        case ItMusic:
        case ItPictures: {
            const MediaKind kind = static_cast<MediaKind>(item);
            const int k = static_cast<int>(kind);
            if (!recentValid[k]) {
                recentCache[k] = Library::recent(s.sourcesOf(kind), kind, s.showHidden, 30U);
                recentValid[k] = true;
            }
            recentItems = recentCache[k];
            Gui::setText(lblSection, std::string("최근 추가된 ") + Library::kindTitle(kind));
            Gui::setText(lblSourceInfo, "소스: " + joinSources(s.sourcesOf(kind)));
            for (const MediaEntry& e : recentItems) {
                rows.push_back(stem(e.name) + "   ·   " + etBaseName(Library::parentDir(e.path)));
            }
            empty = std::string(Library::kindTitle(kind)) + " 파일이 없습니다. 소스 폴더에 파일을 넣거나 설정 파일에서 경로를 바꾸세요.";
            break;
        }
        case ItFiles:
            Gui::setText(lblSection, "파일");
            Gui::setText(lblSourceInfo, "미디어 소스, 홈 폴더, 루트에서 모든 파일을 탐색합니다");
            for (const std::string& src : s.allSources()) {
                MediaEntry e;
                e.type = EntryType::Source;
                e.name = Library::displayPath(src);
                e.path = src;
                recentItems.push_back(e);
                rows.push_back(Gui::entryRow(e));
            }
            break;
        case ItSettings: {
            std::string exe;
            const std::string backend = Player::resolve(s, exe);
            Gui::setText(lblSection, "설정");
            Gui::setText(lblSourceInfo, Library::displayPath(s.path));
            rows.push_back(std::string("플레이어: ") + Settings::playerName(s.player) + "  (" +
                           (backend.empty() ? "설치된 플레이어 없음" : backend) + ")");
            rows.push_back("음량: " + std::to_string(s.volume));
            rows.push_back("슬라이드쇼 간격: " + std::to_string(s.slideshowSec) + "초");
            rows.push_back("숨김 파일 표시: " + onOff(s.showHidden));
            rows.push_back("반복 재생: " + onOff(s.repeat) + "   ·   셔플 재생: " + onOff(s.shuffle));
            recentItems.resize(rows.size());
            break;
        }
        default:
            Gui::setText(lblSection, "종료");
            Gui::setText(lblSourceInfo, "");
            empty = "Enter를 누르면 appkodi를 종료합니다";
            break;
    }
    lstRecent->setSelected(-1);
    lstRecent->setItems(Gui::items(lstRecent, rows));
    lstRecent->scrollTo(0);
    lblEmpty->setText(rows.empty() ? empty : std::string());
    lblEmpty->setVisible(rows.empty());
    if (rows.empty()) {
        setFocus(true);
    } else if (!focusMenu) {
        lstRecent->setSelected(0);
    }
}

void HomeWindow::setFocus(bool menu) {
    focusMenu = menu;
    lstRecent->setBorderWidth(menu ? 0 : 2);
    if (!menu && lstRecent->getSelected() < 0 && lstRecent->getItemCount() > 0) {
        lstRecent->setSelected(0);
    }
}

void HomeWindow::openItem(int32 item) {
    switch (item) {
        case ItVideo: app.media().open(MediaKind::Video); break;
        case ItMusic: app.media().open(MediaKind::Music); break;
        case ItPictures: app.media().open(MediaKind::Pictures); break;
        case ItFiles: app.media().open(MediaKind::Files); break;
        case ItSettings: app.activate(WinId::Settings); break;
        case ItQuit: app.quit(); break;
        default: break;
    }
}

void HomeWindow::openRecent(int32 index) {
    if (index < 0 || index >= static_cast<int32>(recentItems.size())) {
        return;
    }
    const MediaEntry& e = recentItems[static_cast<size_t>(index)];
    if (section == ItSettings) {
        app.activate(WinId::Settings);
    } else if (section == ItFiles) {
        app.media().open(MediaKind::Files);
        app.media().browse(e.path);
    } else if (e.type == EntryType::Picture) {
        app.slideshow().start(recentItems, index);
    } else if (e.isPlayable() && app.player.setPlaylist(recentItems, index)) {
        app.activate(WinId::NowPlaying);
    }
}

bool HomeWindow::onKey(const EtKey& key) {
    if (focusMenu) {
        if (key.code == EtKeyCode::Return) {
            openItem(lstMenu->getSelected());
            return true;
        }
        if (key.code == EtKeyCode::Right) {
            if (lstRecent->getItemCount() > 0) {
                setFocus(false);
            }
            return true;
        }
        return Gui::listKey(lstMenu, key);
    }
    if (key.code == EtKeyCode::Return) {
        openRecent(lstRecent->getSelected());
        return true;
    }
    if (key.code == EtKeyCode::Left || key.code == EtKeyCode::Escape || key.code == EtKeyCode::BackSpace) {
        setFocus(true);
        return true;
    }
    return Gui::listKey(lstRecent, key);
}

bool HomeWindow::onWheel(int32 rows) {
    Gui::listWheel(lstRecent, rows);
    return true;
}

void HomeWindow::onTick() {
    updateClock();
    if (app.player.active()) {
        updateNowPlayingTime();
    }
}

void HomeWindow::updateClock() {
    static const char* const wday[] = { "일", "월", "화", "수", "목", "금", "토" };
    const time_t t = time(nullptr);
    struct tm tmv;
    localtime_r(&t, &tmv);
    char buf[64];
    snprintf(buf, sizeof(buf), "%02d:%02d", tmv.tm_hour, tmv.tm_min);
    Gui::setText(lblClock, buf);
    snprintf(buf, sizeof(buf), "%d년 %d월 %d일 %s요일", tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
             wday[tmv.tm_wday % 7]);
    Gui::setText(lblDate, buf);
}

void HomeWindow::updateNowPlaying() {
    const Player& p = app.player;
    const MediaEntry* m = p.current();
    const bool on = p.active() && m != nullptr;
    if (pnlNowPlaying->getVisible() != on) {
        pnlNowPlaying->setVisible(on);
    }
    if (!on) {
        return;
    }
    Gui::setText(lblNpState, playerStatus(p.state()));
    Gui::setText(lblNpTitle, stem(m->name));
    lblNpGlyph->setText(Gui::entryGlyph(m->type));
    const bool cover = app.setImage("cover", coverOf(*m));
    if (cover) {
        imgNpCover->setSrc("cover");
    }
    if (imgNpCover->getVisible() != cover) {
        imgNpCover->setVisible(cover);
    }
    updateNowPlayingTime();
}

void HomeWindow::updateNowPlayingTime() {
    const Player& p = app.player;
    Gui::setText(lblNpTime, Library::formatTime(p.elapsedMs()) + " / " + Library::formatTime(p.durationMs()));
    const int64 d = p.durationMs();
    prgNp->setMax(d > 0 ? static_cast<int32>(d / 100) : 1);
    prgNp->setValue(d > 0 ? static_cast<int32>(p.elapsedMs() / 100) : 0);
}

void HomeWindow::onPlayerChanged() {
    if (isShown()) {
        updateNowPlaying();
    }
}

void HomeWindow::onSettingsChanged(const SettingsChange& change) {
    if (change.visibility || change.sources) {
        invalidate();
    } else if (section == ItSettings && (change.player || change.volume || change.slideshow || change.playback)) {
        section = -1;
        if (isShown()) showSection(lstMenu->getSelected());
    }
}

// MediaWindow
//
void MediaWindow::onInit() {
    lblTitle = req<EtLabel>("lblTitle");
    lblPath = req<EtLabel>("lblPath");
    tabSort = req<EtTabBar>("tabSort");
    lstItems = req<EtListBox>("lstItems");
    lblEmpty = req<EtLabel>("lblEmpty");
    lblGlyph = req<EtLabel>("lblGlyph");
    imgThumb = req<EtImage>("imgThumb");
    lblName = req<EtLabel>("lblName");
    lblType = req<EtLabel>("lblType");
    lblDetail[0] = req<EtLabel>("lblDetail1");
    lblDetail[1] = req<EtLabel>("lblDetail2");
    lblDetail[2] = req<EtLabel>("lblDetail3");
    btnOpen = req<EtXmlButton>("btnOpen");
    btnQueue = req<EtXmlButton>("btnQueue");
    lblNowPlaying = req<EtLabel>("lblNowPlaying");
    bind("lstItems", EtEvent::Click, "itemClicked", [this](EtWidget&, int32 v) { activateEntry(v); });
    bind("lstItems", EtEvent::Change, "itemChanged", [this](EtWidget&, int32) { updateInfo(); });
    bind("tabSort", EtEvent::Change, "sortChanged", [this](EtWidget&, int32 v) { setSort(static_cast<SortMode>(v)); });
    bind("btnOpen", EtEvent::Click, "openClicked", [this](EtWidget&, int32) { activateEntry(lstItems->getSelected()); });
    bind("btnQueue", EtEvent::Click, "queueClicked", [this](EtWidget&, int32) { enqueueEntry(lstItems->getSelected()); });
    if (tabSort != nullptr && tabSort->getItemCount() != 3) {
        missing.push_back("tabSort needs three items (Name, Date, Size)");
    }
}

void MediaWindow::onReady() {
    thumbTimer.init(exWatchDisp, this, &MediaWindow::onThumbTimer);
    tabSort->setSelected(static_cast<int32>(app.settings.sort));
}

void MediaWindow::open(MediaKind k) {
    kind = k;
    const std::vector<std::string> srcs = (k == MediaKind::Files) ? app.settings.allSources() : app.settings.sourcesOf(k);
    browse((k != MediaKind::Files && srcs.size() == 1U) ? srcs[0] : std::string());
    app.activate(WinId::Media);
}

void MediaWindow::browse(const std::string& d, const std::string& select) {
    dir = d;
    lstItems->scrollTo(0);
    refreshList(select);
}

bool MediaWindow::isSourceRoot(const std::string& d) const {
    const std::vector<std::string> srcs =
        (kind == MediaKind::Files) ? app.settings.allSources() : app.settings.sourcesOf(kind);
    return std::find(srcs.begin(), srcs.end(), d) != srcs.end();
}

void MediaWindow::refreshList(const std::string& selectPath, bool selectParent) {
    listDirty = false;
    entries.clear();
    std::string err;
    std::string emptyText;
    if (dir.empty()) {
        const std::vector<std::string> srcs =
            (kind == MediaKind::Files) ? app.settings.allSources() : app.settings.sourcesOf(kind);
        for (const std::string& src : srcs) {
            MediaEntry e;
            e.type = EntryType::Source;
            e.path = src;
            e.name = Library::displayPath(src);
            struct stat st;
            if (stat(src.c_str(), &st) == 0) {
                e.mtime = static_cast<int64>(st.st_mtime);
            } else {
                e.name += "  (없음)";
            }
            entries.push_back(e);
        }
        emptyText = "미디어 소스가 없습니다. 설정 파일에 source 경로를 추가하세요.";
        Gui::setText(lblPath, "미디어 소스  ·  " + std::to_string(entries.size()) + "개");
    } else {
        if (!Library::listDir(dir, kind, app.settings.showHidden, entries, err)) {
            emptyText = "폴더를 열 수 없습니다 - " + err;
        } else {
            emptyText = (kind == MediaKind::Files) ? std::string("빈 폴더입니다")
                                                    : std::string("이 폴더에는 ") + Library::kindTitle(kind) + " 파일이 없습니다";
        }
        Library::sort(entries, app.settings.sort);
        Gui::setText(lblPath, std::to_string(entries.size()) + "개 항목  ·  " + Library::displayPath(dir));
        MediaEntry up;
        up.type = EntryType::Parent;
        up.name = "..";
        up.path = isSourceRoot(dir) ? std::string() : Library::parentDir(dir);
        entries.insert(entries.begin(), up);
    }
    Gui::setText(lblTitle, Library::kindTitle(kind));

    std::vector<std::string> rows;
    int32 sel = -1;
    for (size_t i = 0; i < entries.size(); ++i) {
        rows.push_back(Gui::entryRow(entries[i]));
        if ((selectParent && entries[i].type == EntryType::Parent) ||
            (!selectPath.empty() && entries[i].path == selectPath && entries[i].type != EntryType::Parent)) {
            sel = static_cast<int32>(i);
        }
    }
    if (sel < 0) {
        sel = (entries.size() > 1U && entries[0].type == EntryType::Parent) ? 1 : 0;
    }
    lstItems->setItems(Gui::items(lstItems, rows));
    lstItems->setSelected(entries.empty() ? -1 : sel);
    const bool none = entries.empty() || (entries.size() == 1U && entries[0].type == EntryType::Parent);
    lblEmpty->setText(none ? emptyText : std::string());
    lblEmpty->setVisible(none);
    updateInfo();
}

void MediaWindow::refreshCurrentList() {
    const int32 sel = lstItems->getSelected();
    const MediaEntry* current = (sel >= 0 && sel < static_cast<int32>(entries.size()))
                                    ? &entries[static_cast<size_t>(sel)] : nullptr;
    const std::string keep = current != nullptr ? current->path : std::string();
    const bool parent = current != nullptr && current->type == EntryType::Parent;
    refreshList(keep, parent);
}

void MediaWindow::invalidate() {
    listDirty = true;
    if (isShown()) refreshCurrentList();
}

bool MediaWindow::selectFirstFile() {
    for (size_t i = 0; i < entries.size(); ++i) {
        if (entries[i].isPlayable() || entries[i].type == EntryType::Picture) {
            lstItems->setSelected(static_cast<int32>(i));
            updateInfo();
            loadThumb();
            return true;
        }
    }
    // The snapshot helper shares the home library's bounded multi-source scan.
    const auto recent = Library::recent(app.settings.sourcesOf(kind), kind, app.settings.showHidden, 1U);
    if (!recent.empty()) {
        const std::string& path = recent.front().path;
        browse(Library::parentDir(path), path);
        const int32 sel = lstItems->getSelected();
        if (sel >= 0 && sel < static_cast<int32>(entries.size()) && entries[static_cast<size_t>(sel)].path == path) {
            loadThumb();
            return true;
        }
    }
    return false;
}

void MediaWindow::playSelected() {
    activateEntry(lstItems->getSelected());
}

void MediaWindow::updateInfo() {
    thumbTimer.stop();
    const int32 sel = lstItems->getSelected();
    const bool valid = sel >= 0 && sel < static_cast<int32>(entries.size());
    imgThumb->setVisible(false);
    lblGlyph->setVisible(true);
    if (!valid) {
        lblGlyph->setText("");
        lblName->setText("");
        lblType->setText("");
        for (EtLabel* l : lblDetail) {
            l->setText("");
        }
        btnOpen->setEnabled(false);
        btnQueue->setEnabled(false);
        return;
    }
    const MediaEntry& e = entries[static_cast<size_t>(sel)];
    lblGlyph->setText(Gui::entryGlyph(e.type));
    Gui::setText(lblName, (e.type == EntryType::Parent) ? std::string("상위 폴더") : e.name);
    Gui::setText(lblType, Library::typeName(e.type));
    std::string d[3];
    switch (e.type) {
        case EntryType::Parent:
            d[0] = e.path.empty() ? std::string("미디어 소스 목록") : Library::displayPath(e.path);
            break;
        case EntryType::Source:
        case EntryType::Folder:
            d[0] = Library::displayPath(e.path);
            if (e.mtime > 0) {
                d[1] = "수정: " + Library::formatDate(e.mtime);
            }
            break;
        default: {
            d[0] = "크기: " + Library::formatSize(e.size);
            d[1] = "수정: " + Library::formatDate(e.mtime);
            int32 w = 0, h = 0;
            const int64 ms = Library::wavDurationMs(e.path);
            if (ms >= 0) {
                d[2] = "길이: " + Library::formatTime(ms);
            } else if (e.type == EntryType::Picture && Library::imageSize(e.path, w, h)) {
                d[2] = "해상도: " + std::to_string(w) + " × " + std::to_string(h);
            }
            break;
        }
    }
    for (int i = 0; i < 3; ++i) {
        Gui::setText(lblDetail[i], d[i]);
    }
    const char* open = e.isContainer() ? "열기" : (e.type == EntryType::Picture) ? "보기" : e.isPlayable() ? "재생" : "열기";
    btnOpen->setText(open);
    btnOpen->setEnabled(e.isContainer() || e.isPlayable() || e.type == EntryType::Picture);
    btnQueue->setEnabled(e.isPlayable() || e.type == EntryType::Folder || e.type == EntryType::Source);
    if (e.type != EntryType::Parent) {
        thumbTimer.start(120U); // decode after the selection settles (keyboard repeat)
    }
}

uint32 MediaWindow::onThumbTimer(ExTimer* timer, ExCbInfo* cbinfo) {
    loadThumb();
    return Ex_Continue;
}

void MediaWindow::loadThumb() {
    thumbTimer.stop();
    const int32 sel = lstItems->getSelected();
    if (sel < 0 || sel >= static_cast<int32>(entries.size())) {
        return;
    }
    const std::string file = coverOf(entries[static_cast<size_t>(sel)]);
    const bool ok = !file.empty() && app.setImage("thumb", file);
    if (ok) {
        imgThumb->setSrc("thumb");
    }
    imgThumb->setVisible(ok);
    lblGlyph->setVisible(!ok);
}

void MediaWindow::activateEntry(int32 index) {
    if (index < 0 || index >= static_cast<int32>(entries.size())) {
        return;
    }
    const MediaEntry e = entries[static_cast<size_t>(index)];
    switch (e.type) {
        case EntryType::Parent:
            goUp();
            break;
        case EntryType::Source:
        case EntryType::Folder:
            browse(e.path);
            break;
        case EntryType::Video:
        case EntryType::Music:
            if (app.player.setPlaylist(entries, index) && e.type == EntryType::Video) {
                app.activate(WinId::NowPlaying); // the video itself shows in the player's window
            }
            break;
        case EntryType::Picture: {
            std::vector<MediaEntry> pics;
            int32 at = 0;
            for (const MediaEntry& m : entries) {
                if (m.type == EntryType::Picture) {
                    if (m.path == e.path) {
                        at = static_cast<int32>(pics.size());
                    }
                    pics.push_back(m);
                }
            }
            app.slideshow().start(pics, at);
            break;
        }
        default:
            app.notify("지원하지 않는 파일입니다", e.name);
            break;
    }
}

void MediaWindow::enqueueEntry(int32 index) {
    if (index < 0 || index >= static_cast<int32>(entries.size())) {
        return;
    }
    const MediaEntry e = entries[static_cast<size_t>(index)];
    if (e.isPlayable()) {
        const auto result = app.player.enqueue(e);
        if (result.added > 0 && !result.startFailed) app.notify("대기열에 추가", stem(e.name));
        return;
    }
    if (e.type != EntryType::Folder && e.type != EntryType::Source) {
        return;
    }
    std::vector<MediaEntry> items;
    std::string err;
    if (!Library::listDir(e.path, kind, app.settings.showHidden, items, err)) {
        app.notify("폴더를 열 수 없습니다", err);
        return;
    }
    Library::sort(items, SortMode::Name);
    const auto result = app.player.enqueueMany(items);
    if (result.added == 0) {
        app.notify("추가할 항목이 없습니다", e.name);
    } else if (!result.startFailed) {
        app.notify("대기열에 추가", std::to_string(result.added) + "개 항목  ·  " + e.name);
    }
}

void MediaWindow::goUp() {
    if (dir.empty()) {
        app.back();
        return;
    }
    const std::string from = dir;
    browse(isSourceRoot(dir) ? std::string() : Library::parentDir(dir), from);
}

void MediaWindow::setSort(SortMode mode) {
    if (mode == app.settings.sort) {
        return;
    }
    app.settings.sort = mode;
    app.settingsChanged(); // saves, and refreshes this list through onSettingsChanged
}

bool MediaWindow::onKey(const EtKey& key) {
    if (Gui::listKey(lstItems, key)) {
        return true;
    }
    switch (key.code) {
        case EtKeyCode::Return:
            activateEntry(lstItems->getSelected());
            return true;
        case EtKeyCode::BackSpace:
            goUp();
            return true;
        case EtKeyCode::Left:
        case EtKeyCode::Right: {
            const int32 d = (key.code == EtKeyCode::Left) ? 2 : 1;
            setSort(static_cast<SortMode>((static_cast<int32>(app.settings.sort) + d) % 3));
            return true;
        }
        default:
            break;
    }
    if (Gui::isKey(key, 'q')) {
        enqueueEntry(lstItems->getSelected());
        return true;
    }
    return false;
}

bool MediaWindow::onWheel(int32 rows) {
    Gui::listWheel(lstItems, rows);
    return true;
}

void MediaWindow::onActivate() {
    if (listDirty) refreshCurrentList();
    else updateInfo(); // restart a pending thumbnail when returning to the folder
    onPlayerChanged();
}

void MediaWindow::onDeactivate() {
    thumbTimer.stop();
}

void MediaWindow::onPlayerChanged() {
    if (lblNowPlaying == nullptr) {
        return;
    }
    const Player& p = app.player;
    const MediaEntry* m = p.current();
    std::string t;
    if (p.active() && m != nullptr) {
        t = std::string(playerStatus(p.state())) + ": " + stem(m->name) +
            "   (Tab: 재생 화면)";
    }
    Gui::setText(lblNowPlaying, t);
}

void MediaWindow::onSettingsChanged(const SettingsChange& change) {
    if (change.sort && tabSort->getSelected() != static_cast<int32>(app.settings.sort)) {
        tabSort->setSelected(static_cast<int32>(app.settings.sort));
    }
    if (change.sort || change.visibility || change.sources) invalidate();
}

// NowPlayingWindow
//
void NowPlayingWindow::onInit() {
    lblGlyph = req<EtLabel>("lblGlyph");
    imgCover = req<EtImage>("imgCover");
    lblQueueInfo = req<EtLabel>("lblQueueInfo");
    lblState = req<EtLabel>("lblState");
    lblTitle = req<EtLabel>("lblTitle");
    lblSub = req<EtLabel>("lblSub");
    lblBackend = req<EtLabel>("lblBackend");
    prgPos = req<EtProgressBar>("prgPos");
    lblElapsed = req<EtLabel>("lblElapsed");
    lblTotal = req<EtLabel>("lblTotal");
    btnPause = req<EtXmlButton>("btnPause");
    swRepeat = req<EtSwitch>("swRepeat");
    swShuffle = req<EtSwitch>("swShuffle");
    lstPlaylist = req<EtListBox>("lstPlaylist");
    (void)req<EtXmlButton>("btnPrev");
    (void)req<EtXmlButton>("btnStop");
    (void)req<EtXmlButton>("btnNext");
    bind("btnPrev", EtEvent::Click, "prevClicked", [this](EtWidget&, int32) { app.player.prev(); });
    bind("btnPause", EtEvent::Click, "pauseClicked", [this](EtWidget&, int32) { app.player.togglePause(); });
    bind("btnStop", EtEvent::Click, "stopClicked", [this](EtWidget&, int32) { app.player.stop(); });
    bind("btnNext", EtEvent::Click, "nextClicked", [this](EtWidget&, int32) { app.player.next(); });
    bind("swRepeat", EtEvent::Change, "repeatChanged", [this](EtWidget&, int32 v) {
        app.settings.repeat = (v != 0);
        app.settingsChanged();
    });
    bind("swShuffle", EtEvent::Change, "shuffleChanged", [this](EtWidget&, int32 v) {
        app.settings.shuffle = (v != 0);
        app.settingsChanged();
    });
    bind("lstPlaylist", EtEvent::Click, "playlistClicked", [this](EtWidget&, int32 v) { (void)app.player.play(v); });
}

void NowPlayingWindow::onActivate() {
    syncPlaybackSettings();
    updateTrack();
    updateTime();
}

void NowPlayingWindow::updateTrack() {
    const Player& p = app.player;
    const MediaEntry* m = p.current();
    const std::vector<MediaEntry>& list = p.playlist();

    const bool newPlaylist = !playlistBuilt || shownPlaylistRevision != p.playlistRevision();
    if (newPlaylist) {
        std::vector<std::string> rows;
        rows.reserve(list.size());
        for (size_t i = 0; i < list.size(); ++i) {
            rows.push_back(std::to_string(i + 1) + ".  " + stem(list[i].name));
        }
        lstPlaylist->setItems(Gui::items(lstPlaylist, rows));
        playlistBuilt = true;
        shownPlaylistRevision = p.playlistRevision();
    }
    if (newPlaylist || shownTrack != p.index()) {
        shownTrack = p.index();
        lstPlaylist->setSelected(shownTrack);
    }

    if (m == nullptr) {
        Gui::setText(lblState, "정지됨");
        Gui::setText(lblTitle, "재생 중인 항목이 없습니다");
        Gui::setText(lblSub, "동영상이나 음악을 선택하면 여기에서 제어합니다");
        Gui::setText(lblBackend, "");
        lblQueueInfo->setText("");
        lblGlyph->setText("♪");
        lblGlyph->setVisible(true);
        imgCover->setVisible(false);
        btnPause->setText("재생");
        btnPause->setEnabled(false);
        return;
    }
    Gui::setText(lblState, std::string(playerStatus(p.state())) + "  ·  " + Library::typeName(m->type));
    Gui::setText(lblTitle, stem(m->name));
    Gui::setText(lblSub, Library::displayPath(Library::parentDir(m->path)));
    std::string backend = p.backendLabel();
    if (backend.empty() || p.state() == Player::State::Starting) {
        std::string exe;
        backend = Player::resolve(app.settings, exe);
    }
    std::string info = "플레이어: " + (backend.empty() ? std::string("없음") : backend) + "  ·  음량 " +
                       std::to_string(app.settings.volume);
    if (m->type == EntryType::Video) {
        info += "  ·  영상은 플레이어 창에 표시됩니다";
    }
    Gui::setText(lblBackend, info);
    lblQueueInfo->setText(std::to_string(p.index() + 1) + " / " + std::to_string(list.size()));
    btnPause->setText(p.state() == Player::State::Starting ? "재생 준비 중"
                     : p.state() == Player::State::Playing ? "일시정지" : "재생");
    btnPause->setEnabled(p.state() != Player::State::Starting);
    lblGlyph->setText(Gui::entryGlyph(m->type));
    const bool cover = app.setImage("cover", coverOf(*m));
    if (cover) {
        imgCover->setSrc("cover");
    }
    imgCover->setVisible(cover);
    lblGlyph->setVisible(!cover);
}

void NowPlayingWindow::updateTime() {
    const Player& p = app.player;
    const int64 d = p.durationMs();
    const int64 e = p.elapsedMs();
    prgPos->setMax(d > 0 ? static_cast<int32>(d / 100) : 1);
    prgPos->setValue(d > 0 ? static_cast<int32>(e / 100) : 0);
    Gui::setText(lblElapsed, p.active() ? Library::formatTime(e) : std::string("0:00"));
    Gui::setText(lblTotal, Library::formatTime(d));
}

bool NowPlayingWindow::onKey(const EtKey& key) {
    switch (key.code) {
        case EtKeyCode::Left:
            app.player.prev();
            return true;
        case EtKeyCode::Right:
            app.player.next();
            return true;
        case EtKeyCode::Return:
            (void)app.player.play(lstPlaylist->getSelected());
            return true;
        default:
            return Gui::listKey(lstPlaylist, key);
    }
}

bool NowPlayingWindow::onWheel(int32 rows) {
    Gui::listWheel(lstPlaylist, rows);
    return true;
}

void NowPlayingWindow::onTick() {
    updateTime();
}

void NowPlayingWindow::onPlayerChanged() {
    if (isShown()) {
        updateTrack();
        updateTime();
    }
}

void NowPlayingWindow::onSettingsChanged(const SettingsChange& change) {
    if (change.playback) syncPlaybackSettings();
    if (isShown() && (change.player || change.volume)) updateTrack();
}

void NowPlayingWindow::syncPlaybackSettings() {
    if (swRepeat->getChecked() != app.settings.repeat) {
        swRepeat->setChecked(app.settings.repeat);
    }
    if (swShuffle->getChecked() != app.settings.shuffle) {
        swShuffle->setChecked(app.settings.shuffle);
    }
}

// SlideshowWindow
//
void SlideshowWindow::onInit() {
    imgSlide = req<EtImage>("imgSlide");
    lblError = req<EtLabel>("lblError");
    pnlInfo = req<EtPanel>("pnlInfo");
    lblName = req<EtLabel>("lblName");
    lblMeta = req<EtLabel>("lblMeta");
    lblIndex = req<EtLabel>("lblIndex");
    lblState = req<EtLabel>("lblState");
}

void SlideshowWindow::onReady() {
    slideTimer.init(exWatchDisp, this, &SlideshowWindow::onSlideTimer);
}

void SlideshowWindow::start(const std::vector<MediaEntry>& items, int32 index) {
    pictures.clear();
    int32 at = 0;
    for (size_t i = 0; i < items.size(); ++i) {
        if (items[i].type == EntryType::Picture) {
            if (static_cast<int32>(i) == index) {
                at = static_cast<int32>(pictures.size());
            }
            pictures.push_back(items[i]);
        }
    }
    if (pictures.empty()) {
        app.notify("사진이 없습니다");
        return;
    }
    paused = false;
    pnlInfo->setVisible(true);
    showPicture(at);
    app.activate(WinId::Slideshow);
}

void SlideshowWindow::showPicture(int32 index) {
    if (pictures.empty()) {
        return;
    }
    const int32 n = static_cast<int32>(pictures.size());
    cur = ((index % n) + n) % n;
    const MediaEntry& e = pictures[static_cast<size_t>(cur)];
    const bool ok = app.setImage("slide", e.path);
    if (ok) {
        imgSlide->setSrc("slide");
    }
    imgSlide->setVisible(ok);
    lblError->setVisible(!ok);
    Gui::setText(lblName, e.name);
    std::string meta;
    int32 w = 0, h = 0;
    if (Library::imageSize(e.path, w, h)) {
        meta = std::to_string(w) + " × " + std::to_string(h) + "  ·  ";
    }
    meta += Library::formatSize(e.size) + "  ·  " + Library::formatDate(e.mtime);
    Gui::setText(lblMeta, meta);
    lblIndex->setText(std::to_string(cur + 1) + " / " + std::to_string(n));
    updateState();
}

void SlideshowWindow::step(int32 dir) {
    showPicture(cur + dir);
    if (!paused && isShown()) { // a manual step restarts the countdown
        const uint32 ms = static_cast<uint32>(app.settings.slideshowSec) * 1000U;
        slideTimer.start(ms, ms);
    }
}

void SlideshowWindow::updateState() {
    Gui::setText(lblState, paused ? std::string("일시정지 (Space)")
                                  : "슬라이드쇼  ·  " + std::to_string(app.settings.slideshowSec) + "초");
}

uint32 SlideshowWindow::onSlideTimer(ExTimer* timer, ExCbInfo* cbinfo) {
    if (!paused && pictures.size() > 1U) {
        showPicture(cur + 1);
    }
    return Ex_Continue;
}

void SlideshowWindow::onActivate() {
    if (!paused) {
        const uint32 ms = static_cast<uint32>(app.settings.slideshowSec) * 1000U;
        slideTimer.start(ms, ms);
    }
}

void SlideshowWindow::onDeactivate() {
    slideTimer.stop();
}

bool SlideshowWindow::onKey(const EtKey& key) {
    switch (key.code) {
        case EtKeyCode::Left:
        case EtKeyCode::Up:
        case EtKeyCode::PageUp:
            step(-1);
            return true;
        case EtKeyCode::Right:
        case EtKeyCode::Down:
        case EtKeyCode::PageDown:
            step(1);
            return true;
        case EtKeyCode::Home:
            step(-cur);
            return true;
        case EtKeyCode::End:
            step(static_cast<int32>(pictures.size()) - 1 - cur);
            return true;
        case EtKeyCode::Return:
            pnlInfo->setVisible(!pnlInfo->getVisible());
            return true;
        default:
            break;
    }
    if (Gui::isKey(key, ' ') || Gui::isKey(key, 'p')) {
        paused = !paused;
        if (paused) {
            slideTimer.stop();
        } else {
            onActivate();
        }
        updateState();
        return true;
    }
    if (Gui::isKey(key, 'i')) {
        pnlInfo->setVisible(!pnlInfo->getVisible());
        return true;
    }
    if (Gui::isKey(key, '.')) {
        step(1);
        return true;
    }
    if (Gui::isKey(key, ',')) {
        step(-1);
        return true;
    }
    return false;
}

bool SlideshowWindow::onWheel(int32 rows) {
    step(rows > 0 ? 1 : -1);
    return true;
}

void SlideshowWindow::onSettingsChanged(const SettingsChange& change) {
    if (!change.slideshow) return;
    updateState();
    if (isShown() && !paused) {
        onActivate();
    }
}

// SettingsWindow
//
void SettingsWindow::onInit() {
    lblConfig = req<EtLabel>("lblConfig");
    pnlFocus = req<EtPanel>("pnlFocus");
    lblPlayerInfo = req<EtLabel>("lblPlayerInfo");
    cmbPlayer = req<EtComboBox>("cmbPlayer");
    sldVolume = req<EtSlider>("sldVolume");
    lblVolume = req<EtLabel>("lblVolume");
    spnSlide = req<EtSpinBox>("spnSlide");
    swHidden = req<EtSwitch>("swHidden");
    swRepeat = req<EtSwitch>("swRepeat");
    swShuffle = req<EtSwitch>("swShuffle");
    const bool themeRowDeclared = app.hasDayTheme() || doc.find("swTheme") != nullptr || doc.find("lblTheme") != nullptr;
    if (themeRowDeclared) {
        swTheme = req<EtSwitch>("swTheme");
        lblTheme = req<EtLabel>("lblTheme");
    }
    lblSrc[0] = req<EtLabel>("lblSrcVideo");
    lblSrc[1] = req<EtLabel>("lblSrcMusic");
    lblSrc[2] = req<EtLabel>("lblSrcPictures");
    actionButtons[0] = req<EtXmlButton>("btnRescan");
    actionButtons[1] = req<EtXmlButton>("btnDefaults");
    if (cmbPlayer != nullptr && cmbPlayer->getItemCount() != static_cast<int32>(PlayerChoice::Max)) {
        missing.push_back("cmbPlayer needs five items (Auto, mpv, ffplay, GStreamer, Custom)");
    }

    Settings& s = app.settings;
    auto changed = [this](int32 r) {
        if (!loading) {
            setRow(r);
            app.settingsChanged();
        }
    };
    bind("cmbPlayer", EtEvent::Change, "playerChanged", [&s, changed](EtWidget&, int32 v) {
        s.player = static_cast<PlayerChoice>(std::max(0, std::min(v, static_cast<int32>(PlayerChoice::Max) - 1)));
        changed(RowPlayer);
    });
    bind("sldVolume", EtEvent::Change, "volumeChanged", [&s, changed](EtWidget&, int32 v) {
        s.volume = std::clamp(v, 0, 100);
        changed(RowVolume);
    });
    bind("spnSlide", EtEvent::Change, "slideChanged", [&s, changed](EtWidget&, int32 v) {
        s.slideshowSec = std::clamp(v, 1, 60);
        changed(RowSlide);
    });
    bind("swHidden", EtEvent::Change, "hiddenChanged", [&s, changed](EtWidget&, int32 v) {
        s.showHidden = (v != 0); changed(RowHidden);
    });
    bind("swRepeat", EtEvent::Change, "repeatChanged", [&s, changed](EtWidget&, int32 v) {
        s.repeat = (v != 0); changed(RowRepeat);
    });
    bind("swShuffle", EtEvent::Change, "shuffleChanged", [&s, changed](EtWidget&, int32 v) {
        s.shuffle = (v != 0); changed(RowShuffle);
    });
    if (themeRowDeclared) {
        bind("swTheme", EtEvent::Change, "themeChanged", [this, &s, changed](EtWidget&, int32 v) {
            if (app.hasDayTheme()) {
                s.theme = (v != 0) ? SkinTheme::Day : SkinTheme::Night;
                changed(RowTheme);
            }
        });
    }
    bind("btnRescan", EtEvent::Click, "rescanClicked", [this](EtWidget&, int32) { reloadLibrary(); });
    bind("btnDefaults", EtEvent::Click, "defaultsClicked", [this](EtWidget&, int32) { restoreDefaults(); });
}

void SettingsWindow::onReady() {
    for (int i = 0; i < 2; ++i) {
        actionBorderWidth[i] = actionButtons[i]->getBorderWidth();
        actionBorderColor[i] = actionButtons[i]->getBorderColor();
    }
}

void SettingsWindow::reloadLibrary() {
    setRow(RowRescan);
    app.reloadLibrary();
}

void SettingsWindow::restoreDefaults() {
    setRow(RowDefaults);
    Settings& s = app.settings;
    std::vector<std::string> keep[3] = { s.sources[0], s.sources[1], s.sources[2] };
    s.setDefaults();
    for (int i = 0; i < 3; ++i) {
        s.sources[i] = std::move(keep[i]); // sources are edited in the file: keep them
    }
    if (app.settingsChanged()) {
        app.notify("설정", "기본값으로 되돌렸습니다");
    }
}

void SettingsWindow::onActivate() {
    load();
    setRow(row);
}

void SettingsWindow::onDeactivate() {
    cmbPlayer->close();
}

void SettingsWindow::load() {
    const Settings& s = app.settings;
    loading = true;
    Gui::setText(lblConfig, Library::displayPath(s.path));
    if (cmbPlayer->getSelected() != static_cast<int32>(s.player)) {
        cmbPlayer->setSelected(static_cast<int32>(s.player));
    }
    std::string exe;
    const std::string backend = Player::resolve(s, exe);
    std::string info;
    if (s.player == PlayerChoice::Custom) {
        info = "명령: " + s.customCommand;
    } else if (backend.empty()) {
        info = "설치된 플레이어가 없습니다 (mpv, ffplay, gst-launch-1.0)";
    } else {
        info = "사용: " + backend + "  (" + exe + ")";
    }
    Gui::setText(lblPlayerInfo, info);
    if (sldVolume->getValue() != s.volume) {
        sldVolume->setValue(s.volume);
    }
    lblVolume->setText(std::to_string(s.volume));
    if (spnSlide->getValue() != s.slideshowSec) {
        spnSlide->setValue(s.slideshowSec);
    }
    if (swHidden->getChecked() != s.showHidden) swHidden->setChecked(s.showHidden);
    if (swRepeat->getChecked() != s.repeat) swRepeat->setChecked(s.repeat);
    if (swShuffle->getChecked() != s.shuffle) swShuffle->setChecked(s.shuffle);
    syncTheme();
    static const char* const names[3] = { "동영상", "음악", "사진" };
    for (int i = 0; i < 3; ++i) {
        Gui::setText(lblSrc[i], std::string(names[i]) + "   " + joinSources(s.sources[i]));
    }
    loading = false;
}

void SettingsWindow::syncTheme() {
    if (swTheme == nullptr) return;
    const bool available = app.hasDayTheme();
    const bool day = available && app.settings.theme == SkinTheme::Day;
    if (swTheme->getEnabled() != available) swTheme->setEnabled(available);
    if (swTheme->getChecked() != day) swTheme->setChecked(day);
    Gui::setText(lblTheme, !available ? "사용 불가" : day ? "주간" : "야간");
}

void SettingsWindow::setRow(int32 r) {
    int32 next = (r + RowCount) % RowCount;
    if (next == RowTheme && !app.hasDayTheme()) {
        next = r < row ? RowShuffle : RowRescan;
    }
    row = next;
    pnlFocus->setVisible(row < RowRescan);
    if (row < RowRescan) pnlFocus->setY(8 + 72 * row);
    for (int i = 0; i < 2; ++i) {
        const bool focus = row == RowRescan + i;
        actionButtons[i]->setBorderWidth(focus ? std::max(2, actionBorderWidth[i]) : actionBorderWidth[i]);
        actionButtons[i]->setBorderColor(focus ? EtTheme::get().accent : app.themeColor(actionBorderColor[i]));
    }
}

void SettingsWindow::adjust(int32 r, int32 dir) {
    Settings& s = app.settings;
    switch (r) {
        case RowPlayer: {
            const int32 n = static_cast<int32>(PlayerChoice::Max);
            s.player = static_cast<PlayerChoice>((static_cast<int32>(s.player) + (dir == 0 ? 1 : dir) + n) % n);
            break;
        }
        case RowVolume:
            s.volume = std::max(0, std::min(100, s.volume + 5 * dir));
            break;
        case RowSlide:
            s.slideshowSec = std::max(1, std::min(60, s.slideshowSec + dir));
            break;
        case RowHidden:
            s.showHidden = (dir == 0) ? !s.showHidden : (dir > 0);
            break;
        case RowRepeat:
            s.repeat = (dir == 0) ? !s.repeat : (dir > 0);
            break;
        case RowShuffle:
            s.shuffle = (dir == 0) ? !s.shuffle : (dir > 0);
            break;
        case RowTheme: {
            if (!app.hasDayTheme()) return;
            const bool day = (dir == 0) ? s.theme != SkinTheme::Day : (dir > 0);
            s.theme = day ? SkinTheme::Day : SkinTheme::Night;
            break;
        }
        case RowRescan:
            if (dir == 0) reloadLibrary();
            return;
        case RowDefaults:
            if (dir == 0) restoreDefaults();
            return;
        default:
            return;
    }
    app.settingsChanged();
}

bool SettingsWindow::onKey(const EtKey& key) {
    if (cmbPlayer->isOpen()) {
        if (key.code == EtKeyCode::Escape || key.code == EtKeyCode::BackSpace) {
            cmbPlayer->close();
            return true;
        }
        // EtComboBox mounts the mouse-open popup last under the owning Screen.
        ExWidget* layer = doc.screen()->getChildTail();
        if (layer != nullptr && ExIsBase<EtComboPopup>(layer)) {
            auto* list = static_cast<EtComboPopup*>(layer)->getList();
            if (key.code == EtKeyCode::Return) {
                const int32 selected = list->getSelected();
                if (selected >= 0) list->emit(EtEvent::Click, selected);
                else cmbPlayer->close();
            } else {
                (void)Gui::listKey(list, key);
            }
        }
        return true;
    }
    switch (key.code) {
        case EtKeyCode::Up: setRow(row - 1); return true;
        case EtKeyCode::Down: setRow(row + 1); return true;
        case EtKeyCode::Home: setRow(RowPlayer); return true;
        case EtKeyCode::End: setRow(RowDefaults); return true;
        case EtKeyCode::Left: adjust(row, -1); return true;
        case EtKeyCode::Right: adjust(row, 1); return true;
        case EtKeyCode::Return: adjust(row, 0); return true;
        default: break;
    }
    if (Gui::isKey(key, 'r')) { reloadLibrary(); return true; }
    if (Gui::isKey(key, 'd')) { restoreDefaults(); return true; }
    return false;
}

void SettingsWindow::onSettingsChanged(const SettingsChange& change) {
    if (!isShown()) return;
    if (change.player || change.volume || change.slideshow || change.visibility || change.playback || change.sources) {
        load();
    } else if (change.theme) {
        syncTheme();
    }
    if (change.theme) {
        cmbPlayer->close();
        setRow(row);
    }
}
