/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#ifndef __exwatch_h__
#define __exwatch_h__

#include "excallback.h"
#include "exthread.h"
#ifndef EX_CORE_ONLY
#include "exmodal.h"
#include <mutex>
#endif
#include <atomic>
#include <memory>
#include <type_traits>
#ifdef __linux__
#include <sys/poll.h>
#include <sys/epoll.h>
#endif // __linux__

#ifdef __linux__
//#define IOMUX_PPOLL
#if defined(__GLIBC_PREREQ) && !defined(IOMUX_TIMERFD) && !defined(IOMUX_EPOLL2)
  #if __GLIBC_PREREQ(2, 35)
  #define IOMUX_EPOLL2
  #endif
#endif
#endif // __linux__

class ExTimer;

// Watch thread hook proc
//
struct ExHookProc : public ExPolyFunc<uint32(uint32)> {
    ExHookProc() noexcept = default;
    template <typename A>
    ExHookProc(A* d, uint32 (A::*f)(uint32)) noexcept : ExPolyFunc(d, f) {}
    template <typename A>
    ExHookProc(uint32 (*f)(A*, uint32), A* d) noexcept : ExPolyFunc(f, d) {}
    enum : uint32 {
        Startup,
        Process,
        Cleanup,
    };
};

// Watch thread
//
class ExWatch : public ExThread {
    friend class ExCallbackPoolBase;
    ExCallbackPoolBase* callbackPools = nullptr;
    bool callbackWarningPending = false;
    void detachCallbackPools() noexcept;
    // Only copy the address. The callback and its payload must outlive all
    // queued and running calls and I/O registrations. Do not reset, destroy
    // or share a capture across destination threads until they are drained.
    // Only the destination may rebind, keeping the same argument types.
    static const ExCallback* watchTarget(ExCallback& cb) noexcept {
        return cb.watchReady ? &cb : nullptr;
    }
protected:
    // Intrusive red-black tree. Cache both ends for polling and ordered bursts.
    class TimerSet {
        ExTimer* root = nullptr;
        ExTimer* head = nullptr;
        ExTimer* tail = nullptr;
        static bool isRed(const ExTimer* node) noexcept;
        void replace(ExTimer* node, ExTimer* replacement) noexcept;
        void rotate(ExTimer* node, bool raiseRight) noexcept;
        void insert(ExTimer* timer) noexcept;
        void fixRemoval(ExTimer* node, ExTimer* parent) noexcept;
    public:
        TimerSet() noexcept = default;
        TimerSet(const TimerSet&) = delete;
        TimerSet& operator=(const TimerSet&) = delete;
        bool empty() const noexcept { return head == nullptr; }
        void fini() noexcept;
        void remove(ExTimer* timer) noexcept;
        void active(ExTimer* timer);
        int64 waitAt(uint64 now) const noexcept;
        int64 invoke(uint64 tick_count, size_t budget = static_cast<size_t>(-1));
    };
    // IomuxMap
    struct Iomux {
        const ExCallback* notify;
        ExIoFd          mux_fd;
        epoll_event     arg_ev;
        Iomux(ExIoFd mux_fd) noexcept : notify(), mux_fd(mux_fd), arg_ev{} {}
    };
    class IomuxMap {
        friend class ExWatch;
    protected:
        ExWatch*        watch;
        bool install(ExIoFd fd, uint32 events, const ExCallback* notify, bool replace);
#ifdef WIN32
        static constexpr DWORD Limit = MAXIMUM_WAIT_OBJECTS;
        struct Slot : Iomux {
            uint64 generation = 0;
            bool ready = false;
            Slot() noexcept : Iomux(nullptr) {}
        };
        DWORD capacity = 0;
        uint64 serial = 0;
        // The watch mutex protects waiting and the slots. The waiter drops
        // snapshot before reacquiring the watch mutex so ioDel can retire
        // the old handle while still holding the watch mutex.
        bool waiting = false;
        SRWLOCK snapshot = SRWLOCK_INIT;
        Slot* findSlot(ExIoFd fd) const noexcept;
        void waitReady(int64 waittick);
#else // __linux__
        // The index table, hash buckets and ready links share one allocation.
        static constexpr uint32 Nil = ~uint32(0);
        struct Slot : Iomux {
            uint32 bucket = Nil;
            uint32 next = Nil; // either hash chain or free list
            uint32 readyPrev = Nil;
            uint32 readyNext = Nil;
            uint32 pending = 0U;
            Slot() noexcept : Iomux(-1) {}
        };
        uint32 serial = 0U;
        uint32 available = Nil;
        uint32 head = Nil;
        uint32 tail = Nil;
        uint32 indexOf(ExIoFd fd) const noexcept;
        void enqueue(uint32 index, uint32 events) noexcept;
        void unlinkReady(uint32 index) noexcept;
        bool directWait = true;
        #if defined(IOMUX_PPOLL)
        int32           dirty;
        pollfd*         fds;
        #else // !IOMUX_PPOLL
        int32           tm_fd;  // timer fd
        int32           ep_fd;  // epoll fd
        epoll_event*    evrepo;
        #endif // IOMUX_PPOLL
        size_t          max_fds;
#endif
        Slot* slots = nullptr;
        bool borrowed = false;
        struct Buffers {
            Slot* slots;
#ifndef WIN32
#ifdef IOMUX_PPOLL
            using Event = pollfd;
#else
            using Event = epoll_event;
#endif
            Event* events;
#endif
        };
    public:
        ~IomuxMap() noexcept {
            fini();
        }
#ifdef WIN32
        explicit IomuxMap(ExWatch* watch) noexcept : watch(watch) {}
#else // __linux__
        #if defined(IOMUX_PPOLL)
        IomuxMap(ExWatch* watch) noexcept
            : watch(watch), dirty(0), fds(nullptr), max_fds(0U) {
        }
        #else // !IOMUX_PPOLL
        IomuxMap(ExWatch* watch) noexcept
            : watch(watch), tm_fd(-1), ep_fd(-1), evrepo(nullptr), max_fds(0U) {
        }
    protected:
        uint32 on_timerfd(ExWatch*, const epoll_event* ev);
        ExCallback timerHandler{this, &IomuxMap::on_timerfd};
        int wait(int64 usec);
        #endif // IOMUX_PPOLL
#endif
    public:
        void fini();
        bool init(size_t max, Buffers buffers = {});
        #if defined(IOMUX_PPOLL)
        nfds_t setup();
        #endif // IOMUX_PPOLL
        const Iomux* search(ExIoFd mux_fd) const;
        uint32 probe(const ExCallback& callback, void* cbinfo);
        bool add(ExIoFd mux_fd, uint32 events, const ExCallback* notify);
        bool mod(ExIoFd mux_fd, uint32 events, const ExCallback* notify);
        bool del(ExIoFd mux_fd);
        int64 invoke(int64 waittick = 60000000L);
    };
public:
    static uint64 tickAppLaunch;
protected:
    IomuxMap        iomuxmap;
    TimerSet        timerset;
    ExEvCnt         evWake; // event to wakeup this watch
    std::atomic<uint32> halt;
    uint64          tickCount;
    ExMutex         mutex;
private:
#ifndef EX_CORE_ONLY
    friend struct ExModalCtrl;
    // Intrusive stack. Only the owner changes links, under modalMutex.
    ExModalCtrl* modalTop = nullptr;
    size_t modalCount = 0;
    // Protect registration and first response only. Never hold across a callback
    // or wait for the watch lock while holding this mutex.
    std::mutex modalMutex;
    const size_t depthLimit;
    size_t depthPeak = 0;
    bool depthWarned = false;
#endif
    uint8 postBudget = 64U;
    uint8 timerCheckInterval = 8U;
#ifdef EX_CORE_ONLY
    static constexpr bool yieldModal() noexcept { return false; }
#else
    bool ownsModalThread() const noexcept;
    bool yieldModal() const noexcept {
        return modalTop && modalTop->status() != ExModalEnd::Pending;
    }
    void dispatch(const ExModalCtrl& ctrl);
    void detachModal(ExModalCtrl& ctrl) noexcept;
    bool finishModal(ExModalHandle handle, ExModalEnd reason, void* value);
#endif // !EX_CORE_ONLY
public:
    static constexpr size_t PostCapacity = 64U;
    // Configure between runs, before init(). Keep the full queue available
    // even when another source needs more frequent turns.
    bool setPostBudget(size_t limit) noexcept {
        if (inbox || !limit || limit > PostCapacity) return false;
        postBudget = static_cast<uint8>(limit);
        return true;
    }
    size_t getPostBudget() const noexcept { return postBudget; }
    bool setTimerCheckInterval(size_t count) noexcept {
        if (inbox || !count || count > PostCapacity) return false;
        timerCheckInterval = static_cast<uint8>(count);
        return true;
    }
    size_t getTimerCheckInterval() const noexcept { return timerCheckInterval; }
    // Counts rejected submissions due to lack of space, not individual
    // payloads, invalid callbacks, or attempts to post after shutdown.
    uint64 postOverflows() const noexcept { return overflows.load(std::memory_order_relaxed); }
    // A one-value channel for a consumer that already polls (e.g. paint
    // or telemetry). It never posts or blocks behind the watch's FIFO.
    template <typename T>
    class Latest {
        static_assert(std::is_trivially_copyable<T>::value &&
                      std::is_trivially_copy_assignable<T>::value,
                      "Latest requires a simple snapshot value");
        ExMutex lock;
        T value{};
        bool pending = false;
        uint64 replaced = 0;
    public:
        void publish(const T& item) noexcept {
            const ExAutoLock guard(lock);
            if (pending) ++replaced;
            value = item;
            pending = true;
        }
        bool take(T& item) noexcept {
            const ExAutoLock guard(lock);
            if (!pending) return false;
            item = value;
            pending = false;
            return true;
        }
        uint64 replacements() const noexcept {
            const ExAutoLock guard(lock);
            return replaced;
        }
    };
    struct Post {
    private:
        friend class ExWatch;
        const ExCallback* callback = nullptr;
        const void* payload = nullptr;
    public:
        Post() noexcept = default;
        Post(ExCallback& cb, const void* data = nullptr) noexcept
            : callback(watchTarget(cb)), payload(data) {}
    };
private:
    static_assert(PostCapacity == 64 && std::atomic<uint64>::is_always_lock_free,
                  "The watch inbox needs lock-free 64-bit atomics");
    struct Inbox {
        // Zero denotes an empty cell. Slot ids 1..64 need seven bits.
        static constexpr unsigned SlotBits = 7U;
        static constexpr uint64 SlotMask = (uint64(1) << SlotBits) - 1U;
        std::atomic<bool> inUse{false};
        Post* slots;
        uint64* batches;
        std::atomic<uint64>* ring;
        uint64 indexMask;
        std::atomic<uint64> freeSlots{0};
        std::atomic<uint64> tail{0};
        std::atomic<uint64> bell{0};
        uint64 head = 0;       // only the destination advances these
        uint64 remaining = 0;
        void reset() noexcept;
        uint64 reserve(size_t count) noexcept;
        void publish(uint64 mask) noexcept;
        bool ready() noexcept;
    };
    template <size_t N>
    struct Queue final : Inbox {
        static_assert(N && N <= PostCapacity && (N & (N - 1)) == 0,
                      "Post slots must be a power of two between 1 and 64");
        Post items[N];
        uint64 masks[N];
        std::atomic<uint64> cells[N];
        Queue() noexcept {
            slots = items;
            batches = masks;
            ring = cells;
            indexMask = N - 1U;
        }
    };
    // Count publishers separately from the payload slots. Closing blocks
    // new publishers before waiting for users of inbox and the wake handle.
    static constexpr uint64 Closed = uint64(1) << 63;
    std::atomic<uint64> postState{Closed};
    std::atomic<uint64> overflows{0};
    std::unique_ptr<Queue<PostCapacity>> ownedInbox;
    Inbox* inbox = nullptr;
    bool init(size_t max_iomux, size_t stacksize, IomuxMap::Buffers buffers, Inbox* supplied);
    bool enqueue(const Post* items, size_t count);
    void signalPosts();
    void drainPosts();
    void closeInbox();
public:
    // Only two pointers are copied. Keep the callback and payload alive
    // until consumed or until the destination has stopped and joined.
    // The destination calls (ExWatch*, payload) using the current binding.
    bool post(ExCallback& callback, const void* payload = nullptr);
    // Reserve and publish the entire batch, or reject it without delivery.
    bool postBatch(const Post* items, size_t count);
public:
    ExHookProc      hookStartup;    // startup
    ExHookProc      hookProcess;    // process
    ExHookProc      hookCleanup;    // cleanup
public:
    // Bind pools on the owning thread or before starting the watch.
    void flushCallbackWarnings() noexcept {
        if (!callbackWarningPending) return;
        callbackWarningPending = false;
        for (auto* pool = callbackPools; pool; pool = pool->nextPool) pool->flushWarnings();
    }
    ~ExWatch() noexcept override {
        fini();
        detachCallbackPools();
    }
#ifdef EX_CORE_ONLY
    explicit ExWatch(const char* name) noexcept : ExThread(name)
#else
    static constexpr size_t DefaultModalLimit = 8U;
    explicit ExWatch(const char* name, size_t modalLimit = DefaultModalLimit) noexcept : ExThread(name)
#endif
        , iomuxmap(this), timerset(), evWake(), halt(0U), tickCount(tickAppLaunch), mutex()
#ifndef EX_CORE_ONLY
        , depthLimit(modalLimit)
#endif
        , hookStartup(), hookProcess(this, &ExWatch::process), hookCleanup() {}
    bool fini();
    bool init(size_t max_iomux = 256UL, size_t stacksize = 1048576UL);

    // Provide one exclusive store per live watch. It must remain at the
    // same address until fini() has closed publishers and joined the worker.
    template <size_t IoSlots, size_t Posts = PostCapacity>
    class Storage {
        friend class ExWatch;
        static_assert(IoSlots > 0, "At least one I/O slot is required");
        IomuxMap::Slot io[IoSlots];
#ifndef WIN32
        IomuxMap::Buffers::Event events[IoSlots];
#endif
        Queue<Posts> queue;
    public:
        Storage() noexcept = default;
        Storage(const Storage&) = delete;
        Storage& operator=(const Storage&) = delete;
    };
    template <size_t IoSlots, size_t Posts>
    bool init(Storage<IoSlots, Posts>& store, size_t stacksize = 1048576UL) {
        const IomuxMap::Buffers buffers{store.io
#ifndef WIN32
            , store.events
#endif
        };
        return init(IoSlots, stacksize, buffers, &store.queue);
    }
    bool leave() const { return mutex.unlock(); }
    bool enter() const { return mutex.lock(); }
    bool isOwner() const noexcept { return mutex.isowner(); }
    bool wakeup() const { return evWake.signal(); }
    uint32 setHalt(uint32 r = Ex_Halt);
    uint32 getHalt() const { return halt.load(std::memory_order_acquire); }
    uint64 getTick() const { return tickCount; }
    uint32 getTickMs() const { return static_cast<uint32>(tickCount / 1000U); }
public:
    uint32 onWake(ExWatch*, const epoll_event* ev);
private:
    ExCallback wakeHandler{this, &ExWatch::onWake};
public:
    uint32 proc(const ExThread* const self);
    uint32 process(uint32 hook = ExHookProc::Process);
#ifndef EX_CORE_ONLY
    uint32 guiloop(uint32 hook = ExHookProc::Process);
    // begin/run and depth queries belong to the locked owner thread. Register
    // before exposing a dialog to callbacks. An empty handle means failure.
    [[nodiscard]] ExModalHandle beginModal(ExModalCtrl& ctrl);
    [[nodiscard]] ExModalResult runModal(ExModalCtrl& ctrl);
    // Any thread may submit a result while the watch lives. Only the first
    // request wins. The caller keeps value alive until its consumer is done.
    [[nodiscard]] bool endModal(ExModalHandle handle, void* value = nullptr);
    [[nodiscard]] bool cancelModal(ExModalHandle handle);
    size_t modalLimit() const noexcept { return depthLimit; }
    size_t modalDepth() const noexcept { return modalCount; }
    size_t modalPeak() const noexcept { return depthPeak; }
#endif // !EX_CORE_ONLY

    // The borrowed callback receives (this, const epoll_event*). Keep its
    // address stable through ioDel/ioMod and the last active invocation.
    // Duplicate handles are rejected. Ex_Remove applies only to the original
    // registration, even when the same handle is replaced during dispatch.
    bool ioAdd(ExCallback& callback, ExIoFd mux_fd, uint32 events = EPOLLIN | EPOLLERR) {
        const auto* const notify = watchTarget(callback);
        return notify && iomuxmap.add(mux_fd, events, notify);
    }
    bool ioMod(ExCallback& callback, ExIoFd mux_fd, uint32 events = EPOLLIN | EPOLLERR) {
        const auto* const notify = watchTarget(callback);
        return notify && iomuxmap.mod(mux_fd, events, notify);
    }
    bool ioDel(const ExIoFd mux_fd) {
        // The owning thread retires its devices after the loop stops, before fini().
        return (getHalt() == 0U || self() == this) && iomuxmap.del(mux_fd);
    }
protected:
#if 0 // tbd
    // export api for inheritance
    void timerset_fini() { timerset.fini(); }
    void iomuxmap_fini() { iomuxmap.fini(); }
    void iomuxmap_init(uint32 max) { iomuxmap.init(max); }
    int64 timerset_invoke(uint64 tick_count) { return timerset.invoke(tick_count); }
    int64 iomuxmap_invoke(int64 waittick = 60000000L) { return iomuxmap.invoke(waittick); }
#endif // tbd
public:
#ifndef EX_CORE_ONLY
    friend class ExApp;
    friend int32 ExMainLoop();
#endif
    friend class ExTimer;
public:
    Ex_DECLARE_TYPEINFO(ExWatch, ExThread);
};

// One coordinator owns the accounting array. Registration remains explicit.
class ExWatchGroup {
public:
    struct Worker {
        ExWatch* watch;
        uint64 load = 0U;
    };
    ExWatchGroup(Worker* workers, size_t count) noexcept
        : workers(workers), count(count) {}
    ExWatch* acquire(uint32 cost) noexcept;
    bool release(ExWatch* watch, uint32 cost) noexcept;
private:
    Worker* const workers;
    const size_t count;
};

extern ExWatch* exWatchMain;
extern ExWatch* exWatchLast;
extern ExWatch* exWatchDisp;

#endif//__exwatch_h__
