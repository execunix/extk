/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "exevent.h"
#ifdef __linux__
#include <sys/eventfd.h>
#include <poll.h>
#include <errno.h>
#endif // __linux__

#ifdef WIN32
void ExEvent::fini() noexcept {
    if (hev != nullptr) {
        (void)CloseHandle(hev);
        hev = nullptr;
    }
}

bool ExEvent::init() noexcept {
    exassert(hev == nullptr);
    // MinGW POSIX may allocate the native mutex on its first lock.
    // Prepare it before this event becomes visible to any producer.
    const std::lock_guard<std::mutex> guard(counterMutex);
    u64 = 0UL;
    hev = CreateEvent(nullptr, TRUE, FALSE, nullptr); // manual reset, non-signaled
    exassert(hev != nullptr);
    return (hev != nullptr);
}

bool ExEvent::getEvent(uint64* value) const {
    // Consume the count and reset the manual event as one operation. A
    // concurrent producer must either be counted here or leave the event set.
    const std::lock_guard<std::mutex> guard(counterMutex);
    exassert(hev != nullptr);
    const BOOL r = ResetEvent(hev);
    exassert(r != FALSE);
    if (r != FALSE) {
        if (value) {
            *value = u64;
        }
        u64 = 0UL;
    }
    return (r != FALSE);
}

bool ExEvent::setEvent(uint64 value) const {
    const std::lock_guard<std::mutex> guard(counterMutex);
    exassert(hev != nullptr);
    const BOOL r = SetEvent(hev);
    exassert(r != FALSE);
    if (r != FALSE) {
        u64 += value;
    }
    return (r != FALSE);
}

bool ExEvent::isSignaled() const {
    return (WAIT_OBJECT_0 == WaitForSingleObject(hev, 0U));
}
#endif // WIN32

#ifdef __linux__
void ExEvent::fini() noexcept {
    if (efd != -1) {
        (void)close(efd);
        efd = -1;
    }
}

bool ExEvent::init() noexcept {
    exassert(efd == -1);
    efd = eventfd(0U, EFD_CLOEXEC);
    exassert(efd != -1);
    return (efd != -1);
}

bool ExEvent::getEvent(uint64* value) const {
    exassert(efd != -1);
    uint64 counter;
    ssize_t result;
    do {
        result = read(efd, &counter, sizeof(counter));
    } while (result < 0 && errno == EINTR);
    if (result != ssizeof(counter)) {
        return false;
    }
    if (value) {
        *value = counter;
    }
    return true;
}

bool ExEvent::setEvent(uint64 value) const {
    // eventfd already maintains the counter atomically across producers.
    exassert(efd != -1);
    ssize_t result;
    do {
        result = write(efd, &value, sizeof(value));
    } while (result < 0 && errno == EINTR);
    return result == ssizeof(value);
}

bool ExEvent::isSignaled() const {
    pollfd fd{efd, POLLIN, 0};
    return poll(&fd, 1, 0) > 0 && (fd.revents & POLLIN);
}
#endif // __linux__

namespace {
// A token also exists for foreign threads and before ExThread sets its TLS.
// Only the native mutex synchronizes the protected data. The atomic token
// permits an ownership test without touching another thread's depth.
thread_local unsigned char ownerToken;
}

ExMutex::ExMutex() noexcept
{
#ifdef WIN32
    InitializeCriticalSection(&native);
#else
    pthread_mutexattr_t attr;
    exassert2(pthread_mutexattr_init(&attr) == 0, "pthread_mutexattr_init failed");
    int error = pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    if (!error) error = pthread_mutex_init(&native, &attr);
    exassert2(pthread_mutexattr_destroy(&attr) == 0, "pthread_mutexattr_destroy failed");
    exassert2(error == 0, "recursive mutex initialization failed");
#endif
}

ExMutex::~ExMutex() noexcept
{
    exassert2(owner.load(std::memory_order_relaxed) == nullptr, "destroying a locked ExMutex");
#ifdef WIN32
    DeleteCriticalSection(&native);
#else
    exassert2(pthread_mutex_destroy(&native) == 0, "pthread_mutex_destroy failed");
#endif
}

bool ExMutex::acquire(bool wait) const noexcept
{
#ifdef WIN32
    if (wait) {
        EnterCriticalSection(&native);
    } else if (!TryEnterCriticalSection(&native)) {
        return false;
    }
#else
    const int error = wait ? pthread_mutex_lock(&native) : pthread_mutex_trylock(&native);
    if (error != 0) return false;
#endif
    if (depth++ == 0U)
        owner.store(&ownerToken, std::memory_order_relaxed);
    return true;
}

bool ExMutex::lock() const noexcept
{
    return acquire(true);
}

bool ExMutex::trylock() const noexcept
{
    return acquire(false);
}

bool ExMutex::isowner() const noexcept
{
    return owner.load(std::memory_order_relaxed) == &ownerToken;
}

bool ExMutex::unlock() const noexcept
{
    const bool owned = isowner();
    if (!owned) {
        exassert(owned && "ExMutex::unlock called by non-owner");
        return false;
    }
    // Clear the token before the native release can admit a new owner.
    if (--depth == 0U)
        owner.store(nullptr, std::memory_order_relaxed);
#ifdef WIN32
    LeaveCriticalSection(&native);
#else
    if (pthread_mutex_unlock(&native) != 0) {
        if (depth++ == 0U)
            owner.store(&ownerToken, std::memory_order_relaxed);
        return false;
    }
#endif
    return true;
}
