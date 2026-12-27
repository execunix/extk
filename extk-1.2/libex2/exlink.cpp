/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "exlink.h"
#include "extimer.h"
#include <list>
#include <new>

struct ExWeakLife::State {
    std::list<ExLink> links;

    ~State() noexcept {
        // No Node can lock this state during destruction. It is therefore
        // safe to iterate while unlinking releases sender-owned nodes.
        for (const ExLink& link : links) {
            link.unlink();
        }
    }
};

ExWeakLife ExLife::weak() const {
    if (!state) {
        state = std::make_shared<ExWeakLife::State>();
    }
    ExWeakLife token;
    token.state = state;
    return token;
}

struct ExLink::Node {
    std::weak_ptr<ExWeakLife::State> receiver;
    std::list<ExLink>::iterator position;
    void* context;
    Remove remove;

    ~Node() noexcept {
        if (const auto state = receiver.lock()) {
            state->links.erase(position);
        }
    }
};

ExLink::Binding ExLink::bind(const ExWeakLife& receiver,
                            void* context, Remove remove) {
    const auto state = receiver.state.lock();
    if (!state) {
        return {};
    }
    auto binding = std::make_shared<Node>();
    binding->context = context;
    binding->remove = remove;
    binding->position = state->links.insert(state->links.end(), ExLink(binding));
    binding->receiver = state;
    return binding;
}

bool ExLink::linked() const noexcept {
    const auto binding = node.lock();
    return binding && binding->context != nullptr && !binding->receiver.expired();
}

bool ExLink::unlink() const noexcept {
    const auto binding = node.lock();
    if (!binding || !binding->context) {
        return false;
    }
    void* context = binding->context;
    binding->context = nullptr;
    binding->remove(context, binding.get());
    return true;
}

// class ExGate
//
// One Guard per running invoke(), innermost first. The destructor marks them
// so that each invoke() can tell its caller the gate is gone.
struct ExGate::Guard {
    ExGate* gate;
    Guard* next;
    bool destroyed;

    explicit Guard(ExGate* owner) noexcept : gate(owner), next(owner->guards), destroyed(false) {
        owner->guards = this;
    }
    ~Guard() noexcept {
        if (!destroyed) {
            gate->guards = next;
        }
    }
};

ExGate::~ExGate() noexcept {
    for (Guard* guard = guards; guard != nullptr; guard = guard->next) {
        guard->destroyed = true;
    }
    (void)clear();
}

ExGate::Ref ExGate::clear() noexcept {
    ++serial;
    if (kind == Kind::Object) {
        Ref taken(std::move(target.function));
        target.function.~Ref();
        kind = Kind::Empty;
        return taken;
    }
    if (kind == Kind::Member) {
        target.callback.~Method();
    } else if (kind == Kind::Inline) {
        ExGate** link = &target.borrow.source->gates;
        while (*link != this) link = &(*link)->target.borrow.next;
        *link = target.borrow.next;
        target.borrow.~Borrow();
    }
    kind = Kind::Empty;
    return Ref();
}

void ExGate::install(const ExCallback& next, ExTimer* timer) noexcept {
    if (const Method* const method = next.plainMethod()) {
        new (&target.callback) Method(*method);
        kind = Kind::Member;
    } else {
        new (&target.borrow) Borrow{&next, next.gates, timer};
        next.gates = this;
        kind = Kind::Inline;
    }
}

void ExGate::releaseCapture() noexcept {
    if (target.borrow.timer) {
        target.borrow.timer->fini();
    } else {
        unlink();
    }
}

ExLink ExGate::link(const ExWeakLife& life, const ExCallback& next) {
    return linkWithDrop(life, next, this, &ExGate::drop);
}

ExLink ExGate::linkWithDrop(const ExWeakLife& life, const ExCallback& next,
                            void* context, ExLink::Remove remove) {
    if (!next) {
        return {};
    }
    ExLink::Binding linked = ExLink::bind(life, context, remove);
    if (!linked) {
        return {};
    }
    binding = linked; // the previous handles report unlinked
    const Ref previous = clear();
    install(next, nullptr);
    return ExLink(binding);
}

ExLink ExGate::linkFunction(const ExWeakLife& life, Thunk* next) {
    Ref owned(next); // deletes next if the link fails
    if (next == nullptr) {
        return {};
    }
    ExLink::Binding linked = ExLink::bind(life, this, &ExGate::drop);
    if (!linked) {
        return {};
    }
    binding = linked;
    const Ref previous = clear();
    new (&target.function) Ref(std::move(owned));
    kind = Kind::Object;
    return ExLink(binding);
}

bool ExGate::linkUnbound(const ExCallback& next, ExTimer* timer) {
    if (!next) {
        return false;
    }
    binding.reset(); // the previous handles report unlinked
    const Ref previous = clear();
    install(next, timer);
    return true;
}

void ExGate::unlink() noexcept {
    const Ref previous = clear();
    binding.reset();
}

void ExGate::drop(void* context, const ExLink::Node* node) noexcept {
    ExGate* const gate = static_cast<ExGate*>(context);
    if (gate->owns(node)) {
        gate->unlink();
    }
}

bool ExGate::invoke(const void* source, const void* argument) {
    const uint32 before = serial;
    uint32 r;
    if (!dispatch(source, argument, r)) {
        return false;
    }
    if ((r & Ex_Remove) != 0U && serial == before) { // not relinked meanwhile
        unlink();
    }
    return true;
}

bool ExGate::dispatch(const void* source, const void* argument, uint32& result) {
    result = Ex_Continue;
    if (closed || kind == Kind::Empty) {
        return true;
    }
    Guard guard(this);
    if (kind == Kind::Object) {
        const Ref call = target.function; // keeps the lambda alive if it links another one
        result = call->call(source, argument);
    } else if (kind == Kind::Inline) {
        result = (*target.borrow.source)(source, argument);
    } else {
        // The invoker reads the receiver and function before entering user
        // code. A relink or destruction may invalidate target during the call.
        result = target.callback(source, argument);
    }
    return !guard.destroyed;
}
