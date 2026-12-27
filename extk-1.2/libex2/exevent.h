/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exevent_h__
#define __exevent_h__

#include "excallback.h"
#include "exdebug.h"
#include <atomic>
#ifdef WIN32
#include <mutex>
#endif // WIN32
#ifdef __linux__
#include <pthread.h>
#endif // __linux__

class ExEvent {
protected:
    #ifdef WIN32
    HANDLE          hev;    // handle event
    mutable uint64  u64;
    mutable std::mutex counterMutex;
    #endif // WIN32
    #ifdef __linux__
    int32           efd;    // event fd
    #endif // __linux__
public:
    ~ExEvent() noexcept { fini(); }
    #ifdef WIN32
    explicit ExEvent() noexcept : hev(nullptr), u64(0UL) {}
    operator HANDLE () const { return hev; }
    #endif // WIN32
    #ifdef __linux__
    explicit ExEvent() noexcept : efd(-1) {}
    operator int32 () const { return efd; }
    #endif // __linux__
public:
    void fini() noexcept;
    bool init() noexcept;
    bool reset() const { return getEvent(); };
    bool signal() const { return setEvent(1UL); };
    bool getEvent(uint64* u64 = nullptr) const;
    bool setEvent(uint64 u64 = 1UL) const;
    bool isSignaled() const;
public:
    friend class ExWatch;
};

// Process-local recursive mutex. The owner must release every acquisition
// before exiting. Destroy only after all owners and waiters have finished.
// isowner() is diagnostic only: it does not grant access to shared data.
class ExMutex {
#ifdef WIN32
    mutable CRITICAL_SECTION native;
#else
    mutable pthread_mutex_t native;
#endif
    mutable std::atomic<const void*> owner{nullptr};
    mutable uint32 depth = 0; // accessed only while holding the native lock
    bool acquire(bool wait) const noexcept;
public:
    explicit ExMutex() noexcept;
    ~ExMutex() noexcept;
    ExMutex(const ExMutex&) = delete;
    ExMutex& operator=(const ExMutex&) = delete;
    ExMutex(ExMutex&&) = delete;
    ExMutex& operator=(ExMutex&&) = delete;

    bool lock() const noexcept;
    bool trylock() const noexcept;
    bool isowner() const noexcept;
    bool unlock() const noexcept;
};

// A constructed guard always holds one acquisition. Use lock()/trylock()
// directly when the caller needs to handle failure instead of stopping.
class ExAutoLock {
    const ExMutex& mutex;
public:
    explicit ExAutoLock(const ExMutex& mutex) noexcept : mutex(mutex) {
        exassert2(mutex.lock(), "ExAutoLock: lock failed");
    }
    ~ExAutoLock() noexcept {
        exassert2(mutex.unlock(), "ExAutoLock: unlock failed");
    }
    ExAutoLock(const ExAutoLock&) = delete;
    ExAutoLock& operator=(const ExAutoLock&) = delete;
    ExAutoLock(ExAutoLock&&) = delete;
    ExAutoLock& operator=(ExAutoLock&&) = delete;
};

#endif//__exevent_h__
