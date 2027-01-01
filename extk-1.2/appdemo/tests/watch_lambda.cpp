/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <extk2.h>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <type_traits>
#include <utility>

#ifdef NDEBUG
#error Build with assertions enabled
#endif

#ifdef EX_MEASURE_ALLOCATIONS
static unsigned allocations = 0U;
static unsigned releases = 0U;
void* operator new(size_t n) {
    ++allocations;
    if (void* ptr = std::malloc(n ? n : 1U)) {
        return ptr;
    }
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    throw std::bad_alloc();
#else
    std::abort();
#endif
}
void* operator new[](size_t n) { return ::operator new(n); }
void operator delete(void* ptr) noexcept {
    if (ptr) {
        ++releases;
        std::free(ptr);
    }
}
void operator delete(void* ptr, size_t) noexcept { ::operator delete(ptr); }
void operator delete[](void* ptr) noexcept { ::operator delete(ptr); }
void operator delete[](void* ptr, size_t) noexcept { ::operator delete(ptr); }
#endif

namespace {
using Slot = ExCallback;
struct Oversized {
    char bytes[ExCallback::capacity + 1];
    void operator()(ExWidget*, ExCbInfo*) const {}
};
struct WrongResult {
    bool operator()(ExWidget*, ExCbInfo*) const { return false; }
};
static_assert(!Slot::fits<ExWidget, ExCbInfo, Oversized>());
static_assert(!Slot::fits<ExWidget, ExCbInfo, WrongResult>());

struct alignas(2U * alignof(std::max_align_t)) Aligned {
    void operator()(ExWatch*, const uint32*) const {}
};
static_assert(!Slot::fits<ExWatch, const uint32, Aligned>());
static_assert(!std::is_copy_assignable_v<Slot> && !std::is_move_assignable_v<Slot>);

struct Token {
    unsigned* count;
    explicit Token(unsigned* count) noexcept : count(count) {}
    Token(Token&& t) noexcept : count(std::exchange(t.count, nullptr)) {}
    Token(const Token&) = delete;
    ~Token() noexcept {
        if (count) {
            ++*count;
        }
    }
};

struct First {
    virtual ~First() = default;
    uint32 padding = 0;
};
struct Second {
    virtual uint32 read(const uint32* value) { return *value; }
    uint32 offset = 7;
};
struct Receiver final : First, Second {
    uint32 read(const uint32* value) override { return offset + *value; }
    uint32 hook(uint32 value) { return value + offset; }
    void draw(ExCanvas*, const ExWgtRes*, const ExRegion*) { ++padding; }
};

uint32 readFree(Receiver* receiver, const uint32* value) {
    return receiver->read(value);
}

void testPolyFunc() {
    using Binding = ExPolyFunc<uint32(const uint32*)>;
    static_assert(std::is_trivially_copyable_v<Binding> && Binding::capacity == 0);
    static_assert(std::is_trivially_copyable_v<ExHookProc>);
    static_assert(std::is_trivially_copyable_v<ExFlushFunc>);
    static_assert(!std::is_copy_constructible_v<ExDrawFunc>);
    static_assert(std::is_nothrow_move_constructible_v<ExDrawFunc>);
    static_assert(std::is_nothrow_move_assignable_v<ExDrawFunc>);
    static_assert(ExDrawFunc::capacity == 4 * sizeof(void*));
    static_assert(!ExDrawFunc::fits<WrongResult>());
    const uint32 value = 3;
    Receiver receiver;
    using Read = uint32 (Receiver::*)(const uint32*);
    Second* const second = &receiver;
    const Binding member(second, &Second::read);
    const Binding derived(&receiver, &Receiver::read);
    assert(derived(&value) == 10 && member == Binding(second, &Second::read));
    const Binding freeFunc(&readFree, &receiver);
    Binding copy = member;
    assert(copy == member && copy(&value) == 10);
    assert(!(member == freeFunc));
    copy = freeFunc;
    assert(copy == freeFunc && copy(&value) == 10);
    const Binding empty(&receiver, static_cast<Read>(nullptr));
    assert(!empty && empty(&value) == Ex_Continue);
    assert(ExHookProc()(value) == Ex_Continue);
    assert(ExHookProc(&receiver, &Receiver::hook)(value) == 10);
    ExPolyFunc<uint32(uint32), sizeof(void*)> fn;
    assert(fn.bind([&receiver](uint32 v) { return receiver.hook(v); }));
    assert(fn(value) == 10 && fn.reset());

    const ExRegion damage(ExBox(0, 0, 1, 1));
    unsigned destroyed = 0;
    unsigned calls = 0;
#ifdef EX_MEASURE_ALLOCATIONS
    allocations = releases = 0U;
#endif
    for (unsigned i = 0; i < 1000; ++i) {
        ExDrawFunc draw(&receiver, &Receiver::draw);
        ExDrawFunc method(std::move(draw));
        assert(!draw && method);
        method(nullptr, nullptr, &damage);
        assert(draw.bind([token = Token(&destroyed), &calls, &method](
                ExCanvas*, const ExWgtRes*, const ExRegion*) {
            assert(token.count && !method.reset());
            ++calls;
        }));
        ExDrawFunc moved(std::move(draw));
        method = std::move(moved);
        assert(!draw && !moved && method);
        method(nullptr, nullptr, &damage);
        method = ExDrawFunc();
        assert(!method && destroyed == i + 1);
    }
    assert(receiver.padding == 1000 && calls == 1000 && destroyed == 1000);
#ifdef EX_MEASURE_ALLOCATIONS
    assert(!allocations && !releases);
    std::puts("draw bind/move/invoke/reset x1000: new=0 delete=0");
#endif
    std::printf("ExDrawFunc=%zu ExHookProc=%zu ExFlushFunc=%zu\n",
                sizeof(ExDrawFunc), sizeof(ExHookProc), sizeof(ExFlushFunc));
}

void testCallbackPools() {
    using Pool = ExCallbackPool<ExCallback, 10>;
    static_assert(!std::is_copy_constructible_v<Pool> && !std::is_move_constructible_v<Pool>);
    static_assert(std::is_trivially_copyable_v<ExCallbackHandle>);
    ExWatch watch("pool-test");
    Pool pool(watch, "listener");
    Pool other(watch, "handler");
    ExCallback::List<4> list;
    ExCallback source;
    unsigned hits = 0;
    assert((source.bind<void, void>([&hits, n = 0U](void*, void*) mutable { hits += ++n; })));
    ExCallbackHandle handles[10];
#ifdef EX_MEASURE_ALLOCATIONS
    allocations = releases = 0;
#endif
    for (unsigned i = 0; i < 10; ++i) {
        handles[i] = list.tryAddCopy(pool, source, 1);
        assert(handles[i] && pool.stats().warnings == (i >= 7 ? 1U : 0U));
    }
    assert(!list.tryAddCopy(pool, source, 2) && pool.stats().failures == 1);
    assert(pool.stats().peak == 10 && pool.available() == 0 && other.stats().used == 0);
    assert(source.reset());
    list.invoke(nullptr, 1, nullptr, nullptr);
    assert(hits == 10);
    const auto stale = handles[9];
    assert(handles[9].unbind() && !stale && !stale.unbind());
    assert(handles[8].unbind() && handles[7].unbind());
    assert(pool.stats().used == 7);
    assert((source.bind<void, void>([](void*, void*) { return Ex_Remove; })));
    for (unsigned i = 0; i < 3; ++i) assert(list.tryAddCopy(pool, source, 2));
    assert(!stale && !stale.unbind() && pool.stats().warnings == 2);
    watch.flushCallbackWarnings();
    list.invoke(nullptr, 2, nullptr, nullptr);
    assert(pool.stats().used == 7 && list.removeAll() == 7 && pool.stats().used == 0);
    assert(!handles[0].unbind());
    for (unsigned i = 0; i < 1000; ++i) {
        const auto h = list.tryAddCopy(pool, source, 5);
        assert(h && h.unbind() && !h && pool.available() == 10);
    }
#ifdef EX_MEASURE_ALLOCATIONS
    assert(!allocations && !releases);
    std::puts("pool copy/add/unbind/reuse x1000: new=0 delete=0");
#endif
    assert(source.reset());
    ExCallbackHandle current;
    assert((source.bind<void, void>([&](void*, void*) {
        assert(current.unbind() && !current && !current.unbind());
        assert(pool.stats().used == 1);
        list.invoke(nullptr, 1, nullptr, nullptr);
        assert(pool.stats().used == 1);
    })));
    current = list.tryAddCopy(pool, source, 1);
    list.invoke(nullptr, 1, nullptr, nullptr);
    assert(list.empty() && pool.stats().used == 0);

    unsigned destroyed = 0;
    ExCallback moveOnly;
    assert((moveOnly.bind<void, void>([token = Token(&destroyed)](void*, void*) { (void)token; })));
    assert(!list.tryAddCopy(pool, moveOnly, 1) && moveOnly && !destroyed);
    assert(!list.tryAddCopy(pool, ExCallback(), 1) && pool.stats().used == 0);
    assert(moveOnly.reset() && destroyed == 1);
    ExCallbackBatch<2> batch;
    assert(batch.add(list.tryAddCopy(pool, source, 1)));
    assert(!batch.add(list.tryAddCopy(other, moveOnly, 1)));
    assert(!batch.commit() && list.empty() && pool.stats().used == 0);

    ExCallbackHandle removed;
    {
        ExListenerList events;
        removed = events.tryAddCopy(pool, source, Ex_CbActivate);
        assert(removed);
    }
    assert(!removed && pool.stats().used == 0);
    {
        Pool local;
        assert(list.tryAddCopy(local, source, 2));
    }
    assert(list.empty());

    ExDrawFunc draw, copy;
    assert(draw.bind([&hits](ExCanvas*, const ExWgtRes*, const ExRegion*) { ++hits; }));
    assert(copy.tryCopyFrom(draw) && !copy.tryCopyFrom(draw) && draw.reset());
    const ExRegion damage(ExBox(0, 0, 1, 1));
    copy(nullptr, nullptr, &damage);
    assert(hits == 11);
    ExCallback job, clone;
    assert((job.bind<ExWatch, const uint32>([&hits](ExWatch*, const uint32*) { ++hits; })));
    assert(clone.tryCopyFrom(job) && job.reset());
    clone(nullptr, nullptr);
    assert(hits == 12);
    std::printf("Pool<10>=%zu Pool<48>=%zu handle=%zu\n", sizeof(pool),
                sizeof(ExCallbackPool<ExCallback, 48>), sizeof(ExCallbackHandle));
}

void testFixedStorage() {
    const uint32 payload = 2U;
    unsigned destroyed = 0U;
#ifdef EX_MEASURE_ALLOCATIONS
    allocations = releases = 0U;
#endif
    {
        ExCallback job;
        assert(!job.bound() && job(nullptr, &payload) == Ex_Continue);
        void (*empty)(ExWatch*, const uint32*) = nullptr;
        assert((!job.bind<ExWatch, const uint32>(empty)));
        unsigned value = 0U;
        for (unsigned i = 0U; i < 1000U; ++i) {
            auto fn = [token = Token(&destroyed), &value, step = 0U](ExWatch*, const uint32* p) mutable {
                assert(token.count);
                value += ++step * *p;
            };
            static_assert(Slot::fits<ExWatch, const uint32, decltype(fn)>());
            static_assert(!Slot::fits<ExWatch, const uint32, decltype(fn)&>());
            assert((job.bind<ExWatch, const uint32>(std::move(fn)) && job.bound()));
            assert((!job.bind<ExWatch, const uint32>([](ExWatch*, const uint32*) {})));
            assert(job(nullptr, &payload) == Ex_Continue && job(nullptr, &payload) == Ex_Continue);
            assert(value == (i + 1U) * 6U);
            assert(job.reset() && job.reset() && destroyed == i + 1U);
        }
        assert((job.bind<ExWatch, const uint32>([t = Token(&destroyed)](ExWatch*, const uint32*) {
            assert(t.count);
            return ExCallbackRet::Break;
        })));
        assert(job(nullptr, &payload) == Ex_Break);
    }
    assert(destroyed == 1001U);
#ifdef EX_MEASURE_ALLOCATIONS
    assert(!allocations && !releases);
    std::puts("watch target bind/invoke/reset x1000: new=0 delete=0");
#endif
}

void testNested() {
    Slot slot;
    ExCbInfo ci(Ex_CbActivate);
    assert(!slot && slot(nullptr, &ci) == Ex_Continue);
    unsigned calls = 0U;
    assert((slot.bind<ExWidget, ExCbInfo>([&](ExWidget* w, ExCbInfo* info) {
        if (++calls == 1U) {
            assert(slot(w, info) == Ex_Break);
        }
        assert(!slot.reset() && slot.bound());
        return Ex_Break;
    })));
    assert(slot(nullptr, &ci) == Ex_Break && calls == 2U);
    assert(slot.reset() && !slot.bound());
#ifdef __cpp_exceptions
    struct Failure {
        Failure() = default;
        Failure(Failure&&) { throw 1; }
        void operator()(ExWidget*, ExCbInfo*) {}
    };
    try {
        (void)slot.bind<ExWidget, ExCbInfo>(Failure());
        assert(false);
    } catch (int n) {
        assert(n == 1 && !slot.bound());
    }
    assert((slot.bind<ExWidget, ExCbInfo>([](ExWidget*, ExCbInfo*) { throw 2; })));
    try {
        (void)slot(nullptr, &ci);
        assert(false);
    } catch (int n) {
        assert(n == 2 && slot.reset());
    }
#endif
}

void testRebind() {
    struct Steps {
        ExCallbackList list;
        ExCallback node{this, &Steps::first};
        ExCallbackHandle handle;
        unsigned trace = 0;
        uint32 first(ExWidget* sender, ExCbInfo* info) {
            trace = trace * 10 + 1;
            const bool ok = handle ? handle.rebind(this, &Steps::second)
                                   : node.rebind(this, &Steps::second);
            assert(ok && list.size() == 1);
            list.invoke(sender, info);
            trace = trace * 10 + 3;
            return Ex_Continue;
        }
        uint32 second(ExWidget*, ExCbInfo*) {
            trace = trace * 10 + 2;
            return Ex_Continue;
        }
        static uint32 switchToCapture(Steps* self, ExWidget* sender, ExCbInfo* info) {
            assert((self->node.rebind<ExWidget, ExCbInfo>(
                [self](ExWidget*, ExCbInfo*) { ++self->trace; })));
            self->list.invoke(sender, info);
            return Ex_Continue;
        }
        static uint32 last(Steps* self, ExWidget*, ExCbInfo*) {
            const bool ok = self->handle ? self->handle.rebind(self, &Steps::first)
                                         : self->node.rebind(self, &Steps::first);
            assert(ok);
            return Ex_Remove;
        }
    } steps;
    ExWidget sender;
    ExCbInfo info(Ex_CbActivate);
    ExWatch watch("switch");
    ExCallbackPool<ExCallback, 4> pool(watch);
    auto& cb = steps.node;
    assert(cb.bound() && !cb.registered() && !cb.pendingRemoval());
    ExCallback empty;
    assert(!empty.rebind(&steps, &Steps::first));
    using Method = decltype(&Steps::first);
    assert(!cb.rebind(&steps, static_cast<Method>(nullptr)));
    assert(!cb.rebind(static_cast<Steps*>(nullptr), &Steps::second));
#ifdef EX_MEASURE_ALLOCATIONS
    allocations = releases = 0;
#endif
    for (unsigned i = 0; i < 1000; ++i) {
        for (const bool pooled : {false, true}) {
            steps.trace = 0;
            const auto stale = steps.handle;
            if (pooled) {
                steps.handle = steps.list.tryAddCopy(pool, cb);
                assert(steps.handle && !stale.rebind(&steps, &Steps::second));
            } else {
                assert(steps.list.add(cb));
            }
            const auto saved = steps.handle;
            steps.list.invoke(&sender, &info);
            steps.list.invoke(&sender, &info);
            assert(steps.trace == 1232 && cb.registered() == !pooled);
            assert(steps.list.size() == 1 && pool.stats().used == unsigned(pooled));
            if (pooled) assert(saved.rebind(&Steps::last, &steps));
            else assert(cb.rebind(&Steps::last, &steps));
            steps.list.invoke(&sender, &info);
            assert(!saved && !cb.registered() && !steps.list.size() && !pool.stats().used);
        }
    }
    assert(!pool.stats().failures && !pool.stats().warnings);
#ifdef EX_MEASURE_ALLOCATIONS
    assert(!allocations && !releases);
    std::puts("direct/pooled nested rebind x1000: new=0 delete=0");
#endif

    steps.trace = 0;
    assert(cb.rebind(&Steps::switchToCapture, &steps) && steps.list.add(cb));
    steps.list.invoke(&sender, &info);
    using InlineFunction = uint32 (*)(ExWidget*, ExCbInfo*);
    assert((!cb.rebind<ExWidget, ExCbInfo>(static_cast<InlineFunction>(nullptr))));
    steps.list.invoke(&sender, &info);
    assert(steps.trace == 2 && cb.unbind());

    // A plain gate keeps its copy. A borrowed capture stays in the node.
    ExLife life;
    ExGate gate;
    steps.trace = 0;
    assert(cb.rebind(&steps, &Steps::second));
    assert(gate.link(life, cb).linked());
    assert(cb.rebind(&steps, &Steps::first));
    assert(gate.invoke(&sender, &info) && steps.trace == 2);
    gate.unlink();
    unsigned calls = 0, destroyed = 0;
    assert((cb.rebind<ExWidget, ExCbInfo>(
        [&, token = Token(&destroyed)](ExWidget*, ExCbInfo*) {
            assert(token.count && !cb.rebind(&steps, &Steps::first));
            ++calls;
        })));
    assert(gate.link(life, cb).linked());
    assert(!cb.rebind(&steps, &Steps::first));
    gate.unlink();
    ExTimer timer;
    timer.setup(&watch, cb);
    timer.stop();
    assert(!cb.rebind(&steps, &Steps::first));
    timer.fini();
    cb(&sender, &info);
    assert(calls == 1 && !destroyed);
    assert((cb.rebind<ExWidget, ExCbInfo>([&](ExWidget*, ExCbInfo*) { ++calls; })));
    assert(destroyed == 1);
    const auto h = steps.list.tryAddCopy(pool, cb);
    assert(h);
    assert((h.rebind<ExWidget, ExCbInfo>([&](ExWidget*, ExCbInfo*) {
        assert(!h.rebind(&steps, &Steps::second));
        calls += 10;
    })));
    steps.list.invoke(&sender, &info);
    cb(&sender, &info);
    assert(calls == 12 && h.rebind(&steps, &Steps::second));
    steps.list.invoke(&sender, &info);
    assert(steps.trace == 22 && h.unbind());
    assert(cb.rebind(&steps, &Steps::first));
}

void testRegistration() {
    ExWidget widget;
    ExCbInfo ci(Ex_CbActivate);
    ExListenerList events;
    unsigned count = 0U;
    unsigned destroyed = 0U;
#ifdef EX_MEASURE_ALLOCATIONS
    allocations = releases = 0U;
#endif
    for (unsigned i = 0; i < 1000; ++i) {
        ExCallback cb;
        auto fn = [token = Token(&destroyed), &count](ExWidget* w, ExCbInfo* info) mutable {
            assert(token.count && w && info->type == Ex_CbActivate);
            ++count;
        };
        static_assert(ExCallback::fits<ExWidget, ExCbInfo, decltype(fn)>());
        static_assert(!ExCallback::fits<ExWidget, ExCbInfo, decltype(fn)&>());
        assert((cb.bind<ExWidget, ExCbInfo>(std::move(fn))));
        assert(events.add(cb, Ex_CbActivate));
        assert(!cb.reset() && !widget.addListener(cb, Ex_CbActivate));
        assert(events.invoke(Ex_CbActivate, &widget, &ci) == Ex_Continue);
        assert(cb.unbind() && !cb.unbind());
        assert(widget.addListener(cb, Ex_CbActivate));
        assert(widget.invokeListener(Ex_CbActivate, &ci) == Ex_Continue);
        assert(cb.unbind());
        if (i % 2) assert(cb.reset() && cb.reset());
    }
    assert(count == 2000 && destroyed == 1000);
#ifdef EX_MEASURE_ALLOCATIONS
    assert(allocations == 0U && releases == 0U);
    std::puts("ExCallback bind/add/invoke/unbind/reset x1000: new=0 delete=0");
#endif
    ExCallback first, second;
    assert((first.bind<ExWidget, ExCbInfo>([&](ExWidget*, ExCbInfo*) {
        assert(second.unbind() && !second.reset());
        return Ex_Remove;
    })));
    assert((second.bind<ExWidget, ExCbInfo>([](ExWidget*, ExCbInfo*) { assert(false); })));
    assert(events.add(second, ci.type) && events.add(first, ci.type));
    events.invoke(ci.type, &widget, &ci);
    assert(first.reset() && second.reset());
}

void testBucketStorage() {
    ExWidget sender;
    ExListenerList listeners;
    ExCbInfo info(Ex_CbButPress);
    unsigned hits[8]{};
    ExCallback callbacks[8];
    for (unsigned i = 0; i < 8; ++i) {
        assert((callbacks[i].bind<ExWidget, ExCbInfo>([&hits, i](ExWidget*, ExCbInfo* event) {
            assert(event->type == Ex_CbButPress);
            ++hits[i];
        })));
    }
#ifdef EX_MEASURE_ALLOCATIONS
    allocations = releases = 0U;
#endif
    for (unsigned round = 0; round < 1000; ++round) {
        // Two types collide in each bucket. Alternate which half is removed
        // by node address, then clear the other four in a single call.
        for (unsigned i = 0; i < 8; ++i) {
            assert(listeners.add(callbacks[i], Ex_CbUser + i));
        }
        for (unsigned i = 0; i < 8; ++i) {
            listeners.invoke(Ex_CbUser + i, &sender, &info);
            assert(hits[i] == round + 1);
        }
        for (unsigned i = 0; i < 4; ++i) {
            assert(callbacks[i + (round % 2) * 4].unbind());
        }
        assert(listeners.remove() == 4 && listeners.size() == 0);
    }
#ifdef EX_MEASURE_ALLOCATIONS
    assert(allocations == 0U && releases == 0U);
    std::puts("four buckets, eight types x1000: new=0 delete=0");
#endif
    std::printf("List<1>=%zu List<4>=%zu ExWidget=%zu\n",
                sizeof(ExCallback::List<1>), sizeof(ExCallback::List<4>), sizeof(ExWidget));
}

// The caller stays bound while its delegate changes implementation.
void testDelegation() {
    struct Policy {
        uint32 run(ExWidget*, ExCbInfo* info) {
            info->subtype += 1;
            return Ex_Continue;
        }
    } policy;
    ExWidget widget;
    ExCbInfo info(Ex_CbActivate, 0U);
    ExCallbackList outer, inner;
    ExCallback caller, action(&policy, &Policy::run);
    assert((caller.bind<ExWidget, ExCbInfo>([&action](ExWidget* from, ExCbInfo* arg) {
        return action(from, arg);
    })));
    ExCallback empty;
    assert(empty(&widget, &info) == Ex_Continue);
    assert(outer.add(caller) && inner.add(action));
    outer.invoke(&widget, &info);
    assert(info.subtype == 1 && caller.registered());
    assert((action.rebind<ExWidget, ExCbInfo>([&](ExWidget* from, ExCbInfo* arg) {
        assert(from == &widget && arg == &info);
        arg->subtype += 2;
        return Ex_Remove;
    })));
    // A direct call returns the flags untouched. Only the dispatching list
    // processes Ex_Remove, and applies it to its own node.
    assert(caller(&widget, &info) == Ex_Remove);
    assert(info.subtype == 3 && action.registered() && caller.registered());
    outer.invoke(&widget, &info);
    assert(info.subtype == 5 && action.registered() && !caller.registered());
    inner.invoke(&widget, &info);
    assert(info.subtype == 7 && !action.registered());

    // A running caller can change a different, idle target before delegating.
    assert((caller.rebind<ExWidget, ExCbInfo>(
        [&](ExWidget* from, ExCbInfo* arg) {
            assert(action.rebind(&policy, &Policy::run));
            return action(from, arg);
        })));
    assert(caller(&widget, &info) == Ex_Continue && info.subtype == 8);
}

void testWatchIO() {
    struct Watch : ExWatch {
        Watch() : ExWatch("callback-io") {
            assert(iomuxmap.init(4));
        }
        void dispatchReady() {
            assert(enter());
            iomuxmap.invoke(10000);
            assert(leave());
        }
    } watch;
    ExEvCnt evcnt;
    ExCallback input, updated;
    unsigned count = 0;
    assert(evcnt.init() && !watch.ioAdd(input, evcnt));
    assert((input.bind<ExWatch, const epoll_event>(
        [](ExWatch*, const epoll_event*) { assert(false); })));
    assert(watch.ioAdd(input, evcnt) && !watch.ioMod(updated, evcnt));
    assert(!watch.ioAdd(input, evcnt));
    assert((updated.bind<ExWatch, const epoll_event>(
        [&](ExWatch* sender, const epoll_event* ev) {
            assert(sender == &watch && (ev->events & EPOLLIN));
            ++count;
            return Ex_Continue;
        })));
    assert(watch.ioMod(updated, evcnt) && input.reset() && evcnt.signal());
    watch.dispatchReady();
    assert(count == 1 && watch.ioDel(evcnt) && updated.reset());
    ExCallback first, second;
    assert((first.bind<ExWatch, const epoll_event>(
        [&](ExWatch* sender, const epoll_event*) {
            assert(evcnt.reset());
            assert(sender->ioMod(second, evcnt));
            return Ex_Remove;
        })));
    assert((second.bind<ExWatch, const epoll_event>(
        [&](ExWatch*, const epoll_event*) {
            ++count;
            return Ex_Remove;
        })));
    assert(watch.ioAdd(first, evcnt) && evcnt.signal());
    watch.dispatchReady();
    assert(first.reset() && evcnt.signal());
    watch.dispatchReady();
    assert(count == 2 && !watch.ioDel(evcnt));

    // Reusing the same handle and callback still creates a new registration.
    assert((first.bind<ExWatch, const epoll_event>(
        [&](ExWatch* sender, const epoll_event*) {
            assert(evcnt.reset() && sender->ioDel(evcnt));
            assert(sender->ioAdd(first, evcnt));
            return Ex_Remove;
        })));
    assert(watch.ioAdd(first, evcnt) && evcnt.signal());
    watch.dispatchReady();
    assert(watch.ioDel(evcnt));
#ifdef EX_MEASURE_ALLOCATIONS
    allocations = releases = 0;
    for (unsigned i = 0; i < 1000; ++i) {
        assert(watch.ioAdd(first, evcnt));
        assert(watch.ioMod(second, evcnt));
        assert(watch.ioDel(evcnt));
    }
    assert(!allocations && !releases);
    std::puts("watch ioAdd/ioMod/ioDel x1000: new=0 delete=0");
#endif
#ifdef WIN32
    ExEvCnt more[4];
    for (auto& item : more) assert(item.init());
    for (unsigned i = 0; i < 4; ++i) assert(watch.ioAdd(second, more[i]));
    assert(!watch.ioAdd(second, evcnt));
    assert(watch.ioDel(more[1]) && watch.ioAdd(second, evcnt));
    assert(watch.ioDel(evcnt));
    for (unsigned i = 0; i < 4; ++i) {
        if (i != 1) assert(watch.ioDel(more[i]));
    }
#endif
}

void testBorrowers() {
    ExLife life;
    ExGate one, two;
    ExLink link;
    unsigned calls = 0;
    {
        ExCallback cb;
        assert((cb.bind<const ExWidget, const ExCbInfo>([&](const ExWidget*, const ExCbInfo*) {
            ++calls;
            one.unlink();
            assert(!cb.reset());
            return ExCallbackRet::Continue;
        })));
        link = one.link(life, cb);
        assert(link.linked() && two.link(life, cb).linked());
        assert(!cb.reset());
        assert(one.invoke(nullptr, nullptr) && !link.linked() && !cb.reset());
        assert(two.invoke(nullptr, nullptr) && calls == 2);
        two.unlink();
        assert(cb.reset());
        assert((cb.bind<ExWidget, ExCbInfo>([](ExWidget*, ExCbInfo*) {})));
        link = one.link(life, cb);
        assert(two.link(life, cb).linked());
    }
    assert(!link.linked() && !one.linked() && !two.linked());
}
} // namespace

int main() {
    testPolyFunc();
    testCallbackPools();
    testFixedStorage();
    testNested();
    testRegistration();
    testRebind();
    testBucketStorage();
    testDelegation();
    testWatchIO();
    testBorrowers();
    std::printf("PASS ExCallback=%zu ExGate=%zu ExTimer=%zu\n",
                sizeof(Slot), sizeof(ExGate), sizeof(ExTimer));
}
