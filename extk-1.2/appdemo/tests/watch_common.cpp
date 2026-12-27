/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

// Shared Linux and Windows watch tests. No display or native window needed.
#include "exwatch.h"
#if defined(WIN32) && !defined(EX_CORE_ONLY)
#include "exmessage.h"
#include "extimer.h"
#endif
#include "watch_alloc.h"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <thread>

#ifdef NDEBUG
#error Run with assertions enabled
#endif

namespace {
constexpr size_t capacity = ExWatch::PostCapacity;
static_assert(capacity == 64U);

template <typename Done>
void waitUntil(Done done) {
    const uint64 start = ExGetTickCount();
    while (!done()) {
        assert(ExGetTickCount() - start < 5000000U);
        std::this_thread::yield();
    }
}

void capacityAndReuse(ExWatch& owner) {
    ExCallback callback;
    size_t values[capacity]{};
    ExWatch::Post batch[capacity];
    size_t calls = 0;
    assert((callback.bind<ExWatch, const size_t>([&](ExWatch* watch, const size_t* item) {
        assert(watch == &owner && ExThread::self() == watch);
        assert(*item == calls++);
        return calls == capacity ? Ex_Halt : Ex_Continue;
    })));
    for (size_t i = 0; i < capacity; ++i) {
        values[i] = i;
        batch[i] = {callback, &values[i]};
    }
    assert(!owner.init(0, 0) && !owner.post(callback));
    for (int cycle = 0; cycle < 2; ++cycle) {
        calls = 0;
        assert(owner.init(8, 0) && !owner.init(8, 0));
        assert(owner.enter());
#ifdef COUNT_ALLOC
        watch_alloc::start();
#endif
        assert(!owner.postBatch(nullptr, 1) && !owner.postBatch(batch, 0));
        assert(!owner.postBatch(batch, capacity + 1));
        if (cycle == 0) {
            assert(owner.postBatch(batch, capacity - 1));
            assert(!owner.postBatch(batch, 2)); // must not take the last slot
            assert(owner.post(callback, &values[capacity - 1]));
        } else {
            assert(owner.postBatch(batch, capacity));
        }
        assert(!owner.post(callback));
        owner.process();
        assert(!owner.post(callback) && calls == capacity);
#ifdef COUNT_ALLOC
        watch_alloc::stop();
        assert(!watch_alloc::requests && !watch_alloc::releases);
#endif
        assert(owner.leave() && owner.fini());
        assert(!owner.post(callback));
    }
}

void manySenders(ExWatch& owner) {
    // Keep these constants out of the inline capture on MSVC in C++17 mode.
    static constexpr size_t producers = 3, perProducer = 256;
    struct Item { size_t source, sequence; };
    Item data[producers][perProducer]{};
    size_t next[producers]{}, received = 0;
    ExCallback callback;
    assert((callback.bind<ExWatch, const Item>([&](ExWatch* w, const Item* item) {
        assert(w == &owner && ExThread::self() == w);
        assert(item->source < producers && item->sequence == next[item->source]++);
        return ++received == producers * perProducer ? Ex_Halt : Ex_Continue;
    })));
    assert(owner.init(8, 0) && owner.enter());
    std::thread threads[producers];
    std::atomic<size_t> ready{0};
    std::atomic<bool> start{false};
    for (size_t id = 0; id < producers; ++id) {
        threads[id] = std::thread([&, id] {
            ++ready;
            waitUntil([&] { return start.load(); });
            for (size_t j = 0; j < perProducer; j += 2) {
                auto* pair = &data[id][j];
                pair[0] = {id, j};
                pair[1] = {id, j + 1};
                const ExWatch::Post posts[] = {{callback, pair}, {callback, pair + 1}};
                waitUntil([&] { return owner.postBatch(posts, 2); });
            }
            // Keep C++ thread teardown outside the measured interval.
            waitUntil([&] { return !start.load(); });
        });
    }
    waitUntil([&] { return ready == producers; });
#ifdef COUNT_ALLOC
    watch_alloc::start();
#endif
    start = true;
    owner.process();
#ifdef COUNT_ALLOC
    watch_alloc::stop();
    assert(!watch_alloc::requests && !watch_alloc::releases);
#endif
    start = false;
    for (auto& thread : threads) thread.join();
    for (size_t n : next) assert(n == perProducer);
    assert(owner.leave() && owner.fini());
}

void remoteRegistration() {
    ExWatch worker("registration");
    ExWatchGroup::Worker members[] = {{&worker}};
    ExWatchGroup group(members, 1);
    ExEvent event;
    assert(event.init());
    std::atomic<unsigned> count{0};
    ExCallback first, second, posted;
    assert((posted.bind<ExWatch, const unsigned>([&](ExWatch* w, const unsigned*) {
        assert(ExThread::self() == w && w == &worker);
        assert(++count == 1);
    })));
    assert((first.bind<ExWatch, const epoll_event>([&](ExWatch* w, const epoll_event*) {
        assert(ExThread::self() == w && event.reset());
        assert(++count == 2);
    })));
    assert((second.bind<ExWatch, const epoll_event>([&](ExWatch* w, const epoll_event*) {
        assert(ExThread::self() == w && event.reset());
        assert(++count == 3);
    })));
    assert(worker.init(8) && group.acquire(4) == &worker);
    assert(worker.post(posted));
    waitUntil([&] { return count == 1; });
    // Taking the watch lock waits for the worker to release it for the
    // native wait. A ready handle added now must wake the old snapshot.
    assert(worker.enter() && event.signal() && worker.ioAdd(first, event));
    assert(worker.leave());
    waitUntil([&] { return count == 2; });
    assert(worker.ioMod(second, event) && event.signal());
    waitUntil([&] { return count == 3; });
    assert(worker.ioDel(event));
    event.fini(); // the stale native wait must no longer touch this handle
    assert(worker.fini() && !worker.post(posted));
    assert(!group.acquire(1) && group.release(&worker, 4));
}

void earlyReturn() {
    struct Worker : ExWatch {
        ExEvent event;
        ExCallback input{this, &Worker::onEvent};
        bool removed = false;
        Worker() : ExWatch("early-return") {}
        uint32 onEvent(ExWatch*, const epoll_event*) {
            assert(false);
            return Ex_Continue;
        }
        uint32 setup(uint32) {
            assert(event.init() && ioAdd(input, event));
            return Ex_Continue;
        }
        uint32 run(uint32) { return 0; }
        uint32 cleanup(uint32) {
            removed = ioDel(event);
            if (removed) event.fini();
            return Ex_Continue;
        }
    } worker;
    ExWatchGroup::Worker members[] = {{&worker}};
    ExWatchGroup group(members, 1);
    ExCallback callback;
    assert((callback.bind<ExWatch, const void>([](ExWatch*, const void*) { assert(false); })));
    worker.hookStartup = ExHookProc(&worker, &Worker::setup);
    worker.hookProcess = ExHookProc(&worker, &Worker::run);
    worker.hookCleanup = ExHookProc(&worker, &Worker::cleanup);
    assert(worker.init(8) && worker.join());
    assert(worker.removed);
    assert(!worker.post(callback) && !group.acquire(1));
    assert(worker.fini());
}

#if defined(WIN32) && !defined(EX_CORE_ONLY)
void internalMessages(ExWatch& owner) {
    struct Probe {
        size_t remaining = 0;
        uint32 onTimer(ExTimer*, ExCbInfo*) {
            remaining = exMsgList.size();
            return Ex_Halt;
        }
    } probe;
    assert(owner.init(8, 0) && owner.enter());
    // Empty native polls must not consume any of the 64 message slots.
    MSG native{};
    assert(!PeekMessageW(&native, nullptr, 0, 0, PM_NOREMOVE));
    assert(exMsgList.empty());
    for (unsigned i = 0; i < 65; ++i) assert(ExPostMessage(ExMsg(None, WM_NULL)));
    ExTimer timer;
    timer.init(&owner, &probe, &Probe::onTimer);
    timer.start(0);
    (void)owner.guiloop();
    assert(probe.remaining == 1 && exMsgList.getMessage() && exMsgList.empty());
    timer.fini();
    assert(owner.leave() && owner.fini());
}
#endif

#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
void interruptedBatch(ExWatch& owner) {
    unsigned calls = 0;
    ExCallback callback;
    assert((callback.bind<ExWatch, const unsigned>([&](ExWatch*, const unsigned*) {
        if (++calls == 1) throw 17;
        return Ex_Halt;
    })));
    const ExWatch::Post items[] = {{callback}, {callback}};
    assert(owner.init(8, 0) && owner.enter());
    assert(owner.postBatch(items, 2));
    try {
        owner.process();
        assert(false);
    } catch (int error) {
        assert(error == 17 && calls == 1);
    }
    owner.process(); // the second callback needs a fresh wake
    assert(calls == 2 && owner.leave() && owner.fini());
}
#endif
} // namespace

int main(int, char** argv) {
    ExWatch owner("main");
    assert(ExInitProcess(&owner, argv[0]));
    capacityAndReuse(owner);
    manySenders(owner);
    remoteRegistration();
#if defined(WIN32) && !defined(EX_CORE_ONLY)
    internalMessages(owner);
#endif
    earlyReturn();
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    interruptedBatch(owner);
#endif
    ExFiniProcess();
    std::puts("watch_common PASS");
}
