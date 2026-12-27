/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __player_h__
#define __player_h__

#include "settings.h"

#include <ex2.h>

#include <deque>
#include <random>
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
// The child's state is polled without waiting, so every callback runs on the GUI thread.
// Only shutdown waits briefly for the process to exit.
//
class Player {
public:
    enum class State { Stopped, Starting, Playing, Paused };
    struct EnqueueResult {
        size_t added = 0;
        bool startFailed = false;
    };

    Player() noexcept;
    ~Player();

    void setup(const Settings* settings, const std::string& display);
    void settingsChanged(); // observe shuffle being disabled, even between transport actions
    void setDryRun(bool on) { dryRun = on; } // no process: state changes only (snapshots, tests)

    // playlist
    bool setPlaylist(std::vector<MediaEntry> items, int32 start); // true if playing or queued to start
    EnqueueResult enqueue(const MediaEntry& item);
    EnqueueResult enqueueMany(const std::vector<MediaEntry>& items); // plays first appended item if stopped
    void clearPlaylist();
    const std::vector<MediaEntry>& playlist() const { return list; }
    uint64 playlistRevision() const { return listRevision; }
    int32 index() const { return cur; }
    const MediaEntry* current() const;

    // transport
    bool play(int32 index);
    void togglePause();
    void stop();
    void next();
    void prev();     // restarts the track when more than 3 s were played (like Kodi)
    void shutdown(); // stop and reap the child (application exit)
    void poll();     // update child status now (the timer also calls it)
    pid_t childPid() const { return pid; }

    State state() const { return st; }
    bool active() const { return st != State::Stopped; }
    int64 elapsedMs() const;
    int64 durationMs() const { return duration; }

    // The backend that 'choice' resolves to on this system; "" when none is installed.
    static std::string resolve(const Settings& s, std::string& exe);
    std::string backendLabel() const { return backend; }

    // Direct synchronous calls on the main thread. The error string is
    // borrowed for the duration of the call. The application owns both targets.
    ExCallback onChanged; // (Player*, const void*)
    ExCallback onError;   // (Player*, const std::string*)

private:
    enum class ChildStatus { Running, Exited, Lost };

    uint32 onPoll(ExTimer* timer, ExCbInfo* cbinfo);
    bool requestTrack(int32 index);
    bool startSelected();
    bool spawn(const MediaEntry& item, std::string& error);
    void beginStop();
    void forceStopIfDue();
    ChildStatus collectChild(int& status);
    void finished(ChildStatus result, int status);
    bool advance();
    int32 adjacentTrack(bool forward) const;
    void resetShuffle();
    void syncShuffle();
    void repeatShuffle();
    void recordShuffleTrack(int32 index);
    void notify();
    void signal(int sig);
    static int64 nowMs();

    const Settings* settings;
    std::string display;
    std::vector<MediaEntry> list;
    uint64 listRevision = 0;
    std::mt19937 shuffleRandom;
    std::vector<int32> shuffleBag;
    std::deque<int32> shuffleHistory;
    size_t shuffleKnownSize = 0;
    size_t shuffleCursor = 0;
    bool shuffleActive = false;
    int32 cur;
    State st;
    pid_t pid;
    bool terminating = false;
    bool killSent = false;
    bool pauseOnStart = false;
    int64 stopDeadline = 0;
    bool dryRun;
    int64 startMs;      // clock when the track (re)started
    int64 pausedMs;     // total paused time of the track
    int64 pauseAt;      // clock when the current pause began
    int64 duration;     // -1 unknown
    std::string backend;
    ExTimer pollTimer;
};

#endif//__player_h__
