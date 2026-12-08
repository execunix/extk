/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "player.h"

#include <exuiplat.h>

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <ctime>

#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

namespace {

std::string fileUri(const std::string& path) {
    static const char hex[] = "0123456789ABCDEF";
    std::string out = "file://";
    for (unsigned char c : path) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
            c == '/' || c == '-' || c == '_' || c == '.' || c == '~') {
            out += static_cast<char>(c);
        } else {
            out += '%';
            out += hex[c >> 4];
            out += hex[c & 15];
        }
    }
    return out;
}

// "mpv --fs {file}" -> argv; '...' and "..." group words
std::vector<std::string> splitCommand(const std::string& cmd, const std::string& file) {
    std::vector<std::string> out;
    std::string cur;
    bool have = false;
    char quote = 0;
    for (char c : cmd) {
        if (quote != 0) {
            if (c == quote) quote = 0; else cur += c;
        } else if (c == '\'' || c == '"') {
            quote = c;
            have = true;
        } else if (c == ' ' || c == '\t') {
            if (have || !cur.empty()) out.push_back(cur);
            cur.clear();
            have = false;
        } else {
            cur += c;
        }
    }
    if (have || !cur.empty()) {
        out.push_back(cur);
    }
    bool replaced = false;
    for (std::string& a : out) {
        const size_t p = a.find("{file}");
        if (p != std::string::npos) {
            a.replace(p, 6, file);
            replaced = true;
        }
    }
    if (!replaced) {
        out.push_back(file);
    }
    return out;
}

} // namespace

Player::Player() noexcept
    : settings(nullptr), cur(-1), st(State::Stopped), pid(-1), userStop(false), dryRun(false), startMs(0), pausedMs(0)
    , pauseAt(0), duration(-1) {
}

Player::~Player() {
    shutdown();
}

void Player::setup(const Settings* s, const std::string& disp) {
    settings = s;
    display = disp;
    srand(static_cast<unsigned>(time(nullptr)));
    pollTimer.init(exWatchDisp, this, &Player::onPoll);
}

int64 Player::nowMs() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<int64>(ts.tv_sec) * 1000 + ts.tv_nsec / 1000000;
}

std::string Player::resolve(const Settings& s, std::string& exe) {
    struct Cand { PlayerChoice c; const char* prog; const char* label; };
    static const Cand cands[] = {
        { PlayerChoice::Mpv, "mpv", "mpv" },
        { PlayerChoice::Ffplay, "ffplay", "ffplay" },
        { PlayerChoice::GStreamer, "gst-launch-1.0", "GStreamer" },
    };
    exe.clear();
    if (s.player == PlayerChoice::Custom) {
        const std::vector<std::string> argv = splitCommand(s.customCommand, "x");
        if (!argv.empty()) {
            if (argv[0].find('/') == std::string::npos) {
                exe = exuiFindProgram(argv[0]);
            } else if (access(argv[0].c_str(), X_OK) == 0) {
                exe = argv[0];
            }
        }
        return exe.empty() ? std::string() : "사용자 지정 (" + exuiBaseName(argv[0]) + ")";
    }
    for (const Cand& c : cands) {
        if (s.player != PlayerChoice::Auto && s.player != c.c) {
            continue;
        }
        exe = exuiFindProgram(c.prog);
        if (!exe.empty()) {
            return c.label;
        }
    }
    return std::string();
}

const MediaEntry* Player::current() const {
    return (cur >= 0 && cur < static_cast<int32>(list.size())) ? &list[static_cast<size_t>(cur)] : nullptr;
}

void Player::notify() {
    if (onChanged) {
        onChanged();
    }
}

void Player::setPlaylist(std::vector<MediaEntry> items, int32 start) {
    kill(true);
    list.clear();
    for (const MediaEntry& m : items) {
        if (m.isPlayable()) {
            list.push_back(m);
        }
    }
    // 'start' indexes 'items': find the same entry in the filtered list
    int32 idx = 0;
    if (start >= 0 && start < static_cast<int32>(items.size())) {
        for (size_t i = 0; i < list.size(); ++i) {
            if (list[i].path == items[static_cast<size_t>(start)].path) {
                idx = static_cast<int32>(i);
                break;
            }
        }
    }
    if (list.empty()) {
        cur = -1;
        st = State::Stopped;
        notify();
        return;
    }
    (void)play(idx);
}

void Player::enqueue(const MediaEntry& item) {
    if (!item.isPlayable()) {
        return;
    }
    list.push_back(item);
    if (st == State::Stopped) {
        (void)play(static_cast<int32>(list.size()) - 1);
    } else {
        notify();
    }
}

void Player::clearPlaylist() {
    kill(true);
    list.clear();
    cur = -1;
    st = State::Stopped;
    notify();
}

bool Player::play(int32 index) {
    if (index < 0 || index >= static_cast<int32>(list.size()) || settings == nullptr) {
        return false;
    }
    kill(true);
    cur = index;
    if (!spawn(list[static_cast<size_t>(index)])) {
        st = State::Stopped;
        notify();
        return false;
    }
    st = State::Playing;
    startMs = nowMs();
    pausedMs = 0;
    pauseAt = 0;
    duration = Library::wavDurationMs(list[static_cast<size_t>(index)].path);
    pollTimer.start(200U, 200U);
    notify();
    return true;
}

bool Player::spawn(const MediaEntry& item) {
    std::string exe;
    backend = resolve(*settings, exe);
    if (dryRun) {
        if (backend.empty()) {
            backend = "(dry run)";
        }
        return true;
    }
    if (backend.empty()) {
        if (onError) {
            onError(settings->player == PlayerChoice::Auto
                        ? "재생할 플레이어가 없습니다 (mpv, ffplay, gst-launch-1.0)"
                        : std::string("플레이어를 찾을 수 없습니다: ") + Settings::playerName(settings->player));
        }
        return false;
    }
    const bool video = (item.type == EntryType::Video);
    const int32 vol = settings->volume;
    char vbuf[32];
    std::vector<std::string> args;
    if (settings->player == PlayerChoice::Custom) {
        args = splitCommand(settings->customCommand, item.path);
    } else if (backend == "mpv") {
        args = { "mpv", "--really-quiet", "--volume=" + std::to_string(vol) };
        args.push_back(video ? "--force-window=yes" : "--no-video");
        args.push_back("--");
        args.push_back(item.path);
    } else if (backend == "ffplay") {
        args = { "ffplay", "-hide_banner", "-loglevel", "quiet", "-autoexit", "-volume", std::to_string(vol) };
        if (!video) {
            args.push_back("-nodisp");
        }
        args.push_back(item.path);
    } else { // GStreamer playbin
        snprintf(vbuf, sizeof(vbuf), "volume=%.2f", static_cast<double>(vol) / 100.);
        args = { "gst-launch-1.0", "-q", "playbin", "uri=" + fileUri(item.path), vbuf };
    }

    const pid_t child = fork();
    if (child < 0) {
        if (onError) {
            onError("프로세스를 만들 수 없습니다");
        }
        return false;
    }
    if (child == 0) {
        (void)setpgid(0, 0); // own group: pause/stop reach the whole pipeline
        const int devnull = open("/dev/null", O_RDWR);
        if (devnull >= 0) {
            (void)dup2(devnull, STDIN_FILENO);
            (void)dup2(devnull, STDOUT_FILENO);
            (void)dup2(devnull, STDERR_FILENO);
        }
        if (!display.empty()) {
            (void)setenv("DISPLAY", display.c_str(), 1);
        }
        std::vector<char*> argv;
        for (std::string& a : args) {
            argv.push_back(&a[0]);
        }
        argv.push_back(nullptr);
        execv(exe.c_str(), argv.data());
        _exit(127);
    }
    (void)setpgid(child, child);
    pid = child;
    userStop = false;
    return true;
}

void Player::signal(int sig) {
    if (pid > 0) {
        (void)::kill(-pid, sig); // the player's process group
    }
}

void Player::kill(bool wait) {
    if (pid <= 0) {
        return;
    }
    userStop = true;
    signal(SIGCONT);
    signal(SIGTERM);
    if (wait) {
        for (int i = 0; i < 50; ++i) { // up to 0.5 s, then force
            if (waitpid(pid, nullptr, WNOHANG) == pid) {
                pid = -1;
                break;
            }
            usleep(10000);
        }
        if (pid > 0) {
            (void)::kill(-pid, SIGKILL);
            (void)waitpid(pid, nullptr, 0);
            pid = -1;
        }
        pollTimer.stop();
    }
}

void Player::togglePause() {
    if (st == State::Stopped) {
        if (!list.empty()) {
            (void)play((cur >= 0) ? cur : 0);
        }
        return;
    }
    if (st == State::Playing) {
        signal(SIGSTOP);
        st = State::Paused;
        pauseAt = nowMs();
    } else if (st == State::Paused) {
        signal(SIGCONT);
        st = State::Playing;
        pausedMs += nowMs() - pauseAt;
        pauseAt = 0;
    }
    notify();
}

void Player::stop() {
    if (st == State::Stopped && pid <= 0) {
        return;
    }
    kill(true);
    st = State::Stopped;
    notify();
}

void Player::shutdown() {
    kill(true);
    st = State::Stopped;
}

int32 Player::pickNext(bool forward) const {
    const int32 n = static_cast<int32>(list.size());
    if (n == 0) {
        return -1;
    }
    if (settings != nullptr && settings->shuffle && n > 1) {
        int32 r = cur;
        while (r == cur) {
            r = rand() % n;
        }
        return r;
    }
    const int32 i = cur + (forward ? 1 : -1);
    if (i >= 0 && i < n) {
        return i;
    }
    if (settings != nullptr && settings->repeat) {
        return forward ? 0 : n - 1;
    }
    return -1;
}

void Player::next() {
    const int32 i = pickNext(true);
    if (i >= 0) {
        (void)play(i);
    }
}

void Player::prev() {
    if (active() && elapsedMs() > 3000) {
        (void)play(cur);
        return;
    }
    const int32 i = pickNext(false);
    (void)play((i >= 0) ? i : std::max(cur, 0));
}

int64 Player::elapsedMs() const {
    if (st == State::Stopped) {
        return 0;
    }
    const int64 end = (st == State::Paused) ? pauseAt : nowMs();
    int64 e = end - startMs - pausedMs;
    if (duration >= 0 && e > duration) {
        e = duration;
    }
    return std::max<int64>(0, e);
}

uint32 Player::onPoll(ExTimer* timer, ExCbInfo* cbinfo) {
    poll();
    // A repeating ExTimer cannot stop() itself inside its callback: Ex_Remove drops it.
    // When the next track was started from here, play() already restarted the timer.
    return (pid > 0) ? Ex_Continue : Ex_Remove;
}

void Player::poll() {
    if (pid <= 0) {
        pollTimer.stop();
        return;
    }
    int status = 0;
    const pid_t r = waitpid(pid, &status, WNOHANG);
    if (r == pid || (r < 0 && errno == ECHILD)) {
        pid = -1;
        pollTimer.stop();
        finished(status);
    }
}

void Player::finished(int status) {
    if (userStop) {
        return;
    }
    const bool ok = WIFEXITED(status) && WEXITSTATUS(status) == 0;
    if (!ok) {
        st = State::Stopped;
        if (onError) {
            const MediaEntry* m = current();
            std::string msg = (WIFEXITED(status) && WEXITSTATUS(status) == 127)
                                  ? "플레이어를 실행할 수 없습니다: " + backend
                                  : "재생하지 못했습니다";
            if (m != nullptr) {
                msg += " - " + m->name;
            }
            onError(msg);
        }
        notify();
        return;
    }
    const int32 i = pickNext(true);
    if (i >= 0) {
        (void)play(i);
    } else {
        st = State::Stopped;
        notify();
    }
}
