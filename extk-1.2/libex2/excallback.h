/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __excallback_h__
#define __excallback_h__

#include "extypes.h"

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

// Callback Info
//
struct ExCbInfo {
    uint32      type;
    uint32      subtype;
    ExMsg*      exmsg; // A pointer to a ExMsg structure that describes the exmsg
                       //   that caused this callback to be invoked.
    void*       data;  // A pointer to callback-specific data.

    ExCbInfo(uint32 t, uint32 s = 0, ExMsg* e = nullptr, void* d = nullptr) noexcept
        : type(t), subtype(s), exmsg(e), data(d) {}
    // Ex_CbTimer reserves data for the firing timer, even with a custom sender.
    // The pointer is borrowed. A copy of the event does not extend its lifetime.
    ExTimer* timer() const noexcept {
        return type == Ex_CbTimer ? static_cast<ExTimer*>(data) : nullptr;
    }
    // pointer
    ExCbInfo* set(uint32 t, uint32 s, ExMsg* e, void* d = nullptr) {
        type = t; subtype = s; exmsg = e; data = d;
        return this;
    }
    ExCbInfo* set(uint32 t, uint32 s) {
        type = t; subtype = s;
        return this;
    }
    ExCbInfo* set(uint32 t) {
        type = t;
        return this;
    }
    // reference
    ExCbInfo& operator () (uint32 t, uint32 s, ExMsg* e, void* d = nullptr) {
        type = t; subtype = s; exmsg = e; data = d;
        return *this;
    }
    ExCbInfo& operator () (uint32 t, uint32 s) {
        type = t; subtype = s;
        return *this;
    }
    ExCbInfo& operator () (uint32 t) {
        type = t;
        return *this;
    }
};

// Bytes == 0 is a copyable non-owning binding. The receiver must outlive
// every copy. Keep the actual pointer type through invocation and comparison.
template <typename Signature, size_t Bytes = 0>
class ExPolyFunc;

template <typename R, typename... Args>
class ExPolyFunc<R(Args...), 0> {
    struct Ops {
        R (*invoke)(const ExPolyFunc&, Args...);
        bool (*equal)(const ExPolyFunc&, const ExPolyFunc&) noexcept;
    };
    const Ops* ops = nullptr;
    void* receiver = nullptr;
    // MSVC may use a larger representation for virtual inheritance on x86.
#ifdef _MSC_VER
    unsigned char pointer[16]{};
#else
    unsigned char pointer[2 * sizeof(void*)]{};
#endif

    template <typename F>
    F load() const noexcept {
        F f;
        std::memcpy(&f, pointer, sizeof(f));
        return f;
    }
    template <typename F>
    static bool equal(const ExPolyFunc& a, const ExPolyFunc& b) noexcept {
        return a.load<F>() == b.load<F>();
    }
    template <typename A, typename F, typename... T>
    static R invoke(const ExPolyFunc& self, Args... args) {
        const F f = self.load<F>();
        return std::invoke(f, static_cast<A*>(self.receiver),
                           argument<T>(std::forward<Args>(args))...);
    }
    template <typename A, typename... T, typename F>
    void install(A* data, F f) noexcept {
        static_assert(sizeof(F) <= sizeof(pointer), "Unsupported function pointer size");
        static constexpr Ops table{&invoke<A, F, T...>, &equal<F>};
        if (f) {
            receiver = data;
            std::memcpy(pointer, &f, sizeof(f));
            ops = &table;
        }
    }

    template <typename, size_t> friend class ExPolyFunc;
    template <typename T, typename U>
    static decltype(auto) argument(U&& value) {
        // Only erased event/notification payloads recover their declared
        // pointer type. The owner must supply the matching object and cv type.
        if constexpr (std::is_same_v<std::decay_t<U>, const void*> && std::is_pointer_v<T>) {
            return static_cast<T>(const_cast<void*>(value));
        } else {
            return static_cast<T>(std::forward<U>(value));
        }
    }
public:
    using FuncPtr = R (*)(void*, Args...);
    static constexpr size_t capacity = 0;

    ExPolyFunc() noexcept = default;
    template <typename A, typename... T>
    ExPolyFunc(A* data, R (A::*f)(T...)) noexcept { install<A, T...>(data, f); }
    template <typename A, typename... T>
    ExPolyFunc(R (*f)(A*, T...), A* data) noexcept { install<A, T...>(data, f); }

    bool bound() const noexcept { return ops != nullptr; }
    operator bool() const noexcept { return bound(); }
    bool operator==(const ExPolyFunc& other) const noexcept {
        return ops == other.ops && receiver == other.receiver && (!ops || ops->equal(*this, other));
    }
    R operator()(Args... args) const {
        if (!ops) return R();
        return ops->invoke(*this, std::forward<Args>(args)...);
    }
};

// Fixed storage shared by plain bindings and owned captures. No heap fallback.
// reset() is rejected during construction, execution or destruction. A running
// capture must stay at its address until the outermost invocation returns.
template <size_t Bytes, typename R, typename... Args>
class ExPolyFunc<R(Args...), Bytes> {
    static_assert(Bytes > 0, "An inline target requires storage");
    using Method = ExPolyFunc<R(Args...)>;
    struct Guard {
        const ExPolyFunc& target;
        const bool saved;
        explicit Guard(const ExPolyFunc& target) noexcept : target(target), saved(target.busy) {
            target.busy = true;
        }
        ~Guard() noexcept { target.busy = saved; }
        Guard(const Guard&) = delete;
        Guard& operator=(const Guard&) = delete;
    };
    struct Buffer {
        alignas(std::max_align_t) unsigned char bytes[Bytes];
    };
    struct Ops {
        R (*invoke)(void*, Args...);
        void (*destroy)(void*) noexcept;
        void (*move)(void*, void*) noexcept;
        void (*copy)(void*, const void*) noexcept;
    };
    union {
        Method method;
        mutable Buffer buffer;
    };
    const Ops* ops = nullptr;
    // Only the owner accesses this byte. Keep producer-visible state separate.
    bool plain : 1;
    mutable bool busy : 1;

    template <typename F, typename... T>
    static constexpr bool fitsAs() noexcept {
        using Fn = std::decay_t<F>;
        if constexpr (!std::is_invocable_v<Fn&, T...>) {
            return false;
        } else {
            using Result = std::invoke_result_t<Fn&, T...>;
            return sizeof(Fn) <= Bytes && alignof(Fn) <= alignof(Buffer) &&
                std::is_constructible_v<Fn, F&&> && std::is_nothrow_destructible_v<Fn> &&
                (std::is_same_v<Result, R> || (std::is_same_v<R, uint32> &&
                 (std::is_void_v<Result> || std::is_same_v<Result, ExCallbackRet>)));
        }
    }
    template <typename Fn, typename... T>
    static R invoke(void* data, Args... args) {
        Fn& fn = *std::launder(static_cast<Fn*>(data));
        if constexpr (std::is_void_v<std::invoke_result_t<Fn&, T...>>) {
            std::invoke(fn, Method::template argument<T>(std::forward<Args>(args))...);
            return R();
        } else {
            return static_cast<R>(std::invoke(fn,
                Method::template argument<T>(std::forward<Args>(args))...));
        }
    }
    template <typename Fn>
    static void drop(void* data) noexcept {
        std::launder(static_cast<Fn*>(data))->~Fn();
    }
    template <typename Fn>
    static void relocate(void* dst, void* src) noexcept {
        ::new (dst) Fn(std::move(*std::launder(static_cast<Fn*>(src))));
        drop<Fn>(src);
    }
    template <typename... T, typename F>
    bool bindAs(F&& next) {
        static_assert(fitsAs<F, T...>(), "Check capture size, alignment, arguments and return type");
        using Fn = std::decay_t<F>;
        if (busy || ops || plain) return false;
        if constexpr (std::is_pointer_v<Fn> || std::is_member_pointer_v<Fn>) {
            if (next == nullptr) return false;
        }
        static constexpr Ops table{&invoke<Fn, T...>, &drop<Fn>, []() constexpr {
            if constexpr (std::is_nothrow_move_constructible_v<Fn>) return &relocate<Fn>;
            else return nullptr;
        }(), []() constexpr {
            if constexpr (std::is_trivially_copy_constructible_v<Fn> &&
                          std::is_nothrow_copy_constructible_v<Fn> &&
                          std::is_trivially_destructible_v<Fn>) {
                return +[](void* dst, const void* src) noexcept {
                    ::new (dst) Fn(*std::launder(static_cast<const Fn*>(src)));
                };
            } else return nullptr;
        }()};
        Guard guard(*this);
        ::new (static_cast<void*>(buffer.bytes)) Fn(std::forward<F>(next));
        ops = &table;
        return true;
    }
    friend struct ExCallback;
protected:
    // Only movable wrappers that require nothrow movement expose this operation.
    void moveFrom(ExPolyFunc& src) noexcept {
        if (this == &src) return;
        if (busy || src.busy || (src.ops && !src.ops->move)) std::abort();
        Guard from(src);
        (void)reset();
        Guard to(*this);
        if (src.plain) {
            ::new (&method) Method(src.method);
            plain = true;
            ::new (&src.buffer) Buffer;
            src.plain = false;
        } else if (src.ops) {
            const Ops* const table = std::exchange(src.ops, nullptr);
            table->move(buffer.bytes, src.buffer.bytes);
            ops = table;
        }
    }
public:
    static constexpr size_t capacity = Bytes;
    ExPolyFunc() noexcept : buffer{}, plain(false), busy(false) {}
    template <typename A, typename... T>
    ExPolyFunc(A* data, R (A::*f)(T...)) noexcept : method(data, f), plain(true), busy(false) {}
    template <typename A, typename... T>
    ExPolyFunc(R (*f)(A*, T...), A* data) noexcept : method(f, data), plain(true), busy(false) {}
    ExPolyFunc(const ExPolyFunc&) = delete;
    ExPolyFunc& operator=(const ExPolyFunc&) = delete;
    ~ExPolyFunc() noexcept {
        if (!reset()) {
            exassert(!busy);
            std::abort();
        }
    }
    template <typename F>
    static constexpr bool fits() noexcept { return fitsAs<F, Args...>(); }
    template <typename F>
    [[nodiscard]] bool bind(F&& next) & { return bindAs<Args...>(std::forward<F>(next)); }
    // Copy only an idle target into an empty object. A captured pointer
    // still borrows its pointee. Never copy the closure as raw bytes.
    [[nodiscard]] bool tryCopyFrom(const ExPolyFunc& src) noexcept {
        if (busy || plain || ops || src.busy || !src.bound()) return false;
        if (src.plain) {
            ::new (&method) Method(src.method);
            plain = true;
        } else {
            if (!src.ops->copy) return false;
            src.ops->copy(buffer.bytes, src.buffer.bytes);
            ops = src.ops;
        }
        return true;
    }
    [[nodiscard]] bool reset() noexcept {
        if (busy) return false;
        if (plain) {
            ::new (&buffer) Buffer;
            plain = false;
        } else if (ops) {
            Guard guard(*this);
            const Ops* const old = std::exchange(ops, nullptr);
            old->destroy(buffer.bytes);
        }
        return true;
    }
    bool bound() const noexcept { return plain ? method.bound() : ops != nullptr; }
    operator bool() const noexcept { return bound(); }
    bool operator==(const ExPolyFunc& other) const noexcept {
        return plain && other.plain ? method == other.method : this == &other;
    }
    R operator()(Args... args) const {
        if (plain) return method(std::forward<Args>(args)...);
        if (!ops) return R();
        Guard guard(*this);
        return ops->invoke(buffer.bytes, std::forward<Args>(args)...);
    }
};

class ExGate;

// The owner keeps the receiver and any referenced data alive. A node has one
// stable address and at most one list registration. Finish all active calls
// before destroying an inline capture. Destroying its owner during construction,
// invocation or destruction is fatal. Use all bindings on the same thread.
struct ExCallback : private ExPolyFunc<uint32(const void*, const void*), 4 * sizeof(void*)> {
private:
    using Target = ExPolyFunc<uint32(const void*, const void*), 4 * sizeof(void*)>;
    using Method = Target::Method;
public:
    template <size_t BucketCount = 1> class List;
    using FuncPtr = Method::FuncPtr;
    using Target::capacity;
    using Target::bound;
    using Target::operator bool;
    // A direct call is synchronous. Pass the exact source and argument types
    // expected by the current binding. An empty target returns Ex_Continue.
    // No list traversal, automatic removal, or watch dispatch is performed.
    // The caller decides which result flags to propagate. Avoid call cycles.
    using Target::operator();

private:
    friend class ExGate;
    friend class ExCallbackPoolBase;
    void warnReuse(const char* operation, const char* reason) noexcept;
    bool pendingConflict(const char* operation) noexcept {
        if (!pendingRemoval()) return false;
        warnReuse(operation, "pending-removal");
        return true;
    }
    bool canRebind() noexcept;
    bool replaceMethod(const Method& next) noexcept;
    const Method* plainMethod() const noexcept { return plain ? &method : nullptr; }
    uint8 prio = 0;
    uint8 flags = 0;
    // Published with the owner, immutable until reset. Producers must never
    // inspect the callable storage while the destination may rebind it.
    friend class ExWatch;
    bool watchReady = Target::bound();
    uint32 type = 0;
    mutable ExGate* gates = nullptr;
    class ListBase;
    ListBase* owner = nullptr;
    // Address of the bucket head or the preceding node's next pointer.
    ExCallback** prevLink = nullptr;
    ExCallback* next = nullptr;

public:
    ExCallback() noexcept = default;
    template <typename A, typename B, typename C>
    ExCallback(A* d, uint32 (A::*f)(B*, C*)) noexcept : Target(d, f) {}
    template <typename A, typename B, typename C>
    ExCallback(uint32 (*f)(A*, B*, C*), A* d) noexcept : Target(f, d) {}
    ~ExCallback() noexcept;
    ExCallback(const ExCallback&) = delete;
    ExCallback& operator=(const ExCallback&) = delete;
    ExCallback(ExCallback&&) = delete;
    ExCallback& operator=(ExCallback&&) = delete;

    template <typename S, typename C, typename F>
    static constexpr bool fits() noexcept { return Target::fitsAs<F, S*, C*>(); }
    // S and C must match the actual source and argument, including const.
    template <typename S, typename C, typename F>
    [[nodiscard]] bool bind(F&& next) & {
        if (pendingConflict("bind") || !Target::bindAs<S*, C*>(std::forward<F>(next))) return false;
        watchReady = true;
        return true;
    }

    // Replace only the target on the owner thread. A running plain function
    // keeps its original arguments. The next call (even nested) sees the new
    // target. Ex_Remove still removes this registration. Keep the sender/info
    // types compatible. Never replace a running or borrowed inline capture.
    template <typename A, typename B, typename C>
    [[nodiscard]] bool rebind(A* d, uint32 (A::*f)(B*, C*)) noexcept {
        return d && f && replaceMethod(Method(d, f));
    }
    template <typename A, typename B, typename C>
    [[nodiscard]] bool rebind(uint32 (*f)(A*, B*, C*), A* d) noexcept {
        return f && replaceMethod(Method(f, d));
    }
    template <typename S, typename C, typename F>
    [[nodiscard]] bool rebind(F&& next) & noexcept {
        using Fn = std::decay_t<F>;
        static_assert(std::is_nothrow_constructible_v<Fn, F&&>,
                      "Replacement capture construction must not throw");
        if (!canRebind()) return false;
        if constexpr (std::is_pointer_v<Fn> || std::is_member_pointer_v<Fn>) {
            if (next == nullptr) return false;
        }
        // Validate before destroying the previous target. No throwing work
        // remains, and bindAs guards construction against recursive changes.
        if (!Target::reset()) return false;
        return Target::bindAs<S*, C*>(std::forward<F>(next));
    }

    [[nodiscard]] bool tryCopyFrom(const ExCallback& src) noexcept {
        if (pendingConflict("tryCopyFrom")) return false;
        if (owner || gates || !Target::tryCopyFrom(src)) return false;
        watchReady = true;
        return true;
    }

    // A pending removal still occupies its list until outermost return.
    // Reuse only after registered() becomes false.
    bool registered() const noexcept { return owner != nullptr; }
    bool pendingRemoval() const noexcept;

    // unbind() removes just the list entry. reset() releases the callable
    // only after deferred removal, all gate/timer borrows and calls have ended.
    bool unbind() noexcept;
    [[nodiscard]] bool reset() noexcept;
    bool operator==(const ExCallback& other) const noexcept {
        return Target::operator==(other);
    }
};

struct ExDrawFunc : private ExPolyFunc<void(ExCanvas*, const ExWgtRes*, const ExRegion*), 4 * sizeof(void*)> {
private:
    using Target = ExPolyFunc<void(ExCanvas*, const ExWgtRes*, const ExRegion*), 4 * sizeof(void*)>;
    template <typename B, typename C, typename D>
    static constexpr void check() noexcept {
        static_assert(std::is_base_of_v<ExCanvas, B>, "Expected a canvas");
        static_assert(std::is_same_v<C, const ExWgtRes>, "Expected const widget resources");
        static_assert(std::is_base_of_v<ExRegion, D> && std::is_const_v<D>, "Expected a const region");
    }
public:
    using Target::capacity;
    using Target::bound;
    using Target::reset;
    using Target::operator bool;
    using Target::operator();
    ExDrawFunc() noexcept = default;
    template <typename A, typename B, typename C, typename D>
    ExDrawFunc(A* d, void (A::*f)(B*, C*, D*)) noexcept : Target(d, f) { check<B, C, D>(); }
    template <typename A, typename B, typename C, typename D>
    ExDrawFunc(void (*f)(A*, B*, C*, D*), A* d) noexcept : Target(f, d) { check<B, C, D>(); }
    ExDrawFunc(ExDrawFunc&& src) noexcept { moveFrom(src); }
    ExDrawFunc& operator=(ExDrawFunc&& src) noexcept {
        moveFrom(src);
        return *this;
    }
    [[nodiscard]] bool tryCopyFrom(const ExDrawFunc& src) noexcept {
        return Target::tryCopyFrom(src);
    }
    bool operator==(const ExDrawFunc& other) const noexcept {
        return Target::operator==(other);
    }
    template <typename F>
    static constexpr bool fits() noexcept {
        return std::is_nothrow_move_constructible_v<std::decay_t<F>> && Target::fits<F>();
    }
    template <typename F>
    [[nodiscard]] bool bind(F&& next) & {
        static_assert(fits<F>(), "Drawing captures must support nothrow movement");
        return Target::bind(std::forward<F>(next));
    }
};

struct ExFlushFunc : public ExPolyFunc<void(ExWindow*, const ExRegion*)> {
    ExFlushFunc() noexcept = default;
    template <typename A, typename W>
    ExFlushFunc(A* d, void (A::*f)(W*, const ExRegion*)) noexcept : ExPolyFunc(d, f) {}
    template <typename A, typename W>
    ExFlushFunc(void (*f)(A*, W*, const ExRegion*), A* d) noexcept : ExPolyFunc(f, d) {}
};

// One dispatch stack per list, including recursive calls to other buckets.
// A node can detach itself without knowing the number of buckets.
class ExCallback::ListBase {
    friend struct ::ExCallback;
protected:
    enum Flags : uint8 {
        fRemoved = 1 << 0,
        fHoldOff = 1 << 1,
        fOwned = 1 << 2,
        fPooled = 1 << 3,
        fWarned = 1 << 4,
    };
    struct Frame {
        Frame* outer;
        ExCallback* current;
        ExCallback* next;
    };
    struct Owned final : ExCallback {
        std::shared_ptr<void> binding;
        template <typename A, typename B>
        Owned(A a, B b, std::shared_ptr<void> binding) noexcept
            : ExCallback(a, b), binding(std::move(binding)) {}
    };
    Frame* active = nullptr;
    size_t count = 0;
    bool changed = false;

    void insert(ExCallback*& head, ExCallback& cb, uint32 type, uint8 prio, uint8 flags) noexcept;
    void detach(ExCallback& cb) noexcept;
    bool remove(ExCallback& cb) noexcept;
    void finish(ExCallback* head) noexcept;
    uint32 dispatch(Frame& frame, ExWatch* watch, uint32 type, const void* object, const void* info);

    template <typename Match>
    size_t removeMatching(ExCallback* cb, Match matches, bool all) noexcept {
        size_t removed = 0;
        while (cb) {
            ExCallback* const next = cb->next;
            if (!(cb->flags & fRemoved) && matches(*cb)) {
                remove(*cb);
                ++removed;
                if (!all) break;
            }
            cb = next;
        }
        return removed;
    }
};

inline bool ExCallback::pendingRemoval() const noexcept {
    return owner && (flags & ListBase::fRemoved);
}

// One owner thread per pool. Construct before use and keep the pool alive
// until all handles and active calls are finished. No heap fallback.
// An attached watch reports warnings before sleeping. Without a watch,
// threshold crossings are reported synchronously.
class ExCallbackPoolBase {
    friend class ExWatch;
    friend class ExCallback::ListBase;
    template <size_t> friend class ExCallback::List;
    template <typename, size_t> friend class ExCallbackPool;

    struct Slot final : ExCallback {
        ExCallbackPoolBase* pool = nullptr;
        uint64 generation = 0;
    };

public:
    // A handle borrows its pool. Copies refer to the same registration.
    // Reuse of a slot cannot make an old handle refer to a new registration.
    class Handle {
        friend class ExCallbackPoolBase;
        template <size_t> friend class ExCallback::List;
        Slot* slot = nullptr;
        uint64 generation = 0;
        explicit Handle(Slot* s) noexcept : slot(s), generation(s->generation) {}
    public:
        Handle() noexcept = default;
        explicit operator bool() const noexcept {
            return slot && slot->generation == generation;
        }
        bool unbind() const noexcept { return *this && slot->unbind(); }
        template <typename A, typename B, typename C>
        [[nodiscard]] bool rebind(A* d, uint32 (A::*f)(B*, C*)) const noexcept {
            return *this && slot->rebind(d, f);
        }
        template <typename A, typename B, typename C>
        [[nodiscard]] bool rebind(uint32 (*f)(A*, B*, C*), A* d) const noexcept {
            return *this && slot->rebind(f, d);
        }
        template <typename S, typename C, typename F>
        [[nodiscard]] bool rebind(F&& next) const noexcept {
            // A pool slot must not run user constructors or destructors
            // while its generation and free-list membership can change.
            using Fn = std::decay_t<F>;
            static_assert(std::is_trivially_constructible_v<Fn, F&&> &&
                          std::is_trivially_copy_constructible_v<Fn> &&
                          std::is_trivially_destructible_v<Fn>,
                          "Pool replacements require a trivial capture");
            return *this && slot->template rebind<S, C>(std::forward<F>(next));
        }
    };

    struct Stats {
        size_t capacity;
        size_t used;
        size_t peak;
        uint64 failures;
        uint64 warnings;
    };
    ExCallbackPoolBase(const ExCallbackPoolBase&) = delete;
    ExCallbackPoolBase& operator=(const ExCallbackPoolBase&) = delete;
    Stats stats() const noexcept { return usage; }
    size_t available() const noexcept { return usage.capacity - usage.used; }
    void flushWarnings() noexcept;

private:
    Stats usage;
    ExCallback* freeHead = nullptr;
    ExWatch* watch = nullptr;
    ExCallbackPoolBase* nextPool = nullptr;
    uint64 serial = 0;
    size_t pending = 0;
    bool armed = true;
    char label[32]{};

    ExCallbackPoolBase(size_t capacity, const char* name, ExWatch* owner) noexcept;
    ~ExCallbackPoolBase() noexcept;
    void initialize(Slot* storage) noexcept;
    void shutdown(Slot* storage) noexcept;
    Slot* acquire(const ExCallback& source) noexcept;
    static void release(ExCallback& node) noexcept;
};

using ExCallbackHandle = ExCallbackPoolBase::Handle;

template <typename T, size_t Capacity = 256>
class ExCallbackPool;

template <size_t Capacity>
class ExCallbackPool<ExCallback, Capacity> final : public ExCallbackPoolBase {
    static_assert(Capacity > 0, "A callback pool requires at least one slot");
    Slot slots[Capacity];
public:
    static constexpr size_t capacity = Capacity;
    explicit ExCallbackPool(const char* name = "callback") noexcept
        : ExCallbackPoolBase(Capacity, name, nullptr) { initialize(slots); }
    explicit ExCallbackPool(ExWatch& owner, const char* name = "callback") noexcept
        : ExCallbackPoolBase(Capacity, name, &owner) { initialize(slots); }
    ~ExCallbackPool() noexcept { shutdown(slots); }
};

// Roll back a group of registrations unless every add succeeds and the
// caller commits. Do not dispatch events between add() and commit().
template <size_t Capacity>
class ExCallbackBatch final {
    static_assert(Capacity > 0, "A callback batch requires at least one handle");
    ExCallbackHandle handles[Capacity];
    size_t count = 0;
    bool failed = false;
    void rollback() noexcept {
        while (count) handles[--count].unbind();
    }
public:
    ExCallbackBatch() noexcept = default;
    ~ExCallbackBatch() noexcept { rollback(); }
    ExCallbackBatch(const ExCallbackBatch&) = delete;
    ExCallbackBatch& operator=(const ExCallbackBatch&) = delete;
    [[nodiscard]] bool add(ExCallbackHandle handle) noexcept {
        if (failed || !handle || count == Capacity) {
            handle.unbind();
            rollback();
            failed = true;
            return false;
        }
        handles[count++] = handle;
        return true;
    }
    [[nodiscard]] bool commit() noexcept {
        if (failed) return false;
        count = 0;
        return true;
    }
};

// Each sender owns its heads. Bucket selection uses the registration type,
// not the event subtype carried by the payload. Collisions compare full types.
template <size_t BucketCount>
class ExCallback::List : private ListBase {
    static_assert(BucketCount && !(BucketCount & (BucketCount - 1)),
                  "BucketCount must be a nonzero power of two");
    ExCallback* heads[BucketCount]{};

    ExCallback*& bucket(uint32 type) noexcept {
        return heads[type & (BucketCount - 1)];
    }

    // The outermost invocation commits changes across all buckets, including
    // those that were never invoked. The guard also runs on exception exit.
    struct Invocation final : Frame {
        List& list;
        Invocation(List& list, ExCallback* first) noexcept
            : Frame{list.active, nullptr, first}, list(list) {
            list.active = this;
        }
        ~Invocation() noexcept {
            list.active = outer;
            if (!outer && list.changed) {
                list.changed = false;
                for (ExCallback* head : list.heads) list.finish(head);
            }
        }
        Invocation(const Invocation&) = delete;
        Invocation& operator=(const Invocation&) = delete;
    };
public:
    List() noexcept = default;
    ~List() noexcept {
        exassert(!active);
        for (ExCallback*& head : heads) {
            while (head) detach(*head);
        }
    }
    List(const List&) = delete;
    List& operator=(const List&) = delete;
    size_t size() const noexcept { return count; }
    bool empty() const noexcept { return count == 0; }

    // The owner-supplied path never allocates. Legacy overloads use emplace.
    bool add(ExCallback& cb, uint32 type, uint8 prio) noexcept {
        if (cb.owner) {
            cb.pendingConflict("add");
            return false;
        }
        if (!cb) return false;
        insert(bucket(type), cb, type, prio, 0);
        return true;
    }
    [[nodiscard]] ExCallbackHandle tryAddCopy(ExCallbackPoolBase& pool, const ExCallback& src,
                                              uint32 type, uint8 prio = 5U) noexcept {
        auto* const slot = pool.acquire(src);
        if (!slot) return {};
        insert(bucket(type), *slot, type, prio, fPooled);
        return ExCallbackHandle(slot);
    }
    template <typename A, typename B>
    void emplace(A a, B b, uint32 type, uint8 prio, std::shared_ptr<void> binding = {}) {
        auto* const cb = new Owned(a, b, std::move(binding));
        insert(bucket(type), *cb, type, prio, fOwned);
    }
    bool remove(uint32 type, uint8 prio) noexcept {
        return removeMatching(bucket(type), [type, prio](const ExCallback& cb) {
            return cb.type == type && cb.prio == prio;
        }, false) != 0;
    }
    bool remove(uint32 type, const ExCallback& key) noexcept {
        // Legacy lookup by target. Use cb.unbind() for exact identity.
        return removeMatching(bucket(type), [type, &key](const ExCallback& cb) {
            return cb.type == type && cb == key;
        }, false) != 0;
    }
    size_t removeAll() noexcept {
        size_t removed = 0;
        for (ExCallback* head : heads) {
            removed += removeMatching(head, [](const ExCallback&) { return true; }, true);
        }
        return removed;
    }
    size_t removeAll(uint32 type) noexcept {
        return removeMatching(bucket(type), [type](const ExCallback& cb) {
            return cb.type == type;
        }, true);
    }
    void unbind(const void* binding) noexcept {
        // A null key drops all managed registrations when the sender dies.
        for (ExCallback* head : heads) {
            const size_t removed = removeMatching(head, [binding](const ExCallback& cb) {
                if (!(cb.flags & fOwned)) return false;
                const auto& link = static_cast<const Owned&>(cb).binding;
                return link && (!binding || link.get() == binding);
            }, !binding);
            if (binding && removed) break;
        }
    }
    uint32 invoke(ExWatch* watch, uint32 type, const void* object, const void* info) {
        ExCallback* const first = bucket(type);
        if (!first) return Ex_Continue;
        Invocation frame(*this, first);
        return dispatch(frame, watch, type, object, info);
    }
};

class ExCallbackList {
    ExCallback::List<1> cblist;
public:
    ExCallbackList() noexcept = default;
    ExCallbackList(const ExCallbackList&) = delete;
    ExCallbackList& operator=(const ExCallbackList&) = delete;

    [[nodiscard]] ExCallbackHandle tryAddCopy(ExCallbackPoolBase& pool, const ExCallback& src,
                                              uint8 prio = 5U) noexcept {
        return cblist.tryAddCopy(pool, src, 0, prio);
    }
    bool add(ExCallback&&, uint8 prio = 5U) = delete;
    bool add(ExCallback& cb, uint8 prio = 5U) noexcept {
        return cblist.add(cb, 0, prio);
    }
    template <typename A, typename B, typename C>
    void add(uint32 (*f)(A*, B*, C*), A* d, uint8 prio = 5U) {
        cblist.emplace(f, d, 0, prio);
    }
    template <typename A, typename B, typename C>
    void add(A* d, uint32 (A::*f)(B*, C*), uint8 prio = 5U) {
        cblist.emplace(d, f, 0, prio);
    }
    void remove(const ExCallback& cb) {
        cblist.remove(0, cb);
    }
    template <typename B, typename C>
    uint32 invoke(B* object, C* cbinfo) {
        return cblist.invoke(nullptr, 0, object, cbinfo);
    }
    size_t size() const { return cblist.size(); }
};

class ExListenerList {
    ExCallback::List<4> cblist;
public:
    ExListenerList() noexcept = default;
    ExListenerList(const ExListenerList&) = delete;
    ExListenerList& operator=(const ExListenerList&) = delete;

    [[nodiscard]] ExCallbackHandle tryAddCopy(ExCallbackPoolBase& pool, const ExCallback& src,
                                              uint32 type, uint8 prio = 5U) noexcept {
        return cblist.tryAddCopy(pool, src, type, prio);
    }
    bool add(ExCallback&&, uint32 type, uint8 prio = 5U) = delete;
    bool add(ExCallback& cb, uint32 type, uint8 prio = 5U) noexcept {
        return cblist.add(cb, type, prio);
    }
    template <typename A, typename B, typename C>
    void add(uint32 (*f)(A*, B*, C*), A* d, uint32 type, uint8 prio = 5U) {
        static_assert(std::is_base_of<ExObject, B>::value, "B must be derived from ExObject");
        static_assert(std::is_base_of<ExCbInfo, C>::value, "C must be derived from ExCbInfo");
        cblist.emplace(f, d, type, prio);
    }
    template <typename A, typename B, typename C>
    void add(A* d, uint32 (A::*f)(B*, C*), uint32 type, uint8 prio = 5U) {
        static_assert(std::is_base_of<ExObject, B>::value, "B must be derived from ExObject");
        static_assert(std::is_base_of<ExCbInfo, C>::value, "C must be derived from ExCbInfo");
        cblist.emplace(d, f, type, prio);
    }
    size_t remove() { return cblist.removeAll(); }
    size_t remove(uint32 type) { return cblist.removeAll(type); }
    bool remove(uint32 type, uint8 prio) { return cblist.remove(type, prio); }
    bool remove(uint32 type, const ExCallback& cb) { return cblist.remove(type, cb); }
    template <typename B, typename C>
    uint32 invoke(uint32 type, B* object, C* cbinfo) {
        static_assert(std::is_base_of<ExObject, B>::value, "B must be derived from ExObject");
        static_assert(std::is_base_of<ExCbInfo, C>::value, "C must be derived from ExCbInfo");
        return cblist.invoke(nullptr, type, object, cbinfo);
    }
    size_t size() const { return cblist.size(); }
};

#endif//__excallback_h__
