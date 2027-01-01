/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "extk2.h"
#include <cassert>
#include <cstdio>
#include <optional>
#include <random>
#include <thread>
#include <type_traits>
#include <utility>

#ifdef NDEBUG
#error Run with assertions enabled
#endif

namespace {
constexpr int64 idle = 60000000L;

// Set exact deadlines without making ordering tests depend on host timing.
struct Timer : ExTimer {
    void prepare(uint64 due, uint64 period) {
        stop();
        value = due;
        repeat = period;
    }
};

struct Watch : ExWatch {
    Watch() : ExWatch("watch_timer") {
        assert(evWake.init());
    }
    void arm(Timer& timer, uint64 due, uint64 period = 0) {
        timer.prepare(due, period);
        timerset.active(&timer);
    }
    int64 fire(uint64 now, size_t budget = 64U) {
        tickCount = now;
        return timerset.invoke(now, budget);
    }
    int64 waitAt(uint64 now) const { return timerset.waitAt(now); }
    void clear() { timerset.fini(); }
#ifdef WIN32
    void prepareIO() { assert(iomuxmap.init(4)); }
    void poll() { iomuxmap.invoke(0); }
#endif
    bool signaled() const { return evWake.isSignaled(); }
};

struct Recorder {
    uint32 order[8]{};
    size_t count = 0;
    uint32 record(ExTimer* timer, ExCbInfo* info) {
        assert(!timer->isActive() && info->type == Ex_CbTimer);
        assert(info->timer() == timer);
        assert(count < 8);
        order[count++] = timer->u32[0];
        return Ex_Continue;
    }
};

template <typename... Args>
auto acceptsInit(int) -> decltype(std::declval<ExTimer&>().init(
    std::declval<ExWatch*>(), std::declval<Args>()...), std::true_type{});
template <typename... Args>
std::false_type acceptsInit(...);

struct Shared {
    ExWidget* widget;
    ExTimer* timer;
    unsigned ticks = 0;
    unsigned clicks = 0;
    uint32 handle(ExWidget* sender, ExCbInfo* info) {
        assert(sender == widget);
        if (info->timer()) {
            assert(info->timer() == timer);
            ++ticks;
        } else {
            assert(info->type == Ex_CbActivate);
            ++clicks;
        }
        return Ex_Continue;
    }
    static uint32 forward(Shared* self, ExWidget* sender, ExCbInfo* info) {
        return self->handle(sender, info);
    }
    uint32 base(const ExObject* sender, const ExCbInfo* info) {
        assert(sender == timer && info->timer() == timer);
        ++ticks;
        return Ex_Continue;
    }
};

using Member = decltype(&Shared::handle);
using Function = decltype(&Shared::forward);
struct ExtendedInfo : ExCbInfo {};
using Extended = uint32 (*)(Shared*, ExTimer*, ExtendedInfo*);
static_assert(!decltype(acceptsInit<Extended, Shared*>(0))::value);
static_assert(!decltype(acceptsInit<Shared*, Member>(0))::value);
static_assert(!decltype(acceptsInit<Function, Shared*>(0))::value);
static_assert(!decltype(acceptsInit<Shared*, Member, ExTimer*>(0))::value);
static_assert(!decltype(acceptsInit<Function, Shared*, const ExWidget*>(0))::value);
static_assert(decltype(acceptsInit<Shared*, Member, ExWindow*>(0))::value);
static_assert(decltype(acceptsInit<Function, Shared*, ExWindow*>(0))::value);

void senders(Watch& watch) {
    struct Widget : ExWidget {} widget;
    Timer timer;
    Shared shared{&widget, &timer};
    ExCallback listener(&shared, &Shared::handle);
    assert(widget.addListener(listener, Ex_CbActivate));
    ExCbInfo click(Ex_CbActivate, 0, nullptr, &timer);
    assert(!click.timer() && !ExCbInfo(Ex_CbTimer).timer());
    widget.invokeListener(Ex_CbActivate, &click);
    assert(shared.clicks == 1);

    timer.init(&watch, &shared, &Shared::handle, &widget);
    watch.arm(timer, 10);
    assert(watch.fire(10) == idle && shared.ticks == 1);
    timer.init(&watch, &Shared::forward, &shared, &widget);
    watch.arm(timer, 20);
    assert(watch.fire(20) == idle && shared.ticks == 2);
    timer.init(&watch, &shared, &Shared::base);
    watch.arm(timer, 30, 10);
    assert(watch.fire(30) == 10 && shared.ticks == 3);

    timer.init(&watch, &shared, &Shared::handle, &widget);
    watch.arm(timer, 40, 10);
    assert(timer.object == &widget);
    ExWidget* missing = nullptr;
    timer.init(&watch, &shared, &Shared::handle, missing);
    timer.start(0);
    assert(!timer.object && !timer.isActive() && watch.fire(40) == idle && shared.ticks == 3);
    timer.init(&watch, &Shared::forward, &shared, nullptr);
    timer.start(0);
    assert(!timer.isActive());
    timer.init(&watch, [](void*, ExWidget*, ExCbInfo*) -> uint32 {
        assert(false);
        return Ex_Continue;
    }, nullptr, missing);
    timer.start(0);
    assert(!timer.isActive());
    assert(listener.unbind());
}

void ordering(Watch& watch) {
    Recorder sink;
    Timer t[5];
    for (uint32 i = 0; i < 5; ++i) {
        t[i].init(&watch, &sink, &Recorder::record);
        t[i].u32[0] = i;
    }
    assert(watch.waitAt(0) == idle);
    watch.arm(t[0], 30);
    watch.arm(t[1], 10);
    watch.arm(t[2], 20);
    watch.arm(t[3], 20);
    watch.arm(t[4], 40);
    watch.arm(t[4], 20); // unlink tail
    watch.arm(t[3], 20); // unlink middle and append after existing ties
    assert(watch.waitAt(0) == 10 && watch.waitAt(15) == 0);
    assert(watch.fire(20, 0) == 0 && sink.count == 0);
    assert(watch.fire(20, 2) == 0 && sink.count == 2);
    assert(sink.order[0] == 1 && sink.order[1] == 2);
    assert(watch.fire(20, 2) == 10 && sink.count == 4);
    assert(sink.order[2] == 4 && sink.order[3] == 3);
    assert(watch.fire(30) == idle && sink.count == 5 && sink.order[4] == 0);

    watch.arm(t[0], idle + 100);
    assert(watch.waitAt(0) == idle);
    watch.arm(t[1], 40, 2);
    assert(watch.fire(50) == 1 && sink.count == 6); // missed periods
    watch.clear();
    for (auto& timer : t) {
        assert(!timer.isActive());
    }
    assert(watch.waitAt(50) == idle);
}

void precision(Watch& watch) {
    Recorder sink;
    ExTimer timer;
    assert(!timer.startUs(0) && !timer.startAt(0));
    timer.init(&watch, &sink, &Recorder::record);
    const uint64 before = ExGetTickCount();
    assert(timer.startUs(125));
    const uint64 due = timer;
    assert(due >= before + 125 && due <= ExGetTickCount() + 125);
    assert(watch.fire(due - 1) == 1 && !sink.count);
    assert(watch.fire(due) == idle && sink.count == 1);

    // Reject ambiguous timestamps without replacing the valid schedule.
    constexpr uint64 span = uint64{1} << 62;
    assert(timer.startAt(due, 101));
    assert(!timer.startUs(span) && !timer.startAt(due, span));
    assert(!timer.startAt(ExGetTickCount() + 2 * span) && timer.isActive());
    assert(static_cast<uint64>(timer) == due);
    assert(watch.fire(due + 347) == 57 && sink.count == 2);
    assert(static_cast<uint64>(timer) == due + 404);
    assert(watch.fire(due + 505) == 101 && sink.count == 3);
    assert(static_cast<uint64>(timer) == due + 606);

    // A late first dispatch can skip across wrap without a catch-up loop.
    assert(timer.startAt(~uint64{0} - 13, 7));
    assert(watch.fire(2) == 5 && sink.count == 4);
    assert(static_cast<uint64>(timer) == 7);
    assert(timer.startUs(span - 1));
    assert(watch.waitAt(ExGetTickCount()) == idle);
    timer.start(1, 1);
    const uint64 ms = timer;
    assert(ms % 1000 == 0 && watch.fire(ms + 1500) == 1 && sink.count == 5);
    timer.fini();
    assert(!timer.startAt(due) && watch.waitAt(ms) == idle);
}

void wraparound(Watch& watch) {
    constexpr uint64 last = ~uint64{0};
    Recorder sink;
    Timer t[4];
    for (uint32 i = 0; i < 4; ++i) {
        t[i].init(&watch, &sink, &Recorder::record);
        t[i].u32[0] = i;
    }
    watch.arm(t[0], 0);
    watch.arm(t[1], last - 1, 2);
    watch.arm(t[2], last);
    watch.arm(t[3], 1);
    assert(watch.waitAt(last - 3) == 2);
    assert(watch.fire(last - 1) == 1 && sink.count == 1 && sink.order[0] == 1);
    assert(static_cast<uint64>(t[1]) == 0);
    assert(watch.fire(last) == 1 && sink.count == 2 && sink.order[1] == 2);
    // The original deadline at zero precedes the repeat that wrapped to zero.
    assert(watch.fire(0, 1) == 0 && sink.count == 3 && sink.order[2] == 0);
    assert(watch.fire(0) == 1 && sink.count == 4 && sink.order[3] == 1);
    t[1].stop();
    assert(watch.fire(1) == idle && sink.count == 5 && sink.order[4] == 3);
}

void mixedOrdering(Watch& watch) {
    constexpr uint32 count = 96;
    Recorder sink;
    Timer timers[count];
    for (uint32 i = 0; i < count; ++i) {
        timers[i].init(&watch, &sink, &Recorder::record);
        timers[i].u32[0] = i;
    }

    // Scan an unsorted array by deadline, then registration order. Zero order means stopped.
    std::pair<uint64, uint32> keys[count]{};
    auto first = [&]() {
        uint32 best = count;
        for (uint32 i = 0; i < count; ++i) {
            if (keys[i].second && (best == count || keys[i] < keys[best])) best = i;
        }
        return best;
    };
    uint64 now = 0;
    auto delay = [&]() -> int64 {
        const uint32 i = first();
        if (i == count) return idle;
        return keys[i].first > now ? static_cast<int64>(keys[i].first - now) : 0;
    };
    auto fireOne = [&]() {
        const uint32 i = first();
        sink.count = 0;
        const int64 wait = watch.fire(now, 1);
        if (i < count && keys[i].first <= now) {
            assert(sink.count == 1 && sink.order[0] == i);
            keys[i] = {};
        } else {
            assert(sink.count == 0);
        }
        assert(wait == delay());
    };

    // A narrow deadline range creates ties even after arbitrary stops and restarts.
    std::minstd_rand draw(17U);
    for (uint32 step = 1; step <= 4096; ++step) {
        const auto i = draw() % count;
        const auto op = draw() % 8U;
        if (op < 5) {
            keys[i] = {now + draw() % 32U, step};
            watch.arm(timers[i], keys[i].first);
        } else if (op < 7) {
            timers[i].stop();
            keys[i] = {};
        } else {
            now += draw() % 4U;
            fireOne();
        }
        assert(watch.waitAt(now) == delay());
        for (uint32 j = 0; j < count; ++j) {
            assert(timers[j].isActive() == (keys[j].second != 0));
        }
    }
    now += 32;
    while (first() != count) fireOne();
    assert(watch.waitAt(now) == idle);
}

struct Reentrant {
    Watch& watch;
    Timer& timer;
    unsigned calls = 0;
    uint32 run(ExTimer* source, ExCbInfo*) {
        assert(source == &timer);
        if (++calls == 1) {
            watch.arm(timer, 100, 7);
            assert(watch.fire(100, 1) == 7);
            return Ex_Remove; // only cancels the original invocation
        }
        if (calls == 3) {
            timer.stop();
        }
        return Ex_Continue;
    }
};

struct Owner {
    std::optional<Timer> timer;
    uint32 destroy(ExTimer*, ExCbInfo*) {
        timer.reset();
        return Ex_Continue;
    }
};

void captures(Watch& watch) {
    Timer timer;
    unsigned calls = 0;
    {
        ExCallback cb;
        assert((cb.bind<ExTimer, ExCbInfo>([&](ExTimer* source, ExCbInfo* info) {
            assert(source == &timer && info->type == Ex_CbTimer);
            ++calls;
            source->fini();
            assert(!cb.reset());
        })));
        timer.setup(&watch, cb);
        assert(!cb.reset());
        watch.arm(timer, 120, 10);
        assert(watch.fire(120) == idle && calls == 1);
        assert(cb.reset());
        assert((cb.bind<ExTimer, ExCbInfo>([](ExTimer*, ExCbInfo*) { assert(false); })));
        timer.setup(&watch, cb);
        watch.arm(timer, 130);
        timer.stop();
        assert(!cb.reset());
        watch.arm(timer, 140);
    }
    assert(!timer.isActive() && watch.fire(140) == idle);
}

void callbacks(Watch& watch) {
    Timer timer;
    Reentrant probe{watch, timer};
    timer.init(&watch, &probe, &Reentrant::run);
    watch.arm(timer, 100, 17);
    assert(watch.fire(100) == 7 && probe.calls == 2 && timer.isActive());
    assert(watch.fire(107) == idle && probe.calls == 3 && !timer.isActive());

    Owner owner;
    owner.timer.emplace().init(&watch, &owner, &Owner::destroy);
    watch.arm(*owner.timer, 110, 5);
    assert(watch.fire(110) == idle && !owner.timer);
}

#ifdef __linux__
void wakeups(Watch& watch) {
    Recorder sink;
    Timer later, earlier;
    later.init(&watch, &sink, &Recorder::record);
    earlier.init(&watch, &sink, &Recorder::record);
    later.start(10000U);
    assert(later.isActive() && !watch.signaled());
    std::thread producer([&] { earlier.start(0U); });
    producer.join();
    assert(earlier.isActive() && watch.signaled());
}
#endif
#ifdef WIN32
// Waiting consumes both auto-reset signals. The second one must survive
// the first callback ending the nested loop, without another SetEvent.
void modalEvents(Watch& watch) {
    assert(watch.enter());
    watch.prepareIO();
    HANDLE const first = CreateEventW(nullptr, FALSE, TRUE, nullptr);
    HANDLE const second = CreateEventW(nullptr, FALSE, TRUE, nullptr);
    assert(first && second);
    ExModalCtrl ctrl;
    const auto handle = watch.beginModal(ctrl);
    assert(handle);
    int calls = 0;
    ExCallback cb;
    assert((cb.bind<ExWatch, const epoll_event>([&](ExWatch* w, const epoll_event* ev) -> uint32 {
        assert(ev->data == (calls == 0 ? first : second));
        if (++calls == 1) assert(w->endModal(handle));
        return Ex_Remove;
    })));
    assert(watch.ioAdd(cb, first) && watch.ioAdd(cb, second));
    assert(watch.runModal(ctrl).end == ExModalEnd::Answered && calls == 1);
    assert(WaitForSingleObject(second, 0) == WAIT_TIMEOUT);
    watch.poll();
    assert(calls == 2);
    assert(CloseHandle(first) && CloseHandle(second));
    assert(watch.leave());
}
#endif
} // namespace

int main(int, char** argv) {
    dprint_verbose = -1;
    Watch watch;
    ExModule::init(&watch, argv[0]);
    ordering(watch);
    precision(watch);
    wraparound(watch);
    mixedOrdering(watch);
    senders(watch);
    callbacks(watch);
    captures(watch);
#ifdef __linux__
    wakeups(watch);
#elif defined(WIN32)
    modalEvents(watch);
#endif
    ExModule::fini();
    std::puts("watch_timer OK");
}
