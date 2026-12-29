/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exwatch.h"
#include "extimer.h"

#ifdef WIN32

int32 exmsleep(const uint32 msec) {
    Sleep((DWORD)msec);
    return 0;
}

int32 exusleep(const uint32 usec) {
    Sleep((DWORD)(usec / 1000U));
    return 0;
}

uint64 ExGetTickCount() {
    // QPC is monotonic. Split the counter before scaling to avoid overflow
    // after long uptimes. The OS wait still has millisecond resolution.
    static const uint64 frequency = [] {
        LARGE_INTEGER hz;
        QueryPerformanceFrequency(&hz);
        return static_cast<uint64>(hz.QuadPart);
    }();
    LARGE_INTEGER value;
    QueryPerformanceCounter(&value);
    const uint64 count = static_cast<uint64>(value.QuadPart);
    return count / frequency * 1000000U + count % frequency * 1000000U / frequency;
}

// Iomux
//
void ExWatch::IomuxMap::fini() {
    if (!borrowed) delete[] slots;
    slots = nullptr;
    borrowed = false;
    capacity = 0;
}

bool ExWatch::IomuxMap::init(size_t max, Buffers buffers) {
    if (!max || slots) return false;
    // MsgWaitForMultipleObjectsEx needs one slot for the message queue.
    // Core builds and watches with modal entry disabled only wait on handles.
    DWORD limit = Limit;
#ifndef EX_CORE_ONLY
    if (watch->modalLimit()) --limit;
#endif
    const DWORD count = max < limit ? static_cast<DWORD>(max) : limit;
    borrowed = buffers.slots != nullptr;
    slots = borrowed ? buffers.slots : new (std::nothrow) Slot[count];
    if (borrowed) {
        for (DWORD i = 0; i < count; ++i) slots[i] = Slot{};
    }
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
    const DWORD dwMilliseconds = waittick > 0 ? static_cast<DWORD>((waittick + 999) / 1000) : 0;
    DWORD dwWaitRet;

#ifndef EX_CORE_ONLY
    // Only guiloop/runModal dispatch native messages. A process() loop
    // waiting for input it never removes would spin on an unread message.
    const bool dispatchMessages = watch->modalTop != nullptr;
#endif
    waiting = true;
    AcquireSRWLockExclusive(&snapshot);
    watch->leave();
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
