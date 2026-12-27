/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __exthread_h__
#define __exthread_h__

#include "exevent.h"
#include "exobject.h"
#ifndef EX_CORE_ONLY
#include "exmessage.h"
#endif
#include <atomic>
#include <cstring>
#include <type_traits>

typedef struct {
    int64 tv_sec;
    long tv_usec;
} ExTimeVal;

// class ExThread
//
class ExThread : public ExObject {
public:
    static ExThread* getTlsSelf() noexcept;
    static void setTlsSelf(ExThread* self) noexcept;

    using Mutex = ExMutex; // compatibility name
#ifdef WIN32
    static DWORD WINAPI start(_In_ LPVOID arg);
#endif // WIN32
#ifdef __linux__
    static void* start(void* arg);
#endif // __linux__
    // Keep the original pointer representation, including any this adjustment.
    class Proc {
        friend class ExThread;
        void* data = nullptr;
        unsigned char target[3 * sizeof(void*)]{};
        uint32 (*invoke)(const Proc&, ExThread*) = nullptr;
        const ExThread* required = nullptr;

        template <typename F>
        F load() const noexcept {
            F f;
            std::memcpy(&f, target, sizeof(f));
            return f;
        }
        template <typename B, typename A, typename F>
        bool bind(A* d, F f) noexcept {
            using T = std::remove_cv_t<B>;
            static_assert(std::is_base_of_v<ExThread, T>);
            static_assert(sizeof(f) <= sizeof(target));
            if (!f) return false;
            if constexpr (!std::is_same_v<T, ExThread>) {
                // Without RTTI a derived argument must be the receiver itself.
                static_assert(std::is_convertible_v<A*, T*>);
                if (!d) return false;
                required = static_cast<T*>(d);
            }
            data = d;
            std::memcpy(target, &f, sizeof(f));
            return true;
        }
    public:
        Proc() noexcept = default;
        template <typename A, typename B>
        Proc(A* d, uint32 (A::*f)(B*)) noexcept {
            if (d && bind<B>(d, f)) {
                invoke = [](const Proc& p, ExThread* t) {
                    return (static_cast<A*>(p.data)->*p.load<decltype(f)>())(static_cast<B*>(t));
                };
            }
        }
        template <typename A, typename B>
        Proc(uint32 (*f)(A*, B*), A* d) noexcept {
            if (bind<B>(d, f)) {
                invoke = [](const Proc& p, ExThread* t) {
                    return p.load<decltype(f)>()(static_cast<A*>(p.data), static_cast<B*>(t));
                };
            }
        }
        explicit operator bool() const noexcept { return invoke != nullptr; }
        uint32 operator()(ExThread* thread) const {
            return invoke && thread && (!required || required == thread) ? invoke(*this, thread) : 0U;
        }
    };
    enum class State : uint8 { Idle, Borrowed, Joinable, Detached };
    enum Attr {
        Detached = 0,
        Joinable = 1,
    };
#ifdef WIN32
    enum Prio {
        PrioLow = THREAD_PRIORITY_BELOW_NORMAL,
        PrioNormal = THREAD_PRIORITY_NORMAL,
        PrioHigh = THREAD_PRIORITY_ABOVE_NORMAL,
        PrioUrgent = THREAD_PRIORITY_HIGHEST,
    };
#endif // WIN32
#ifdef __linux__
    enum Prio {
        PrioLow,
        PrioNormal, // Normal Thread: SCHED_OTHER, SCHED_BATCH (+19 ~ -20)
        PrioHigh,   // Real-Time Thread: SCHED_FIFO, SCHED_RR (+1 ~ +99)
        PrioUrgent,
    };
#endif // __linux__
public:
    const char* name; // borrowed
private:
#ifdef WIN32
    DWORD idThread = 0;
    HANDLE hThread = nullptr;
#else
    pthread_t tid{};
#endif
    std::atomic<State> state{State::Idle};
    ExMutex startup; // used only to publish creation results
    Proc userproc;
    static void finish(ExThread* thread) noexcept;
    static uint32 runProc(ExThread* thread);
public:
    explicit ExThread(const char* name) noexcept : name(name) {}
    ExThread(const ExThread&) = delete;
    ExThread& operator=(const ExThread&) = delete;
    ExThread(ExThread&&) = delete;
    ExThread& operator=(ExThread&&) = delete;
    State getState() const noexcept { return state.load(std::memory_order_acquire); }
#ifdef WIN32
    DWORD id() const noexcept { return getState() == State::Idle ? 0U : idThread; }
#else
    pthread_t id() const noexcept { return getState() == State::Idle ? pthread_t{} : tid; }
#endif
    bool join(uint wait = 4000U);
    bool create(const Proc& proc, size_t stacksize = 1048576UL, bool joinable = true);
#ifdef WIN32
#ifdef _WIN32_WCE
    int32 getPriority() const noexcept { return (hThread) ? CeGetThreadPriority(hThread) : -1; }
    int32 setPriority(int32 priority) { return (hThread && CeSetThreadPriority(hThread, priority)) ? 0 : -1; }
#else // _WIN32_WCE
    int32 getPriority() const noexcept { return (hThread) ? GetThreadPriority(hThread) : -1; }
    int32 setPriority(int32 priority) { return (hThread && SetThreadPriority(hThread, priority)) ? 0 : -1; }
#endif // _WIN32_WCE
#endif // WIN32
public:
#ifdef WIN32
    static void exit(DWORD dwExitCode);
#endif // WIN32
#ifdef __linux__
    static void exit(void* retval);
#endif // __linux__
    static ExThread* self() noexcept { return getTlsSelf(); }
public:
    friend void ExFiniProcess();
    friend bool ExInitProcess(ExWatch* self, const char* pathname);
public:
    Ex_DECLARE_TYPEINFO(ExThread, ExObject);
};

// module exports
//
using ExThreadMutex = ExMutex;

#define ExThreadExit ExThread::exit
#define ExThreadSelf ExThread::self

// variables for the exlib
//
extern const char* exModulePath;
extern const char* exModuleName;

// functions for the exlib
//
void ExGetCurrentTime(ExTimeVal* result) noexcept;
uint64 ExThreadGetTime() noexcept;
void ExFiniProcess();
bool ExInitProcess(ExWatch* self, const char* pathname = nullptr);

#endif//__exthread_h__
