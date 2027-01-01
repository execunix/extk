/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "extk2.h"
#include "../src/watchpilot.h"
#include "watch_alloc.h"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <thread>
#include <type_traits>

#ifdef NDEBUG
#error Run with assertions enabled
#endif

namespace {
struct Watch : ExWatch {
    Watch() : ExWatch("runtime") {}
    void pollOnce() { (void)iomuxmap.invoke(10000); }
    bool signaled() const { return evWake.isSignaled(); }
};

void inbox(Watch& loop) {
    constexpr size_t capacity = ExWatch::PostCapacity;
    size_t values[capacity + 1]{};
    size_t calls = 0;
    ExCallback target;
    assert((target.bind<ExWatch, const size_t>([&](ExWatch* watch, const size_t* value) -> uint32 {
        assert(watch == &loop);
        assert(ExThread::self() == &loop && value == &values[calls]);
        if (!calls) assert(loop.post(target, &values[capacity]));
        return ++calls == capacity + 1 ? Ex_Halt : Ex_Continue;
    })));
    assert(!loop.post(target));
    assert(!loop.init(0, 0));
    assert(loop.init(4, 0));
    ExCallback missing;
    assert(!loop.post(missing));
    for (size_t i = 0; i < capacity; ++i) assert(loop.post(target, &values[i]));
    assert(!loop.post(target));
    assert(loop.enter());
    loop.process();
    assert(loop.leave());
    assert(calls == capacity + 1 && !loop.post(target));
    assert(loop.fini());
    assert(loop.init(4, 0));
    assert(loop.post(target));
    assert(loop.fini() && calls == capacity + 1); // cancel pending
    assert(loop.init(4, 0));
    assert(!loop.signaled());
    loop.setHalt(Ex_Halt | Ex_Remove);
    assert(loop.signaled() && loop.fini());
}

void watchTargets(Watch& loop) {
    struct Receiver {
        ExCallback target{this, &Receiver::first};
        Watch* loop = nullptr;
        unsigned trace = 0;
        uint32 first(ExWatch* source, const unsigned* value) {
            assert(source == loop && *value == 1);
            trace = 1;
            assert((target.rebind<ExWatch, const unsigned>(
                [this](ExWatch* watch, const unsigned* n) {
                    assert(watch == loop && *n == 3);
                    trace = trace * 10 + *n;
                })));
            return Ex_Continue;
        }
        uint32 second(ExWatch*, const unsigned* value) {
            trace = trace * 10 + *value;
            return Ex_Continue;
        }
    } receiver;
    receiver.loop = &loop;
    assert(loop.init(4, 0) && loop.enter());
    const unsigned values[] = {1, 2, 3};
    ExCallback empty;
    assert(!loop.post(empty) && empty.tryCopyFrom(receiver.target));
    const ExWatch::Post stale(empty);
    assert(empty.reset() && !loop.post(empty) && !loop.postBatch(&stale, 1));
    const ExWatch::Post invalid[] = {{receiver.target, values}, {empty, nullptr}};
    assert(!loop.postBatch(invalid, 2));
    ExCallback middle(&receiver, &Receiver::second);
    const ExWatch::Post batch[] = {
        {middle, values + 1},
        {receiver.target, values + 2},
    };
    assert(loop.post(receiver.target, values) && loop.postBatch(batch, 2));
    loop.pollOnce();
    assert(receiver.trace == 123 && !empty.registered());

    const int fd = eventfd(1, EFD_CLOEXEC | EFD_NONBLOCK);
    assert(fd >= 0);
    ExCallback input, replacement;
    assert(!loop.ioAdd(input, fd));
    assert((input.bind<ExWatch, const epoll_event>(
        [](ExWatch*, const epoll_event*) { assert(false); })));
    assert(loop.ioAdd(input, fd) && !loop.ioMod(replacement, fd));
    unsigned calls = 0;
    assert((replacement.bind<ExWatch, const epoll_event>(
        [&](ExWatch* watch, const epoll_event* event) {
            assert(watch == &loop && event->data.fd == fd);
            ++calls;
            return Ex_Remove;
        })));
    assert(loop.ioMod(replacement, fd) && input.reset());
    loop.pollOnce();
    assert(calls == 1 && !loop.ioDel(fd) && close(fd) == 0);
    assert(loop.leave() && loop.fini());
}

void batches(Watch& loop) {
    constexpr size_t cap = ExWatch::PostCapacity;
    ExWatch::Post items[cap];
    size_t values[cap], next = 0;
    ExCallback target;
    assert((target.bind<ExWatch, const size_t>([&](ExWatch* watch, const size_t* n) {
        assert(watch == &loop);
        assert(*n == next++);
    })));
    for (size_t i = 0U; i < cap; ++i) {
        values[i] = i;
        items[i] = {target, &values[i]};
    }
    assert(!loop.postBatch(items, cap));
    assert(loop.init(8, 0) && loop.enter());
    assert(!loop.postBatch(nullptr, 1) && !loop.postBatch(items, 0));
    assert(!loop.postBatch(items, cap + 1));
    items[2] = {};
    assert(!loop.postBatch(items, 3) && !loop.signaled());
    items[2] = {target, &values[2]};
    assert(loop.postBatch(items, cap - 1));
    assert(!loop.postBatch(items, 2));
    assert(loop.post(target, &values[cap - 1]));
    loop.pollOnce();
    assert(next == cap && !loop.signaled());
    // Start a full batch near the end of the array and wrap across slot zero.
    next = 0;
    assert(loop.postBatch(items, cap - 1));
    loop.pollOnce();
    assert(next == cap - 1);
    next = 0;
    assert(loop.postBatch(items, cap));
    assert(!loop.postBatch(items, 1));
    loop.pollOnce();
    assert(next == cap && !loop.signaled());
    loop.setHalt();
    assert(!loop.postBatch(items, 1));
    assert(loop.leave() && loop.fini());
}

void manySenders(Watch& loop, bool grouped) {
    constexpr size_t senders = 4, count = 8 * ExWatch::PostCapacity;
    struct Message { size_t sender, sequence; };
    Message messages[senders][count]{};
    struct State {
        size_t next[senders]{};
        size_t received = 0;
        size_t owner = senders;
    } state;
    ExCallback target;
    assert(loop.init(4, 0));
    assert((target.bind<ExWatch, const Message>([&](ExWatch* watch, const Message* item) -> uint32 {
        assert(watch == &loop);
        assert(ExThread::self() == &loop && item && item->sender < senders);
        assert(item->sequence == state.next[item->sender]++);
        if (grouped) {
            if (state.received % 4 == 0) state.owner = item->sender;
            assert(state.owner == item->sender);
        }
        return ++state.received == senders * count ? Ex_Halt : Ex_Continue;
    })));
    std::atomic<bool> running{false};
    std::atomic<size_t> blocked{0};
    std::thread threads[senders];
    for (size_t i = 0; i < senders; ++i) {
        threads[i] = std::thread([&, i] {
            while (!running) std::this_thread::yield();
            bool first = true;
            const size_t step = grouped ? 4U : 1U;
            for (size_t j = 0; j < count; j += step) {
                ExWatch::Post batch[4];
                for (size_t k = 0; k < step; ++k) {
                    messages[i][j + k] = {i, j + k};
                    batch[k] = {target, &messages[i][j + k]};
                }
                while (!(grouped ? loop.postBatch(batch, step) : loop.post(target, &messages[i][j]))) {
                    assert(!ExIsHalt(loop.getHalt()));
                    if (first) {
                        first = false;
                        ++blocked;
                    }
                    std::this_thread::yield();
                }
            }
            // Keep thread destruction outside the allocation measurement.
            while (running) std::this_thread::yield();
            assert(!loop.post(target, &messages[i][0]));
        });
    }
#ifdef COUNT_ALLOC
    watch_alloc::start();
#endif
    running = true;
    // Each sender must have tried to publish to a full queue before draining.
    while (blocked != senders) std::this_thread::yield();
    assert(loop.enter());
    loop.process();
    assert(loop.leave());
#ifdef COUNT_ALLOC
    watch_alloc::stop();
    assert(!watch_alloc::requests && !watch_alloc::releases);
#endif
    running = false;
    for (auto& thread : threads) thread.join();
    for (size_t n : state.next) assert(n == count);
    assert(loop.fini());
}

void closeWhilePosting(Watch& loop) {
    ExCallback unused;
    assert((unused.bind<ExWatch, const void>([](ExWatch*, const void*) { assert(false); })));
    ExWatch::Post batch[ExWatch::PostCapacity];
    for (auto& post : batch) post = {unused};
    // Race the final group of publishers with shutdown. No dispatch runs,
    // so a full queue and a closed inbox must both release the writer pin.
    for (const bool full : {false, true}) {
        assert(loop.init(4, 0));
        if (full) assert(loop.postBatch(batch, ExWatch::PostCapacity));
        std::thread senders[4];
        std::atomic<unsigned> ready{0};
        std::atomic<bool> start{false};
        for (auto& thread : senders) {
            thread = std::thread([&] {
                ++ready;
                while (!start) std::this_thread::yield();
                if (loop.postBatch(batch, ExWatch::PostCapacity)) assert(!full);
                assert(!loop.post(unused));
            });
        }
        while (ready != 4U) std::this_thread::yield();
        start = true;
        assert(loop.fini());
        for (auto& thread : senders) thread.join();
        assert(!loop.post(unused));
    }
}

void modal(Watch& loop) {
    ExModalHandle handle;
    ExCallback target;
    struct State {
        const int items[3] = {0, 1, 2};
        int next = 0;
    } state;
    assert(loop.init(4, 0));
    assert((target.bind<ExWatch, const int>([&](ExWatch* watch, const int* item) -> uint32 {
        assert(watch == &loop);
        assert(*item == state.next++);
        if (*item == 0) {
            // This reentrant post must follow the item already in the queue.
            assert(loop.post(target, &state.items[2]));
            ExModalCtrl frame;
            handle = loop.beginModal(frame);
            assert(handle);
            const auto reply = loop.runModal(frame);
            assert(reply.end == ExModalEnd::Answered && reply.value == &state);
            return Ex_Halt;
        }
        if (*item == 2) assert(loop.endModal(handle, &state));
        return Ex_Continue;
    })));
    assert(loop.post(target, &state.items[0]));
    assert(loop.post(target, &state.items[1]));
    assert(loop.enter());
    loop.process();
    assert(!loop.endModal(handle) && loop.modalDepth() == 0 && state.next == 3);
    assert(loop.leave() && loop.fini());
}

static_assert(!std::is_copy_constructible_v<ExModalCtrl>);
static_assert(!std::is_move_constructible_v<ExModalCtrl>);
static_assert(std::is_trivially_copyable_v<ExModalHandle>);

void modalDepth(Watch& loop, size_t depth) {
    ExModalCtrl ctrl;
    const auto handle = loop.beginModal(ctrl);
    if (depth == loop.modalLimit()) {
        assert(!handle && ctrl.status() == ExModalEnd::DepthLimit);
        return;
    }
    assert(handle && loop.modalDepth() == depth + 1);
    modalDepth(loop, depth + 1);
    assert(loop.cancelModal(handle));
    assert(loop.runModal(ctrl).end == ExModalEnd::Cancelled);
}

struct ModalProbe {
    Watch& loop;
    ExModalHandle outer, inner;
    int items[3]{0, 1, 2};
    int calls = 0;
    bool returned = false;
    bool halt = false;
    ExCallback callback{this, &ModalProbe::post};

    uint32 post(ExWatch*, const int* item) {
        assert(*item == calls++);
        if (*item == 0) {
            ExModalCtrl ctrl;
            inner = loop.beginModal(ctrl);
            assert(inner);
            const auto reply = loop.runModal(ctrl);
            assert(loop.modalDepth() == 1 && !loop.endModal(inner));
            if (halt) {
                assert(reply.end == ExModalEnd::Halted);
            } else {
                assert(reply.end == ExModalEnd::Answered && reply.value == item + 1);
            }
            returned = true;
        } else if (*item == 1) {
            assert(loop.modalDepth() == 2);
            if (halt) return Ex_Halt;
            assert(loop.endModal(outer, items) && !loop.cancelModal(outer));
            assert(loop.endModal(inner, items + 1) && !loop.endModal(inner, items + 2));
            assert(loop.modalDepth() == 2);
        } else {
            assert(returned && loop.modalDepth() == 0);
        }
        return Ex_Continue;
    }

    void batch() {
        calls = 0;
        returned = false;
        const ExWatch::Post posts[] = {{callback, items}, {callback, items + 1}, {callback, items + 2}};
        assert(loop.postBatch(posts, 3));
        ExModalCtrl ctrl;
        outer = loop.beginModal(ctrl);
        assert(outer);
        const auto reply = loop.runModal(ctrl);
        assert(returned && calls == 2 && loop.modalDepth() == 0);
        if (halt) {
            assert(reply.end == ExModalEnd::Halted);
        } else {
            assert(reply.end == ExModalEnd::Answered && reply.value == items);
            loop.pollOnce();
            assert(calls == 3);
        }
    }

    uint32 step(ExTimer*, ExCbInfo*) {
        if (!calls++) assert(loop.cancelModal(outer));
        return Ex_Remove;
    }

    uint32 input(ExWatch*, const epoll_event* ev) {
        eventfd_t value;
        assert(eventfd_read(ev->data.fd, &value) == 0);
        return step(nullptr, nullptr);
    }

    void pending() {
        calls = 0;
        ExTimer a, b;
        a.init(&loop, this, &ModalProbe::step);
        b.init(&loop, this, &ModalProbe::step);
        ExModalCtrl timer;
        outer = loop.beginModal(timer);
        a.start(0);
        b.start(0);
        assert(loop.runModal(timer).end == ExModalEnd::Cancelled);
        assert(calls == 1 && b.isActive());
        b.stop();

        calls = 0;
        ExCallback handler(this, &ModalProbe::input);
        int fds[] = {eventfd(1, EFD_NONBLOCK), eventfd(1, EFD_NONBLOCK)};
        for (int fd : fds) assert(fd >= 0 && loop.ioAdd(handler, fd));
        ExModalCtrl io;
        outer = loop.beginModal(io);
        assert(loop.runModal(io).end == ExModalEnd::Cancelled && calls == 1);
        loop.pollOnce();
        assert(calls == 2);
        for (int fd : fds) close(fd);
    }
};

void modalCases(Watch& loop) {
    assert(loop.init(8, 0) && loop.enter());
    modalDepth(loop, 0);
    assert(loop.modalDepth() == 0 && loop.modalPeak() == loop.modalLimit());
    Watch wrong;
    ExModalHandle stale;
    for (int i = 0; i < 2; ++i) {
        ExModalCtrl ctrl;
        const auto h = loop.beginModal(ctrl);
        assert(h && !wrong.endModal(h));
        if (!i) {
            stale = h;
            continue; // registration abandoned before runModal()
        }
        assert(!loop.endModal(stale));
        assert(!loop.beginModal(ctrl));
        assert(loop.endModal(h) && !loop.cancelModal(h));
        const auto result = loop.runModal(ctrl);
        assert(result.end == ExModalEnd::Answered && !result.value);
        assert(loop.runModal(ctrl).end == ExModalEnd::Invalid);
    }
    ModalProbe probe{loop, {}, {}};
#ifdef COUNT_ALLOC
    watch_alloc::start();
#endif
    for (unsigned i = 0; i < 1000; ++i) probe.batch();
#ifdef COUNT_ALLOC
    watch_alloc::stop();
    assert(!watch_alloc::requests && !watch_alloc::releases);
#endif
    probe.pending();
    ExModalCtrl ctrl;
    const auto h = loop.beginModal(ctrl);
    assert(h);
    std::thread worker([&] {
        // The wait releases the watch lock. Reply without taking that lock.
        assert(loop.enter() && loop.leave());
        assert(loop.endModal(h, &probe) && !loop.endModal(h));
    });
    const auto reply = loop.runModal(ctrl);
    worker.join();
    assert(reply.end == ExModalEnd::Answered && reply.value == &probe);
    probe.halt = true;
    probe.batch();
    assert(loop.leave() && loop.fini());
}

void nestedMessage(Watch& loop) {
    struct Probe {
        Watch& loop;
        ExModalHandle inner;
        ExTimer start, signal;
        ExCallback cancel{this, &Probe::cancelNow};
        explicit Probe(Watch& loop) : loop(loop) {}
        uint32 cancelNow(ExWatch*, const void*) {
            assert(loop.cancelModal(inner));
            return Ex_Continue;
        }
        uint32 send(ExTimer*, ExCbInfo*) {
            assert(ExEmitMessage(WM_QUIT, EXIT_SUCCESS) && loop.post(cancel));
            return Ex_Remove;
        }
        uint32 enter(ExTimer*, ExCbInfo*) {
            ExModalCtrl ctrl;
            inner = loop.beginModal(ctrl);
            assert(inner);
            signal.start(1);
            assert(loop.runModal(ctrl).end == ExModalEnd::Cancelled);
            // The post consumed the shared wakeup. No timers remain to
            // rescue the outer loop if it sleeps before dispatching.
            assert(exMsgList.size() == 1);
            return Ex_Remove;
        }
    } probe(loop);
    assert(loop.init(8, 0) && loop.enter());
    probe.start.init(&loop, &probe, &Probe::enter);
    probe.signal.init(&loop, &probe, &Probe::send);
    probe.start.start(0);
    assert(loop.guiloop() == EXIT_SUCCESS && exMsgList.empty());
    probe.start.fini();
    probe.signal.fini();
    assert(loop.leave() && loop.fini());
}

void nestedIO(Watch& loop) {
    assert(loop.init(80, 0));
    assert(loop.enter());
    int fds[72];
    unsigned calls = 0;
    ExCallback handler;
    assert((handler.bind<ExWatch, const epoll_event>([&](ExWatch* watch, const epoll_event* ev) -> uint32 {
        assert(watch == &loop);
        eventfd_t value;
        assert(eventfd_read(ev->data.fd, &value) == 0 && value == 1);
        if (++calls == 1) loop.pollOnce();
        return Ex_Remove;
    })));
    for (int& fd : fds) {
        fd = eventfd(1, EFD_CLOEXEC | EFD_NONBLOCK);
        assert(fd >= 0 && loop.ioAdd(handler, fd, EPOLLIN | EPOLLET));
    }
    loop.pollOnce();
    assert(calls == 72);
    for (int fd : fds) {
        assert(!loop.ioDel(fd));
        assert(close(fd) == 0);
    }
    assert(loop.leave() && loop.fini());
}

void balance() {
    ExWatch a("a"), b("b");
    ExWatchGroup::Worker workers[] = {{nullptr}, {&a}, {&b}};
    ExWatchGroup group(workers, 3);
    assert(!group.acquire(0) && !group.release(&b, 1));
    assert(group.acquire(5) == &a && group.acquire(2) == &b && group.acquire(3) == &b);
    assert(group.release(&a, 5) && !group.release(&a, 1));
    workers[1].load = UINT64_MAX;
    assert(group.acquire(1) == &b);
}

void pilot(Watch& loop, bool batch) {
    ExWatch dev("dev"), map("map");
    WatchPilot pilot(loop, dev, map, batch);
    assert(pilot.init());
#ifdef COUNT_ALLOC
    watch_alloc::start();
#endif
    const bool ok = pilot.run();
#ifdef COUNT_ALLOC
    watch_alloc::stop();
    std::printf("watch runtime %s allocations=%zu releases=%zu\n", batch ? "batch" : "single",
                watch_alloc::requests.load(), watch_alloc::releases.load());
    assert(!watch_alloc::requests && !watch_alloc::releases);
#endif
    assert(ok && pilot.replies() == 512 && pilot.load(0) == 14 && pilot.load(1) == 14);
}
} // namespace

int main(int, char** argv) {
    dprint_verbose = -1;
    Watch loop;
    assert(ExModule::init(&loop, argv[0]));
#ifdef COUNT_ALLOC
    watch_alloc::start();
    const auto full = ExModule::getFullPath();
    const auto directory = ExModule::getPath();
    const auto name = ExModule::getName();
    assert(!full.empty() && !directory.empty() && !name.empty());
    char file[128];
    for (int i = 0; i < 1000; ++i) {
        assert(ExModule::getFullPath().data() == full.data());
        assert(ExModule::getPath().data() == directory.data());
        assert(ExModule::getName().data() == name.data());
        assert(ExPath::join(file, sizeof(file), "/appdemo/res/", "font/NanumGothic.ttf"));
        assert(ExPath::dirName(file) == "/appdemo/res/font");
        assert(ExPath::fileStem(file) == "NanumGothic" && ExPath::extension(file) == "ttf");
    }
    watch_alloc::stop();
    std::printf("module cache, path joins and views x1000 allocations=%zu releases=%zu\n",
                watch_alloc::requests.load(), watch_alloc::releases.load());
    assert(!watch_alloc::requests && !watch_alloc::releases);
#endif
    inbox(loop);
    watchTargets(loop);
    batches(loop);
    manySenders(loop, false);
    manySenders(loop, true);
    closeWhilePosting(loop);
    modal(loop);
    modalCases(loop);
    nestedMessage(loop);
    nestedIO(loop);
    balance();
    pilot(loop, false);
    pilot(loop, true);
    ExModule::fini();
    std::puts("watch_runtime OK");
}
