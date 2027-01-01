//
// Copyright (C) 2007 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     MIT
//
// Drives appkodi without a display: keys go through App::onKey exactly as ExHost delivers
// them, and the player runs a real child process (a silent custom command) so start, pause,
// automatic next track, skip and stop are exercised end to end.
// usage: selftest <skin dir> <appkodi.ini> <out.png>   (the ini points at test/mkmedia.py output)
//

#include "windows.h"
#include <extextlayout.h>

#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>

#include <sys/resource.h>
#include <unistd.h>

static int failures = 0;

static void expect(bool cond, const char* what) {
    printf("  %s %s\n", cond ? "ok  " : "FAIL", what);
    if (!cond) {
        ++failures;
    }
}

static void checkFailedSave(Settings settings, const std::string& original) {
    // The complete INI fits in the stream buffer. The write fails on close.
    settings.volume = 42;
    std::string error;
    struct rlimit limit{};
    if (getrlimit(RLIMIT_FSIZE, &limit) != 0) {
        expect(false, "read file size limit");
        return;
    }
    const auto previous = std::signal(SIGXFSZ, SIG_IGN);
    const struct rlimit small{32, limit.rlim_max};
    const bool limited = setrlimit(RLIMIT_FSIZE, &small) == 0;
    const bool saved = limited && settings.save(error);
    const bool restored = setrlimit(RLIMIT_FSIZE, &limit) == 0;
    std::signal(SIGXFSZ, previous);
    expect(limited && restored && !saved && !error.empty(), "short settings write reports failure");
    std::ifstream in(settings.path);
    std::ostringstream contents;
    contents << in.rdbuf();
    expect(contents.str() == original, "short settings write preserves the complete original file");
}

static ExKey key(ExKeyCode code) {
    ExKey k;
    k.code = code;
    return k;
}

static void checkCovers(const std::string& output) {
    // Use a separate directory so no other cover takes precedence.
    std::string dir = output + ".covers-XXXXXX";
    if (!mkdtemp(dir.data())) {
        expect(false, "create cover directory");
        return;
    }
    const std::string path = dir + "/cover.gif";
    // Two frames, red then blue. A still image always uses the first.
    static constexpr unsigned char gif[] = {
        'G','I','F','8','9','a', 1,0,1,0, 0x80,0,0, 255,0,0, 0,0,255,
        0x2c, 0,0,0,0,1,0,1,0,0, 2,2,0x44,1,0,
        0x2c, 0,0,0,0,1,0,1,0,0, 2,2,0x4c,1,0, 0x3b
    };
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(gif), sizeof(gif));
    file.close();
    expect(bool(file), "write GIF cover");
    const auto resources = ExRes::makeIsolated();
    std::string error;
    int32 w = 0, h = 0;
#ifndef EX_NO_GIF
    expect(Library::classify("animated.GIF") == EntryType::Picture && Library::findCover(dir) == path,
           "GIF pictures and covers are enabled");
    expect(Library::imageSize(path, w, h) && w == 1 && h == 1, "GIF logical screen size");
    expect(resources->loadImage("cover", path, error), "load GIF cover");
    const auto* image = resources->image("cover");
    uint32 pixel = 0;
    expect(image && image->getPixel(0, 0, pixel) && pixel == 0xffff0000U, "GIF cover uses the first frame");
#else
    expect(Library::classify("animated.GIF") == EntryType::Other && Library::findCover(dir).empty(),
           "GIF pictures and covers are disabled");
    expect(!Library::imageSize(path, w, h) && !resources->loadImage("cover", path, error),
           "GIF metadata and pixels are disabled");
#endif
    unlink(path.c_str());
    // A two-pixel, one-bit TIFF. The strip follows the first directory.
    static constexpr unsigned char tiff[] = {
        'I','I',42,0, 8,0,0,0, 5,0,
        0,1,3,0, 1,0,0,0, 2,0,0,0,
        1,1,3,0, 1,0,0,0, 1,0,0,0,
        6,1,3,0, 1,0,0,0, 1,0,0,0,
        17,1,4,0, 1,0,0,0, 74,0,0,0,
        23,1,4,0, 1,0,0,0, 1,0,0,0,
        0,0,0,0, 0x80
    };
    for (const auto* name : {"/folder.tif", "/Cover.tiff"}) {
        const std::string cover = dir + name;
        std::ofstream out(cover, std::ios::binary);
        out.write(reinterpret_cast<const char*>(tiff), sizeof(tiff));
        out.close();
        expect(bool(out), "write TIFF cover");
#ifndef EX_NO_TIFF
        expect(Library::classify("scan.TIF") == EntryType::Picture &&
               Library::classify("scan.TiFf") == EntryType::Picture && Library::findCover(dir) == cover,
               "TIFF pictures and covers are enabled");
        expect(Library::imageSize(cover, w, h) && w == 2 && h == 1, "TIFF first page size");
        expect(resources->loadImage("scan", cover, error), "load TIFF cover");
        const auto* scan = resources->image("scan");
        uint32 color = 0;
        expect(scan && scan->getPixel(0, 0, color) && color == 0xffffffffU &&
               scan->getPixel(1, 0, color) && color == 0xff000000U, "TIFF cover pixels");
#else
        expect(Library::classify("scan.TIF") == EntryType::Other &&
               Library::classify("scan.TiFf") == EntryType::Other && Library::findCover(dir).empty(),
               "TIFF pictures and covers are disabled");
        expect(!Library::imageSize(cover, w, h) && !resources->loadImage("scan", cover, error),
               "TIFF metadata and pixels are disabled");
#endif
        unlink(cover.c_str());
    }
    rmdir(dir.c_str());
}

static void checkEllipsis() {
    ExLabel label;
    label.setFontSize(24);
    ExglCtx gc;
    gc.font = ExRes::get().font("");
    gc.fontSize = 24.;
    ExTextLayout line;
    const std::string prefix = u8"\u1112\u1161\u11ab" "e\u0301";
    const std::string clipped = prefix + u8"\u2026";
    expect(line.shape(&gc, clipped), "measure the displayed ellipsis");
    const int32 width = static_cast<int32>(std::ceil(line.width()));
    const auto text = prefix + std::string(4096, 'W');
    expect(Gui::fit(&label, text, width) == clipped, "ellipsize a long label after complete graphemes");
    expect(Gui::fit(&label, prefix, width) == prefix, "keep the original decomposed spelling");
    expect(Gui::fit(&label, text, 1).empty(), "omit the ellipsis if it does not fit");
    label.setGeometry(0, 0, 8, 40);
    expect(Gui::fit(&label, text).empty(), "respect the left and right padding of a narrow label");
}

static ExKey chr(char c) {
    ExKey k;
    k.code = ExKeyCode::Char;
    k.ch = static_cast<char32_t>(c);
    k.text = std::string(1, c);
    return k;
}

template <typename T>
static T* skinWidget(ExHost& host, const char* screenId, const char* widgetId) {
    for (ExWidget* w = host.window()->getChildHead(); w != nullptr; w = w->getBroNext()) {
        if (!ExIsBase<ExScreen>(w)) continue;
        auto* screen = static_cast<ExScreen*>(w);
        if (screen->getId() != screenId) continue;
        auto* widget = screen->findById(widgetId);
        return widget != nullptr && ExIsBase<T>(widget) ? static_cast<T*>(widget) : nullptr;
    }
    return nullptr;
}

static bool clickNavigation(ExHost& host, const char* screenId, const char* widgetId) {
    auto* button = skinWidget<ExXmlButton>(host, screenId, widgetId);
    if (button == nullptr || !button->isVisible() || !button->getEnabled()) return false;
    button->emit(ExEvent::Click, 0);
    return true;
}

static uint32 screenCorner(ExHost& host) {
    ExWindow* window = host.window();
    (void)window->render();
    uint32 color = 0U;
    (void)window->canvas->fbo.getPixel(0, 0, color);
    return color;
}

static unsigned pixelLightness(uint32 color) {
    return (3U * ((color >> 16U) & 255U) + 6U * ((color >> 8U) & 255U) + (color & 255U)) / 10U;
}

static char procState(pid_t pid) { // 'S' sleeping, 'T' stopped, ... ; 0 if gone
    std::ifstream in("/proc/" + std::to_string(pid) + "/stat");
    std::string line;
    if (!std::getline(in, line)) {
        return 0;
    }
    const size_t p = line.rfind(')');
    return (p != std::string::npos && p + 2 < line.size()) ? line[p + 2] : 0;
}

// poll the player like its timer does, until 'done' or the timeout
template <typename F> static bool waitFor(App& app, F done, int ms) {
    const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
    do {
        app.player.poll();
        if (done()) {
            return true;
        }
        usleep(20000);
    } while (std::chrono::steady_clock::now() < until);
    return false;
}

int main(int argc, char* argv[]) {
    // Also used as a player that ignores SIGTERM, without leaving a shell or sleep process.
    if (argc == 3 && strcmp(argv[1], "--ignore-term") == 0) {
        std::signal(SIGTERM, SIG_IGN);
        std::ofstream ready(argv[2]);
        ready.close();
        if (!ready) {
            return EXIT_FAILURE;
        }
        for (;;) {
            pause();
        }
    }
    if (argc != 4) {
        fprintf(stderr, "usage: selftest <skin dir> <appkodi.ini> <out.png>\n");
        return EXIT_FAILURE;
    }
    ExHost host(argc, argv);
    if (!host.open("appkodi selftest", 1280, 720, ExHost::Headless)) {
        return host.finish(1);
    }
    App app(host);
    std::string err;
    if (!app.init(argv[1], argv[2], false, err)) {
        fprintf(stderr, "selftest: %s\n", err.c_str());
        return host.finish(1);
    }
    checkEllipsis();
    int errors = 0;
    expect(app.player.onError.rebind<Player, const std::string>(
        [&errors](Player*, const std::string* msg) {
            ++errors;
            printf("  (player error: %s)\n", msg->c_str());
        }), "replace player error handler");
    // silent player: each "track" is a 0.3 s child process
    app.settings.player = PlayerChoice::Custom;
    app.settings.customCommand = "sh -c 'sleep 0.3' {file}";

    printf("library\n");
    const auto recent = Library::recent(app.settings.sourcesOf(MediaKind::Music), MediaKind::Music, false, 2U);
    expect(recent.size() == 2U && recent[0].name == "01 Neon Avenue.wav" && recent[1].name == "02 Midnight Signal.wav",
           "recent files return the requested newest entries in order");
    if (recent.size() != 2U) {
        app.shutdown();
        return host.finish(1);
    }
    expect(Library::classify("poster.JPEG") == EntryType::Picture, "uppercase JPEG extension");
    checkCovers(argv[3]);

    printf("home\n");
    expect(app.active() == WinId::Home, "starts at home");
    const auto* rootBack = skinWidget<ExXmlButton>(host, "home", "btnNavBack");
    expect(!app.canGoBack() && rootBack != nullptr && !rootBack->getVisible(),
           "the Home screen hides Back at the root");
    expect(clickNavigation(host, "home", "btnNavHome") && app.active() == WinId::Home && !app.canGoBack(),
           "clicking Home at the root is a no-op");
    expect(app.hasDayTheme() && app.settings.theme == SkinTheme::Night && pixelLightness(screenCorner(host)) < 100U,
           "stock skin defaults to a dark Night canvas");
    (void)app.onKey(key(ExKeyCode::Down));
    (void)app.onKey(key(ExKeyCode::Return));
    expect(app.active() == WinId::Media && app.media().currentKind() == MediaKind::Music, "Down, Enter opens music");

    printf("media\n");
    expect(app.media().entryCount() == 3, "single source opened directly: .., 2 albums");
    (void)app.onKey(key(ExKeyCode::Return)); // first album is preselected
    expect(app.media().entryCount() == 6, "album: .. + 5 tracks");
    (void)app.onKey(key(ExKeyCode::Return)); // first track is preselected
    expect(app.player.state() == Player::State::Playing && app.player.index() == 0, "Enter plays track 1");
    expect(app.player.playlist().size() == 5U, "playlist holds the folder's tracks");
    const pid_t first = app.player.childPid();
    expect(first > 0 && procState(first) != 0, "player process runs");

    printf("transport\n");
    (void)app.onKey(chr(' '));
    expect(app.player.state() == Player::State::Paused, "Space pauses");
    expect(waitFor(app, [&]() { return procState(first) == 'T'; }, 500), "process group is stopped (SIGSTOP)");
    (void)app.onKey(chr(' '));
    expect(app.player.state() == Player::State::Playing && procState(first) != 'T', "Space resumes (SIGCONT)");
    expect(waitFor(app, [&]() { return app.player.index() == 1; }, 3000), "track end advances to track 2");
    (void)app.onKey(chr('.'));
    expect(app.player.index() == 2, "'.' skips to track 3");
    (void)app.onKey(chr(','));
    expect(app.player.index() == 1, "',' goes back to track 2");
    (void)app.onKey(key(ExKeyCode::Tab));
    expect(app.active() == WinId::NowPlaying, "Tab opens now playing");
    (void)app.onKey(key(ExKeyCode::Right));
    expect(app.player.index() == 2, "Right in now playing: next");
    expect(waitFor(app, [&]() { return app.player.state() == Player::State::Playing && app.player.childPid() > 0; }, 1500),
           "rapid track changes start the last requested track");
    const pid_t last = app.player.childPid();
    (void)app.onKey(chr('x'));
    expect(app.player.state() == Player::State::Stopped, "X makes the transport stop immediately");
    expect(waitFor(app, [&]() { return app.player.childPid() <= 0 && procState(last) == 0; }, 1500),
           "poll reaps the stopped child");
    (void)app.onKey(key(ExKeyCode::Escape));
    expect(app.active() == WinId::Media, "Esc returns to the media window");

    printf("theme\n");
    auto* mediaList = skinWidget<ExListBox>(host, "media", "lstItems");
    expect(mediaList != nullptr, "media list is present before theme changes");
    if (mediaList != nullptr) {
        const int32 originalRowHeight = mediaList->getItemHeight();
        mediaList->setItemHeight(120); // force actual scrolling even with the small media fixture
        (void)app.onKey(key(ExKeyCode::End));
        const int32 selected = mediaList->getSelected(), scroll = mediaList->getScroll();
        expect(selected > 1 && scroll > 0, "theme test has a nondefault selection and scroll position");
        app.settings.customCommand = "sh -c 'sleep 10' {file}";
        expect(app.settingsChanged(), "theme fixture finishes configuring the player before toggling the palette");
        (void)app.onKey(key(ExKeyCode::Return));
        const pid_t themePid = app.player.childPid();
        const int32 playing = app.player.index();
        const uint64 revision = app.player.playlistRevision();
        const auto directory = app.media().currentDir();
        const auto* cover = ExRes::get().image("cover");
        const uint32 night = screenCorner(host);
        expect(themePid > 0 && playing > 0 && app.player.state() == Player::State::Playing && cover != nullptr,
               "theme test starts real playback with a loaded cover");
        app.settings.theme = SkinTheme::Day;
        expect(app.settingsChanged(), "live theme change saves its setting");
        const uint32 day = screenCorner(host);
        expect(pixelLightness(day) > pixelLightness(night) + 75U && ((day >> 24U) & 255U) == 255U,
               "switching to Day repaints the visible Media background");
        expect(app.themeColor(0U) == 0U &&
                   app.themeColor((night & 0x00FFFFFFU) | 0x7A000000U) == ((day & 0x00FFFFFFU) | 0x7A000000U),
               "Day keeps the inherited-color sentinel and authored alpha");
        auto* themedList = skinWidget<ExListBox>(host, "media", "lstItems");
        expect(app.active() == WinId::Media && themedList == mediaList &&
                   themedList->getSelected() == selected && themedList->getScroll() == scroll &&
                   app.media().currentDir() == directory,
               "theme change keeps the active Media view, selection and scroll position");
        expect(app.player.state() == Player::State::Playing && app.player.childPid() == themePid &&
                   app.player.index() == playing && app.player.playlistRevision() == revision &&
                   procState(themePid) != 0 && ExRes::get().image("cover") == cover,
               "theme change keeps playback, the playlist and the cover resource");

        (void)app.onKey(chr('s'));
        (void)app.onKey(key(ExKeyCode::Home));
        for (int i = 0; i < 6; ++i) (void)app.onKey(key(ExKeyCode::Down));
        const auto themeLabel = [&]() {
            const auto* label = skinWidget<ExLabel>(host, "settings", "lblTheme");
            return label != nullptr ? label->getText() : std::string();
        };
        (void)app.onKey(key(ExKeyCode::Left));
        expect(app.settings.theme == SkinTheme::Night && themeLabel() == "야간", "Left selects Night in Settings");
        (void)app.onKey(key(ExKeyCode::Right));
        const auto* themeSwitch = skinWidget<ExSwitch>(host, "settings", "swTheme");
        Settings persisted;
        expect(app.settings.theme == SkinTheme::Day && themeLabel() == "주간" &&
                   themeSwitch != nullptr && themeSwitch->getChecked() &&
                   persisted.load(argv[2]) && persisted.theme == SkinTheme::Day,
               "Right selects Day, reflects it in Settings and persists it to the INI");
        (void)app.onKey(key(ExKeyCode::Return));
        expect(app.settings.theme == SkinTheme::Night && themeLabel() == "야간", "Enter toggles the theme back to Night");
        (void)app.onKey(key(ExKeyCode::Home));
        (void)app.onKey(key(ExKeyCode::Escape));
        expect(app.active() == WinId::Media && screenCorner(host) == night,
               "returning to Night restores the live Media canvas");
        expect(app.player.childPid() == themePid && app.player.state() == Player::State::Playing,
               "keyboard toggles keep the same player process");

        printf("screen navigation\n");
        (void)app.onKey(key(ExKeyCode::Tab)); // Home → Media → Now Playing
        expect(app.active() == WinId::NowPlaying && app.canGoBack(), "Now Playing is stacked over Media");
        (void)app.onKey(chr('s')); // Home → Media → Now Playing → Settings
        expect(app.active() == WinId::Settings && app.canGoBack(), "Settings opens over Now Playing");
        expect(clickNavigation(host, "settings", "btnNavBack") && app.active() == WinId::NowPlaying && app.canGoBack(),
               "clicking Back on Settings returns to Now Playing");
        expect(clickNavigation(host, "nowplaying", "btnNavBack") && app.active() == WinId::Media &&
                   app.canGoBack() && app.media().currentDir() == directory,
               "clicking Back on Now Playing returns to the same Media folder");
        expect(clickNavigation(host, "media", "btnNavBack") && app.active() == WinId::Home &&
                   !app.canGoBack() && app.media().currentDir() == directory,
               "clicking Back on Media returns to Home, not the parent folder");

        app.activate(WinId::Media);
        (void)app.onKey(key(ExKeyCode::Tab));
        (void)app.onKey(chr('s'));
        expect(app.active() == WinId::Settings && clickNavigation(host, "settings", "btnNavHome") &&
                   app.active() == WinId::Home && !app.canGoBack(),
               "clicking Home from a deep stack skips directly to its root");
        const auto* homeBack = skinWidget<ExXmlButton>(host, "home", "btnNavBack");
        (void)app.onKey(key(ExKeyCode::Escape));
        expect(app.active() == WinId::Home && homeBack != nullptr && !homeBack->getVisible(),
               "Back remains hidden and Escape cannot restore the discarded stack");
        (void)app.onKey(key(ExKeyCode::Tab));
        app.activate(WinId::Media);
        expect(clickNavigation(host, "media", "btnNavBack") && app.active() == WinId::NowPlaying,
               "Media Back follows the previous view even when it isn't Home");
        expect(clickNavigation(host, "nowplaying", "btnNavBack") && app.active() == WinId::Home && !app.canGoBack(),
               "Back from the only child returns to the root");
        expect(app.player.state() == Player::State::Playing && app.player.childPid() == themePid &&
                   app.player.index() == playing && app.player.playlistRevision() == revision &&
                   procState(themePid) != 0,
               "Home and Back preserve the playing process, track and playlist");

        app.activate(WinId::Media); // restore the view needed by the existing queue tests
        if (auto* list = skinWidget<ExListBox>(host, "media", "lstItems")) list->setItemHeight(originalRowHeight);
        app.player.stop();
        expect(waitFor(app, [&]() { return app.player.childPid() <= 0; }, 1500), "theme test player is reaped");
        app.settings.customCommand = "sh -c 'sleep 0.3' {file}";
    }

    printf("queue\n");
    (void)app.onKey(key(ExKeyCode::BackSpace));
    expect(app.media().entryCount() == 3, "Backspace goes up to the album list");
    (void)app.onKey(key(ExKeyCode::Down)); // second album
    int changes = 0;
    ExCallback dispatch;
    auto& changed = app.player.onChanged;
    expect(dispatch.tryCopyFrom(changed), "save the normal change handler");
    expect(changed.rebind<Player, const void>([&](Player* sender, const void* data) {
        ++changes;
        return dispatch(sender, data);
    }), "delegate player changes while counting notifications");
    (void)app.onKey(chr('q'));
    expect(app.player.playlist().size() == 8U && app.player.state() == Player::State::Playing,
           "Q on a folder queues its 3 tracks and playback resumes");
    expect(changes == 1 && app.player.index() == 5, "one change notification starts at the first newly queued track");
    expect(changed.reset() && changed.tryCopyFrom(dispatch), "restore the normal change handler");
    (void)app.onKey(chr('x'));
    expect(waitFor(app, [&]() { return app.player.childPid() <= 0; }, 1500), "queued track is reaped after stopping");

    printf("shuffle\n");
    const auto& sample = recent;
    app.settings.shuffle = true;
    app.settings.repeat = false;
    app.player.setPlaylist(sample, 0);
    expect(waitFor(app, [&]() { return app.player.index() == 1; }, 2000), "shuffle visits the other unplayed track");
    expect(waitFor(app, [&]() { return !app.player.active(); }, 2000), "shuffle without repeat stops after all tracks");
    app.settings.repeat = true;
    app.player.setDryRun(true);
    auto three = sample;
    three.push_back(sample.front()); // duplicate paths still occupy independent queue positions
    app.player.setPlaylist(three, 0);
    std::vector<int32> order{app.player.index()};
    for (int i = 0; i < 8; ++i) {
        app.player.next();
        order.push_back(app.player.index());
    }
    expect(std::set<int32>(order.begin(), order.begin() + 3).size() == 3U &&
               std::set<int32>(order.begin() + 3, order.begin() + 6).size() == 3U &&
               std::set<int32>(order.begin() + 6, order.end()).size() == 3U &&
               order[2] != order[3] && order[5] != order[6],
           "repeat reshuffles in complete passes with no duplicate at the boundary");
    app.player.prev();
    expect(app.player.index() == order[7], "previous follows shuffle history");
    app.player.next();
    expect(app.player.index() == order[8], "next returns to the track after moving back in shuffle history");
    app.player.stop();
    app.player.setDryRun(false);
    app.settings.repeat = false;
    app.settings.shuffle = false;

    printf("responsive stop\n");
    const std::string marker = std::string(argv[3]) + ".ready";
    unlink(marker.c_str());
    app.settings.customCommand = std::string("\"") + argv[0] + "\" --ignore-term {file}";
    MediaEntry stubborn = sample.front();
    stubborn.path = marker;
    app.player.setPlaylist({stubborn}, 0);
    expect(waitFor(app, [&]() { return access(marker.c_str(), F_OK) == 0; }, 1500), "test player is ignoring SIGTERM");
    const pid_t stubbornPid = app.player.childPid();
    const auto t0 = std::chrono::steady_clock::now();
    (void)app.onKey(chr('x'));
    expect(std::chrono::steady_clock::now() - t0 < std::chrono::milliseconds(400) &&
               app.player.state() == Player::State::Stopped,
           "X does not wait for the SIGTERM grace period");
    expect(waitFor(app, [&]() { return app.player.childPid() <= 0 && procState(stubbornPid) == 0; }, 1800),
           "SIGKILL and polling reap an uncooperative child");
    unlink(marker.c_str());
    app.settings.customCommand = "sh -c 'sleep 0.3' {file}";

    printf("pictures\n");
    (void)app.onKey(key(ExKeyCode::Escape));
    expect(app.active() == WinId::Home, "Esc returns home");
    (void)app.onKey(key(ExKeyCode::Down));
    (void)app.onKey(key(ExKeyCode::Return));
    expect(app.active() == WinId::Media && app.media().currentKind() == MediaKind::Pictures, "pictures window");
    (void)app.onKey(key(ExKeyCode::Return)); // first set ("Home")
    (void)app.onKey(key(ExKeyCode::Return)); // first picture
    expect(app.active() == WinId::Slideshow && app.slideshow().count() == 2, "Enter starts the slideshow");
    (void)app.onKey(key(ExKeyCode::Right));
    expect(app.slideshow().index() == 1, "Right shows the next picture");
    (void)app.onKey(key(ExKeyCode::Right));
    expect(app.slideshow().index() == 0, "slideshow wraps around");
    expect(clickNavigation(host, "slideshow", "btnNavBack") && app.active() == WinId::Media,
           "clicking Back leaves the slideshow");

    printf("settings\n");
    (void)app.onKey(chr('s'));
    expect(app.active() == WinId::Settings, "S opens settings");
    const int32 vol = app.settings.volume;
    (void)app.onKey(key(ExKeyCode::Down));
    (void)app.onKey(key(ExKeyCode::Right));
    expect(app.settings.volume == vol + 5, "Down, Right raises the volume");
    std::ifstream ini(argv[2]);
    std::stringstream ss;
    ss << ini.rdbuf();
    expect(ss.str().find("volume=" + std::to_string(vol + 5)) != std::string::npos, "settings saved to the ini file");
    checkFailedSave(app.settings, ss.str());

    (void)app.onKey(key(ExKeyCode::Escape));
    (void)app.onKey(key(ExKeyCode::Escape));
    (void)app.onKey(key(ExKeyCode::Up));
    (void)app.onKey(key(ExKeyCode::Return)); // music; the selected album is first on opening
    (void)app.onKey(key(ExKeyCode::Return)); // first album
    expect(app.media().entryCount() == 6, "hidden track is filtered before changing settings");
    (void)app.onKey(chr('s'));
    (void)app.onKey(key(ExKeyCode::Down));
    (void)app.onKey(key(ExKeyCode::Down));
    (void)app.onKey(key(ExKeyCode::Return));
    (void)app.onKey(key(ExKeyCode::Escape));
    expect(app.media().entryCount() == 7, "returning to Media reloads the list with the hidden track");
    const auto sources = app.settings.sourcesOf(MediaKind::Music);
    const std::string refreshFile = sources.front() + "/Night Drive/.rescan.wav";
    unlink(refreshFile.c_str());
    (void)app.onKey(chr('s'));
    std::ofstream(refreshFile).close();
    for (int i = 0; i < 4; ++i) {
        (void)app.onKey(key(ExKeyCode::Down));
    }
    (void)app.onKey(key(ExKeyCode::Return)); // library rescan row
    (void)app.onKey(key(ExKeyCode::Escape));
    expect(app.media().entryCount() == 8, "keyboard library rescan refreshes a directory opened earlier");
    unlink(refreshFile.c_str());
    (void)app.onKey(chr('s'));
    (void)app.onKey(key(ExKeyCode::Down));
    (void)app.onKey(key(ExKeyCode::Return)); // defaults row
    expect(app.settings.volume == 80 && !app.settings.showHidden && app.settings.sourcesOf(MediaKind::Music) == sources,
           "keyboard defaults restore settings without discarding media sources");
    (void)app.onKey(key(ExKeyCode::Escape));
    expect(app.media().entryCount() == 6, "defaults invalidate Media when the hidden flag changes");

    printf("errors\n");
    app.settings.player = PlayerChoice::Custom;
    app.settings.customCommand = "/nonexistent/player {file}";
    app.player.setPlaylist(sample, 0);
    expect(errors == 1 && app.player.state() == Player::State::Stopped, "missing player is reported");
    app.settings.customCommand = "sh -c 'exit 3' {file}";
    app.player.setPlaylist(sample, 0);
    expect(waitFor(app, [&]() { return errors == 2; }, 2000) && app.player.state() == Player::State::Stopped,
           "failed playback is reported and stops");

    (void)host.window()->render();
    (void)host.window()->canvas->fbo.savePng(argv[3]);
    app.shutdown();
    printf("selftest: %s (%d failure(s))\n", failures == 0 ? "OK" : "FAILED", failures);
    return host.finish(failures == 0 ? 0 : 1);
}
