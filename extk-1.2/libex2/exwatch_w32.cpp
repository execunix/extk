/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "exwatch.h"
#include "extimer.h"

#ifdef WIN32

//#define USE_SLEEP_BUSYWAIT

int32 exmsleep(const uint32 msec) {
    Sleep((DWORD)msec);
    return 0;
}

int32 exusleep(const uint32 usec) {
    Sleep((DWORD)(usec / 1000U));
    return 0;
}

#if defined(USE_SLEEP_BUSYWAIT)
static int32 exbusywait(const uint64 usec_tick) {
    uint64 tick;
    do {
        tick = ExGetTickCount();
    } while (tick < usec_tick);
    return 0;
}
#endif // USE_SLEEP_BUSYWAIT

uint64 ExGetTickCount() {
#if defined(USE_SLEEP_BUSYWAIT)
    LARGE_INTEGER freq, tick;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&tick);
    double usec = 1000000.0;
    usec *= static_cast<double>(tick.QuadPart);
    usec /= static_cast<double>(freq.QuadPart);
    return static_cast<uint64>(usec);
#else // !USE_SLEEP_BUSYWAIT
    return GetTickCount64() * 1000ULL;
#endif // USE_SLEEP_BUSYWAIT
}

// Iomux
//
void ExWatch::IomuxMap::fini() {
    slots.reset();
    capacity = 0;
}

bool ExWatch::IomuxMap::init(size_t max) {
    if (!max || slots) return false;
    // MsgWaitForMultipleObjectsEx needs one slot for the message queue.
    // Core builds and watches with modal entry disabled only wait on handles.
    DWORD limit = Limit;
#ifndef EX_CORE_ONLY
    if (watch->modalLimit()) --limit;
#endif
    const DWORD count = max < limit ? static_cast<DWORD>(max) : limit;
    slots.reset(new (std::nothrow) Slot[count]);
    if (!slots) return false;
    capacity = count;
    return true;
}

ExWatch::IomuxMap::Slot* ExWatch::IomuxMap::findSlot(ExIoFd fd) const noexcept {
    for (DWORD i = 0; i < capacity; ++i) {
        if (slots[i].mux_fd == fd) return &slots[i];
    }
    return nullptr;
}

const ExWatch::Iomux* ExWatch::IomuxMap::search(ExIoFd fd) const {
    return fd ? findSlot(fd) : nullptr;
}

uint32 ExWatch::IomuxMap::probe(const ExCallback& callback, void* cbinfo) {
    for (DWORD i = 0; i < capacity; ++i) {
        if (!slots[i].mux_fd) continue;
        const uint32 r = callback(static_cast<Iomux*>(&slots[i]), cbinfo);
        if (r != Ex_Continue) return r;
    }
    return Ex_Continue;
}

bool ExWatch::IomuxMap::install(ExIoFd fd, uint32 events, const ExCallback* notify, bool replace) {
    if (!fd || fd == INVALID_HANDLE_VALUE || !notify || !watch->enter()) return false;
    Slot* slot = findSlot(fd);
    if (!replace) slot = slot ? nullptr : findSlot(nullptr);
    if (slot && waiting && !watch->wakeup()) slot = nullptr;
    if (slot) {
        slot->mux_fd = fd;
        slot->arg_ev = {events, fd};
        slot->notify = notify;
        slot->generation = ++serial;
        slot->ready = false;
    }
    (void)watch->leave();
    return slot != nullptr;
}

bool ExWatch::IomuxMap::add(ExIoFd fd, uint32 events, const ExCallback* notify) {
    return install(fd, events, notify, false);
}

bool ExWatch::IomuxMap::mod(ExIoFd fd, uint32 events, const ExCallback* notify) {
    return install(fd, events, notify, true);
}

bool ExWatch::IomuxMap::del(ExIoFd fd) {
    if (!fd || !watch->enter()) return false;
    Slot* slot = findSlot(fd);
    if (slot && waiting) {
        // CloseHandle is unsafe while another thread waits on the handle.
        // Force that wait to return and retire its snapshot before ioDel
        // returns. The generation check filters the stale slot afterwards.
        if (!watch->wakeup()) {
            (void)watch->leave();
            return false;
        }
        AcquireSRWLockExclusive(&snapshot);
        ReleaseSRWLockExclusive(&snapshot);
    }
    if (slot) *slot = Slot{};
    (void)watch->leave();
    return slot != nullptr;
}

void ExWatch::IomuxMap::waitReady(int64 waittick) {
    // Complete the snapshot before invoking any callback. An auto-reset
    // event may already have been consumed by the wait on this thread.
    HANDLE handles[Limit];
    DWORD indices[Limit];
    uint64 generations[Limit];
    DWORD nCount = 0;
    for (DWORD i = 0; i < capacity; ++i) {
        if (!slots[i].mux_fd) continue;
        handles[nCount] = slots[i].mux_fd;
        indices[nCount] = i;
        generations[nCount++] = slots[i].generation;
    }
    DWORD dwMilliseconds = (DWORD)(waittick / 1000L);//INFINITE;
    DWORD dwWaitRet; // signaled number
#ifdef USE_SLEEP_BUSYWAIT
    const uint64 tick0 = watch->tickCount;
#endif

#ifndef EX_CORE_ONLY
    // Only guiloop/runModal dispatch native messages. A process() loop
    // waiting for input it never removes would spin on an unread message.
    const bool dispatchMessages = watch->modalTop != nullptr;
#endif
    waiting = true;
    AcquireSRWLockExclusive(&snapshot);
    watch->leave();
#if defined(USE_SLEEP_BUSYWAIT)
    (void)exbusywait(tick0 + (waittick % 1000L)); // busy wait for usec
#else // !USE_SLEEP_BUSYWAIT
    (void)exusleep((uint32)(waittick % 1000L)); // sleep for usec
#endif // USE_SLEEP_BUSYWAIT
#ifndef EX_CORE_ONLY
    if (dispatchMessages) {
        dwWaitRet = MsgWaitForMultipleObjectsEx(nCount, handles, dwMilliseconds,
                                                QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    } else
#endif
    {
        dwWaitRet = WaitForMultipleObjects(nCount, handles, FALSE, dwMilliseconds);
    }
    ReleaseSRWLockExclusive(&snapshot);
    watch->enter();
    waiting = false;

    if (dwWaitRet == WAIT_TIMEOUT) { // no messages are available
        dprint0("IomuxMap: nCount=%d WAIT_TIMEOUT\n", nCount);
    } else
#ifndef EX_CORE_ONLY
    if (dispatchMessages && dwWaitRet == WAIT_OBJECT_0 + nCount) {
        dprint0("IomuxMap: nCount=%d message available\n", nCount);
    } else
#endif
    if ((dwWaitRet >= WAIT_OBJECT_0) &&
        (dwWaitRet < (WAIT_OBJECT_0 + nCount))) {
        dprint0("IomuxMap: dwWaitRet=%lu nCount=%lu\n", dwWaitRet, nCount);
        for (DWORD n = 0; n < nCount; ++n) {
            Slot& slot = slots[indices[n]];
            if (slot.generation != generations[n]) continue;
            if (n == dwWaitRet - WAIT_OBJECT_0 ||
                WaitForSingleObject(handles[n], 0U) == WAIT_OBJECT_0) {
                slot.ready = true;
            }
        }
    } else {
        exerror("IomuxMap: dwWaitRet:%lu GetLastError:0x%lx\n", dwWaitRet, GetLastError());
    }
}

int64 ExWatch::IomuxMap::invoke(int64 waittick) {
    const uint64 tick0 = watch->tickCount;
    DWORD first = 0;
    while (first < capacity && !slots[first].ready) ++first;
    if (first == capacity) waitReady(waittick);
    for (DWORD i = 0; i < capacity && !watch->yieldModal() && !ExIsHalt(watch->getHalt()); ++i) {
        Slot& slot = slots[i];
        if (!slot.ready) continue;
        slot.ready = false;
        const uint64 generation = slot.generation;
        epoll_event ev{};
        ev.events = EPOLLIN;
        ev.data = slot.mux_fd;
        uint32 r = (*slot.notify)(watch, &ev);
        r |= watch->getHalt();
        if (ExIsHalt(r)) {
            (void)watch->setHalt(r);
            break;
        }
        if ((r & Ex_Remove) && slot.generation == generation) (void)del(ev.data);
    }
    watch->tickCount = ExGetTickCount(); // update tick
    return (watch->tickCount - tick0); // return elapsed tick
}

#endif // WIN32
