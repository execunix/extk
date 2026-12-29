/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exlink_h__
#define __exlink_h__

#include "excallback.h"
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

// These handles are observed, unlinked and invalidated on the owner's
// event loop. A weak token never keeps its widget or receiver alive.
class ExLife;

class ExWeakLife {
    struct State;
    std::weak_ptr<State> state;
    friend class ExLife;
    friend class ExLink;
public:
    ExWeakLife() noexcept = default;
    // Same as life.weak(), so that an ExLife can be passed wherever a token
    // is expected. Convert on the owner's thread.
    ExWeakLife(const ExLife& life); // NOLINT(google-explicit-constructor)
    bool expired() const noexcept { return state.expired(); }
};

class ExLife {
    mutable std::shared_ptr<ExWeakLife::State> state;
public:
    ExLife() noexcept = default;
    ExLife(const ExLife&) = delete;
    ExLife& operator=(const ExLife&) = delete;

    // Allocate only when observed. After invalidation the next weak() starts
    // a fresh lifetime, even when a widget was reinitialized at the same address.
    ExWeakLife weak() const;
    void invalidate() noexcept { state.reset(); }
};

inline ExWeakLife::ExWeakLife(const ExLife& life) : ExWeakLife(life.weak()) {}

// A copyable handle to one registration. Dropping the handle leaves the
// listener installed. Any copy may unlink it, including inside a callback.
class ExLink {
    struct Node;
    using Binding = std::shared_ptr<Node>;
    using Remove = void (*)(void*, const Node*) noexcept;
    std::weak_ptr<Node> node;

    explicit ExLink(const Binding& binding) noexcept : node(binding) {}
    static Binding bind(const ExWeakLife& receiver, void* context, Remove remove);
    friend class ExWidget;
    friend class ExTimer;
    friend class ExGate;
public:
    ExLink() noexcept = default;
    bool linked() const noexcept;
    bool unlink() const noexcept;
};

// The gate a sender's calls pass through to its single listener: one
// callback bound to a receiver's lifetime. Linking replaces the previous
// callback, whose handles then report unlinked. The gate forgets the callback
// when the receiver's lifetime ends, when any handle unlinks it, or when the
// callback returns Ex_Remove. A blocked gate keeps its link but lets no call
// through. The gate keeps its address while linked: it cannot be copied or
// moved. ExGateOf adds type checks and links lambdas.
class ExGate {
    // Stack-only observers also protect a stream's callback cleanup on unwind.
    struct Guard {
        ExGate* gate;
        Guard* next;
        bool destroyed = false;
        explicit Guard(ExGate* owner) noexcept : gate(owner), next(owner->guards) {
            owner->guards = this;
        }
        ~Guard() noexcept {
            if (!destroyed) gate->guards = next;
        }
    };
protected:
    // A function object linked in place of a callback. Its count is not
    // atomic: a gate, like every handle here, lives on one thread.
    struct Thunk {
        uint32 refs = 1;
        Thunk() noexcept = default;
        Thunk(const Thunk&) = delete;
        Thunk& operator=(const Thunk&) = delete;
        virtual ~Thunk() = default;
        virtual uint32 call(const void* source, const void* argument) = 0;
    };

private:
    // Owns one count of a Thunk. Copying takes another count; the last owner
    // deletes the Thunk.
    class Ref {
        Thunk* thunk = nullptr;
    public:
        Ref() noexcept = default;
        explicit Ref(Thunk* adopted) noexcept : thunk(adopted) {}
        Ref(const Ref& other) noexcept : thunk(other.thunk) {
            if (thunk != nullptr) {
                ++thunk->refs;
            }
        }
        Ref(Ref&& other) noexcept : thunk(other.thunk) { other.thunk = nullptr; }
        Ref& operator=(const Ref&) = delete;
        Ref& operator=(Ref&&) = delete;
        ~Ref() {
            if (thunk != nullptr && --thunk->refs == 0U) {
                delete thunk;
            }
        }
        Thunk* operator->() const noexcept { return thunk; }
    };

    // Plain bindings can come from temporaries. Inline targets stay in their
    // owner and keep a chain of borrowers without allocating a second node.
    friend struct ExCallback;
    using Method = ExCallback::Method;
    struct Borrow {
        const ExCallback* source;
        ExGate* next;
        ExTimer* timer;
    };
    enum class Kind : unsigned char { Empty, Member, Inline, Object };
    union Target {
        Method callback;
        Borrow borrow;
        Ref function;
        Target() noexcept {}
        ~Target() {}
    };
    Target target;
    ExLink::Binding binding;
    Guard* guards = nullptr;
    uint32 serial = 0U; // changes whenever the target does
    Kind kind = Kind::Empty;
    bool closed = false;
    // Empty the target; the function object, if any, goes to the caller, so
    // that its destructor runs after the gate is consistent.
    Ref clear() noexcept;
    void install(const ExCallback& next, ExTimer* timer) noexcept;
    void releaseCapture() noexcept;
    static void drop(void* context, const ExLink::Node* node) noexcept;

    // For ExTimer, whose callbacks predate lifetimes and whose Ex_Remove
    // means "do not repeat" rather than "unlink".
    friend class ExTimer;
    friend class ExIoHandle;
    friend class ExStream;
    // Link without a lifetime: the caller keeps the receiver alive.
    bool linkUnbound(const ExCallback& callback, ExTimer* timer);
    // Link like link(), but call remove(context, node) instead of unlinking
    // when the lifetime ends; the owner unlinks the gate itself.
    ExLink linkWithDrop(const ExWeakLife& life, const ExCallback& callback,
                        void* context, ExLink::Remove remove);
    bool owns(const ExLink::Node* node) const noexcept { return binding != nullptr && binding.get() == node; }
    // Call like invoke(), but report the callback's result without acting on
    // Ex_Remove. Without a callback, or while blocked, result is Ex_Continue.
    bool dispatch(const void* source, const void* argument, uint32& result);
public:
    ExGate() noexcept = default;
    ~ExGate() noexcept;
    ExGate(const ExGate&) = delete;
    ExGate& operator=(const ExGate&) = delete;

    template <typename A, typename B, typename C>
    ExLink link(A* receiver, uint32 (A::*method)(B*, C*)) {
        return receiver ? link(receiver->lifetime(), receiver, method) : ExLink{};
    }
    template <typename A, typename B, typename C>
    ExLink link(const ExWeakLife& life, A* receiver, uint32 (A::*method)(B*, C*)) {
        return (receiver && method) ? link(life, ExCallback(receiver, method)) : ExLink{};
    }
    // Fails, keeping the current callback, if life has already expired.
    ExLink link(const ExWeakLife& life, const ExCallback& callback);
    // True while a callback is linked, even if the gate is blocked.
    bool linked() const noexcept { return kind != Kind::Empty; }
    void unlink() noexcept;
    // Stop calls until unblock(); the link stays. The block outlasts unlink
    // and relink. Returns whether the gate was blocked already, so that a
    // nested user can restore it.
    bool block() noexcept {
        const bool was = closed;
        closed = true;
        return was;
    }
    void unblock() noexcept { closed = false; }
    bool blocked() const noexcept { return closed; }
    // Call the callback with source and argument; without one, or while
    // blocked, do nothing. Returns false if the call destroyed this gate, and
    // with it, usually, the sender that owns it. Never touch the sender after
    // that.
    bool invoke(const void* source, const void* argument);

protected:
    // Link a function object in place of a callback, taking ownership of
    // next even when the link fails. Fails like link().
    ExLink linkFunction(const ExWeakLife& life, Thunk* next);
};

// An ExGate for one sender type S and one argument type C. Linking checks
// that the callback takes S* (or a base of S) and C*. Besides member
// functions it links function objects such as lambdas, bound to a lifetime
// token. A lambda returns void, which counts as Ex_Continue, or an Ex_ code;
// bool is refused, since true would mean Ex_Remove. Move-only lambdas are
// fine. Use the lifetime of what the lambda captures, so that it cannot
// outlive it.
template <typename S, typename C>
class ExGateOf : public ExGate {
    template <typename B, typename D>
    static constexpr bool fits = std::is_base_of<B, S>::value &&
        std::is_same<typename std::remove_const<D>::type, typename std::remove_const<C>::type>::value;

    template <typename Fn>
    struct Hold final : Thunk {
        Fn fn;
        template <typename F>
        explicit Hold(F&& next) : fn(std::forward<F>(next)) {}
        uint32 call(const void* source, const void* argument) override {
            S* const sender = static_cast<S*>(const_cast<void*>(source));
            C* const value = static_cast<C*>(const_cast<void*>(argument));
            if constexpr (std::is_void<std::invoke_result_t<Fn&, S*, C*>>::value) {
                std::invoke(fn, sender, value);
                return Ex_Continue;
            } else {
                return static_cast<uint32>(std::invoke(fn, sender, value));
            }
        }
    };

public:
    template <typename A, typename B, typename D>
    ExLink link(A* receiver, uint32 (A::*method)(B*, D*)) {
        return receiver ? link(receiver->lifetime(), receiver, method) : ExLink{};
    }
    template <typename A, typename B, typename D>
    ExLink link(const ExWeakLife& life, A* receiver, uint32 (A::*method)(B*, D*)) {
        static_assert(fits<B, D>, "The method must take the sender (or a base) and the argument type");
        if constexpr (std::is_same_v<std::remove_cv_t<B>, std::remove_cv_t<S>>) {
            return ExGate::link(life, receiver, method);
        } else {
            // Recover S* before converting to a base subobject. Converting
            // the erased void* directly to B* would skip pointer adjustment.
            if (!receiver || !method) return {};
            return link(life, [receiver, method](S* sender, C* value) {
                return (receiver->*method)(sender, const_cast<D*>(value));
            });
        }
    }
    template <typename F>
    ExLink link(const ExWeakLife& life, F&& next) {
        using Fn = typename std::decay<F>::type;
        static_assert(!std::is_same<Fn, ExCallback>::value, "Link a member function, not an untyped ExCallback");
        static_assert(std::is_invocable<Fn&, S*, C*>::value, "The function must take S* and C*");
        using R = typename std::decay<std::invoke_result_t<Fn&, S*, C*>>::type;
        static_assert(!std::is_same<R, bool>::value,
                      "Return void or an Ex_ code, not bool: true is Ex_Remove. Report results in the argument");
        static_assert(std::is_void<R>::value || std::is_same<R, ExCallbackRet>::value ||
                          std::is_integral<R>::value,
                      "Return void or an Ex_ code");
        if constexpr (std::is_pointer<Fn>::value || std::is_member_pointer<Fn>::value) {
            if (next == nullptr) {
                return {};
            }
        }
        return linkFunction(life, new Hold<Fn>(std::forward<F>(next)));
    }
    bool invoke(S* source, C* argument) { return ExGate::invoke(source, argument); }
};

#endif//__exlink_h__
