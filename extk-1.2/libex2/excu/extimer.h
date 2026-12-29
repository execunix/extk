/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __extimer_h__
#define __extimer_h__

#include "exlink.h"
#include "excallback.h"
#include "exobject.h"
#include "exwatch.h"

// class ExWatch;
// extern ExWatch* exWatchLast;

// class ExTimer
//
class ExTimer : public ExObject {
protected:
    ExWatch*    watch;
    uint64      value;          // absolute deadline in microseconds
    uint64      repeat;         // repeat period in microseconds
private:
    // Intrusive deadline tree. A root has no parent but is still active.
    ExTimer* dueParent = nullptr;
    ExTimer* dueChild[2] = {}; // left, right
    enum DueState : uint8 { Detached, Red, Black } dueState = Detached;
    bool keepPhase = false; // microsecond schedules skip to the next original period
    enum class Start { Milliseconds, Microseconds, Absolute };
    bool schedule(Start mode, uint64 first, uint64 period);
    struct Invocation;
    Invocation* invocation = nullptr;
    // The callback, linked without a lifetime by init() or bound to the
    // receiver's by initBound(). The gate guards calls; Ex_Remove from the
    // callback means "do not repeat" and leaves the link in place.
    ExGate gate;
    void cancelInvocation() noexcept;
    void bind(ExWatch* watch, const ExWeakLife& life, const ExCallback& callback);
    static void drop(void* context, const ExLink::Node* node) noexcept;
    // For ExWatch::TimerSet: false if the callback destroyed the timer.
    bool dispatch(const void* source, ExCbInfo* info, uint32& result) {
        return gate.dispatch(source, info, result);
    }
public:
    const void* object;         // Pass the object linked to the timer
    union {                     // Storing arbitrary user data : 32 bytes
        mutable uint64 u64[4];
        mutable uint32 u32[8];
        mutable void*  ptr[4];
    } /*userdata*/;
    // usage: Type* t = timer->userdata_of<Type>();
    template <typename T> T& userdata_of() const { T* t = (T*)u64; return *t; }
public:
    ~ExTimer() noexcept override;
    explicit ExTimer() noexcept : ExObject()
        , watch(nullptr), value(0UL), repeat(0UL)
        , object(nullptr), u64 { 0ull, } {}
    // The timer set and receiver binding both retain this object's address.
    ExTimer(const ExTimer&) = delete;
    ExTimer& operator=(const ExTimer&) = delete;
    ExTimer(ExTimer&&) = delete;
    ExTimer& operator=(ExTimer&&) = delete;
public:
    void fini();
    // Type-erased entry point. Match the callback's sender type exactly.
    // Prefer init() for functions and member functions.
    void setup(ExWatch* watch, const ExCallback& callback, const void* object = nullptr) {
        fini();
        this->watch = (watch != nullptr) ? watch : exWatchLast;
        (void)gate.linkUnbound(callback, this);
        this->object = object;
    }
public:
    void init(ExWatch* watch, uint32(*f)(void*, ExWidget*, ExCbInfo*), void* d, ExWidget* widget) { // lambda
        setupObject(watch, ExCallback(f, d), widget);
    }
    void init(ExWatch* watch, uint32(*f)(void*, ExTimer*, ExCbInfo*), void* d) { // lambda
        setup(watch, ExCallback(f, d), nullptr);
    }
private:
    // TimerSet constructs an ExCbInfo. Without an explicit sender it can
    // supply only this timer or its ExObject base, never a widget.
    template <typename B, typename C>
    using SelfInit = std::enable_if_t<
        (std::is_same_v<std::remove_const_t<B>, ExTimer> ||
         std::is_same_v<std::remove_const_t<B>, ExObject>) &&
        std::is_same_v<std::remove_const_t<C>, ExCbInfo>>;
    template <typename B, typename C>
    using SenderPtr = std::enable_if_t<std::is_same_v<std::remove_const_t<C>, ExCbInfo>, B*>;

    template <typename B>
    void setupSelf(ExWatch* watch, const ExCallback& callback) {
        if constexpr (std::is_same_v<std::remove_const_t<B>, ExObject>)
            setup(watch, callback, static_cast<ExObject*>(this));
        else
            setup(watch, callback);
    }
    void setupObject(ExWatch* watch, const ExCallback& callback, const void* obj) {
        if (obj)
            setup(watch, callback, obj);
        else
            fini();
    }
public:
    template <typename A, typename B, typename C>
    SelfInit<B, C> init(ExWatch* watch, uint32 (*f)(A*, B*, C*), A* d) {
        setupSelf<B>(watch, ExCallback(f, d));
    }
    template <typename A, typename B, typename C>
    SelfInit<B, C> init(ExWatch* watch, A* d, uint32 (A::*f)(B*, C*)) {
        setupSelf<B>(watch, ExCallback(d, f));
    }
    // Deduce B from the callback alone. Convert the borrowed sender to B*
    // before type erasure. A null sender cancels the old registration.
    // Call fini() before releasing the sender or receiver.
    template <typename A, typename B, typename C>
    void init(ExWatch* watch, uint32 (*f)(A*, B*, C*), A* d, SenderPtr<B, C> obj) {
        setupObject(watch, ExCallback(f, d), obj);
    }
    template <typename A, typename B, typename C>
    void init(ExWatch* watch, A* d, uint32 (A::*f)(B*, C*), SenderPtr<B, C> obj) {
        setupObject(watch, ExCallback(d, f), obj);
    }
    // Bound callbacks and receiver invalidation run on the same watch.
    // Destroying a receiver also cancels any future repeats of its timer.
    template <typename A, typename B, typename C>
    void initBound(ExWatch* watch, A* receiver, uint32(A::*method)(B*, C*)) {
        initBound(watch, receiver ? receiver->lifetime() : ExWeakLife{}, receiver, method);
    }
    template <typename A, typename B, typename C>
    void initBound(ExWatch* watch, const ExWeakLife& life, A* receiver,
                   uint32(A::*method)(B*, C*)) {
        static_assert(std::is_same<typename std::remove_const<B>::type, ExTimer>::value,
                      "A bound timer callback receives an ExTimer");
        static_assert(std::is_same_v<std::remove_const_t<C>, ExCbInfo>,
                      "A bound timer callback receives an ExCbInfo");
        if (!receiver || !method) {
            fini();
            return;
        }
        bind(watch, life, ExCallback(receiver, method));
    }
    bool isActive() const noexcept { return dueState != Detached; }
    void stop(); // also cancels the pending repeat when called in its callback
    // Delays are in milliseconds. A zero repeat schedules one invocation.
    void start(uint32 initial, uint32 repeat = 0U);
    // Use the monotonic ExGetTickCount() clock, without millisecond rounding.
    // Relative delays, periods and distances from now must be < 2^62 us.
    // A rejected request leaves the current schedule intact.
    bool startUs(uint64 initial, uint64 repeat = 0U);
    bool startAt(uint64 deadline, uint64 repeat = 0U);
    uint64 tick() const { return watch->getTick(); }
    operator uint64 () const { return value; }
protected:
    friend class ExWatch;
public:
    Ex_DECLARE_TYPEINFO(ExTimer, ExObject);
};

/**
ExTimer
    ExWatch links each active timer directly into its deadline queue.
    The caller owns the timer. A member, local or static object is valid
    if it stays at a fixed address for the entire scheduled lifetime.
    If allocated dynamically, allocate it during initialization and reuse it.

    init() selects the callback and watch. Without an explicit sender the
    callback receives the timer as ExTimer* or ExObject*. A widget callback
    requires a compatible widget pointer. Passing a null sender explicitly
    calls fini(). For Ex_CbTimer, info->timer() returns the firing timer
    regardless of the sender. For other events it returns nullptr.

    Use setup() for an existing ExCallback and match its sender type exactly.
    Use initBound() for an ExTimer* callback that should be disconnected
    when the receiver's lifetime expires. With init() or setup(), call fini()
    before releasing the receiver, sender or watch.
*/

/**
Usage 1: Run a member timer three times at one-second intervals.
    struct Counter {
        ExTimer timer;
        uint32 onTick(ExTimer* source, ExCbInfo*) {
            return ++source->u32[0] < 3U ? Ex_Continue : Ex_Remove;
        }
        void begin(ExWatch* watch) {
            timer.u32[0] = 0U;
            timer.init(watch, this, &Counter::onTick);
            timer.start(1000U, 1000U);
        }
    };

Usage 2: Schedule one redraw on the Main Watch.
    struct Refresh {
        ExTimer timer;
        uint32 onEvent(ExWidget* widget, ExCbInfo* info) {
            if (info->timer() == &timer)
                widget->damage();
            return Ex_Continue;
        }
        void schedule(ExWidget& widget) {
            timer.init(exWatchDisp, this, &Refresh::onEvent, &widget);
            timer.start(50U);
        }
    };
*/

/**
ExTimer::start(initial, repeat)
    initial is the delay in milliseconds before the first call.
    repeat is the interval in milliseconds between calls. Zero (the default)
    schedules a single call. Calling start() again replaces the schedule.

    stop() cancels the schedule and keeps the callback for reuse. Returning
    Ex_Break or Ex_Remove suppresses automatic repetition without deleting
    the timer. An explicit restart inside the callback takes precedence.
    Ex_Halt requests shutdown of the entire watch.
    fini() also releases the binding. Initialize again before calling start().
*/

#endif//__extimer_h__
