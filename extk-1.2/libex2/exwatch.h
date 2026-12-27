/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exwatch_h__
#define __exwatch_h__

#include "excallback.h"
#include "exthread.h"
#include "exevent.h"
#include <atomic>
#include <memory>
#include <mutex>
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

#ifdef EX_CORE_ONLY
struct ExModalCtrl;
#else
enum class ExModalEnd : uint8 {
    Pending, Answered, Cancelled, Halted, Invalid, DepthLimit
};

struct ExModalResult {
    ExModalEnd end;
    void* value;
};

// Copy this token into responders. A nonempty token identifies one registration,
// even if a later call reuses the same stack address. It does not own the watch.
class ExModalHandle {
    friend class ExWatch;
    const ExWatch* owner = nullptr;
    uint64 id = 0;
    ExModalHandle(const ExWatch* watch, uint64 serial) noexcept : owner(watch), id(serial) {}
public:
    ExModalHandle() noexcept = default;
    explicit operator bool() const noexcept { return id != 0; }
};

// Use a fresh local control per call. Keep it on the watch thread and unwind
// in reverse order, including early returns between beginModal and runModal.
struct ExModalCtrl {
private:
    friend class ExWatch;
    std::atomic<ExModalEnd> end{ExModalEnd::Pending};
    bool running = false;
    void* result = nullptr;
    ExModalCtrl* previous = nullptr;
    ExWatch* owner = nullptr;
    uint64 id = 0;
public:
    ExModalCtrl() noexcept = default;
    ~ExModalCtrl() noexcept;
    ExModalCtrl(const ExModalCtrl&) = delete;
    ExModalCtrl& operator=(const ExModalCtrl&) = delete;
    ExModalCtrl(ExModalCtrl&&) = delete;
    ExModalCtrl& operator=(ExModalCtrl&&) = delete;
    ExModalEnd status() const noexcept { return end.load(std::memory_order_acquire); }
};
#endif // !EX_CORE_ONLY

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
    protected:
        ExWatch*        watch;
        bool install(ExIoFd fd, uint32 events, const ExCallback* notify, bool replace);
#ifdef WIN32
        static constexpr DWORD Limit = MAXIMUM_WAIT_OBJECTS - 1;
        struct Slot : Iomux {
            uint64 generation = 0;
            bool ready = false;
            Slot() noexcept : Iomux(nullptr) {}
        };
        std::unique_ptr<Slot[]> slots;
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
        std::unique_ptr<Slot[]> slots;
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
        bool init(size_t max);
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
    ExEvent         evWake; // event to wakeup this watch
    std::atomic<uint32> halt;
    uint64          tickCount;
    ExMutex         mutex;
private:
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
        std::atomic<uint64> freeSlots{UINT64_MAX};
        Post slots[PostCapacity];
        uint64 batches[PostCapacity];
        std::atomic<uint64> ring[PostCapacity];
        std::atomic<uint64> tail{0};
        std::atomic<uint64> bell{0};
        uint64 head = 0;       // only the destination advances these
        uint64 remaining = 0;
        Inbox() noexcept;
        uint64 reserve(size_t count) noexcept;
        void publish(uint64 mask) noexcept;
        bool ready() noexcept;
    };
    // Count publishers separately from the 64 payload slots. Closing blocks
    // new publishers before waiting for users of inbox and the wake handle.
    static constexpr uint64 Closed = uint64(1) << 63;
    std::atomic<uint64> postState{Closed};
    std::unique_ptr<Inbox> inbox;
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
    static constexpr size_t DefaultModalLimit = 8U;
    explicit ExWatch(const char* name, size_t modalLimit = DefaultModalLimit) noexcept : ExThread(name)
        , iomuxmap(this), timerset(), evWake(), halt(0U), tickCount(0UL), mutex(), depthLimit(modalLimit)
        , hookStartup(), hookProcess(this, &ExWatch::process), hookCleanup() {
        tickCount = tickAppLaunch;
    }
    bool fini();
    bool init(size_t max_iomux = 256UL, size_t stacksize = 1048576UL);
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
