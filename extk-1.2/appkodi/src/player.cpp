/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "player.h"

#include <explat.h>

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <iterator>
#include <string_view>
#include <system_error>
#include <thread>
#include <utility>

#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

namespace {

constexpr uint32 kPlayingPollMs = 200U;
constexpr uint32 kStoppingPollMs = 20U;
constexpr int64 kStopGraceMs = 500;
constexpr int64 kShutdownReapMs = 100;
constexpr size_t kShuffleHistoryLimit = 256;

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
    if (!replaced && !out.empty()) {
        out.push_back(file);
    }
    return out;
}

} // namespace

Player::Player() noexcept
    : settings(nullptr), cur(-1), st(State::Stopped), pid(-1), dryRun(false), startMs(0), pausedMs(0)
    , pauseAt(0), duration(-1) {
}

Player::~Player() {
    shutdown();
}

void Player::setup(const Settings* s, const std::string& disp) {
    settings = s;
    display = disp;
    shuffleRandom.seed(static_cast<unsigned>(nowMs()) ^ static_cast<unsigned>(getpid()));
    pollTimer.init(exWatchDisp, this, &Player::onPoll);
}

void Player::settingsChanged() {
    if (shuffleActive && (settings == nullptr || !settings->shuffle)) resetShuffle();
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
                exe = exFindProgram(argv[0]);
            } else if (access(argv[0].c_str(), X_OK) == 0) {
                exe = argv[0];
            }
        }
        return exe.empty() ? std::string() : "사용자 지정 (" + std::string(ExPath::baseName(argv[0])) + ")";
    }
    for (const Cand& c : cands) {
        if (s.player != PlayerChoice::Auto && s.player != c.c) {
            continue;
        }
        exe = exFindProgram(c.prog);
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
    (void)onChanged(this, nullptr);
}

bool Player::setPlaylist(std::vector<MediaEntry> items, int32 start) {
    const bool wasEmpty = list.empty();
    list.clear();
    list.reserve(items.size());
    int32 index = 0;
    for (size_t i = 0; i < items.size(); ++i) {
        if (!items[i].isPlayable()) continue;
        if (i == static_cast<size_t>(start)) index = static_cast<int32>(list.size());
        list.push_back(std::move(items[i]));
    }
    const bool changed = !wasEmpty || !list.empty();
    if (changed) ++listRevision;
    resetShuffle();
    cur = -1;
    if (!list.empty() && settings != nullptr) return play(index);
    const bool wasStopped = st == State::Stopped;
    stop();
    if (wasStopped && changed) notify();
    return false;
}

Player::EnqueueResult Player::enqueue(const MediaEntry& item) {
    return enqueueMany({item});
}

Player::EnqueueResult Player::enqueueMany(const std::vector<MediaEntry>& items) {
    // A caller can pass playlist() itself.
    if (&items == &list) return enqueueMany(std::vector<MediaEntry>(items));
    const size_t first = list.size();
    std::copy_if(items.begin(), items.end(), std::back_inserter(list),
                 [](const MediaEntry& item) { return item.isPlayable(); });
    const size_t count = list.size() - first;
    if (count == 0U) return {};
    ++listRevision;
    if (st == State::Stopped && settings != nullptr) {
        return {count, !play(static_cast<int32>(first))};
    }
    notify();
    return {count, false};
}

void Player::clearPlaylist() {
    const bool changed = !list.empty();
    if (changed) ++listRevision;
    list.clear();
    resetShuffle();
    cur = -1;
    const bool wasStopped = st == State::Stopped;
    stop();
    if (wasStopped && changed) notify();
}

bool Player::play(int32 index) {
    if (index < 0 || index >= static_cast<int32>(list.size()) || settings == nullptr) return false;
    if (st == State::Stopped && settings->shuffle &&
        (!shuffleActive || (shuffleKnownSize == list.size() && shuffleBag.empty() &&
                            shuffleCursor + 1U >= shuffleHistory.size()))) {
        // Explicit playback starts a new pass once the old one is exhausted.
        resetShuffle();
        cur = -1;
    }
    syncShuffle();
    if (shuffleActive) {
        auto next = std::find(shuffleBag.begin(), shuffleBag.end(), index);
        if (next != shuffleBag.end()) {
            *next = shuffleBag.back();
            shuffleBag.pop_back();
        }
        recordShuffleTrack(index);
    }
    return requestTrack(index);
}

bool Player::requestTrack(int32 index) {
    cur = index;
    pauseOnStart = false;
    if (pid > 0) {
        st = State::Starting;
        duration = -1;
        beginStop();
        notify();
        return true;
    }
    return startSelected();
}

bool Player::startSelected() {
    const MediaEntry& item = list[static_cast<size_t>(cur)];
    std::string error;
    if (!spawn(item, error)) {
        st = State::Stopped;
        duration = -1;
        notify();
        (void)onError(this, &error);
        return false;
    }
    st = pauseOnStart ? State::Paused : State::Playing;
    if (pauseOnStart) signal(SIGSTOP);
    startMs = nowMs();
    pausedMs = 0;
    pauseAt = pauseOnStart ? startMs : 0;
    duration = Library::wavDurationMs(item.path);
    if (pid > 0) pollTimer.start(kPlayingPollMs, kPlayingPollMs);
    notify();
    return true;
}

bool Player::spawn(const MediaEntry& item, std::string& error) {
    std::string exe;
    backend = resolve(*settings, exe);
    if (dryRun) {
        if (backend.empty()) {
            backend = "(dry run)";
        }
        return true;
    }
    if (backend.empty()) {
        error = settings->player == PlayerChoice::Auto
                   ? "재생할 플레이어가 없습니다 (mpv, ffplay, gst-launch-1.0)"
                   : std::string("플레이어를 찾을 수 없습니다: ") + Settings::playerName(settings->player);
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

    std::vector<char*> argv;
    argv.reserve(args.size() + 1U);
    for (std::string& arg : args) argv.push_back(arg.data());
    argv.push_back(nullptr);

    std::string displayEnv;
    std::vector<char*> env;
    if (!display.empty()) {
        displayEnv = "DISPLAY=" + display;
        for (auto p = environ; *p != nullptr; ++p) {
            if (std::string_view(*p).compare(0, 8, "DISPLAY=") != 0) env.push_back(*p);
        }
        env.push_back(displayEnv.data());
        env.push_back(nullptr);
    }

    posix_spawnattr_t attrs;
    int err = posix_spawnattr_init(&attrs);
    if (err == 0) {
        posix_spawn_file_actions_t files;
        err = posix_spawn_file_actions_init(&files);
        if (err == 0) {
            err = posix_spawn_file_actions_addopen(&files, STDIN_FILENO, "/dev/null", O_RDWR, 0);
            if (err == 0) err = posix_spawn_file_actions_adddup2(&files, STDIN_FILENO, STDOUT_FILENO);
            if (err == 0) err = posix_spawn_file_actions_adddup2(&files, STDIN_FILENO, STDERR_FILENO);
            if (err == 0) err = posix_spawnattr_setpgroup(&attrs, 0);
            sigset_t empty, defaults;
            sigemptyset(&empty);
            sigemptyset(&defaults);
            sigaddset(&defaults, SIGTERM);
            sigaddset(&defaults, SIGINT);
            if (err == 0) err = posix_spawnattr_setsigmask(&attrs, &empty);
            if (err == 0) err = posix_spawnattr_setsigdefault(&attrs, &defaults);
            if (err == 0) err = posix_spawnattr_setflags(&attrs, POSIX_SPAWN_SETPGROUP | POSIX_SPAWN_SETSIGMASK |
                                                               POSIX_SPAWN_SETSIGDEF);
            if (err == 0) {
                pid_t child;
                err = posix_spawn(&child, exe.c_str(), &files, &attrs, argv.data(), env.empty() ? environ : env.data());
                if (err == 0) pid = child;
            }
            posix_spawn_file_actions_destroy(&files);
        }
        posix_spawnattr_destroy(&attrs);
    }
    if (err == 0) return true;
    error = "플레이어를 실행할 수 없습니다: " + backend + " - " + item.name + " (" + std::strerror(err) + ")";
    return false;
}

void Player::signal(int sig) {
    if (pid > 0) {
        (void)::kill(-pid, sig); // the player's process group
    }
}

void Player::beginStop() {
    if (pid <= 0 || terminating) return;
    terminating = true;
    killSent = false;
    stopDeadline = nowMs() + kStopGraceMs;
    signal(SIGCONT);
    signal(SIGTERM);
    pollTimer.start(kStoppingPollMs, kStoppingPollMs);
}

void Player::forceStopIfDue() {
    if (terminating && !killSent && nowMs() >= stopDeadline) {
        signal(SIGKILL);
        killSent = true;
    }
}

Player::ChildStatus Player::collectChild(int& status) {
    siginfo_t info{};
    int ret;
    do { ret = waitid(P_PID, static_cast<id_t>(pid), &info, WEXITED | WNOHANG | WNOWAIT); }
    while (ret < 0 && errno == EINTR);
    if (ret < 0) {
        if (errno != ECHILD) return ChildStatus::Running;
        pid = -1;
        return ChildStatus::Lost;
    }
    if (info.si_pid == 0) return ChildStatus::Running;

    // A shell/custom wrapper can exit before its children. Signal its group
    // while the unreaped leader still reserves the process ID.
    signal(SIGKILL);
    pid_t child;
    do { child = waitpid(pid, &status, WNOHANG); } while (child < 0 && errno == EINTR);
    if (child == 0 || (child < 0 && errno != ECHILD)) return ChildStatus::Running;
    pid = -1;
    return child < 0 ? ChildStatus::Lost : ChildStatus::Exited;
}

void Player::togglePause() {
    if (st == State::Stopped) {
        if (!list.empty()) {
            (void)play((cur >= 0) ? cur : 0);
        }
        return;
    }
    if (st == State::Starting) {
        pauseOnStart = !pauseOnStart;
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
    beginStop();
    if (st == State::Stopped) return;
    st = State::Stopped;
    pauseOnStart = false;
    notify();
}

void Player::shutdown() {
    st = State::Stopped;
    pauseOnStart = false;
    beginStop();
    pollTimer.stop();
    const int64 end = std::max(nowMs(), stopDeadline) + kShutdownReapMs;
    while (pid > 0) {
        forceStopIfDue();
        int status = 0;
        if (collectChild(status) != ChildStatus::Running) break;
        if (nowMs() >= end) {
            // SIGKILL is already pending. Don't keep shutdown waiting on a
            // process still in an uninterruptible kernel operation.
            const auto child = std::exchange(pid, -1);
            try {
                std::thread([child] {
                    while (waitpid(child, nullptr, 0) < 0 && errno == EINTR) {}
                }).detach();
            } catch (const std::system_error&) {
                (void)waitpid(child, nullptr, WNOHANG);
            }
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    terminating = false;
}

int32 Player::adjacentTrack(bool forward) const {
    const int32 n = static_cast<int32>(list.size());
    if (n == 0) {
        return -1;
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

void Player::resetShuffle() {
    shuffleActive = false;
    shuffleKnownSize = 0;
    shuffleCursor = 0;
    shuffleBag.clear();
    shuffleHistory.clear();
}

void Player::syncShuffle() {
    if (settings == nullptr || !settings->shuffle) {
        if (shuffleActive) resetShuffle();
        return;
    }
    if (!shuffleActive) {
        shuffleActive = true;
        if (cur >= 0) shuffleHistory.push_back(cur);
    }
    if (shuffleKnownSize < list.size()) {
        // Append only new indices. Entries already visited remain consumed.
        for (size_t i = shuffleKnownSize; i < list.size(); ++i) {
            if (i != static_cast<size_t>(cur)) shuffleBag.push_back(static_cast<int32>(i));
        }
        shuffleKnownSize = list.size();
        std::shuffle(shuffleBag.begin(), shuffleBag.end(), shuffleRandom);
    }
}

void Player::repeatShuffle() {
    for (size_t i = 0; i < list.size(); ++i) shuffleBag.push_back(static_cast<int32>(i));
    std::shuffle(shuffleBag.begin(), shuffleBag.end(), shuffleRandom);
    if (shuffleBag.size() > 1U && shuffleBag.back() == cur) std::swap(shuffleBag.back(), shuffleBag.front());
}

void Player::recordShuffleTrack(int32 index) {
    if (!shuffleHistory.empty()) {
        if (shuffleHistory[shuffleCursor] == index) return;
        shuffleHistory.erase(shuffleHistory.begin() + static_cast<std::ptrdiff_t>(shuffleCursor + 1U),
                             shuffleHistory.end());
    }
    shuffleHistory.push_back(index);
    if (shuffleHistory.size() > kShuffleHistoryLimit) shuffleHistory.pop_front();
    shuffleCursor = shuffleHistory.size() - 1U;
}

bool Player::advance() {
    if (settings == nullptr) return false;
    syncShuffle();
    int32 index;
    if (shuffleActive) {
        if (shuffleCursor + 1U < shuffleHistory.size()) {
            index = shuffleHistory[++shuffleCursor];
        } else {
            if (shuffleBag.empty() && settings->repeat) repeatShuffle();
            if (shuffleBag.empty()) return false;
            index = shuffleBag.back();
            shuffleBag.pop_back();
            recordShuffleTrack(index);
        }
    } else {
        index = adjacentTrack(true);
        if (index < 0) return false;
    }
    (void)requestTrack(index);
    return true;
}

void Player::next() {
    (void)advance();
}

void Player::prev() {
    if (active() && elapsedMs() > 3000) {
        (void)play(cur);
        return;
    }
    if (settings == nullptr || list.empty()) return;
    syncShuffle();
    if (shuffleActive && shuffleCursor > 0U) {
        (void)requestTrack(shuffleHistory[--shuffleCursor]);
        return;
    }
    const int32 i = shuffleActive ? cur : adjacentTrack(false);
    (void)play((i >= 0) ? i : std::max(cur, 0));
}

int64 Player::elapsedMs() const {
    if (st == State::Stopped || st == State::Starting) {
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
    // Ex_Remove drops a repeating timer after its final callback.
    return (pid > 0) ? Ex_Continue : Ex_Remove;
}

void Player::poll() {
    if (pid <= 0) return;
    forceStopIfDue();
    int status = 0;
    const auto child = collectChild(status);
    if (child == ChildStatus::Running) return;
    if (std::exchange(terminating, false)) {
        if (st == State::Starting) (void)startSelected();
    } else {
        finished(child, status);
    }
    if (pid <= 0) pollTimer.stop();
}

void Player::finished(ChildStatus result, int status) {
    const bool ok = result == ChildStatus::Exited && WIFEXITED(status) && WEXITSTATUS(status) == 0;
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
            (void)onError(this, &msg);
        }
        notify();
        return;
    }
    if (!advance()) {
        st = State::Stopped;
        notify();
    }
}
