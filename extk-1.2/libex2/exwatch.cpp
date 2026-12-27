/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "exwatch.h"
#include "extimer.h"
#ifndef EX_CORE_ONLY
#include "exwproc.h"
#include "exapp.h"
#endif
#include <new>
#ifdef _MSC_VER
#include <intrin.h>
#endif
#ifdef __linux__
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
    delete[] fds;
    fds = nullptr;
    dirty = 0;
#else
    delete[] evrepo;
    evrepo = nullptr;
    if (ep_fd >= 0) close(ep_fd);
    if (tm_fd >= 0) close(tm_fd);
    ep_fd = tm_fd = -1;
#endif
    slots.reset();
    head = tail = available = Nil;
    max_fds = 0U;
}

bool ExWatch::IomuxMap::init(size_t max) {
    if (slots || !max || max > INT_MAX / sizeof(epoll_event) ||
        max > PTRDIFF_MAX / sizeof(Slot)) return false;
    slots.reset(new (std::nothrow) Slot[max]);
    if (!slots) return false;
    max_fds = max;
    for (uint32 i = 1U; i < max; ++i) slots[i - 1U].next = i;
    available = 0U;
#if defined(IOMUX_PPOLL)
    fds = new (std::nothrow) pollfd[max];
    if (fds) return true;
#else
    evrepo = new (std::nothrow) epoll_event[max];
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
    return true;
}

bool ExWatch::init(size_t max_iomux, size_t stacksize) {
    if (inbox || !max_iomux) return false;
    if (stacksize ? getState() != State::Idle : self() != this) return false;
    halt.store(0U);
    if (!iomuxmap.init(max_iomux) || !evWake.init() ||
        !ioAdd(wakeHandler, evWake)) {
        (void)fini();
        return false;
    }
    inbox.reset(new (std::nothrow) Inbox);
#ifdef __linux__
    const bool ready = inbox && fcntl(evWake, F_SETFL, O_NONBLOCK) >= 0;
#else
    const bool ready = inbox != nullptr;
#endif
    if (!ready) {
        (void)fini();
        return false;
    }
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
ExWatch::Inbox::Inbox() noexcept {
    for (uint64 i = 0; i < PostCapacity; ++i)
        ring[i].store(i << SlotBits, std::memory_order_relaxed);
}

uint64 ExWatch::Inbox::reserve(size_t count) noexcept {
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
        auto& cell = ring[pos % PostCapacity];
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
    auto& cell = ring[head % PostCapacity];
    const uint64 stamp = cell.load(std::memory_order_acquire);
    const uint64 id = stamp & SlotMask;
    if ((stamp & ~SlotMask) != (head << SlotBits) || !id) return false;
    remaining = batches[id - 1U];
    if (tail.load(std::memory_order_relaxed) == head) {
        uint64 expected = head;
        (void)tail.compare_exchange_strong(expected, head + 1U, std::memory_order_release,
                                          std::memory_order_relaxed);
    }
    cell.store((head + PostCapacity) << SlotBits, std::memory_order_release);
    ++head;
    return true;
}

void ExWatch::closeInbox() {
    postState.fetch_or(Closed, std::memory_order_acq_rel);
    // Only shutdown waits. Give lower-priority publishers a chance to run,
    // even when the closing thread uses a real-time scheduling policy.
    while (postState.load(std::memory_order_acquire) != Closed)
        (void)exmsleep(1U);
    inbox.reset();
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
    if (!mask) return false;
    uint64 left = mask;
    for (size_t i = 0; i < count; ++i) {
        inbox->slots[firstSlot(left)] = items[i];
        left &= left - 1U;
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
    size_t budget = PostCapacity;
    while (!ExIsHalt(getHalt())) {
        // Yield through the normal disarm/recheck path, preserving the batch
        // and waking the outer loop if there is still work.
        if (yieldModal()) budget = 0;
        if (!budget || !inbox->ready()) {
            // Advance the wake epoch before the final check. A publisher
            // either participates in this exchange or sees a disarmed bell.
            const uint64 epoch = inbox->bell.load(std::memory_order_relaxed);
            inbox->bell.exchange((epoch | 1U) + 1U, std::memory_order_acq_rel);
            if (!inbox->ready()) return;
            if (!budget) {
                signalPosts();
                return;
            }
        }
        // A nested modal loop must see the rest of the same batch first.
        const uint64 bit = inbox->remaining & (0U - inbox->remaining);
        const Post item = inbox->slots[firstSlot(bit)];
        inbox->remaining ^= bit;
        inbox->freeSlots.fetch_or(bit, std::memory_order_release);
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

#ifndef EX_CORE_ONLY
uint32 ExWatch::guiloop(uint32 hook) {
    ExModalCtrl ctrl;
    if (!beginModal(ctrl)) return EXIT_FAILURE;
    const auto result = runModal(ctrl);
    return static_cast<uint32>(reinterpret_cast<uintptr_t>(result.value));
}

void ExWatch::dispatch(const ExModalCtrl& ctrl) {
    if (ctrl.status() != ExModalEnd::Pending) return;
    ExMsg msg(None);
    size_t budget = 64U;
    do {
        if (!budget--) {
            // More messages may be queued even if their wakeups coalesced.
            (void)wakeup();
            break;
        }
#ifdef WIN32
        // Keep the entire ExMsg for internal input, including pt and cancellation
        // flags. TranslateMessage is only needed for native keyboard messages.
        // Give native input and WM_QUIT a turn even if every callback
        // publishes another internal message.
        const bool nativeTurn = (budget % 8U == 0U);
        if (nativeTurn || !exMsgList.getMessage(&msg)) {
            MSG native{};
            // PeekMessage can synchronously invoke the window procedure.
            if (!PeekMessageW(&native, nullptr, 0U, 0U, PM_REMOVE)) {
                // Use this turn for internal work when the native queue is empty.
                if (!nativeTurn || ctrl.status() != ExModalEnd::Pending ||
                    ExIsHalt(getHalt()) || !exMsgList.getMessage(&msg)) break;
            } else if (native.message != WM_QUIT) {
                (void)TranslateMessage(&native);
                (void)DispatchMessageW(&native);
                continue;
            } else {
                msg.set(None, WM_QUIT, static_cast<int32>(native.wParam), 0);
            }
        }
#else
        if (ExPeekMessage(&msg) == nullptr) {
            break;
        }
#endif
        if ((msg.message == WM_NULL) || (msg.message == WM_ExEvWake)) {
            dprint("skip message: 0x%04x\n", msg.message);
            continue;
        }
        // message is available
        if (msg.message == WM_QUIT) { // WM_DESTROY => PostQuitMessage
            exassert(msg.wParam == EXIT_SUCCESS);
            dprint("WM_QUIT tick=%lu\n", getTick());
            (void)finishModal(ExModalHandle(this, ctrl.id), ExModalEnd::Halted,
                              reinterpret_cast<void*>(static_cast<uintptr_t>(msg.wParam)));
            (void)setHalt(Ex_Halt); // stop exmsg loop
            break;
        }
        (void)DefWndProc(msg);
    } while (ctrl.status() == ExModalEnd::Pending && !ExIsHalt(getHalt()));
}

ExModalCtrl::~ExModalCtrl() noexcept {
    if (owner) owner->detachModal(*this);
}

bool ExWatch::ownsModalThread() const noexcept {
    // Standalone event pumps may use a locked watch without starting a thread.
    return (self() == this || getState() == State::Idle) && mutex.isowner();
}

ExModalHandle ExWatch::beginModal(ExModalCtrl& ctrl) {
    // Only one loop can consume the process-wide input queue and flush
    // mainWnd. A locked I/O watch must not become a second GUI dispatcher.
    if (exWatchDisp && exWatchDisp != exWatchMain && this != exWatchDisp) return {};
    if (!ownsModalThread() || ctrl.owner || ctrl.id ||
        ctrl.status() != ExModalEnd::Pending) {
        exassert(false && "invalid modal entry");
        return {};
    }
    if (ExIsHalt(getHalt()) || yieldModal()) {
        ctrl.end.store(ExIsHalt(getHalt()) ? ExModalEnd::Halted : ExModalEnd::Invalid);
        return {};
    }
    if (modalDepth() >= depthLimit) {
        ctrl.end.store(ExModalEnd::DepthLimit);
        return {};
    }
    // Unique across watches, including a new watch at a previously used address.
    static std::atomic<uint64> serial{0};
    {
        const std::lock_guard<std::mutex> lock(modalMutex);
        ctrl.owner = this;
        ctrl.id = serial.fetch_add(1, std::memory_order_relaxed) + 1;
        ctrl.previous = modalTop;
        modalTop = &ctrl;
        ++modalCount;
    }
    if (modalDepth() > depthPeak) depthPeak = modalDepth();
    if (!depthWarned && modalDepth() >= depthLimit - depthLimit / 5U) {
        depthWarned = true;
        dprint1("WARN ExWatch(%s) modal depth=%zu/%zu\n", name, modalDepth(), depthLimit);
    }
    return ExModalHandle(this, ctrl.id);
}

void ExWatch::detachModal(ExModalCtrl& ctrl) noexcept {
    exassert(ownsModalThread());
    const std::lock_guard<std::mutex> lock(modalMutex);
    // Only the returning frame removes itself. An abandoned registration
    // (e.g. a failed popup initialization) also comes through this path.
    ExModalCtrl** link = &modalTop;
    exassert(*link == &ctrl && "modal controls must unwind in reverse order");
    while (*link && *link != &ctrl) link = &(*link)->previous;
    if (*link) {
        *link = ctrl.previous;
        --modalCount;
    }
    ctrl.previous = nullptr;
    ctrl.owner = nullptr;
    ctrl.running = false;
}

bool ExWatch::finishModal(ExModalHandle handle, ExModalEnd reason, void* value) {
    if (!handle || handle.owner != this) return false;
    const std::lock_guard<std::mutex> lock(modalMutex);
    if (ExIsHalt(getHalt())) return false;
    for (auto* p = modalTop; p; p = p->previous) {
        if (p->id != handle.id) continue;
        if (p->status() != ExModalEnd::Pending) return false;
        p->result = value;
        // Publish the result without holding the event loop lock. Only the
        // owner dispatches callbacks, unwinds the frame and releases storage.
        p->end.store(reason, std::memory_order_release);
        if (self() != this && p == modalTop) (void)wakeup();
        return true;
    }
    return false;
}

bool ExWatch::endModal(ExModalHandle handle, void* value) {
    return finishModal(handle, ExModalEnd::Answered, value);
}

bool ExWatch::cancelModal(ExModalHandle handle) {
    return finishModal(handle, ExModalEnd::Cancelled, nullptr);
}

ExModalResult ExWatch::runModal(ExModalCtrl& ctrl) {
    if (!ownsModalThread() || ctrl.owner != this || ctrl.running || modalTop != &ctrl) {
        exassert(false && "invalid modal run");
        return {ExModalEnd::Invalid, nullptr};
    }
    ctrl.running = true;
    {
        struct Frame {
            ExWatch& watch;
            ExModalCtrl& ctrl;
            ~Frame() { watch.detachModal(ctrl); }
        } frame{*this, ctrl};
        // Opening a modal from a post may have consumed the only wakeup.
        if (!yieldModal()) drainPosts();
        while (!yieldModal() && !ExIsHalt(getHalt())) {
            dispatch(ctrl);
            if (yieldModal() || ExIsHalt(getHalt())) break;
            tickCount = ExGetTickCount();
            (void)timerset.invoke(tickCount, 64U);
            if (yieldModal() || ExIsHalt(getHalt())) break;
            if (ExApp::mainWnd != nullptr) {
                ExApp::mainWnd->flush();
                ExApp::collect();
            }
            if (yieldModal() || ExIsHalt(getHalt())) break;
            flushCallbackWarnings();
            // A nested callback or a slow flush can change the next deadline.
            (void)iomuxmap.invoke(timerset.waitAt(ExGetTickCount()));
        }
        flushCallbackWarnings();
    }
    if (ctrl.status() == ExModalEnd::Pending) ctrl.end.store(ExModalEnd::Halted);
    const ExModalResult result{ctrl.status(), ctrl.result};
    ExApp::collect();
    return result;
}

#endif // !EX_CORE_ONLY

static ExWatch exWatchDflt("exWatchDflt");
ExWatch* exWatchMain = &exWatchDflt;
ExWatch* exWatchLast = &exWatchDflt;
ExWatch* exWatchDisp = nullptr;
