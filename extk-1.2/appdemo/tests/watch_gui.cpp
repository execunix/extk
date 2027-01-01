/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <exmodule.h>
#include "exwatch.h"
#include "exapp.h"
#include "excanvas.h"
#include "exwproc.h"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <thread>

#ifdef NDEBUG
#error Run with assertions enabled
#endif

namespace {
// Before process registration, a locked standalone watch can still register a
// frame. Once a display is assigned, only that watch may dispatch GUI input.
void standalone(ExWatch& main) {
    ExWatch local("standalone");
    assert(!exWatchDisp && local.enter());
    {
        ExModalCtrl frame;
        assert(local.beginModal(frame));
        exWatchDisp = &main;
        assert(local.runModal(frame).end == ExModalEnd::Invalid);
        exWatchDisp = nullptr;
    }
    assert(!local.modalDepth() && local.leave());
}

void singleDisplay(ExWatch& main) {
    struct Worker : ExWatch {
        Worker() : ExWatch("io") {
            hookProcess = ExHookProc(this, &Worker::attempt);
        }
        uint32 attempt(uint32) {
            assert(ExThread::self() == this && exWatchDisp == exWatchMain);
            ExModalCtrl ctrl;
            assert(!beginModal(ctrl) && !modalDepth());
            assert(guiloop() == EXIT_FAILURE && !ExIsHalt(getHalt()));
            return Ex_Continue;
        }
    } io;
    assert(main.init(8, 0) && main.enter());
    assert(ExEmitMessage(WM_QUIT, EXIT_SUCCESS));
    assert(io.init(8) && io.join() && io.fini());
    ExMsg msg;
    assert(exMsgList.seekMessage(msg) && msg.message == WM_QUIT);
    assert(!ExIsHalt(main.getHalt()) && ExMainLoop() == EXIT_SUCCESS);
    assert(ExIsHalt(main.getHalt()) && exMsgList.empty());
    assert(main.leave() && main.fini());
}

#if defined(__linux__) && !defined(CONF_X11)
// In a single-threaded GUI, destroying the main window normally posts WM_QUIT.
// Both loops must also unwind when the queues cannot accept another item.
void saturatedClose(ExWatch& main) {
    struct Probe {
        ExWindow window;
        ExCallback enter{this, &Probe::nest};
        ExCallback close{this, &Probe::destroy};
        ExCallback filler{this, &Probe::unexpected};
        bool returned = false;

        uint32 unexpected(ExWatch*, const void*) {
            assert(false && "a pending callback ran after shutdown");
            return Ex_Halt;
        }
        uint32 destroy(ExWatch* watch, const void*) {
            assert(watch->modalDepth() == 2 && ExApp::mainWnd == &window);
            for (size_t i = 0; i < exMsgList.capacity(); ++i)
                assert(ExPostMessage(ExMsg(None, WM_NULL)));
            assert(!ExPostMessage(ExMsg(None, WM_NULL)));
            ExWatch::Post items[ExWatch::PostCapacity];
            for (auto& item : items) item = {filler};
            assert(watch->postBatch(items, ExWatch::PostCapacity) && !watch->post(filler));
            assert(window.destroy() == 0 && !ExApp::mainWnd && !window.getHwnd());
            assert(ExIsHalt(watch->getHalt()));
            return Ex_Continue;
        }
        uint32 nest(ExWatch* watch, const void*) {
            ExModalCtrl ctrl;
            assert(watch->beginModal(ctrl) && watch->post(close));
            assert(watch->runModal(ctrl).end == ExModalEnd::Halted);
            assert(watch->modalDepth() == 1);
            returned = true;
            return Ex_Continue;
        }
    } probe;
    assert(main.init(8, 0) && main.enter());
    assert(probe.window.init("saturated", 80, 48) == 0);
    probe.window.canvas = new ExCanvas;
    assert(probe.window.canvas->init(80, 48));
    ExApp::mainWnd = &probe.window;
    assert(probe.window.showWindow(0UL));
    // The guarded WM_SIZE would expire on destroy and free a slot for WM_QUIT.
    ExMsg size;
    assert(exMsgList.getMessage(size) && size.message == WM_SIZE && exMsgList.empty());
    DefWndProc(size);
    assert(main.post(probe.enter) && ExMainLoop() == EXIT_SUCCESS);
    assert(probe.returned && !main.modalDepth() && exMsgList.is_full());
    exMsgList.clear();
    assert(main.leave() && main.fini());
}
#endif

// The failed frame has consumed its damage. With no new input, the GUI loop
// must retry before the only remaining timer (the test watchdog) expires.
void idleRetry(ExWatch& main) {
    struct Probe {
        ExWatch& watch;
        ExModalHandle handle;
        unsigned calls = 0;

        uint32 timeout(ExTimer*, ExCbInfo*) {
            assert(watch.cancelModal(handle));
            return Ex_Remove;
        }
        void flush(ExWindow* window, const ExRegion*) {
            ExRegion painted;
            if (++calls == 1) {
                assert(window->render(painted) != 0 && painted.empty());
                assert(window->canvas->frameFailed());
                return;
            }
            assert(window->render(painted) == 0 && !window->canvas->frameFailed());
            assert(painted == ExBox(0, 0, 520, 8));
            assert(watch.endModal(handle));
        }
    };
    assert(main.init(8, 0) && main.enter());
    ExWindow window;
    assert(window.init("retry", 520, 8) == 0);
    window.canvas = new ExCanvas;
    assert(window.canvas->init(520, 8) && window.render() == 0);
    for (int x = 0; x < 514; x += 2) window.canvas->update.combine(ExBox(x, 0, x + 1, 1));
    assert(window.canvas->update.overflowed() && exMsgList.empty());
    ExModalCtrl ctrl;
    Probe probe{main, main.beginModal(ctrl)};
    assert(probe.handle);
    ExTimer timer;
    timer.init(&main, &probe, &Probe::timeout);
    timer.start(2000U);
    window.flushFunc = ExFlushFunc(&probe, &Probe::flush);
    ExApp::mainWnd = &window;
    const auto result = main.runModal(ctrl);
    assert(result.end == ExModalEnd::Answered && probe.calls == 2);
    ExApp::mainWnd = nullptr;
    timer.fini();
    window.destroy();
    ExApp::collect();
    assert(main.leave() && main.fini());
}

enum class Mode { Normal, MainStops, Full, Failure, Throw };

struct Session {
    ExWatch main{"main"};
    ExWatch gui{"gui"};
    ExEvCnt input;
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
    standalone(test.main);
    assert(ExModule::init(&test.main, argv[0]) && test.input.init());
    singleDisplay(test.main);
#if defined(__linux__) && !defined(CONF_X11)
    saturatedClose(test.main);
#endif
    test.run(Mode::Failure);
    test.run(Mode::Normal);
    test.run(Mode::Full);
    test.run(Mode::MainStops);
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    test.run(Mode::Throw);
#endif
    test.run(Mode::Normal);
    idleRetry(test.main);
    ExModule::fini();
    std::puts("watch_gui PASS");
}
