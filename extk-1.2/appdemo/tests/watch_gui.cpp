/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "exwatch.h"
#include "exapp.h"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <thread>

#ifdef NDEBUG
#error Run with assertions enabled
#endif

namespace {
enum class Mode { Normal, MainStops, Full, Failure, Throw };

struct Session {
    ExWatch main{"main"};
    ExWatch gui{"gui"};
    ExEvent input;
    ExTimer timer;
    ExTimer guiTimer;
    ExCallback ready{this, &Session::onReady};
    ExCallback update{this, &Session::onUpdate};
    ExCallback response{this, &Session::onResponse};
    ExModalHandle modal;
    std::atomic<bool> release{false};
    unsigned calls = 0;
    unsigned reads = 0;
    unsigned ticks = 0;
    unsigned guiTicks = 0;
    Mode mode = Mode::Normal;

    uint32 onReady(ExWatch* owner, const epoll_event*) {
        assert(owner == &main && main.isOwner() && !gui.isOwner() && input.reset());
        assert(ExThread::self() == exWatchMain && ExMainLoop() == EXIT_FAILURE);
        ExModalCtrl wrongThread;
        assert(!main.beginModal(wrongThread) && main.guiloop() == EXIT_FAILURE);
        ++reads;
        if (mode == Mode::MainStops) return Ex_Halt;
        timer.start(1U);
        return Ex_Continue;
    }

    uint32 onTimer(ExTimer*, ExCbInfo*) {
        assert(ExThread::self() == &main);
        ++ticks;
        // The GUI thread still holds its watch lock here.
        ExWatch::Post batch[ExWatch::PostCapacity];
        for (auto& item : batch) item = {update};
        assert(gui.postBatch(batch, ExWatch::PostCapacity) && !gui.post(update));
        if (mode == Mode::Full) {
            for (unsigned i = 0; i < 256U; ++i) assert(ExPostMessage(ExMsg(None, WM_NULL)));
            assert(!ExPostMessage(ExMsg(None, WM_NULL)));
            ExQuitMainLoop();
            assert(ExIsHalt(gui.getHalt()));
        }
        release.store(true);
        return Ex_Break;
    }

    uint32 onUpdate(ExWatch* owner, const void*) {
        assert(owner == &gui && gui.isOwner() && ExThread::self() == exWatchDisp);
        ++calls;
        if (calls == ExWatch::PostCapacity) {
            ExModalCtrl ctrl;
            modal = gui.beginModal(ctrl);
            assert(modal && gui.modalDepth() == 2 && main.post(response, &modal));
            const auto answer = gui.runModal(ctrl);
            assert(answer.end == ExModalEnd::Answered && answer.value == this);
            // Implicit GUI timers and explicit I/O timers must stay independent.
            guiTimer.init(nullptr, this, &Session::onGuiTimer);
            guiTimer.start(1U);
        }
        return Ex_Continue;
    }

    uint32 onGuiTimer(ExTimer*, ExCbInfo*) {
        assert(ExThread::self() == &gui && gui.modalDepth() == 1);
        ++guiTicks;
        ExQuitMainLoop();
        return Ex_Break;
    }

    uint32 onResponse(ExWatch* owner, const ExModalHandle* token) {
        assert(owner == &main && owner == ExThread::self() && gui.endModal(*token, this));
        return Ex_Continue;
    }

    static int32 entry(void* data) {
        Session& s = *static_cast<Session*>(data);
        assert(exWatchDisp == &s.gui && exWatchLast == &s.gui && exWatchMain == &s.main);
        assert(ExThread::self() == &s.gui && s.gui.isOwner() && !s.main.isOwner());
        assert(ExApp::runGui(s.main, entry, data) == EXIT_FAILURE);
        if (s.mode == Mode::Failure) return 37;
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
        if (s.mode == Mode::Throw) throw 53;
#endif
        assert(s.input.signal());
        if (s.mode != Mode::MainStops) {
            const uint64 start = ExGetTickCount();
            while (!s.release.load()) {
                assert(ExGetTickCount() - start < 5000000U);
                std::this_thread::yield();
            }
        }
        (void)ExMainLoop();
        s.guiTimer.fini();
        return 12;
    }

    void run(Mode m) {
        mode = m;
        release.store(false);
        calls = reads = ticks = guiTicks = 0;
        assert(main.init(8, 0) && main.ioAdd(ready, input));
        timer.init(&main, this, &Session::onTimer);
        assert(ExApp::runGui(main, entry, this) == EXIT_FAILURE);
        assert(ExApp::runGui(gui, nullptr) == EXIT_FAILURE);
        assert(main.enter());
        assert(ExApp::runGui(gui, entry, this) == EXIT_FAILURE && main.leave());
        int32 result = 0;
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
        try {
#endif
            result = ExApp::runGui(gui, entry, this, 8);
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
        } catch (int error) {
            assert(mode == Mode::Throw && error == 53);
            result = error;
        }
#endif
        assert(exWatchDisp == &main && exWatchLast == &main && ExThread::self() == &main);
        assert(gui.getState() == ExThread::State::Idle && !main.isOwner() && exMsgList.empty());
        assert(ExIsHalt(main.getHalt()) && main.ioDel(input));
        assert(result == (mode == Mode::Failure ? 37 : mode == Mode::Throw ? 53 : 12));
        if (mode == Mode::Normal || mode == Mode::Full) assert(ticks == 1 && reads == 1);
        assert(calls == (mode == Mode::Normal ? ExWatch::PostCapacity : 0));
        assert(guiTicks == (mode == Mode::Normal ? 1U : 0U));
        timer.fini();
        assert(main.fini());
    }
};
}

int main(int, char** argv) {
    Session test;
    assert(ExInitProcess(&test.main, argv[0]) && test.input.init());
    test.run(Mode::Failure);
    test.run(Mode::Normal);
    test.run(Mode::Full);
    test.run(Mode::MainStops);
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    test.run(Mode::Throw);
#endif
    test.run(Mode::Normal);
    ExFiniProcess();
    std::puts("watch_gui PASS");
}
