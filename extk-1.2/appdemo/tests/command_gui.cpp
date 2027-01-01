/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exmodule.h>
#include "watch.h"
#include "exapp.h"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <sys/ioctl.h>
#include <thread>
#include <unistd.h>

#ifdef NDEBUG
#error Run with assertions enabled
#endif

namespace {
enum class Mode { Retry, StopDelivery, StopRearm };

struct Session {
    WatchApp main;
    int terminal[2], fifo[2];
    Mode mode{};
    std::atomic<bool> blocked{false}, release{false};
    ExCallback filler{this, &Session::ignore};
    ExCallback mark{this, &Session::markRead};
    ExCallback block{this, &Session::pauseMain};
    ExCallback unblock{this, &Session::resumeMain};
    ExCallback command{this, &Session::onCommand};
    unsigned calls = 0;
    bool terminalRead = false, fifoRead = false, eof = false;

    uint32 ignore(ExWatch*, const void*) { return Ex_Continue; }

    uint32 markRead(ExWatch*, const void*) {
        blocked.store(true);
        return Ex_Continue;
    }

    void fill(ExWatch& watch) {
        ExWatch::Post items[ExWatch::PostCapacity];
        for (auto& item : items) item = {filler};
        assert(watch.postBatch(items, ExWatch::PostCapacity) && !watch.post(filler));
    }

    uint32 pauseMain(ExWatch*, const void*) {
        blocked.store(true);
        while (!release.load()) std::this_thread::yield();
        return Ex_Continue;
    }

    uint32 resumeMain(ExWatch*, const void*) {
        // Runs only after both rearm posts have failed.
        if (mode == Mode::StopRearm) ExQuitMainLoop();
        release.store(true);
        return Ex_Continue;
    }

    uint32 onCommand(const int32* argc, const char** argv) {
        assert(ExThread::self() == &gWatchGui && *argc == 1);
        ++calls;
        if (calls == 1) {
            assert(std::strcmp(argv[0], "a") == 0 && main.post(block));
            while (!blocked.load()) std::this_thread::yield();
            fill(main);
            assert(write(terminal[1], "c\nfinal", 7) == 7);
            assert(close(terminal[1]) == 0);
            terminal[1] = -1;
            assert(write(fifo[1], "d\n", 2) == 2);
        } else if (calls == 2) {
            assert(std::strcmp(argv[0], "b") == 0 && gWatchGui.post(unblock));
        } else if (std::strcmp(argv[0], "c") == 0) {
            assert(!terminalRead);
            terminalRead = true;
        } else if (std::strcmp(argv[0], "d") == 0) {
            assert(!fifoRead);
            fifoRead = true;
        } else {
            assert(terminalRead && !eof && std::strcmp(argv[0], "final") == 0);
            eof = true;
        }
        if (eof && fifoRead) ExQuitMainLoop();
        return Ex_Continue;
    }

    void send(int (&pipe)[2], const char* bytes) {
        assert(write(pipe[1], bytes, 2) == 2);
        int count;
        do {
            std::this_thread::yield();
            assert(ioctl(pipe[0], FIONREAD, &count) == 0);
        } while (count);
        // Passing through Main after read() guarantees it tried to post.
        blocked.store(false);
        assert(main.post(mark));
        while (!blocked.load()) std::this_thread::yield();
    }

    static int32 entry(void* data) {
        Session& test = *static_cast<Session*>(data);
        assert(cmdline_callback_list.add(test.command));
        test.fill(gWatchGui);
        test.send(test.terminal, "a\n");
        test.send(test.fifo, "b\n");
        test.blocked.store(false);
        test.release.store(false);
        if (test.mode != Mode::StopDelivery) (void)ExMainLoop();
        (void)test.command.unbind();
        return EXIT_SUCCESS;
    }

    void run(Mode testMode) {
        mode = testMode;
        calls = 0;
        terminalRead = fifoRead = eof = false;
        assert(pipe(terminal) == 0 && pipe(fifo) == 0 && main.init(16U, 0U));
        main.startCommands(terminal[0], fifo[0]);
        assert(ExApp::runGui(gWatchGui, entry, this, 16U) == EXIT_SUCCESS);
        main.cleanup();
        assert(main.fini() && !cmdline_callback_list.size());
        if (terminal[1] >= 0) assert(close(terminal[1]) == 0);
        assert(close(terminal[0]) == 0 && close(fifo[1]) == 0);
        assert(calls == (mode == Mode::Retry ? 5U : mode == Mode::StopRearm ? 2U : 0U));
    }
};
}

int main(int, char** argv) {
    Session test;
    assert(ExModule::init(&test.main, argv[0]));
    test.run(Mode::StopDelivery);
    test.run(Mode::StopRearm);
    test.run(Mode::Retry);
    ExModule::fini();
    std::puts("command_gui PASS");
}
