/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include <extk2.h>
#include <cassert>
#include <memory>
#include <optional>
#include <string>
#include <functional>
#include <type_traits>

namespace {

static_assert(!std::is_copy_constructible_v<ExTimer>);
static_assert(!std::is_copy_assignable_v<ExTimer>);
static_assert(!std::is_move_constructible_v<ExTimer>);
static_assert(!std::is_move_assignable_v<ExTimer>);

template <typename T>
constexpr bool isNoncopyableList =
    !std::is_copy_constructible_v<T> && !std::is_copy_assignable_v<T> &&
    !std::is_move_constructible_v<T> && !std::is_move_assignable_v<T>;

static_assert(isNoncopyableList<ExCallbackList>);
static_assert(isNoncopyableList<ExListenerList>);
static_assert(isNoncopyableList<ExCallback>);
static_assert(isNoncopyableList<ExCallback::List<1>>);
static_assert(isNoncopyableList<ExCallback::List<4>>);
static_assert(std::is_same_v<ExCallback::List<>, ExCallback::List<1>>);
static_assert(sizeof(ExCallback::List<4>) == sizeof(ExCallback::List<1>) + 3 * sizeof(ExCallback*));
static_assert(ExCallback::capacity == 4 * sizeof(void*));
static_assert(noexcept(std::declval<ExCallback&>().reset()));
static_assert(noexcept(std::declval<ExCallback&>().unbind()));
static_assert(noexcept(std::declval<const ExCallback&>().registered()));
static_assert(noexcept(std::declval<const ExCallback&>().pendingRemoval()));
template <typename T, typename = void>
constexpr bool canRegister = false;
template <typename T>
constexpr bool canRegister<T, std::void_t<decltype(std::declval<ExCallbackList&>().add(std::declval<T>()))>> = true;
static_assert(canRegister<ExCallback&>);
static_assert(!canRegister<const ExCallback&>);
static_assert(!canRegister<ExCallback&&>);

struct ListChecks : ExWindow {
    static_assert(std::is_same_v<ExWidget::ListenerList, ExCallback::List<4>>);
    static_assert(std::is_same_v<ExWindow::CallbackList, ExCallback::List<1>>);
    static_assert(isNoncopyableList<ExWidget::ListenerList>);
    static_assert(isNoncopyableList<ExWindow::CallbackList>);
};

// Drive the real timer set without creating a thread or sleeping.
struct ManualWatch final : ExWatch {
    ManualWatch() : ExWatch("timer-test") {
        tickCount = 0;
        const bool ready = evWake.init();
        assert(ready);
    }
    void invokeAt(uint64 usec) {
        tickCount = usec;
        timerset.invoke(tickCount);
    }
    bool empty() const { return timerset.empty(); }
};

struct Receiver final : ExWidget {
    int calls = 0;
    ExLink other;

    uint32 count(ExWidget*, ExCbInfo*) {
        ++calls;
        return Ex_Continue;
    }
    uint32 unlinkNext(ExWidget*, ExCbInfo*) {
        other.unlink();
        return Ex_Remove;
    }
    uint32 installListeners(ExWidget* sender, ExCbInfo*) {
        if (!other.linked()) {
            sender->addListener(this, &Receiver::count, Ex_CbActivate, 3);
            sender->addListener(this, &Receiver::count, Ex_CbActivate, 7);
            other = sender->link(this, &Receiver::count, Ex_CbActivate, 8);
            assert(other.linked());
            sender->invokeListener(Ex_CbActivate);
        }
        return Ex_Remove;
    }
    uint32 stop(ExTimer* timer, ExCbInfo*) {
        ++calls;
        timer->stop();
        return Ex_Continue;
    }
    uint32 restart(ExTimer* timer, ExCbInfo*) {
        if (++calls == 1) {
            timer->stop();
            timer->start(10);
        }
        return Ex_Continue;
    }
    uint32 destroyReceiver(ExTimer*, ExCbInfo*) {
        ++calls;
        destroy();
        return Ex_Continue;
    }
    uint32 once(ExTimer*, ExCbInfo*) {
        ++calls;
        return Ex_Remove;
    }
    uint32 deleteTimer(ExTimer* timer, ExCbInfo*) {
        ++calls;
        delete timer;
        return Ex_Remove;
    }
};

void testListeners() {
    ExWidget sender;
    sender.init(nullptr);
    Receiver receiver;
    receiver.init(nullptr);
    auto first = sender.link(&receiver, &Receiver::count, Ex_CbActivate);
    auto copy = first;
    receiver.other = sender.link(&receiver, &Receiver::count, Ex_CbActivate);
    assert(first.linked() && receiver.other.linked());
    copy.unlink();
    assert(!first.linked() && !copy.unlink());
    sender.invokeListener(Ex_CbActivate);
    assert(receiver.calls == 1);

    // Remove both this callback and its successor during dispatch.
    auto once = sender.link(&receiver, &Receiver::unlinkNext, Ex_CbActivate, 1);
    sender.invokeListener(Ex_CbActivate);
    assert(!once.linked() && !receiver.other.linked() && receiver.calls == 1);

    const auto old = receiver.lifetime();
    sender.link(&receiver, &Receiver::count, Ex_CbActivate); // dropping a handle keeps the slot
    sender.invokeListener(Ex_CbActivate);
    assert(receiver.calls == 2);
    receiver.destroy();
    receiver.init(nullptr);
    assert(old.expired() && !receiver.lifetime().expired());
    sender.invokeListener(Ex_CbActivate);
    assert(receiver.calls == 2);

    ExLink handle;
    {
        Receiver temporary;
        temporary.init(nullptr);
        handle = sender.link(&temporary, &Receiver::count, Ex_CbActivate);
    }
    assert(!handle.linked());
    sender.invokeListener(Ex_CbActivate);
    handle = sender.link(&receiver, &Receiver::count, Ex_CbActivate);
    sender.destroy();
    assert(!handle.linked());

    {
        ExWidget temporary;
        temporary.init(nullptr);
        handle = temporary.link(&receiver, &Receiver::count, Ex_CbActivate);
        assert(handle.linked());
    }
    assert(!handle.linked());
}

void testDeferredListeners() {
    Receiver receiver;
    receiver.init(nullptr);
    ExWidget sender;
    sender.init(nullptr);
    sender.addListener(&receiver, &Receiver::installListeners, Ex_CbActivate, 1);
    sender.addListener(&receiver, &Receiver::count, Ex_CbActivate, 5);
    sender.invokeListener(Ex_CbActivate);
    // Only the original listener runs in the nested and outer invocations.
    assert(receiver.calls == 2);
    receiver.calls = 0;
    sender.invokeListener(Ex_CbActivate);
    assert(receiver.calls == 4);
}

void testPoolRegistration() {
    static_assert(ExCallbackPool<ExCallback>::capacity == 256);
    struct Watch final : ExWatch {
        ExCallbackPool<ExCallback, 4> cbpool{*this, "cbpool"};
        Watch() noexcept : ExWatch("pool-owner") {}
    } watch;
    auto& pool = watch.cbpool;
    ExCallbackPool<ExCallback, 2> separate(watch, "independent");
    ExWindow window;
    ExCallbackList plain;
    Receiver receiver;
    ExCallback source(&receiver, &Receiver::count);
    ExCallback duplicate;
    assert(duplicate.tryCopyFrom(source) && duplicate == source);
    assert(window.addListener(source, Ex_CbActivate));
    const auto a = window.tryAddListenerCopy(pool, source, Ex_CbActivate);
    const auto b = window.tryAddFilterCopy(pool, source);
    const auto c = window.tryAddHandlerCopy(pool, source);
    const auto d = plain.tryAddCopy(pool, source);
    assert(a && b && c && d && !pool.available());
    assert(!window.tryAddFilterCopy(pool, duplicate) && pool.stats().failures == 1);
    assert(source.unbind() && source.reset());
    ExCbInfo info(Ex_CbActivate);
    window.invokeListener(Ex_CbActivate, &info);
    window.invokeFilter(&info);
    window.invokeHandler(&info);
    plain.invoke(&window, &info);
    assert(receiver.calls == 4);
    window.removeListener(Ex_CbActivate);
    window.removeFilter(duplicate);
    window.removeHandler(duplicate);
    plain.remove(duplicate);
    assert(!a && !b && !c && !d && pool.available() == 4);

    ExCallbackBatch<3> batch;
    assert(batch.add(plain.tryAddCopy(pool, duplicate)));
    assert(batch.add(window.tryAddFilterCopy(separate, duplicate)));
    assert(batch.add(window.tryAddHandlerCopy(separate, duplicate)));
    assert(!batch.add(window.tryAddListenerCopy(separate, duplicate, Ex_CbActivate)));
    assert(!batch.commit() && plain.size() == 0 && pool.stats().used == 0);
    assert(separate.stats().used == 0 && separate.stats().failures == 1);
    const auto old = plain.tryAddCopy(pool, duplicate);
    const auto saved = old;
    assert(old.unbind());
    const auto replacement = plain.tryAddCopy(pool, duplicate);
    assert(!saved.unbind() && replacement && replacement.unbind());
}

void testListenerBuckets() {
    ExWidget sender;
    ExListenerList events;
    ExCallback first, second, collision, other;
    constexpr uint32 type = Ex_CbUser;
    int order = 0;
    assert((first.bind<ExWidget, ExCbInfo>([&](ExWidget*, ExCbInfo*) { order = order * 10 + 1; })));
    assert((second.bind<ExWidget, ExCbInfo>([&](ExWidget*, ExCbInfo*) { order = order * 10 + 2; })));
    assert((collision.bind<ExWidget, ExCbInfo>([&](ExWidget*, ExCbInfo*) { order = order * 10 + 3; })));
    assert((other.bind<ExWidget, ExCbInfo>([&](ExWidget*, ExCbInfo*) { order = order * 10 + 4; })));
    assert(events.add(first, type, 7) && events.add(second, type, 7));
    assert(events.add(collision, type + 4, 7) && events.add(other, type + 1, 1));
    ExCbInfo info(type + 1); // The payload does not select a bucket.
    events.invoke(type, &sender, &info);
    assert(order == 21 && !events.remove(type + 8, 7));
    assert(events.remove(type, 7) && !second.unbind());
    assert(events.remove(type) == 1 && !first.unbind());
    events.invoke(type + 4, &sender, &info);
    assert(order == 213 && events.remove() == 2 && events.size() == 0);
    assert(!other.unbind() && !collision.unbind());
}

void testListenerRebind() {
    struct Probe {
        ExCallback next{this, &Probe::unused};
        ExCallbackHandle pooled;
        unsigned order = 0;
        uint32 unused(ExWidget*, ExCbInfo*) {
            assert(false);
            return Ex_Continue;
        }
        uint32 first(ExWidget*, ExCbInfo*) {
            assert(next.rebind(this, &Probe::second));
            assert(pooled.rebind(this, &Probe::third));
            order = 1;
            return Ex_Continue;
        }
        uint32 second(ExWidget*, ExCbInfo*) {
            order = order * 10 + 2;
            return Ex_Continue;
        }
        uint32 third(ExWidget*, ExCbInfo*) {
            order = order * 10 + 3;
            assert(pooled.unbind() && !pooled.rebind(this, &Probe::unused));
            return Ex_Continue;
        }
    } probe;
    static_assert(noexcept(probe.next.rebind(&probe, &Probe::unused)));
    static_assert(noexcept(probe.pooled.rebind(&probe, &Probe::unused)));
    ExCallbackPool<ExCallback, 2> pool;
    ExWidget sender;
    ExCallback first(&probe, &Probe::first);
    // With equal priorities, removing and adding next again would change order.
    probe.pooled = sender.tryAddListenerCopy(pool, probe.next, Ex_CbActivate, 5);
    assert(probe.pooled && sender.addListener(probe.next, Ex_CbActivate, 5));
    assert(sender.addListener(first, Ex_CbActivate, 1));
    sender.invokeListener(Ex_CbActivate);
    assert(probe.order == 123 && !probe.pooled && !pool.stats().used);
    assert(probe.next.registered() && first.unbind() && probe.next.unbind());
}

void testCrossBucketDispatch() {
    struct Probe {
        ExCallback added, removed;
        unsigned calls = 0;
        uint32 activate(ExWidget* sender, ExCbInfo* info) {
            assert(info->type == Ex_CbButPress);
            assert(sender->addListener(added, Ex_CbLayout));
            assert(removed.unbind());
            assert(removed.registered() && removed.pendingRemoval());
            assert(!removed.rebind(this, &Probe::activate));
            assert(!removed.tryCopyFrom(added));
            assert((!removed.bind<ExWidget, ExCbInfo>([](ExWidget*, ExCbInfo*) {})));
            assert(!sender->addListener(removed, Ex_CbActivate));
            assert(added.rebind(this, &Probe::layout)); // still held off
            sender->invokeListener(Ex_CbLayout);
            assert(!calls && !removed.reset());
            return Ex_Remove;
        }
        uint32 layout(ExWidget*, ExCbInfo*) {
            ++calls;
            return Ex_Continue;
        }
        Probe() : added(this, &Probe::layout), removed(this, &Probe::layout) {}
    } probe;
    ExWidget sender;
    sender.init(nullptr);
    sender.addListener(&probe, &Probe::activate, Ex_CbActivate);
    assert(sender.addListener(probe.removed, Ex_CbLayout));
    ExCbInfo press(Ex_CbButPress);
    sender.invokeListener(Ex_CbActivate, &press);
    assert(!probe.removed.registered() && !probe.removed.pendingRemoval());
    assert(probe.removed.rebind(&probe, &Probe::activate) && probe.removed.reset());
    sender.invokeListener(Ex_CbLayout);
    assert(probe.calls == 1 && probe.added.unbind());

    Receiver receiver;
    receiver.init(nullptr);
    ExLink links[4];
    for (uint32 i = 0; i < 4; ++i) {
        links[i] = sender.link(&receiver, &Receiver::count, Ex_CbUser + i);
        assert(links[i].linked());
    }
    assert(links[2].unlink());
    for (uint32 i = 0; i < 4; ++i) sender.invokeListener(Ex_CbUser + i);
    assert(receiver.calls == 3);
    sender.destroy();
    for (const auto& link : links) assert(!link.linked());
}

#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
void testBucketException() {
    struct Stop {};
    struct Probe {
        ExListenerList events;
        unsigned calls = 0;
        uint32 enter(ExWidget* sender, ExCbInfo* info) {
            events.add(this, &Probe::later, Ex_CbUser + 2);
            return events.invoke(Ex_CbUser + 1, sender, info);
        }
        uint32 nested(ExWidget*, ExCbInfo*) {
            assert(events.remove(Ex_CbUser) == 1);
            assert(events.remove(Ex_CbUser + 1) == 1);
            throw Stop{};
        }
        uint32 later(ExWidget*, ExCbInfo*) {
            ++calls;
            return Ex_Remove;
        }
    } probe;
    ExWidget sender;
    ExCbInfo info(Ex_CbUser);
    probe.events.add(&probe, &Probe::enter, Ex_CbUser);
    probe.events.add(&probe, &Probe::nested, Ex_CbUser + 1);
    try {
        probe.events.invoke(Ex_CbUser, &sender, &info);
        assert(false);
    } catch (Stop&) {
        assert(probe.events.size() == 1);
    }
    probe.events.invoke(Ex_CbUser + 2, &sender, &info);
    assert(probe.calls == 1 && probe.events.size() == 0);
}
#endif

void testCallbackLists() {
    struct Probe {
        std::function<bool(ExCallback&, uint8)> add;
        ExCallback early;
        ExCallback late;
        explicit Probe(std::function<bool(ExCallback&, uint8)> add)
            : add(std::move(add)), early(this, &Probe::later), late(this, &Probe::later) {}
        int original = 0;
        int added = 0;
        uint32 install(ExWindow*, ExCbInfo*) {
            assert(add(early, 3));
            assert(add(late, 7));
            return Ex_Remove;
        }
        uint32 existing(ExWindow*, ExCbInfo*) {
            ++original;
            return Ex_Continue;
        }
        uint32 later(ExWindow*, ExCbInfo*) {
            ++added;
            return Ex_Continue;
        }
    };
    ExWindow window;
    window.init("registration", 320, 240);
    ExCbInfo info(Ex_CbFilter);
    auto verify = [](auto add, auto invoke) {
        Probe probe{add};
        ExCallback install(&probe, &Probe::install);
        ExCallback existing(&probe, &Probe::existing);
        assert(add(install, 1));
        assert(add(existing, 5));
        invoke();
        assert(probe.original == 1 && probe.added == 0);
        invoke();
        assert(probe.original == 2 && probe.added == 2);
    };
    ExCallbackList callbacks;
    verify([&](ExCallback& cb, uint8 p) { return callbacks.add(cb, p); },
           [&] { callbacks.invoke(&window, &info); });
    ExListenerList listeners;
    verify([&](ExCallback& cb, uint8 p) { return listeners.add(cb, info.type, p); },
           [&] { listeners.invoke(info.type, &window, &info); });
    verify([&](ExCallback& cb, uint8 p) { return window.addFilter(cb, p); },
           [&] { window.invokeFilter(&info); });
    window.destroy();
}

void testListenerRemoval() {
    constexpr uint32 type = Ex_CbActivate;
    Receiver first, second;
    ExCallback a(&first, &Receiver::count);
    ExCallback earlier(&first, &Receiver::count);
    ExCallback filter(&first, &Receiver::count);
    ExCallback b(&second, &Receiver::count);
    ExListenerList list;
    static_assert(std::is_same_v<decltype(list.remove()), size_t>);
    static_assert(std::is_same_v<decltype(list.remove(type)), size_t>);
    static_assert(std::is_same_v<decltype(list.remove(type, 5U)), bool>);
    static_assert(std::is_same_v<decltype(list.remove(type, a)), bool>);

    list.add(a, type, 5);
    list.add(b, type, 5);
    assert(!list.add(a, type, 1));
    assert(list.add(earlier, type, 1));
    assert(list.add(filter, Ex_CbFilter, 1));
    assert(list.remove(type, 5)); // The newer registration b wins the tie.
    assert(!list.remove(type, b));
    assert(list.remove(type, a)); // The first a has priority 1.
    assert(!list.remove(type, 1));
    assert(list.remove(type, 5));
    assert(!list.remove(type, a));

    const auto count = +[](Receiver* r, ExWidget*, ExCbInfo*) -> uint32 {
        ++r->calls;
        return Ex_Continue;
    };
    list.add(count, &first, type, 0);
    list.add(count, &second, type, 5);
    list.add(a, type, 255);
    assert(list.remove(type, ExCallback(count, &first)));
    assert(!list.remove(type, ExCallback(count, &first)));
    assert(list.remove(type) == 2);
    assert(list.remove(type) == 0 && list.size() == 1);
    list.add(b, type);
    assert(list.remove() == 2 && list.size() == 0);
    assert(list.remove() == 0);
}

void testCallbackUnbind() {
    struct Probe {
        ExCallbackList list;
        ExCallback self{this, &Probe::enter};
        ExCallback next{this, &Probe::later};
        ExCallback last{this, &Probe::later};
        int calls = 0;
        uint32 enter(ExWidget* w, ExCbInfo* info) {
            assert(self.unbind() && !self.unbind());
            assert(next.unbind() && !list.add(next));
            list.invoke(w, info);
            return Ex_Remove;
        }
        uint32 later(ExWidget*, ExCbInfo*) {
            ++calls;
            return Ex_Continue;
        }
    } probe;
    ExWindow window;
    ExCbInfo info(Ex_CbFilter);
    ExCallback empty;
    assert(!probe.list.add(empty));
    assert(probe.list.add(probe.self, 1));
    assert(probe.list.add(probe.next, 2));
    assert(probe.list.add(probe.last, 3));
    probe.list.invoke(&window, &info);
    assert(probe.calls == 2 && probe.list.size() == 1);
    assert(window.addFilter(probe.next));
    assert(!window.addHandler(probe.next));
    assert(probe.next.unbind() && window.addHandler(probe.next));
    window.invokeHandler(&info);
    assert(probe.calls == 3 && probe.next.unbind());
    assert(!probe.self.unbind());
    assert(probe.last.unbind());
    {
        ExListenerList shorter;
        assert(shorter.add(probe.last, info.type));
    }
    assert(!probe.last.unbind());
    assert(probe.list.add(probe.last));
    ExLife life;
    ExGate gate;
    {
        ExCallback same(&probe, &Probe::later);
        assert(probe.list.add(same, 9));
        assert(gate.link(life, same).linked());
        // Lookup by target would remove the earlier registration instead.
        assert(same.unbind() && probe.last.unbind());
    }
    assert(gate.invoke(&window, &info) && probe.calls == 4);
    assert(probe.list.size() == 0);

    ExCallback converted(&probe, &Probe::later);
    assert(probe.list.add(converted) && !converted.reset());
    assert(converted.unbind() && converted.reset() && !converted.bound());
    assert((converted.bind<ExWidget, ExCbInfo>([&probe](ExWidget*, ExCbInfo*) {
        ++probe.calls;
        return Ex_Remove;
    })));
    assert(gate.link(life, converted).linked() && !converted.reset());
    assert(gate.invoke(&window, &info) && !gate.linked() && probe.calls == 5);
    assert(gate.link(life, converted).linked());
    life.invalidate();
    assert(!gate.linked() && converted.reset());
}

void testCallbackDestruction() {
    struct Probe {
        ExCallbackList list;
        std::optional<ExCallback> current;
        std::optional<ExCallback> next;
        unsigned visits = 0;
        uint32 nested(ExWidget* w, ExCbInfo* info) {
            if (++visits == 1) {
                list.invoke(w, info);
            } else {
                // Both stack cursors refer to these two nodes.
                next.reset();
                current.reset();
            }
            return Ex_Remove;
        }
        uint32 skip(ExWidget*, ExCbInfo*) {
            assert(false);
            return Ex_Break;
        }
    } probe;
    ExWidget widget;
    ExCbInfo info(Ex_CbUser);
    assert(probe.list.add(probe.current.emplace(&probe, &Probe::nested), 1));
    assert(probe.list.add(probe.next.emplace(&probe, &Probe::skip), 2));
    probe.list.invoke(&widget, &info);
    assert(probe.visits == 2 && probe.list.size() == 0);
}

void testListenerRemovalDuringInvoke() {
    struct Probe {
        ExListenerList list;
        int calls = 0;
        uint32 duplicate(ExWidget*, ExCbInfo* info) {
            if (++calls == 1) return Ex_Continue;
            // Explicit removal selects the earlier duplicate. The return
            // value independently removes this registration.
            const bool removed = list.remove(info->type, ExCallback(this, &Probe::duplicate));
            assert(removed);
            return Ex_Remove;
        }
        uint32 clearType(ExWidget* sender, ExCbInfo* info) {
            ++calls;
            list.add(this, &Probe::duplicate, info->type);
            const size_t removed = list.remove(info->type);
            assert(removed == 3 && list.remove(info->type) == 0);
            assert(list.size() == 4); // Physical erasure waits for the outer call.
            list.invoke(info->type, sender, info);
            return Ex_Remove;
        }
    } probe;
    ExWidget sender;
    ExCbInfo info(Ex_CbActivate);
    auto& list = probe.list;
    list.add(&probe, &Probe::duplicate, info.type, 3);
    list.add(&probe, &Probe::duplicate, info.type, 7);
    list.invoke(info.type, &sender, &info);
    assert(probe.calls == 2 && list.size() == 0);

    list.add(&probe, &Probe::clearType, info.type, 1);
    list.add(&probe, &Probe::duplicate, info.type, 7);
    list.add(&probe, &Probe::duplicate, Ex_CbFilter);
    list.invoke(info.type, &sender, &info);
    assert(probe.calls == 3 && list.size() == 1);
    assert(list.remove(Ex_CbFilter) == 1);
}

#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
void testCallbackException() {
    struct Probe {
        struct Interrupted {};
        ExCallbackList callbacks;
        int calls = 0;
        uint32 replace(void*, void*) {
            callbacks.remove(ExCallback(this, &Probe::replace));
            callbacks.add(this, &Probe::later);
            throw Interrupted{};
        }
        uint32 later(void*, void*) {
            ++calls;
            return Ex_Remove;
        }
    } probe;
    probe.callbacks.add(&probe, &Probe::replace);
    try {
        probe.callbacks.invoke(&probe, &probe);
        assert(false);
    } catch (const Probe::Interrupted&) {
        assert(probe.callbacks.size() == 1 && probe.calls == 0);
    }
    probe.callbacks.invoke(&probe, &probe);
    assert(probe.callbacks.size() == 0 && probe.calls == 1);
}
#endif

void testMessageReclamation() {
    static_assert(!std::is_convertible_v<ExMsgFifo*, tmemfifo<ExMsg, 256U>*>);
    ExMsgFifo q;
    ExMsg msg;
    ExLife owner, other;
    const auto dead = owner.weak();
    const auto live = other.weak();
    // Start near the end so both the source and destination wrap.
    for (size_t i = 0; i < q.capacity() - 5; ++i) {
        assert(q.post(ExMsg(None, WM_KEYDOWN)) && q.getMessage(msg));
    }
    for (size_t i = 0; i < q.capacity(); ++i) {
        ExMsg entry(None, WM_COMMAND, uint32(i));
        assert(q.post(entry, i % 2 ? live : dead));
    }
    assert(q.is_full() && !q.post(ExMsg(None, WM_KEYUP)));
    owner.invalidate();
    assert(!q.is_full() && q.spare() == q.capacity() / 2);
    assert(q.post(ExMsg(None, WM_LBUTTONUP)));
    for (size_t i = 1; i < 13; i += 2) assert(q.getMessage(msg) && msg.wParam == i);
    other.invalidate();
    assert(q.size() == 1 && q.getMessage(msg) && msg.message == WM_LBUTTONUP);
    assert(q.empty() && !q.post(msg, dead));

    const auto fresh = owner.weak();
    for (size_t i = 0; i < q.capacity(); ++i) assert(q.post(msg, fresh));
    owner.invalidate();
    assert(q.empty() && q.post(ExMsg(None, WM_KEYUP)));
    assert(q.getMessage(msg) && msg.message == WM_KEYUP);
    q.clear();
}

void testMessageLifetime() {
    ExMsgFifo queue;
    ExMsg msg;
    // Span the end of the ring so slot metadata must follow the queue head.
    for (size_t i = 1; i < queue.capacity(); ++i) {
        assert(queue.post(ExMsg(None, WM_KEYDOWN)));
        assert(queue.getMessage(msg));
    }
    ExLife owner;
    const auto life = owner.weak();
    assert(queue.post(ExMsg(None, WM_KEYDOWN, 1), life));
    assert(queue.post(ExMsg(None, WM_KEYDOWN, 2)));
    assert(queue.post(ExMsg(None, WM_KEYDOWN, 3), life));
    assert(queue.post(ExMsg(None, WM_KEYDOWN, 4)));
    assert(queue.seekMessage(msg) && msg.wParam == 1);
    owner.invalidate();
    assert(queue.seekMessage(msg) && msg.wParam == 2);
    assert(queue.seekMessage(msg, 1) && msg.wParam == 4);
    assert(!queue.seekMessage(msg, 2));
    assert(queue.getMessage(msg) && msg.wParam == 2);
    assert(queue.seekMessage(msg) && msg.wParam == 4);
    assert(queue.getMessage(msg) && msg.wParam == 4);
    assert(!queue.getMessage(msg));
    assert(msg.wParam == 4); // A failed read leaves the output unchanged.
}

#ifdef __linux__
void testWatchRegistration() {
    struct Watch final : ExWatch {
        ExEvCnt first, second;
        int original = 0;
        int replacement = 0;
        Watch() : ExWatch("registration") {
            iomuxmap.init(3); // timerfd and two ready descriptors
        }
        void dispatchReady() {
            enter();
            iomuxmap.invoke(10000);
            leave();
        }
        ExCallback originalHandler{this, &Watch::replaceOther};
        ExCallback nextHandler{this, &Watch::replaced};
        uint32 replaceOther(ExWatch*, const epoll_event* event) {
            ++original;
            const int fd = event->data.fd == first ? second : first;
            assert(ioDel(fd));
            assert(ioAdd(nextHandler, fd));
            return Ex_Remove;
        }
        uint32 replaced(ExWatch*, const epoll_event*) {
            ++replacement;
            return Ex_Remove;
        }
    } watch;
    assert(watch.first.init() && watch.second.init());
    assert(watch.first.signal() && watch.second.signal());
#ifndef IOMUX_PPOLL
    assert(!watch.ioAdd(watch.originalHandler, -1)); // must not consume a slot
#endif
    assert(watch.ioAdd(watch.originalHandler, watch.first));
    assert(!watch.ioAdd(watch.nextHandler, watch.first));
    assert(watch.ioAdd(watch.originalHandler, watch.second));
    // Whichever event arrives first, the second entry in this batch is stale.
    watch.dispatchReady();
    assert(watch.original == 1 && watch.replacement == 0);
    watch.dispatchReady();
    assert(watch.original == 1 && watch.replacement == 1);
    // Both callbacks returned Ex_Remove, so both registrations are free.
    assert(watch.ioAdd(watch.nextHandler, watch.first));
    assert(watch.ioAdd(watch.nextHandler, watch.second));
    assert(watch.ioDel(watch.first) && watch.ioDel(watch.second));
}

void testWindowMessageFilter() {
    ExWindow main;
    main.init("main", 320, 240);
    ExWindow* saved = ExApp::mainWnd;
    ExApp::mainWnd = &main;
    main.setHwnd(1);
    const HWND other = 2;
    ExMsgFifo queue;
    ExMsg msg;
    assert(queue.post(ExMsg(main.getHwnd(), WM_LBUTTONDOWN)));
    assert(queue.post(ExMsg(None, WM_LBUTTONUP)));
    assert(queue.post(ExMsg(other, WM_MOUSEMOVE)));
    assert(queue.post(ExMsg(main.getHwnd(), WM_KEYDOWN)));
    assert(queue.filter(WM_MOUSEFIRST, WM_MOUSELAST, None) == 0);
    assert(queue.filter(WM_MOUSEFIRST, WM_MOUSELAST, other) == 1);
    assert(queue.seekMessage(msg) && msg.message == WM_LBUTTONDOWN);
    assert(queue.seekMessage(msg, 1) && msg.message == WM_LBUTTONUP);
    assert(queue.seekMessage(msg, 2) && msg.message == WM_KEYDOWN);
    assert(queue.filter(WM_MOUSEFIRST, WM_MOUSELAST, main.getHwnd()) == 2);
    assert(queue.size() == 1 && queue.seekMessage(msg) && msg.message == WM_KEYDOWN);
    assert(queue.filter(WM_KEYDOWN, WM_KEYDOWN) == 1);
    assert(queue.empty());
    for (size_t i = 0; i < queue.capacity(); ++i) {
        assert(queue.post(ExMsg(other, WM_MOUSEMOVE)));
    }
    assert(queue.filter(WM_MOUSEMOVE, WM_MOUSEMOVE, other) == queue.capacity());
    assert(queue.spare() == queue.capacity());
    assert(queue.post(ExMsg(other, WM_MOUSEMOVE), true));
    assert(queue.post(ExMsg(other, WM_LBUTTONUP)));
    assert(queue.filter(WM_LBUTTONUP, WM_LBUTTONUP, other) == 1);
    assert(queue.post(ExMsg(other, WM_MOUSEMOVE), true));
    assert(queue.size() == 2); // Do not merge across a removed release.
    main.setHwnd(None);
    ExApp::mainWnd = saved;
}
#endif

void testMainWatch() {
    ExWatch watch("main-test");
    assert(ExModule::init(&watch, "./connection"));
    assert(watch.init(4, 0));
    assert(watch.fini());
    assert(ExThread::self() == &watch);
    ExModule::fini();
    assert(!ExThread::self());
}

void testTimers() {
    ManualWatch watch;
    ExTimer timer;
    Receiver receiver;
    receiver.init(nullptr);
    timer.init(&watch, &receiver, &Receiver::stop);
    // As in an I/O callback, the watch's cached tick still predates the wait.
    // Bracket start() so the check also works across a millisecond boundary.
    const uint64 before = ExGetTickCount() / 1000U;
    timer.start(200, 200);
    const uint64 after = ExGetTickCount() / 1000U;
    const uint64 deadline = timer;
    assert(timer.tick() == 0);
    assert(deadline % 1000U == 0);
    assert(deadline >= (before + 200) * 1000U && deadline <= (after + 200) * 1000U);
    watch.invokeAt(deadline - 1);
    assert(receiver.calls == 0 && timer.isActive());
    watch.invokeAt(deadline);
    assert(receiver.calls == 1 && !timer.isActive() && watch.empty());

    receiver.calls = 0;
    timer.initBound(&watch, &receiver, &Receiver::restart);
    timer.start(1, 200);
    const uint64 beforeRestart = ExGetTickCount() / 1000U;
    watch.invokeAt(timer);
    const uint64 afterRestart = ExGetTickCount() / 1000U;
    const uint64 restarted = timer;
    assert(restarted >= (beforeRestart + 10) * 1000U && restarted <= (afterRestart + 10) * 1000U);
    watch.invokeAt(restarted - 1);
    assert(receiver.calls == 1 && timer.isActive());
    watch.invokeAt(restarted);
    assert(receiver.calls == 2 && !timer.isActive() && watch.empty());

    timer.initBound(&watch, &receiver, &Receiver::destroyReceiver);
    timer.start(1, 200);
    watch.invokeAt(timer);
    assert(receiver.calls == 3 && !timer.isActive() && watch.empty());
    timer.start(1);
    assert(!timer.isActive());

    {
        Receiver owner;
        owner.init(nullptr);
        timer.initBound(&watch, &owner, &Receiver::stop);
        timer.start(5000);
        assert(timer.isActive());
    }
    assert(!timer.isActive() && watch.empty());

    receiver.init(nullptr);
    ExLife owner;
    timer.initBound(&watch, owner.weak(), &receiver, &Receiver::stop);
    timer.start(10, 5);
    owner.invalidate();
    assert(!timer.isActive() && watch.empty());

    ExTimer* ephemeral = new ExTimer;
    ephemeral->initBound(&watch, &receiver, &Receiver::deleteTimer);
    ephemeral->start(1, 10);
    watch.invokeAt(*ephemeral);
    assert(receiver.calls == 4 && watch.empty());

    // For a timer, Ex_Remove means "do not repeat": the callback stays linked,
    // bound or not, and the next start() calls it again.
    receiver.calls = 0;
    timer.init(&watch, &receiver, &Receiver::once);
    timer.start(1, 10);
    watch.invokeAt(timer);
    assert(receiver.calls == 1 && !timer.isActive() && watch.empty());
    timer.start(1, 10);
    watch.invokeAt(timer);
    assert(receiver.calls == 2 && watch.empty());
    timer.initBound(&watch, &receiver, &Receiver::once);
    timer.start(1, 10);
    watch.invokeAt(timer);
    timer.start(1, 10);
    watch.invokeAt(timer);
    assert(receiver.calls == 4 && watch.empty());

    // An expired receiver leaves the timer uninitialized, so start() does nothing.
    ExLife gone;
    const ExWeakLife expired = gone;
    gone.invalidate();
    timer.initBound(&watch, expired, &receiver, &Receiver::once);
    timer.start(1);
    assert(!timer.isActive() && watch.empty());
    timer.fini();
}

void testWidgetTree() {
    ExWindow window;
    window.init("window", 800, 480);
    ExWidget panel, first, last;
    const ExRect panelRect(50, 30, 400, 400);
    const ExRect rect(100, 100, 40, 30);
    panel.init(&window, "panel", &panelRect);
    first.init(&panel, "first", &rect);
    last.init(&panel, "last", &rect);
    assert(first.getRect() == ExRect(150, 130, 40, 30));
    assert(first.getBox() == ExBox(150, 130, 190, 160));
    panel.realize();
    assert(first.getFlags(Ex_Realized) && last.getFlags(Ex_Realized));
    panel.unrealize();
    assert(!first.getFlags(Ex_Realized) && !last.getFlags(Ex_Realized));
    const auto child = first.lifetime();
    panel.destroy();
    assert(child.expired());
}

// A sender with one listener, built on ExGate.
// Counts how many calls reach it and records its destruction.
struct GateProbe {
    int* calls;
    bool* gone;
    GateProbe(int* c, bool* g) noexcept : calls(c), gone(g) {}
    GateProbe(const GateProbe&) = delete;
    GateProbe& operator=(const GateProbe&) = delete;
    ~GateProbe() { *gone = true; }
};

int gatePointerCalls = 0;
uint32 gatePointer(struct GateSender*, int*) {
    ++gatePointerCalls;
    return Ex_Remove;
}

struct GateSender {
    ExGate gate;
    int value = 0;
    bool send() { return gate.invoke(this, &value); }
};

struct GateReceiver {
    ExLife life;
    int calls = 0;
    int seen = -1;
    uint32 result = Ex_Continue;
    GateSender* destroy = nullptr;
    ExGate* relink = nullptr;
    ExGate* block = nullptr;

    ExWeakLife lifetime() const { return life.weak(); }
    uint32 onValue(GateSender*, int* value) {
        ++calls;
        seen = *value;
        if (block != nullptr) {
            (void)block->block();
        }
        if (relink != nullptr) {
            (void)relink->link(this, &GateReceiver::onOther);
        }
        if (destroy != nullptr) {
            delete destroy;
        }
        return result;
    }
    uint32 onOther(GateSender*, int*) {
        calls += 100;
        return Ex_Continue;
    }
};

static_assert(!std::is_copy_constructible_v<ExGate> && !std::is_copy_assignable_v<ExGate>);

void testGate() {
    GateSender sender;
    assert(!sender.gate.linked() && sender.send()); // empty: nothing to call

    // A new link replaces the old one, whose handles report unlinked.
    GateReceiver first, second;
    const ExLink a = sender.gate.link(&first, &GateReceiver::onValue);
    assert(a.linked() && sender.gate.linked());
    const ExLink b = sender.gate.link(&second, &GateReceiver::onValue);
    assert(!a.linked() && b.linked());
    sender.value = 7;
    assert(sender.send() && first.calls == 0 && second.calls == 1 && second.seen == 7);

    // Any handle unlinks; so does the receiver's lifetime ending.
    assert(b.unlink() && !sender.gate.linked() && !b.linked());
    {
        GateReceiver temporary;
        (void)sender.gate.link(&temporary, &GateReceiver::onValue);
        assert(sender.gate.linked());
    }
    assert(!sender.gate.linked() && sender.send());

    // An expired lifetime links nothing and keeps the current callback.
    const ExLink c = sender.gate.link(&first, &GateReceiver::onValue);
    ExWeakLife gone;
    {
        ExLife life;
        gone = life.weak();
    }
    assert(!sender.gate.link(gone, &second, &GateReceiver::onValue).linked() && c.linked());

    // Ex_Remove unlinks, unless the callback linked another one first.
    first.result = Ex_Remove;
    assert(sender.send() && first.calls == 1 && !c.linked() && !sender.gate.linked());
    first.calls = 0;
    first.relink = &sender.gate;
    (void)sender.gate.link(&first, &GateReceiver::onValue);
    assert(sender.send() && first.calls == 1 && sender.gate.linked());
    assert(sender.send() && first.calls == 101);
    sender.gate.unlink();
    assert(!sender.gate.linked());

    // A blocked gate keeps its link and calls nothing until unblocked. The
    // block outlasts unlink and relink.
    GateReceiver watcher;
    const ExLink d = sender.gate.link(&watcher, &GateReceiver::onValue);
    assert(!sender.gate.block() && sender.gate.blocked());
    assert(sender.gate.block()); // already blocked: a nested user keeps it
    assert(sender.send() && watcher.calls == 0 && d.linked() && sender.gate.linked());
    sender.gate.unlink();
    (void)sender.gate.link(&watcher, &GateReceiver::onValue);
    assert(sender.gate.blocked() && sender.send() && watcher.calls == 0);
    sender.gate.unblock();
    assert(!sender.gate.blocked() && sender.send() && watcher.calls == 1);

    // The callback may block its own gate: later calls stop.
    watcher.block = &sender.gate;
    assert(sender.send() && watcher.calls == 2 && sender.gate.blocked());
    assert(sender.send() && watcher.calls == 2);
    sender.gate.unblock();
    sender.gate.unlink();

    // ExGateOf links lambdas bound to a lifetime. A running lambda that links
    // another one stays alive until it returns.
    ExGateOf<GateSender, int> typed;
    ExLife owner;
    int sum = 0;
    const std::string tag = "first";
    (void)typed.link(owner.weak(), [&, tag](GateSender*, int* v) {
        sum += *v;
        (void)typed.link(owner.weak(), [&sum](GateSender*, const int* w) { sum += 100 * *w; });
        assert(tag == "first");
    });
    int one = 1;
    assert(typed.invoke(&sender, &one) && sum == 1);
    assert(typed.invoke(&sender, &one) && sum == 101);
    GateReceiver typedReceiver;
    assert(typed.link(&typedReceiver, &GateReceiver::onValue).linked());
    assert(typed.invoke(&sender, &one) && typedReceiver.seen == 1 && sum == 101);
    {
        struct Left { int a = 0; };
        struct Right { int b = 1; };
        struct Both : Left, Right {} source;
        struct Listener {
            const Right* got = nullptr;
            uint32 receive(const Right* sender, int*) {
                got = sender;
                return Ex_Remove;
            }
        } listener;
        ExGateOf<Both, int> gate;
        assert(gate.link(owner, &listener, &Listener::receive).linked());
        assert(gate.invoke(&source, &one) && !gate.linked());
        assert(listener.got == static_cast<Right*>(&source));
    }
    (void)typed.link(owner.weak(), [&sum](GateSender*, int*) { ++sum; });
    owner.invalidate();
    assert(!typed.linked() && typed.invoke(&sender, &one) && sum == 101);

    // A move-only lambda links, and the gate destroys it on unlink. An ExLife
    // passes where a token is expected.
    ExLife holder;
    int probeCalls = 0;
    bool probeGone = false;
    auto probe = std::make_unique<GateProbe>(&probeCalls, &probeGone);
    assert(typed.link(holder, [p = std::move(probe)](GateSender*, int*) { ++*p->calls; }).linked());
    assert(typed.invoke(&sender, &one) && probeCalls == 1 && !probeGone);
    holder.invalidate();
    assert(!typed.linked() && probeGone && typed.invoke(&sender, &one) && probeCalls == 1);

    // A plain function links too; a null one fails and keeps the current link.
    // An Ex_ code from a function object reaches the gate.
    ExLife functions;
    assert(typed.link(functions, &gatePointer).linked());
    uint32 (*none)(GateSender*, int*) = nullptr;
    assert(!typed.link(functions, none).linked() && typed.linked());
    assert(typed.invoke(&sender, &one) && gatePointerCalls == 1 && !typed.linked());
    assert(typed.link(functions, [](GateSender*, int*) { return Ex_Remove; }).linked());
    assert(typed.invoke(&sender, &one) && !typed.linked());
    const ExWeakLife empty;
    assert(empty.expired());

    // A gate holds a member function or a lambda in the same storage. Switching
    // between them destroys the previous lambda, and so does destroying the gate.
    {
        ExLife scope;
        int switchCalls = 0;
        bool switchGone = false;
        auto* owned = new ExGateOf<GateSender, int>;
        GateReceiver member;
        assert(owned->link(&member, &GateReceiver::onValue).linked());
        auto first = std::make_unique<GateProbe>(&switchCalls, &switchGone);
        assert(owned->link(scope, [p = std::move(first)](GateSender*, int*) { ++*p->calls; }).linked());
        assert(owned->invoke(&sender, &one) && switchCalls == 1 && member.calls == 0);
        assert(owned->link(&member, &GateReceiver::onValue).linked() && switchGone);
        assert(owned->invoke(&sender, &one) && member.calls == 1 && switchCalls == 1);
        bool lastGone = false;
        auto last = std::make_unique<GateProbe>(&switchCalls, &lastGone);
        (void)owned->link(scope, [p = std::move(last)](GateSender*, int*) { ++*p->calls; });
        delete owned;
        assert(lastGone);
    }

    // A failed link destroys the lambda it was given and keeps the current one.
    {
        ExLife dead;
        (void)dead.weak();
        const ExWeakLife expired = dead;
        dead.invalidate();
        int failedCalls = 0;
        bool failedGone = false;
        (void)typed.link(functions, [](GateSender*, int*) {});
        auto doomedProbe = std::make_unique<GateProbe>(&failedCalls, &failedGone);
        assert(!typed.link(expired, [p = std::move(doomedProbe)](GateSender*, int*) { ++*p->calls; }).linked());
        assert(failedGone && typed.linked());
        typed.unlink();
    }

    // invoke() tells the caller when the callback destroyed the gate.
    auto* doomed = new GateSender;
    GateReceiver killer;
    killer.destroy = doomed;
    (void)doomed->gate.link(&killer, &GateReceiver::onValue);
    assert(!doomed->send() && killer.calls == 1);
}

} // namespace

void testConnection() {
    testListeners();
    testDeferredListeners();
    testCallbackLists();
    testListenerBuckets();
    testPoolRegistration();
    testListenerRebind();
    testCrossBucketDispatch();
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    testBucketException();
#endif
    testListenerRemoval();
    testCallbackUnbind();
    testCallbackDestruction();
    testListenerRemovalDuringInvoke();
    testGate();
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    testCallbackException();
#endif
    testMessageReclamation();
    testMessageLifetime();
#ifdef __linux__
    testWatchRegistration();
    testWindowMessageFilter();
#endif
    testMainWatch();
    testTimers();
    testWidgetTree();
}
