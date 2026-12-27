/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __coretest_h__
#define __coretest_h__

#include <chrono>
#include <string>
#include <string_view>
#ifndef WIN32
#include <sys/types.h>
#endif

// Each instance owns one external appcore process on its polling thread.
class CoreTest {
    using Clock = std::chrono::steady_clock;
    Clock::time_point deadline{};
#ifdef WIN32
    void* process = nullptr;
    void* reader = nullptr;
    void* writer = nullptr;
#else
    pid_t process = 0;
    int reader = -1;
    int writer = -1;
#endif
    std::string text, failure;
    size_t parsed = 0;
    int code = -1;
    bool server = false;
    bool stopping = false;
    unsigned short boundPort = 0;
    struct Settings {
        unsigned rate = 0, bytes = 0, window = 0; // No third field in normal mode.
    } accepted, pending;

    bool launch(bool asServer);
    bool writeCommand(std::string_view command);
    void closeInput();
    bool readServer();
    bool refresh();
    bool drain();
    void finish();
    bool fail(const char* reason);

public:
    CoreTest() = default;
    CoreTest(const CoreTest&) = delete;
    CoreTest& operator=(const CoreTest&) = delete;
    ~CoreTest() { stop(); }

    bool start();
    bool startServer();
    bool configure(unsigned rate, unsigned bytes, unsigned window = 0);
    bool poll();
    // Send halt once and let GUI refresh ticks reap the process.
    void requestStop();
    void stop();
    bool running() const noexcept { return static_cast<bool>(process); }
    // Zero until a complete READY line arrives, and again after shutdown.
    unsigned short port() const noexcept { return boundPort; }
    // Keep the previous settings visible until the server confirms the new one.
    bool configuring() const noexcept { return pending.bytes != 0; }
    unsigned window() const noexcept { return accepted.window; }
    unsigned rate() const noexcept { return accepted.rate; }
    unsigned packetSize() const noexcept { return accepted.bytes; }
    const std::string& output() const noexcept { return text; }
    const std::string& error() const noexcept { return failure; }
    int exitCode() const noexcept { return code; }
};

#endif//__coretest_h__
