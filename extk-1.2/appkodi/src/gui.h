/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __appkodi_gui_h__
#define __appkodi_gui_h__

#include "player.h"
#include "settings.h"

#include <exui.h>

#include <map>
#include <memory>
#include <string>
#include <vector>

// GUI framework of appkodi, modelled on Kodi's window manager:
//
//   skin/<window>.xml   one libexui document per window (Kodi: one skin XML per window id).
//                       Loaded at run time with ExUiDoc, so the skin can be changed with
//                       extkbldr (preview reloads on save) without recompiling appkodi.
//   GuiWindow           behaviour of a window: binds the document's handlers by name, handles
//                       keys (remote-control style navigation) and player updates.
//   App                 window stack (activate / back), global key map, notifications,
//                       clock tick, settings and the player.

enum class WinId : int { Home = 0, Media, NowPlaying, Slideshow, Settings, Max };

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

    virtual void onInit() {}                 // document loaded: look up widgets, bind handlers
    virtual void onActivate() {}             // about to be shown
    virtual void onDeactivate() {}           // hidden
    virtual bool onKey(const ExUiKey& key) { return false; }
    virtual bool onWheel(int32 rows) { return false; } // rows > 0: down
    virtual void onTick() {}                 // every 500 ms while shown
    virtual void onPlayerChanged() {}        // also while hidden
    virtual void onSettingsChanged() {}

protected:
    // Required widget: a missing id is recorded and reported by App::init (skin error).
    template <typename T> T* req(const char* wid) {
        T* w = doc.get<T>(wid);
        if (w == nullptr) {
            missing.push_back(std::string(wid) + " (" + T::klass.tag + ")");
        }
        return w;
    }
    void bind(const char* handler, ExUiWidget::Handler fn);

    App& app;
    ExUiDoc doc;
    WinId wid;
    const char* skin;
    std::vector<std::string> missing;
    friend class App;
};

// helpers shared by the windows
namespace Gui {
std::string fit(const ExUiWidget* w, const std::string& text, int32 width = 0); // ellipsize to width
std::string items(const ExUiListBox* list, const std::vector<std::string>& rows); // '|' joined, fitted
void setText(ExUiLabel* label, const std::string& text);                           // fitted to the label
bool listKey(ExUiListBox* list, const ExUiKey& key);  // Up/Down/PageUp/PageDown/Home/End
void listWheel(ExUiListBox* list, int32 rows);
std::string entryRow(const MediaEntry& e);            // list row text for an entry
const char* entryGlyph(EntryType t);                  // big icon when there is no picture
bool isKey(const ExUiKey& key, char c);               // character key (also its shifted text)
}

class HomeWindow;
class MediaWindow;
class NowPlayingWindow;
class SlideshowWindow;
class SettingsWindow;

class App {
public:
    explicit App(ExUiHost& host) noexcept;
    ~App();

    bool init(const std::string& skinDir, const std::string& configFile, bool dryRun, std::string& err);
    void shutdown();

    // window stack
    void activate(WinId id);
    void back();
    WinId active() const { return stack.empty() ? WinId::Home : stack.back(); }

    // input from ExUiHost
    bool onKey(const ExUiKey& key);
    bool onButton(int button, int32 x, int32 y);

    void notify(const std::string& title, const std::string& msg = std::string()); // Kodi-style toast
    void settingsChanged();   // save and tell every window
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

    ExUiHost& host;
    Settings settings;
    Player player;
    std::string skinDir;

private:
    uint32 onTickTimer(ExTimer* timer, ExCbInfo* cbinfo);
    uint32 onToastTimer(ExTimer* timer, ExCbInfo* cbinfo);
    void dispatchPlayer();
    bool render(const std::string& file);

    std::unique_ptr<GuiWindow> windows[static_cast<int>(WinId::Max)];
    std::vector<WinId> stack;
    std::map<std::string, std::string> imageFiles; // resource id -> loaded file
    ExUiPanel* toast;
    ExUiLabel* toastTitle;
    ExUiLabel* toastMsg;
    ExTimer tickTimer;
    ExTimer toastTimer;
};

#endif//__appkodi_gui_h__
