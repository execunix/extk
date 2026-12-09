/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __appkodi_windows_h__
#define __appkodi_windows_h__

#include "gui.h"

// Home (skin/home.xml): main menu, clock, recently added media, now playing bar.
//
class HomeWindow : public GuiWindow {
public:
    explicit HomeWindow(App& app) noexcept : GuiWindow(app, WinId::Home, "home.xml") {}
    void invalidate(); // rescan the recently added lists on the next view

    void onInit() override;
    void onActivate() override;
    bool onKey(const EtKey& key) override;
    bool onWheel(int32 rows) override;
    void onTick() override;
    void onPlayerChanged() override;
    void onSettingsChanged(const SettingsChange& change) override;

private:
    enum Item { ItVideo = 0, ItMusic, ItPictures, ItFiles, ItSettings, ItQuit };
    void showSection(int32 item);
    void openItem(int32 item);
    void openRecent(int32 index);
    void setFocus(bool menu);
    void updateClock();
    void updateNowPlaying();
    void updateNowPlayingTime();

    EtListBox* lstMenu = nullptr;
    EtListBox* lstRecent = nullptr;
    EtLabel* lblClock = nullptr;
    EtLabel* lblDate = nullptr;
    EtLabel* lblSection = nullptr;
    EtLabel* lblSourceInfo = nullptr;
    EtLabel* lblEmpty = nullptr;
    EtPanel* pnlNowPlaying = nullptr;
    EtLabel* lblNpGlyph = nullptr;
    EtImage* imgNpCover = nullptr;
    EtLabel* lblNpState = nullptr;
    EtLabel* lblNpTitle = nullptr;
    EtLabel* lblNpTime = nullptr;
    EtProgressBar* prgNp = nullptr;

    bool focusMenu = true;
    int32 section = -1;
    std::vector<MediaEntry> recentItems;               // rows of lstRecent
    std::vector<MediaEntry> recentCache[3];            // per MediaKind (video, music, pictures)
    bool recentValid[3] = { false, false, false };
};

// Media browser (skin/media.xml): sources, folders and files of one media kind.
//
class MediaWindow : public GuiWindow {
public:
    explicit MediaWindow(App& app) noexcept : GuiWindow(app, WinId::Media, "media.xml") {}

    void open(MediaKind kind);                 // sources root (or the only source) and activate
    void browse(const std::string& dir, const std::string& select = std::string()); // "" sources root
    bool selectFirstFile();
    void invalidate(); // refresh active/delayed folder contents after list-affecting changes
    void playSelected();                       // open/play/view the selected entry
    const std::string& currentDir() const { return dir; }
    MediaKind currentKind() const { return kind; }
    int32 entryCount() const { return static_cast<int32>(entries.size()); }

    void onInit() override;
    void onReady() override;
    void onActivate() override;
    void onDeactivate() override;
    bool onKey(const EtKey& key) override;
    bool onWheel(int32 rows) override;
    void onPlayerChanged() override;
    void onSettingsChanged(const SettingsChange& change) override;

private:
    void activateEntry(int32 index);
    void enqueueEntry(int32 index);
    void goUp();
    void refreshList(const std::string& selectPath, bool selectParent = false);
    void refreshCurrentList();
    void updateInfo();
    void setSort(SortMode mode);
    bool isSourceRoot(const std::string& dir) const;
    void loadThumb();
    uint32 onThumbTimer(ExTimer* timer, ExCbInfo* cbinfo);

    EtLabel* lblTitle = nullptr;
    EtLabel* lblPath = nullptr;
    EtTabBar* tabSort = nullptr;
    EtListBox* lstItems = nullptr;
    EtLabel* lblEmpty = nullptr;
    EtLabel* lblGlyph = nullptr;
    EtImage* imgThumb = nullptr;
    EtLabel* lblName = nullptr;
    EtLabel* lblType = nullptr;
    EtLabel* lblDetail[3] = { nullptr, nullptr, nullptr };
    EtButton* btnOpen = nullptr;
    EtButton* btnQueue = nullptr;
    EtLabel* lblNowPlaying = nullptr;

    MediaKind kind = MediaKind::Music;
    std::string dir;                    // "" = sources root
    std::vector<MediaEntry> entries;
    bool listDirty = false;
    ExTimer thumbTimer;                 // decode the thumbnail once the selection settles
};

// Now playing / OSD (skin/nowplaying.xml).
//
class NowPlayingWindow : public GuiWindow {
public:
    explicit NowPlayingWindow(App& app) noexcept : GuiWindow(app, WinId::NowPlaying, "nowplaying.xml") {}

    void onInit() override;
    void onActivate() override;
    bool onKey(const EtKey& key) override;
    bool onWheel(int32 rows) override;
    void onTick() override;
    void onPlayerChanged() override;
    void onSettingsChanged(const SettingsChange& change) override;

private:
    void updateTrack();
    void updateTime();
    void syncPlaybackSettings();

    EtLabel* lblGlyph = nullptr;
    EtImage* imgCover = nullptr;
    EtLabel* lblQueueInfo = nullptr;
    EtLabel* lblState = nullptr;
    EtLabel* lblTitle = nullptr;
    EtLabel* lblSub = nullptr;
    EtLabel* lblBackend = nullptr;
    EtProgressBar* prgPos = nullptr;
    EtLabel* lblElapsed = nullptr;
    EtLabel* lblTotal = nullptr;
    EtButton* btnPause = nullptr;
    EtSwitch* swRepeat = nullptr;
    EtSwitch* swShuffle = nullptr;
    EtListBox* lstPlaylist = nullptr;
    bool playlistBuilt = false;
    uint64 shownPlaylistRevision = 0;
    int32 shownTrack = -1;
};

// Slideshow (skin/slideshow.xml).
//
class SlideshowWindow : public GuiWindow {
public:
    explicit SlideshowWindow(App& app) noexcept : GuiWindow(app, WinId::Slideshow, "slideshow.xml") {}

    void start(const std::vector<MediaEntry>& pictures, int32 index); // and activate
    int32 index() const { return cur; }
    int32 count() const { return static_cast<int32>(pictures.size()); }
    bool hasLoadedPicture() const { return imgSlide != nullptr && imgSlide->getVisible(); }

    void onInit() override;
    void onReady() override;
    void onActivate() override;
    void onDeactivate() override;
    bool onKey(const EtKey& key) override;
    bool onWheel(int32 rows) override;
    void onSettingsChanged(const SettingsChange& change) override;

private:
    void showPicture(int32 index);
    void step(int32 dir);
    void updateState();
    uint32 onSlideTimer(ExTimer* timer, ExCbInfo* cbinfo);

    EtImage* imgSlide = nullptr;
    EtLabel* lblError = nullptr;
    EtPanel* pnlInfo = nullptr;
    EtLabel* lblName = nullptr;
    EtLabel* lblMeta = nullptr;
    EtLabel* lblIndex = nullptr;
    EtLabel* lblState = nullptr;

    std::vector<MediaEntry> pictures;
    int32 cur = -1;
    bool paused = false;
    ExTimer slideTimer;
};

// Settings (skin/settings.xml).
//
class SettingsWindow : public GuiWindow {
public:
    explicit SettingsWindow(App& app) noexcept : GuiWindow(app, WinId::Settings, "settings.xml") {}

    void onInit() override;
    void onReady() override;
    void onActivate() override;
    void onDeactivate() override;
    bool onKey(const EtKey& key) override;
    void onSettingsChanged(const SettingsChange& change) override;

private:
    enum Row { RowPlayer = 0, RowVolume, RowSlide, RowHidden, RowRepeat, RowShuffle, RowTheme, RowRescan, RowDefaults, RowCount };
    void load();         // settings -> widgets
    void syncTheme();
    void setRow(int32 row);
    void adjust(int32 row, int32 dir);
    void reloadLibrary();
    void restoreDefaults();

    EtLabel* lblConfig = nullptr;
    EtPanel* pnlFocus = nullptr;
    EtLabel* lblPlayerInfo = nullptr;
    EtComboBox* cmbPlayer = nullptr;
    EtSlider* sldVolume = nullptr;
    EtLabel* lblVolume = nullptr;
    EtSpinBox* spnSlide = nullptr;
    EtSwitch* swHidden = nullptr;
    EtSwitch* swRepeat = nullptr;
    EtSwitch* swShuffle = nullptr;
    EtSwitch* swTheme = nullptr;
    EtLabel* lblTheme = nullptr;
    EtLabel* lblSrc[3] = { nullptr, nullptr, nullptr };
    EtButton* actionButtons[2] = { nullptr, nullptr };
    int32 actionBorderWidth[2] = { 0, 0 };
    uint32 actionBorderColor[2] = { 0U, 0U }; // authored Night colors
    int32 row = 0;
    bool loading = false;
};

#endif//__appkodi_windows_h__
