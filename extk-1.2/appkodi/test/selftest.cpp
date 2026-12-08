//
// Copyright (C) 2026 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//
// Drives appkodi without a display: keys go through App::onKey exactly as ExUiHost delivers
// them, and the player runs a real child process (a silent custom command) so start, pause,
// automatic next track, skip and stop are exercised end to end.
// usage: selftest <skin dir> <appkodi.ini> <out.png>   (the ini points at test/mkmedia.py output)
//

#include "windows.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

#include <unistd.h>

static int failures = 0;

static void expect(bool cond, const char* what) {
    printf("  %s %s\n", cond ? "ok  " : "FAIL", what);
    if (!cond) {
        ++failures;
    }
}

static ExUiKey key(ExUiKeyCode code) {
    ExUiKey k;
    k.code = code;
    return k;
}

static ExUiKey chr(char c) {
    ExUiKey k;
    k.code = ExUiKeyCode::Char;
    k.ch = static_cast<char32_t>(c);
    k.text = std::string(1, c);
    return k;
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
    for (int t = 0; t < ms; t += 20) {
        app.player.poll();
        if (done()) {
            return true;
        }
        usleep(20000);
    }
    return false;
}

int main(int argc, char* argv[]) {
    if (argc != 4) {
        fprintf(stderr, "usage: selftest <skin dir> <appkodi.ini> <out.png>\n");
        return EXIT_FAILURE;
    }
    ExUiHost host(argc, argv);
    if (!host.open("appkodi selftest", 1280, 720, ExUiHost::Headless)) {
        return host.finish(1);
    }
    App app(host);
    std::string err;
    if (!app.init(argv[1], argv[2], false, err)) {
        fprintf(stderr, "selftest: %s\n", err.c_str());
        return host.finish(1);
    }
    int errors = 0;
    app.player.onError = [&errors](const std::string& msg) { ++errors; printf("  (player error: %s)\n", msg.c_str()); };
    // silent player: each "track" is a 0.3 s child process
    app.settings.player = PlayerChoice::Custom;
    app.settings.customCommand = "sh -c 'sleep 0.3' {file}";

    printf("home\n");
    expect(app.active() == WinId::Home, "starts at home");
    (void)app.onKey(key(ExUiKeyCode::Down));
    (void)app.onKey(key(ExUiKeyCode::Return));
    expect(app.active() == WinId::Media && app.media().currentKind() == MediaKind::Music, "Down, Enter opens music");

    printf("media\n");
    expect(app.media().entryCount() == 3, "single source opened directly: .., 2 albums");
    (void)app.onKey(key(ExUiKeyCode::Return)); // first album is preselected
    expect(app.media().entryCount() == 6, "album: .. + 5 tracks");
    (void)app.onKey(key(ExUiKeyCode::Return)); // first track is preselected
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
    (void)app.onKey(key(ExUiKeyCode::Tab));
    expect(app.active() == WinId::NowPlaying, "Tab opens now playing");
    (void)app.onKey(key(ExUiKeyCode::Right));
    expect(app.player.index() == 2, "Right in now playing: next");
    const pid_t last = app.player.childPid();
    (void)app.onKey(chr('x'));
    expect(app.player.state() == Player::State::Stopped && procState(last) == 0, "X stops and reaps the process");
    (void)app.onKey(key(ExUiKeyCode::Escape));
    expect(app.active() == WinId::Media, "Esc returns to the media window");

    printf("queue\n");
    (void)app.onKey(key(ExUiKeyCode::BackSpace));
    expect(app.media().entryCount() == 3, "Backspace goes up to the album list");
    (void)app.onKey(key(ExUiKeyCode::Down)); // second album
    (void)app.onKey(chr('q'));
    expect(app.player.playlist().size() == 8U && app.player.state() == Player::State::Playing,
           "Q on a folder queues its 3 tracks and playback resumes");
    (void)app.onKey(chr('x'));

    printf("pictures\n");
    (void)app.onKey(key(ExUiKeyCode::Escape));
    expect(app.active() == WinId::Home, "Esc returns home");
    (void)app.onKey(key(ExUiKeyCode::Down));
    (void)app.onKey(key(ExUiKeyCode::Return));
    expect(app.active() == WinId::Media && app.media().currentKind() == MediaKind::Pictures, "pictures window");
    (void)app.onKey(key(ExUiKeyCode::Return)); // first set ("Home")
    (void)app.onKey(key(ExUiKeyCode::Return)); // first picture
    expect(app.active() == WinId::Slideshow && app.slideshow().count() == 2, "Enter starts the slideshow");
    (void)app.onKey(key(ExUiKeyCode::Right));
    expect(app.slideshow().index() == 1, "Right shows the next picture");
    (void)app.onKey(key(ExUiKeyCode::Right));
    expect(app.slideshow().index() == 0, "slideshow wraps around");
    (void)app.onKey(key(ExUiKeyCode::Escape));
    expect(app.active() == WinId::Media, "Esc leaves the slideshow");

    printf("settings\n");
    (void)app.onKey(chr('s'));
    expect(app.active() == WinId::Settings, "S opens settings");
    const int32 vol = app.settings.volume;
    (void)app.onKey(key(ExUiKeyCode::Down));
    (void)app.onKey(key(ExUiKeyCode::Right));
    expect(app.settings.volume == vol + 5, "Down, Right raises the volume");
    std::ifstream ini(argv[2]);
    std::stringstream ss;
    ss << ini.rdbuf();
    expect(ss.str().find("volume=" + std::to_string(vol + 5)) != std::string::npos, "settings saved to the ini file");

    printf("errors\n");
    app.settings.customCommand = "/nonexistent/player {file}";
    app.player.setPlaylist(app.player.playlist(), 0);
    expect(errors == 1 && app.player.state() == Player::State::Stopped, "missing player is reported");
    app.settings.customCommand = "sh -c 'exit 3' {file}";
    app.player.setPlaylist(app.player.playlist(), 0);
    expect(waitFor(app, [&]() { return errors == 2; }, 2000) && app.player.state() == Player::State::Stopped,
           "failed playback is reported and stops");

    (void)app.onKey(key(ExUiKeyCode::Escape));
    (void)host.window()->render();
    (void)cr_surface_write_to_png(cr_get_target(host.window()->canvas->cr), argv[3]);
    app.shutdown();
    printf("selftest: %s (%d failure(s))\n", failures == 0 ? "OK" : "FAILED", failures);
    return host.finish(failures == 0 ? 0 : 1);
}
