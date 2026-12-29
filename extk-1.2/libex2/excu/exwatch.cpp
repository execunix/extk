/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exwatch.h"
#include "extimer.h"
#include <new>
#include <cstring>
#ifdef _MSC_VER
#include <intrin.h>
#endif
#ifdef __linux__
#include <cerrno>
#include <climits>
#include <fcntl.h>
#include <time.h>
#include <sys/unistd.h>
#include <sys/timerfd.h>

// #undef dprint1
// #define dprint1(...) printf("ExWatch@" __VA_ARGS__)

int32 exmsleep(const uint32 msec) {
    #ifdef _POSIX_TIMERS
    struct timespec req;
    req.tv_sec = (long)msec / 1000L;
    req.tv_nsec = ((long)msec % 1000L) * 1000000L;
    return nanosleep(&req, nullptr);
    #else
    return usleep(msec * 1000UL);
    #endif
}

int32 exusleep(const uint32 usec) {
    #ifdef _POSIX_TIMERS
    struct timespec req;
    req.tv_sec = (long)usec / 1000000L;
    req.tv_nsec = ((long)usec % 1000000L) * 1000L;
    return nanosleep(&req, nullptr);
    #else
    return usleep(usec);
    #endif
}

uint64 ExGetTickCount() {
    struct timespec ts;
    (void)clock_gettime(CLOCK_MONOTONIC, &ts);
    uint64 usec = (static_cast<uint64>(ts.tv_sec) * 1000000UL);
    usec += (ts.tv_nsec / 1000L);
    return usec;
}

// Iomux
//
void ExWatch::IomuxMap::fini() {
#if defined(IOMUX_PPOLL)
    if (!borrowed) delete[] fds;
    fds = nullptr;
    dirty = 0;
#else
    if (!borrowed) delete[] evrepo;
    evrepo = nullptr;
    if (ep_fd >= 0) close(ep_fd);
    if (tm_fd >= 0) close(tm_fd);
    ep_fd = tm_fd = -1;
#endif
    if (!borrowed) delete[] slots;
    slots = nullptr;
    borrowed = false;
    head = tail = available = Nil;
    max_fds = 0U;
}

bool ExWatch::IomuxMap::init(size_t max, Buffers buffers) {
    if (slots || !max || max > INT_MAX / sizeof(epoll_event) ||
        max > PTRDIFF_MAX / sizeof(Slot)) return false;
    borrowed = buffers.slots != nullptr;
    slots = borrowed ? buffers.slots : new (std::nothrow) Slot[max];
    if (borrowed) {
        for (size_t i = 0; i < max; ++i) slots[i] = Slot{};
    }
    if (!slots) return false;
    max_fds = max;
    for (uint32 i = 1U; i < max; ++i) slots[i - 1U].next = i;
    available = 0U;
#if defined(IOMUX_PPOLL)
    fds = borrowed ? buffers.events : new (std::nothrow) pollfd[max];
    if (fds) return true;
#else
    evrepo = borrowed ? buffers.events : new (std::nothrow) epoll_event[max];
    ep_fd = epoll_create1(EPOLL_CLOEXEC);
    tm_fd = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
    // Reserve the fallback descriptor up front, including on newer hosts.
    if (evrepo && ep_fd >= 0 && tm_fd >= 0 &&
        watch->ioAdd(timerHandler, tm_fd)) return true;
#endif
    fini();
    return false;
}

#if defined(IOMUX_PPOLL)
nfds_t ExWatch::IomuxMap::setup() {
    nfds_t n = 0U;
    for (uint32 i = 0U; i < max_fds; ++i) {
        const Slot& s = slots[i];
        if (s.mux_fd >= 0) {
            fds[n++] = {s.mux_fd, static_cast<short>(s.arg_ev.events), 0};
        }
    }
    dirty = 0;
    return n;
}
#else
uint32 ExWatch::IomuxMap::on_timerfd(ExWatch*, const epoll_event*) {
    uint64 count;
    while (read(tm_fd, &count, sizeof(count)) < 0 && errno == EINTR) {}
    return Ex_Continue;
}

int ExWatch::IomuxMap::wait(int64 usec) {
    const int size = static_cast<int>(max_fds);
    if (usec <= 0L) return epoll_wait(ep_fd, evrepo, size, 0);
    if (usec == 60000000L) return epoll_wait(ep_fd, evrepo, size, 60000);
    const timespec ts{static_cast<time_t>(usec / 1000000L),
                      static_cast<long>(usec % 1000000L) * 1000L};
#ifdef IOMUX_EPOLL2
    if (directWait) {
        const int n = epoll_pwait2(ep_fd, evrepo, size, &ts, nullptr);
        if (n >= 0 || (errno != ENOSYS && errno != EPERM)) return n;
        directWait = false;
    }
#endif
    // A zero it_value disarms timerfd. Due timers use the nonblocking path above.
    itimerspec spec{};
    spec.it_value = ts;
    const int timeout = timerfd_settime(tm_fd, 0, &spec, nullptr) == 0 ?
        -1 : static_cast<int>((usec + 999L) / 1000L);
    return epoll_wait(ep_fd, evrepo, size, timeout);
}
#endif

uint32 ExWatch::IomuxMap::indexOf(ExIoFd fd) const noexcept {
    if (fd < 0 || !max_fds) return Nil;
    uint32 index = slots[static_cast<uint32>(fd) % max_fds].bucket;
    while (index != Nil && slots[index].mux_fd != fd) index = slots[index].next;
    return index;
}

const ExWatch::Iomux* ExWatch::IomuxMap::search(ExIoFd fd) const {
    const uint32 index = indexOf(fd);
    return index == Nil ? nullptr : &slots[index];
}

uint32 ExWatch::IomuxMap::probe(const ExCallback& callback, void* info) {
    for (uint32 i = 0U; i < max_fds; ++i) {
        if (slots[i].mux_fd < 0) continue;
        const uint32 r = callback(static_cast<Iomux*>(&slots[i]), info);
        if (r != Ex_Continue) return r;
    }
    return Ex_Continue;
}

void ExWatch::IomuxMap::enqueue(uint32 i, uint32 events) noexcept {
    Slot& s = slots[i];
    if (!events) return;
    if (!s.pending) {
        s.readyPrev = tail;
        if (tail == Nil) head = i;
        else slots[tail].readyNext = i;
        tail = i;
    }
    s.pending |= events;
}

void ExWatch::IomuxMap::unlinkReady(uint32 i) noexcept {
    Slot& s = slots[i];
    if (!s.pending) return;
    if (s.readyPrev == Nil) head = s.readyNext;
    else slots[s.readyPrev].readyNext = s.readyNext;
    if (s.readyNext == Nil) tail = s.readyPrev;
    else slots[s.readyNext].readyPrev = s.readyPrev;
    s.readyNext = s.readyPrev = Nil;
    s.pending = 0U;
}

bool ExWatch::IomuxMap::install(ExIoFd fd, uint32 events, const ExCallback* notify, bool replace) {
    const ExAutoLock lock(watch->mutex);
    if (fd < 0 || !notify) { errno = EINVAL; return false; }
    uint32 i = indexOf(fd);
    if (replace && i == Nil) { errno = ENOENT; return false; }
    if (!replace) {
        if (i != Nil) { errno = EEXIST; return false; }
        if (available == Nil) { errno = ENOSPC; return false; }
        i = available;
    }
    epoll_event ev{};
    ev.events = events;
    ev.data.u64 = (static_cast<uint64>(++serial) << 32) | i;
#if !defined(IOMUX_PPOLL)
    const int op = replace ? EPOLL_CTL_MOD : EPOLL_CTL_ADD;
    if (epoll_ctl(ep_fd, op, fd, &ev) != 0) return false;
#endif
    Slot& s = slots[i];
    if (replace) {
        unlinkReady(i);
    } else {
        available = s.next;
        uint32& bucket = slots[static_cast<uint32>(fd) % max_fds].bucket;
        s.next = bucket;
        bucket = i;
    }
    s.mux_fd = fd;
    s.notify = notify;
    s.arg_ev = ev;
#if defined(IOMUX_PPOLL)
    dirty = 1;
    if (static_cast<int>(watch->evWake) >= 0 && fd != static_cast<int>(watch->evWake)) (void)watch->wakeup();
#endif
    return true;
}

bool ExWatch::IomuxMap::add(ExIoFd fd, uint32 events, const ExCallback* notify) {
    return install(fd, events, notify, false);
}

bool ExWatch::IomuxMap::mod(ExIoFd fd, uint32 events, const ExCallback* notify) {
    return install(fd, events, notify, true);
}

bool ExWatch::IomuxMap::del(ExIoFd fd) {
    const ExAutoLock lock(watch->mutex);
    if (fd < 0 || !max_fds) return false;
    uint32* link = &slots[static_cast<uint32>(fd) % max_fds].bucket;
    while (*link != Nil && slots[*link].mux_fd != fd) link = &slots[*link].next;
    if (*link == Nil) { errno = ENOENT; return false; }
    const uint32 i = *link;
    Slot& s = slots[i];
#if defined(IOMUX_PPOLL)
    dirty = 1;
    if (static_cast<int>(watch->evWake) >= 0 && fd != static_cast<int>(watch->evWake)) (void)watch->wakeup();
    const bool ok = true;
#else
    const bool ok = epoll_ctl(ep_fd, EPOLL_CTL_DEL, fd, nullptr) == 0;
#endif
    // Retire the local registration even when the descriptor was already closed.
    unlinkReady(i);
    *link = s.next;
    s.next = available;
    available = i;
    s.mux_fd = -1;
    s.notify = nullptr;
    return ok;
}

int64 ExWatch::IomuxMap::invoke(int64 waittick) {
    const uint64 before = watch->tickCount;
    if (head == Nil) {
#if defined(IOMUX_PPOLL)
        const nfds_t n = setup();
        const timespec ts{static_cast<time_t>(waittick / 1000000L),
                          static_cast<long>(waittick % 1000000L) * 1000L};
#endif
        (void)watch->leave();
#if defined(IOMUX_PPOLL)
        const int cnt = ppoll(fds, n, &ts, nullptr);
#else
        const int cnt = wait(waittick);
#endif
        const int error = errno;
        (void)watch->enter();
        if (cnt < 0 && error != EINTR) {
            errno = error;
            exerror("IomuxMap: wait failed: %s\n", exstrerr());
        }
        // Preserve all undelivered registrations before callbacks can re-enter.
#if defined(IOMUX_PPOLL)
        if (cnt > 0 && !dirty) {
            for (nfds_t j = 0U; j < n; ++j) {
                if (!fds[j].revents) continue;
                const uint32 i = indexOf(fds[j].fd);
                if (i != Nil) enqueue(i, static_cast<uint32>(fds[j].revents));
            }
        }
#else
        for (int j = 0; j < cnt; ++j) {
            const uint64 token = evrepo[j].data.u64;
            const uint32 i = static_cast<uint32>(token);
            if (i < max_fds && slots[i].mux_fd >= 0 && slots[i].arg_ev.data.u64 == token)
                enqueue(i, evrepo[j].events);
        }
#endif
    }
    for (size_t budget = 64U; head != Nil && budget && !watch->yieldModal() && !ExIsHalt(watch->getHalt()); --budget) {
        const uint32 i = head;
        Slot& s = slots[i];
        const uint64 token = s.arg_ev.data.u64;
        epoll_event ev{};
        ev.data.fd = s.mux_fd;
        ev.events = s.pending;
        unlinkReady(i);
        const ExCallback* const notify = s.notify;
        uint32 r = (*notify)(watch, &ev);
        r |= watch->getHalt();
        if (ExIsHalt(r)) {
            (void)watch->setHalt(r);
            break;
        }
        if ((r & Ex_Remove) && s.mux_fd >= 0 && s.arg_ev.data.u64 == token)
            (void)del(s.mux_fd);
    }
    watch->tickCount = ExGetTickCount();
    return static_cast<int64>(watch->tickCount - before);
}
#endif // __linux__

// Watch thread
//
uint64 ExWatch::tickAppLaunch = ExGetTickCount();

bool ExWatch::fini() {
    if (getState() == State::Joinable) {
        (void)setHalt(Ex_Halt);
        // Wait until no callback can access this watch. The timeout
        // parameter is ignored on Linux and INFINITE on Windows.
        if (!join(UINT32_MAX)) return false;
    }
    closeInbox();
    iomuxmap.fini();
    timerset.fini();
    evWake.fini();
    if (inbox) {
        inbox->inUse.store(false, std::memory_order_release);
        inbox = nullptr;
        ownedInbox.reset();
    }
    return true;
}

bool ExWatch::init(size_t max_iomux, size_t stacksize) {
    return init(max_iomux, stacksize, {}, nullptr);
}

bool ExWatch::init(size_t max_iomux, size_t stacksize, IomuxMap::Buffers buffers,
                   Inbox* supplied) {
    if (inbox || !max_iomux) return false;
    if (stacksize ? getState() != State::Idle : self() != this) return false;
    if (supplied) {
        if (supplied->inUse.exchange(true, std::memory_order_acquire)) return false;
        inbox = supplied;
    }
    halt.store(0U);
    if (!iomuxmap.init(max_iomux, buffers) || !evWake.init() ||
        !ioAdd(wakeHandler, evWake)) {
        (void)fini();
        return false;
    }
    if (!inbox) {
        ownedInbox.reset(new (std::nothrow) Queue<PostCapacity>);
        inbox = ownedInbox.get();
    }
#ifdef __linux__
    const bool ready = inbox && fcntl(evWake, F_SETFL, O_NONBLOCK) >= 0;
#else
    const bool ready = inbox != nullptr;
#endif
    if (!ready) {
        (void)fini();
        return false;
    }
    inbox->reset();
    overflows.store(0, std::memory_order_relaxed);
    postState.store(0U, std::memory_order_release);
    tickCount = ExGetTickCount();
    if (stacksize && !create(Proc(this, &ExWatch::proc), stacksize)) {
        (void)fini();
        return false;
    }
    return true;
}

// The mask passed here always has at least one bit set.
static uint32 firstSlot(uint64 mask) noexcept {
#ifdef _MSC_VER
    unsigned long index;
#if defined(_M_X64) || defined(_M_ARM64)
    (void)_BitScanForward64(&index, mask);
#else
    if (!_BitScanForward(&index, static_cast<unsigned long>(mask))) {
        (void)_BitScanForward(&index, static_cast<unsigned long>(mask >> 32));
        index += 32U;
    }
#endif
    return static_cast<uint32>(index);
#else
    return static_cast<uint32>(__builtin_ctzll(mask));
#endif
}

// The ring contains references to already initialized payloads. A producer
// suspended while filling a batch owns only its slots, never a FIFO position.
void ExWatch::Inbox::reset() noexcept {
    const uint64 capacity = indexMask + 1U;
    head = remaining = 0;
    tail.store(0, std::memory_order_relaxed);
    bell.store(0, std::memory_order_relaxed);
    freeSlots.store(UINT64_MAX >> (PostCapacity - capacity), std::memory_order_relaxed);
    for (uint64 i = 0; i < capacity; ++i)
        ring[i].store(i << SlotBits, std::memory_order_relaxed);
}

uint64 ExWatch::Inbox::reserve(size_t count) noexcept {
    if (count > indexMask + 1U) return 0;
    if (count == indexMask + 1U) {
        // The entire queue is a single reservation. Avoid scanning 64 bits.
        uint64 expected = UINT64_MAX >> (PostCapacity - count);
        return freeSlots.compare_exchange_strong(expected, 0, std::memory_order_acquire,
                                                 std::memory_order_relaxed) ? expected : 0;
    }
    uint64 free = freeSlots.load(std::memory_order_relaxed);
    for (;;) {
        uint64 left = free;
        for (size_t i = 0; i < count; ++i) {
            if (!left) return 0U;
            left &= left - 1U;
        }
        if (freeSlots.compare_exchange_weak(free, left, std::memory_order_acquire,
                                           std::memory_order_relaxed)) return free ^ left;
    }
}

void ExWatch::Inbox::publish(uint64 mask) noexcept {
    const uint32 index = firstSlot(mask);
    batches[index] = mask;
    uint64 pos = tail.load(std::memory_order_acquire);
    for (;;) {
        auto& cell = ring[pos & indexMask];
        uint64 empty = pos << SlotBits;
        const uint64 next = pos + 1;
        // This CAS commits the whole batch. Other producers and the consumer
        // can advance a lagging tail if the publisher stops at this point.
        if (cell.compare_exchange_strong(empty, empty | (index + 1U),
                                         std::memory_order_release, std::memory_order_relaxed)) {
            (void)tail.compare_exchange_strong(pos, next, std::memory_order_release,
                                              std::memory_order_relaxed);
            return;
        }
        if ((empty & ~SlotMask) == (pos << SlotBits)) {
            (void)tail.compare_exchange_strong(pos, next, std::memory_order_acq_rel);
        }
        pos = tail.load(std::memory_order_acquire);
    }
}

bool ExWatch::Inbox::ready() noexcept {
    if (remaining) return true;
    auto& cell = ring[head & indexMask];
    const uint64 stamp = cell.load(std::memory_order_acquire);
    const uint64 id = stamp & SlotMask;
    if ((stamp & ~SlotMask) != (head << SlotBits) || !id) return false;
    remaining = batches[id - 1U];
    if (tail.load(std::memory_order_relaxed) == head) {
        uint64 expected = head;
        (void)tail.compare_exchange_strong(expected, head + 1U, std::memory_order_release,
                                          std::memory_order_relaxed);
    }
    cell.store((head + indexMask + 1U) << SlotBits, std::memory_order_release);
    ++head;
    return true;
}

void ExWatch::closeInbox() {
    postState.fetch_or(Closed, std::memory_order_acq_rel);
    // Only shutdown waits. Give lower-priority publishers a chance to run,
    // even when the closing thread uses a real-time scheduling policy.
    while (postState.load(std::memory_order_acquire) != Closed)
        (void)exmsleep(1U);
}

void ExWatch::signalPosts() {
    // Publish before notifying. Record the signaled state only AFTER the
    // write so a stalled sender cannot suppress another sender's wakeup.
    // The release RMW also pairs with the receiver's disarm and recheck.
    uint64 epoch = inbox->bell.fetch_or(0U, std::memory_order_release);
    if (epoch & 1U) return;
    if (!wakeup()) {
#ifdef __linux__
        if (errno == EAGAIN) return; // the eventfd is already readable
#endif
        // The batch is already visible and must never be submitted twice.
        (void)setHalt();
        return;
    }
    (void)inbox->bell.compare_exchange_strong(epoch, epoch | 1U, std::memory_order_release,
                                             std::memory_order_relaxed);
}

bool ExWatch::enqueue(const Post* items, size_t count) {
    // Pin before reading inbox, even when the slot reservation will fail.
    uint64 state = postState.load(std::memory_order_relaxed);
    do {
        if (state >= Closed - 1U || ExIsHalt(getHalt())) return false;
    } while (!postState.compare_exchange_weak(state, state + 1U, std::memory_order_acquire,
                                              std::memory_order_relaxed));
    // The wake write can be a cancellation point on an external pthread.
    // Do not leave the inbox pinned if that call unwinds.
    struct Publisher {
        std::atomic<uint64>& state;
        ~Publisher() { state.fetch_sub(1U, std::memory_order_release); }
    } publisher{postState};
    const uint64 mask = inbox->reserve(count);
    if (!mask) {
        overflows.fetch_add(1, std::memory_order_relaxed);
        return false;
    }
    if (count == 1U) {
        inbox->slots[firstSlot(mask)] = *items;
    } else if (!(mask & (mask + 1U))) {
        // A full batch, or any other contiguous run starting at slot zero.
        static_assert(std::is_trivially_copyable<Post>::value);
        std::memcpy(inbox->slots, items, count * sizeof(Post));
    } else {
        uint64 left = mask;
        for (size_t i = 0; i < count; ++i) {
            inbox->slots[firstSlot(left)] = items[i];
            left &= left - 1U;
        }
    }
    inbox->publish(mask);
    signalPosts();
    return true;
}

bool ExWatch::post(ExCallback& cb, const void* payload) {
    const Post item(cb, payload);
    return item.callback && enqueue(&item, 1U);
}

bool ExWatch::postBatch(const Post* items, size_t count) {
    if (!items || !count || count > PostCapacity) return false;
    for (size_t i = 0; i < count; ++i) {
        if (!items[i].callback || !items[i].callback->watchReady) return false;
    }
    return enqueue(items, count);
}

void ExWatch::drainPosts() {
    if (!inbox) return;
    // fini() joins the owner before detaching the inbox. Nested dispatch
    // may change remaining, so read it again after each callback.
    Inbox& queue = *inbox;
    const size_t interval = timerCheckInterval;
    size_t budget = postBudget;
    size_t untilCheck = interval;
    while (!ExIsHalt(getHalt())) {
        // Yield through the normal disarm/recheck path, preserving the batch
        // and waking the outer loop if there is still work.
        if (yieldModal()) budget = 0;
        if (!budget || (!queue.remaining && !queue.ready())) {
            // Advance the wake epoch before the final check. A publisher
            // either participates in this exchange or sees a disarmed bell.
            const uint64 epoch = queue.bell.load(std::memory_order_relaxed);
            queue.bell.exchange((epoch | 1U) + 1U, std::memory_order_acq_rel);
            if (!queue.ready()) return;
            if (!budget) {
                signalPosts();
                return;
            }
        }
        // A nested modal loop must see the rest of the same batch first.
        const uint64 bit = queue.remaining & (0U - queue.remaining);
        const Post item = queue.slots[firstSlot(bit)];
        queue.remaining ^= bit;
        queue.freeSlots.fetch_or(bit, std::memory_order_release);
        --budget;
        uint32 r;
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
        try {
#endif
            r = (*item.callback)(this, item.payload);
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
        } catch (...) {
            // The wake was consumed before dispatch. A caller that catches
            // and resumes process() must see the rest of this batch.
            (void)wakeup();
            throw;
        }
#endif
        if (ExIsHalt(r)) {
            (void)setHalt(r);
            return;
        }
        // A callback can arm a timer or post more work. Check the current
        // head periodically, keeping the clock off the untimed fast path.
        // Yield through the same disarm/recheck as a depleted budget.
        if (!--untilCheck) {
            if (budget && !timerset.empty() && timerset.waitAt(ExGetTickCount()) == 0)
                budget = 0;
            untilCheck = interval;
        }
    }
}

uint32 ExWatch::onWake(ExWatch*, const epoll_event* ev) {
#ifdef WIN32
    exassert(evWake == ev->data);
#else
    exassert(evWake == ev->data.fd);
#endif
    (void)evWake.reset();
    drainPosts();
    return Ex_Continue;
}

ExWatch* ExWatchGroup::acquire(uint32 cost) noexcept {
    if (!workers || !cost) return nullptr;
    Worker* best = nullptr;
    for (size_t i = 0U; i < count; ++i) {
        Worker& w = workers[i];
        if (!w.watch || ExIsHalt(w.watch->getHalt()) || w.load > UINT64_MAX - cost) continue;
        if (!best || w.load < best->load) best = &w;
    }
    if (!best) return nullptr;
    best->load += cost;
    return best->watch;
}

bool ExWatchGroup::release(ExWatch* watch, uint32 cost) noexcept {
    if (!watch || !workers || !cost) return false;
    for (size_t i = 0U; i < count; ++i) {
        Worker& w = workers[i];
        if (w.watch == watch && w.load >= cost) {
            w.load -= cost;
            return true;
        }
    }
    return false;
}

uint32 ExWatch::setHalt(uint32 r) {
    exassert(((getHalt() | r) & Ex_Halt) != 0U);
    const uint32 previous = halt.fetch_or(r | 0x01100000U, std::memory_order_release);
    if (!ExIsHalt(previous)) {
#ifdef __linux__
        if (evWake >= 0) (void)wakeup();
#else
        if (evWake != nullptr) (void)wakeup();
#endif
    }
    return getHalt();
}

void ExWatch::detachCallbackPools() noexcept {
    flushCallbackWarnings();
    while (callbackPools) {
        auto* const pool = callbackPools;
        callbackPools = pool->nextPool;
        pool->watch = nullptr;
        pool->nextPool = nullptr;
    }
}

uint32 ExWatch::proc(const ExThread* const self) {
#ifdef __linux__
    pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, nullptr);
#endif // __linux__
    dprint("ExWatch::proc(%s) tickAppLaunch=%lu tickCount=%lu\n", name, tickAppLaunch, tickCount);
    (void)enter();
    // seq-1 : prepare resources
    (void)hookStartup(ExHookProc::Startup);
    // seq-2 : dispatch... ~ seq-5 : wait blocked iomux...
    (void)hookProcess(ExHookProc::Process);
    // A custom process hook can return without calling setHalt(). Do not
    // let the group assign new channels or producers queue more callbacks.
    halt.fetch_or(Ex_Halt, std::memory_order_release);
    // seq-6 : cleanup resources
    (void)hookCleanup(ExHookProc::Cleanup);
    flushCallbackWarnings();
    (void)leave();
    dprint("ExWatch::proc(%s) done... tickCount=%lu\n", name, tickCount);
    return 0U;
}

uint32 ExWatch::process(uint32 hook) {
    exassert(mutex.isowner());
    while (!ExIsHalt(getHalt())) {
        if (timerset.empty()) {
            flushCallbackWarnings();
            (void)iomuxmap.invoke();
            continue;
        }
        tickCount = ExGetTickCount();
        (void)timerset.invoke(tickCount, 64U);
        if (ExIsHalt(getHalt())) break;
        flushCallbackWarnings();
        (void)iomuxmap.invoke(timerset.waitAt(ExGetTickCount()));
    }
    return 0U;
}

static ExWatch exWatchDflt("exWatchDflt");
ExWatch* exWatchMain = &exWatchDflt;
ExWatch* exWatchLast = &exWatchDflt;
ExWatch* exWatchDisp = nullptr;
