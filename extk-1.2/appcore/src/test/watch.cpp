/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "testcase.h"
#include <algorithm>
#include <iterator>
#include <memory>
#include <new>

namespace core {
namespace {

constexpr size_t capacity = ExWatch::PostCapacity;

void finishMeasurement(Run& r) {
    stopAllocations(r.stats);
    if (!r.done() && (r.stats.allocations || r.stats.frees))
        r.fail("heap activity during watch dispatch");
}

// The producer completes before process() starts, so the last queue slot
// cannot disappear between the rejected batch and the successful single post.
struct WatchProbe {
    Run& r;
    ExEvCnt evcnt;
    ExCallback input{this, &WatchProbe::onInput};
    ExCallback delivery{this, &WatchProbe::onPost};
    uint32 values[capacity]{};
    size_t received = 0;
    bool published = false;

    explicit WatchProbe(Run& run) : r(run) {}

    uint32 produce(ExThread* thread) {
        ExWatch::Post batch[capacity];
        for (size_t i = 0; i < capacity; ++i) {
            values[i] = static_cast<uint32>(i);
            batch[i] = {delivery, &values[i]};
        }
        // The coordinator waits in join() before inspecting the verdict.
        published = ExThread::self() == thread && !thread->join() && !r.cancelled() &&
                    r.watch.postBatch(batch, capacity - 1) && !r.watch.postBatch(batch, 2) &&
                    !r.cancelled() && r.watch.post(delivery, &values[capacity - 1]) &&
                    !r.watch.post(delivery) &&
                    evcnt.setEvent(2) && evcnt.signal();
        return Ex_Continue;
    }

    uint32 onPost(ExWatch* owner, const uint32* value) {
        if (owner != &r.watch || ExThread::self() != owner || !owner->isOwner() ||
            received >= capacity || value != &values[received] || *value != received) {
            r.fail("post order or owner mismatch");
        } else if (++received == capacity && r.stats.rx == r.opt.count) {
            (void)owner->setHalt();
        }
        return Ex_Continue;
    }

    uint32 onInput(ExWatch* owner, const epoll_event*) {
        if (r.cancelled()) return Ex_Remove;
        uint64 n = 0;
        if (owner != &r.watch || !evcnt.getEvent(&n) || n != 3 || evcnt.isSignaled()) {
            r.fail("event counter mismatch");
        } else if (++r.stats.rx == r.opt.count) {
            if (received == capacity) (void)owner->setHalt();
        } else if (!owner->ioMod(input, evcnt) || !evcnt.setEvent(3)) {
            r.fail("event rearm failed");
        } else {
            ++r.stats.tx;
        }
        // A replacement installed by ioMod() must survive this removal.
        return Ex_Remove;
    }

    void run() {
        ExThread thread("producer");
        if (!evcnt.init() || !r.watch.ioAdd(input, evcnt))
            return r.fail("event registration failed");
        if (!thread.create(ExThread::Proc(this, &WatchProbe::produce)) ||
            !thread.join(UINT32_MAX) || !published) {
            (void)r.watch.ioDel(evcnt);
            return r.fail("thread or atomic batch admission failed");
        }
        r.stats.tx = 1;
        startAllocations();
        r.process();
        finishMeasurement(r);
        (void)r.watch.ioDel(evcnt);
        if (r.done()) return;
        if (received != capacity || r.stats.rx != r.opt.count || r.watch.post(delivery))
            return r.fail("incomplete queue drain or post accepted after halt");
        r.detail = "thread, queue saturation, atomic rejection, event rearm";
        r.pass();
    }
};

struct TimerProbe {
    Run& r;
    uint64 previous = 0;

    uint32 fire(ExTimer* timer, ExCbInfo* info) {
        const uint64 deadline = *timer;
        const uint64 now = ExGetTickCount();
        if (info->timer() != timer || deadline > now || deadline < previous ||
            ++timer->u32[0] > r.opt.count) {
            r.fail("invalid timer deadline, sender or repeat count");
            return Ex_Break;
        }
        previous = deadline;
        r.stats.sample(now - deadline);
        if (++r.stats.rx == r.stats.tx) (void)r.watch.setHalt();
        return timer->u32[0] == r.opt.count ? Ex_Break : Ex_Continue;
    }

    void run() {
        const std::unique_ptr<ExTimer[]> timers(new (std::nothrow) ExTimer[r.opt.timers]);
        if (!timers) return r.fail("timer storage allocation failed");
        r.stats.tx = static_cast<uint64>(r.opt.count) * r.opt.timers;
        startAllocations();
        for (uint32 i = 0; i < r.opt.timers; ++i) {
            timers[i].init(&r.watch, this, &TimerProbe::fire);
            timers[i].start(r.opt.interval, r.opt.interval);
        }
        r.process();
        bool active = false;
        for (uint32 i = 0; i < r.opt.timers; ++i) {
            active |= timers[i].isActive();
            timers[i].fini();
        }
        finishMeasurement(r);
        if (r.done()) return;
        if (active || r.stats.rx != r.stats.tx) return r.fail("incomplete timer dispatch");
        r.detail = "timer lateness relative to scheduled deadlines";
        r.pass();
    }
};

// Each destination borrows one stable set of messages until its last item
// posts a receipt. Only the coordinator changes the group and the counters.
struct Exchange {
    struct Lane {
        ExWatch worker{"post-worker"};
        ExWatch* target = nullptr;
        Exchange* exchange = nullptr;
        ExCallback consume{this, &Lane::onMessage};
        uint64 values[capacity]{};
        uint64 first = 0, started = 0;
        size_t count = 0, next = 0;

        uint32 onMessage(ExWatch* owner, const uint64* value) {
            if (owner != target || ExThread::self() != owner || !owner->isOwner() ||
                next >= count || value != &values[next] || *value != first + next) {
                exchange->failed.store(true);
                (void)exchange->r.watch.setHalt();
            } else if (++next == count && !exchange->r.watch.post(exchange->receipt, this)) {
                exchange->rejected.store(true);
                (void)exchange->r.watch.setHalt();
            }
            return Ex_Continue;
        }
    };

    Run& r;
    Lane lanes[8];
    ExWatchGroup::Worker members[8]{};
    const uint32 width;
    ExWatchGroup group;
    ExCallback receipt{this, &Exchange::onReceipt};
    ExCallback ready{this, &Exchange::onReady};
    std::atomic<bool> failed{false}, rejected{false};
    uint32 workersReady = 0;
    bool measuring = false;

    explicit Exchange(Run& run)
        : r(run), width(std::max(1U, run.opt.workers)), group(members, width) {}

    // init() returns after thread creation. Wait for every worker's startup
    // hook before counting dispatch allocations, including on static MinGW.
    uint32 onStartup(uint32) {
        if (!r.watch.post(ready)) {
            rejected.store(true);
            (void)r.watch.setHalt();
        }
        return Ex_Continue;
    }

    uint32 onReady(ExWatch*, const void*) {
        if (++workersReady == width) begin();
        return Ex_Continue;
    }

    void begin() {
        startAllocations();
        measuring = true;
        for (uint32 i = 0; i < width && !r.done(); ++i) send();
    }

    void send() {
        const size_t count = std::min<uint64>(r.opt.window, r.opt.count - r.stats.tx);
        if (!count) return;
        ExWatch* const target = group.acquire(1);
        uint32 index = 0;
        while (index < width && members[index].watch != target) ++index;
        if (index == width || members[index].load != 1)
            return r.fail("watch group selected a busy or missing worker");
        Lane& lane = lanes[index];
        lane.first = r.stats.tx;
        lane.next = 0;
        lane.count = count;
        ExWatch::Post batch[capacity];
        for (size_t i = 0; i < count; ++i) {
            lane.values[i] = lane.first + i;
            batch[i] = {lane.consume, &lane.values[i]};
        }
        lane.started = measurementTick();
        size_t sent = 0;
        if (r.opt.test == "batch") {
            if (!r.cancelled() && target->postBatch(batch, count)) sent = count;
        } else {
            while (sent < count && !r.cancelled() && target->post(lane.consume, &lane.values[sent]))
                ++sent;
        }
        r.stats.tx += sent;
        r.stats.peakPending = std::max(r.stats.peakPending, r.stats.tx - r.stats.rx);
        if (sent < count && !r.done()) {
            ++r.stats.postFailures;
            r.fail("message admission failed");
        }
    }

    uint32 onReceipt(ExWatch* owner, const Lane* lane) {
        if (owner != &r.watch || lane->next != lane->count || !group.release(lane->target, 1)) {
            r.fail("invalid worker receipt");
            return Ex_Continue;
        }
        r.stats.sample(measurementTick() - lane->started);
        r.stats.rx += lane->count;
        if (r.stats.rx == r.opt.count) (void)owner->setHalt();
        else send();
        return Ex_Continue;
    }

    void run() {
        if (width > std::size(lanes) || !r.opt.window || r.opt.window > capacity)
            return r.fail("invalid workers or message window");
        uint32 started = 0;
        for (uint32 i = 0; i < width; ++i) {
            Lane& lane = lanes[i];
            lane.exchange = this;
            members[i].watch = lane.target = r.opt.workers ? &lane.worker : &r.watch;
            if (r.opt.workers) {
                lane.worker.hookStartup = ExHookProc(this, &Exchange::onStartup);
                if (!lane.worker.init(8)) {
                    r.fail("worker initialization failed");
                    break;
                }
                ++started;
            }
        }
        if (!r.opt.workers) begin();
        if (!r.done()) r.process();
        if (measuring) finishMeasurement(r);
        for (uint32 i = 0; i < started; ++i)
            if (!lanes[i].worker.fini()) r.fail("worker shutdown failed");
        if (r.done()) return;
        if (rejected.load()) {
            ++r.stats.postFailures;
            return r.fail("worker receipt rejected");
        }
        if (failed.load() || r.stats.rx != r.opt.count) return r.fail("post order or owner mismatch");
        for (uint32 i = 0; i < width; ++i)
            if (members[i].load) return r.fail("worker load not released");
        if (group.acquire(1)) return r.fail("halted worker still eligible");
        r.detail = "round trip per message window";
        r.pass();
    }
};

struct Callbacks {
    uint32 trace = 0;

    uint32 first(void*, void*) {
        trace = trace * 10 + 1;
        return Ex_Remove;
    }
    uint32 last(void*, void*) {
        trace = trace * 10 + 2;
        return Ex_Continue;
    }
    uint32 tick(ExTimer*, ExCbInfo*) { return Ex_Halt; }

    bool checkLifetime(ExWatch& owner) {
        ExTimer timer;
        ExGate gate;
        ExLife life;
        const ExWeakLife token = life.weak();
        const ExLink link = gate.link(token, this, &Callbacks::last);
        timer.initBound(&owner, token, this, &Callbacks::tick);
        timer.start(1, 1);
        if (!timer.isActive() || !link.linked() || gate.block() ||
            !gate.invoke(nullptr, nullptr) || trace) return false;
        gate.unblock();
        if (!gate.invoke(nullptr, nullptr) || trace != 2) return false;
        life.invalidate();
        if (!token.expired() || link.linked() || timer.isActive() || gate.linked() ||
            !gate.invoke(nullptr, nullptr) || trace != 2) return false;
        const ExLink fresh = gate.link(life, this, &Callbacks::last);
        const ExLink copy = fresh;
        return fresh.linked() && !link.unlink() && copy.unlink() && !fresh.linked();
    }

    void run(Run& r) {
        // Lifetime tokens and managed links allocate during setup.
        if (!checkLifetime(r.watch)) return r.fail("stale link or bound timer");
        ExCallback a(this, &Callbacks::first), b(this, &Callbacks::last);
        ExCallbackList list;
        if (!list.add(b, 5)) return r.fail("callback registration failed");
        startAllocations();
        for (uint32 i = 0; i < r.opt.count; ++i) {
            if ((i % 1024U) == 0 && r.checkControl()) break;
            trace = 0;
            ++r.stats.tx;
            const uint64 start = measurementTick();
            if (!list.add(a, 1)) break;
            (void)list.invoke(static_cast<void*>(nullptr), static_cast<void*>(nullptr));
            if (trace != 12 || a.registered() || list.size() != 1) break;
            r.stats.sample(measurementTick() - start);
            ++r.stats.rx;
        }
        finishMeasurement(r);
        if (r.done()) return;
        if (r.stats.rx != r.opt.count || !b.unbind() || list.size())
            return r.fail("callback priority, removal or reuse failed");
        r.detail = "link invalidation, timer cancellation, priority and removal";
        r.pass();
    }
};

} // namespace

void runWatch(Run& r) {
    if (r.opt.test == "watch") WatchProbe(r).run();
    else if (r.opt.test == "timer") TimerProbe{r}.run();
    else if (r.opt.test == "callback") Callbacks{}.run(r);
    else if (r.opt.test == "post" || r.opt.test == "batch") Exchange(r).run();
    else r.fail("unknown watch test");
}

} // namespace core
