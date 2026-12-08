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
    bool onKey(const ExUiKey& key) override;
    bool onWheel(int32 rows) override;
    void onTick() override;
    void onPlayerChanged() override;
    void onSettingsChanged() override;

private:
    enum Item { ItVideo = 0, ItMusic, ItPictures, ItFiles, ItSettings, ItQuit };
    void showSection(int32 item);
    void openItem(int32 item);
    void openRecent(int32 index);
    void setFocus(bool menu);
    void updateClock();
    void updateNowPlaying();

    ExUiListBox* lstMenu = nullptr;
    ExUiListBox* lstRecent = nullptr;
    ExUiLabel* lblClock = nullptr;
    ExUiLabel* lblDate = nullptr;
    ExUiLabel* lblSection = nullptr;
    ExUiLabel* lblSourceInfo = nullptr;
    ExUiLabel* lblEmpty = nullptr;
    ExUiPanel* pnlNowPlaying = nullptr;
    ExUiLabel* lblNpGlyph = nullptr;
    ExUiImage* imgNpCover = nullptr;
    ExUiLabel* lblNpState = nullptr;
    ExUiLabel* lblNpTitle = nullptr;
    ExUiLabel* lblNpTime = nullptr;
    ExUiProgressBar* prgNp = nullptr;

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
    void selectFirstFile();
    void playSelected();                       // open/play/view the selected entry
    const std::string& currentDir() const { return dir; }
    MediaKind currentKind() const { return kind; }
    int32 entryCount() const { return static_cast<int32>(entries.size()); }

    void onInit() override;
    void onActivate() override;
    void onDeactivate() override;
    bool onKey(const ExUiKey& key) override;
    bool onWheel(int32 rows) override;
    void onPlayerChanged() override;
    void onSettingsChanged() override;

private:
    void activateEntry(int32 index);
    void enqueueEntry(int32 index);
    void goUp();
    void refreshList(const std::string& selectPath);
    void updateInfo();
    void setSort(SortMode mode);
    bool isSourceRoot(const std::string& dir) const;
    void loadThumb();
    uint32 onThumbTimer(ExTimer* timer, ExCbInfo* cbinfo);

    ExUiLabel* lblTitle = nullptr;
    ExUiLabel* lblPath = nullptr;
    ExUiTabBar* tabSort = nullptr;
    ExUiListBox* lstItems = nullptr;
    ExUiLabel* lblEmpty = nullptr;
    ExUiLabel* lblGlyph = nullptr;
    ExUiImage* imgThumb = nullptr;
    ExUiLabel* lblName = nullptr;
    ExUiLabel* lblType = nullptr;
    ExUiLabel* lblDetail[3] = { nullptr, nullptr, nullptr };
    ExUiButton* btnOpen = nullptr;
    ExUiButton* btnQueue = nullptr;
    ExUiLabel* lblNowPlaying = nullptr;

    MediaKind kind = MediaKind::Music;
    std::string dir;                    // "" = sources root
    std::vector<MediaEntry> entries;
    ExTimer thumbTimer;                 // decode the thumbnail once the selection settles
};

// Now playing / OSD (skin/nowplaying.xml).
//
class NowPlayingWindow : public GuiWindow {
public:
    explicit NowPlayingWindow(App& app) noexcept : GuiWindow(app, WinId::NowPlaying, "nowplaying.xml") {}

    void onInit() override;
    void onActivate() override;
    bool onKey(const ExUiKey& key) override;
    bool onWheel(int32 rows) override;
    void onTick() override;
    void onPlayerChanged() override;
    void onSettingsChanged() override;

private:
    void updateTrack();
    void updateTime();

    ExUiLabel* lblGlyph = nullptr;
    ExUiImage* imgCover = nullptr;
    ExUiLabel* lblQueueInfo = nullptr;
    ExUiLabel* lblState = nullptr;
    ExUiLabel* lblTitle = nullptr;
    ExUiLabel* lblSub = nullptr;
    ExUiLabel* lblBackend = nullptr;
    ExUiProgressBar* prgPos = nullptr;
    ExUiLabel* lblElapsed = nullptr;
    ExUiLabel* lblTotal = nullptr;
    ExUiButton* btnPause = nullptr;
    ExUiSwitch* swRepeat = nullptr;
    ExUiSwitch* swShuffle = nullptr;
    ExUiListBox* lstPlaylist = nullptr;
    std::string shownPlaylist;          // rows currently in lstPlaylist
};

// Slideshow (skin/slideshow.xml).
//
class SlideshowWindow : public GuiWindow {
public:
    explicit SlideshowWindow(App& app) noexcept : GuiWindow(app, WinId::Slideshow, "slideshow.xml") {}

    void start(const std::vector<MediaEntry>& pictures, int32 index); // and activate
    int32 index() const { return cur; }
    int32 count() const { return static_cast<int32>(pictures.size()); }

    void onInit() override;
    void onActivate() override;
    void onDeactivate() override;
    bool onKey(const ExUiKey& key) override;
    bool onWheel(int32 rows) override;
    void onSettingsChanged() override;

private:
    void showPicture(int32 index);
    void step(int32 dir);
    void updateState();
    uint32 onSlideTimer(ExTimer* timer, ExCbInfo* cbinfo);

    ExUiImage* imgSlide = nullptr;
    ExUiLabel* lblError = nullptr;
    ExUiPanel* pnlInfo = nullptr;
    ExUiLabel* lblName = nullptr;
    ExUiLabel* lblMeta = nullptr;
    ExUiLabel* lblIndex = nullptr;
    ExUiLabel* lblState = nullptr;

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
    void onActivate() override;
    bool onKey(const ExUiKey& key) override;
    void onSettingsChanged() override;

private:
    enum Row { RowPlayer = 0, RowVolume, RowSlide, RowHidden, RowRepeat, RowShuffle, RowCount };
    void load();         // settings -> widgets
    void setRow(int32 row);
    void adjust(int32 row, int32 dir);

    ExUiLabel* lblConfig = nullptr;
    ExUiPanel* pnlFocus = nullptr;
    ExUiLabel* lblPlayerInfo = nullptr;
    ExUiComboBox* cmbPlayer = nullptr;
    ExUiSlider* sldVolume = nullptr;
    ExUiLabel* lblVolume = nullptr;
    ExUiSpinBox* spnSlide = nullptr;
    ExUiSwitch* swHidden = nullptr;
    ExUiSwitch* swRepeat = nullptr;
    ExUiSwitch* swShuffle = nullptr;
    ExUiLabel* lblSrc[3] = { nullptr, nullptr, nullptr };
    int32 row = 0;
    bool loading = false;
};

#endif//__appkodi_windows_h__
