/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __gui_h__
#define __gui_h__

#include "player.h"
#include "settings.h"

#include <etbuilder.h>

#include <map>
#include <memory>
#include <string>
#include <vector>

// GUI framework of appkodi, modelled on Kodi's window manager:
//
//   skin/<window>.xml   one libextk document per window (Kodi: one skin XML per window id).
//                       Loaded at run time with EtDoc, so the skin can be changed with
//                       extkbldr (preview reloads on save) without recompiling appkodi.
//   GuiWindow           behaviour of a window: binds the document's handlers by name, handles
//                       keys (remote-control style navigation) and player updates.
//   App                 window stack (activate / back), global key map, notifications,
//                       clock tick, settings and the player.

enum class WinId : int { Home = 0, Media, NowPlaying, Slideshow, Settings, Max };

struct SettingsChange {
    bool player;
    bool volume;
    bool slideshow;
    bool visibility;
    bool playback;
    bool sort;
    bool sources;
    bool theme;
};

class App;

class GuiWindow {
public:
    GuiWindow(App& app, WinId id, const char* skinFile) noexcept;
    virtual ~GuiWindow() {}

    bool load(const std::string& skinDir, ExWidget* parent, std::string& report);
    void show(bool on);
    bool isShown() const;
    WinId id() const { return wid; }
    const char* skinFile() const { return skin; }

    virtual void onInit() {}                 // record widget and event requirements; do not dereference them
    virtual void onReady() {}                // every skin contract is valid; initialize live behavior
    virtual void onActivate() {}             // about to be shown
    virtual void onDeactivate() {}           // hidden
    virtual bool onKey(const EtKey& key) { return false; }
    virtual bool onWheel(int32 rows) { return false; } // rows > 0: down
    virtual void onTick() {}                 // every 500 ms while shown
    virtual void onPlayerChanged() {}        // also while hidden
    virtual void onSettingsChanged(const SettingsChange&) {}

protected:
    // Record all missing or mistyped widgets before using any of them.
    template <typename T> T* req(const char* wid) {
        T* w = doc.get<T>(wid);
        if (w == nullptr) {
            const EtWidget* actual = doc.find(wid);
            missing.push_back(std::string(wid) + " (expected " + T::klass.tag +
                              (actual != nullptr ? std::string(", found ") + actual->uiClass()->tag : "") + ")");
        }
        return w;
    }
    void bind(const char* id, EtEvent event, const char* handler, EtWidget::Handler fn);

    App& app;
    EtDoc doc;
    WinId wid;
    const char* skin;
    std::vector<std::string> missing;
    friend class App;

private:
    void bindNavigation();
    void prepareNavigation();
    EtXmlButton* navHome = nullptr;
    EtXmlButton* navBack = nullptr;
};

// helpers shared by the windows
namespace Gui {
std::string fit(const EtWidget* w, const std::string& text, int32 width = 0); // ellipsize to width
std::string items(const EtListBox* list, const std::vector<std::string>& rows); // '|' joined, fitted
void setText(EtLabel* label, const std::string& text);                           // fitted to the label
bool listKey(EtListBox* list, const EtKey& key);  // Up/Down/PageUp/PageDown/Home/End
void listWheel(EtListBox* list, int32 rows);
std::string entryRow(const MediaEntry& e);            // list row text for an entry
const char* entryGlyph(EntryType t);                  // big icon when there is no picture
bool isKey(const EtKey& key, char c);               // character key (also its shifted text)
}

class HomeWindow;
class MediaWindow;
class NowPlayingWindow;
class SlideshowWindow;
class SettingsWindow;

class App {
public:
    explicit App(EtHost& host) noexcept;
    ~App();

    bool init(const std::string& skinDir, const std::string& configFile, bool dryRun, std::string& err);
    bool checkSkin(const std::string& skinDir, std::string& err); // no settings, playback or media scan
    void shutdown();

    // window stack
    void activate(WinId id);
    void goHome();
    void back();
    WinId active() const { return stack.empty() ? WinId::Home : stack.back(); }
    bool canGoBack() const { return stack.size() > 1U; }

    // input from EtHost
    uint32 hostKey(EtHost*, EtHostKey* offer);
    uint32 hostButton(EtHost*, EtHostButton* event);
    uint32 hostClose(EtHost*, EtHostClose* request);
    bool onKey(const EtKey& key);
    bool onButton(int button, int32 x, int32 y);

    void notify(const std::string& title, const std::string& msg = std::string()); // Kodi-style toast
    bool settingsChanged();   // save and notify each window of only what changed
    bool hasDayTheme() const { return !dayPalette.empty(); }
    uint32 themeColor(uint32 nightColor) const; // resolve an authored ARGB swatch, preserving alpha
    void reloadLibrary();
    void changeVolume(int32 delta);
    void quit();

    // dynamic image resources (after the skin is loaded); an empty file unloads the id
    bool setImage(const std::string& id, const std::string& file);

    HomeWindow& home();
    MediaWindow& media();
    NowPlayingWindow& nowPlaying();
    SlideshowWindow& slideshow();
    SettingsWindow& settingsWin();

    bool snapshot(const std::string& dir, std::string& err); // headless: every window to PNG

    EtHost& host;
    Settings settings;
    Player player;
    std::string skinDir;

private:
    uint32 onTickTimer(ExTimer* timer, ExCbInfo* cbinfo);
    uint32 onToastTimer(ExTimer* timer, ExCbInfo* cbinfo);
    void dispatchPlayer();
    bool loadDayPalette(const std::string& dir, std::string& err);
    bool loadSkin(const std::string& dir, std::string& err);
    void captureSkinColors(EtWidget& widget);
    void applyTheme();
    bool render(const std::string& file);

    struct SkinColors {
        EtWidget* widget;
        uint32 bg;
        uint32 fg;
        uint32 border;
    };

    std::unique_ptr<GuiWindow> windows[static_cast<int>(WinId::Max)];
    std::vector<WinId> stack;
    std::map<std::string, std::string> imageFiles; // resource id -> loaded file
    std::map<uint32, uint32> dayPalette;           // authored RGB -> Day RGB
    std::vector<SkinColors> skinColors;
    Settings displayedSettings; // compare UI settings changes without refreshing unrelated windows
    EtPanel* toast;
    EtLabel* toastTitle;
    EtLabel* toastMsg;
    ExTimer tickTimer;
    ExTimer toastTimer;
};

#endif//__gui_h__
