/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __appkodi_player_h__
#define __appkodi_player_h__

#include "settings.h"

#include <ex.h>

#include <functional>
#include <string>
#include <vector>

#include <sys/types.h>

// Player - plays the playlist through an external player process.
//
// Kodi plays media in-process and can also hand files to an "external player"
// (playercorefactory.xml). appkodi always does the latter: the core is a child process
// (mpv, ffplay, gst-launch-1.0 playbin or a custom command) in its own process group.
//
//   pause/resume  SIGSTOP / SIGCONT to the process group (works with every backend)
//   stop          SIGCONT + SIGTERM, then SIGKILL if it does not exit
//   track end     the process exits with status 0 -> next track (repeat/shuffle)
//   position      measured by the clock; duration from the WAV header when available
//
// The child is polled with waitpid(WNOHANG) from a timer on the GUI thread, so every callback
// runs on the GUI thread.
//
class Player {
public:
    enum class State { Stopped, Playing, Paused };

    Player() noexcept;
    ~Player();

    void setup(const Settings* settings, const std::string& display);
    void setDryRun(bool on) { dryRun = on; } // no process: state changes only (snapshots, tests)

    // playlist
    void setPlaylist(std::vector<MediaEntry> items, int32 start); // and play 'start' (a copy: may be playlist())
    void enqueue(const MediaEntry& item);                                 // plays if stopped
    void clearPlaylist();
    const std::vector<MediaEntry>& playlist() const { return list; }
    int32 index() const { return cur; }
    const MediaEntry* current() const;

    // transport
    bool play(int32 index);
    void togglePause();
    void stop();
    void next();
    void prev();     // restarts the track when more than 3 s were played (like Kodi)
    void shutdown(); // stop and reap the child (application exit)
    void poll();     // reap a finished child now (the timer does this every 200 ms)
    pid_t childPid() const { return pid; }

    State state() const { return st; }
    bool active() const { return st != State::Stopped; }
    int64 elapsedMs() const;
    int64 durationMs() const { return duration; }

    // The backend that 'choice' resolves to on this system; "" when none is installed.
    static std::string resolve(const Settings& s, std::string& exe);
    std::string backendLabel() const { return backend; }

    std::function<void()> onChanged;                       // state, track or playlist changed
    std::function<void(const std::string& msg)> onError;   // player missing, playback failed

private:
    uint32 onPoll(ExTimer* timer, ExCbInfo* cbinfo);
    bool spawn(const MediaEntry& item);
    void kill(bool wait);
    void finished(int status);
    int32 pickNext(bool forward) const;
    void notify();
    void signal(int sig);
    static int64 nowMs();

    const Settings* settings;
    std::string display;
    std::vector<MediaEntry> list;
    int32 cur;
    State st;
    pid_t pid;
    bool userStop;
    bool dryRun;
    int64 startMs;      // clock when the track (re)started
    int64 pausedMs;     // total paused time of the track
    int64 pauseAt;      // clock when the current pause began
    int64 duration;     // -1 unknown
    std::string backend;
    ExTimer pollTimer;
};

#endif//__appkodi_player_h__
