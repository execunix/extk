/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exthread.h"
#include "exmemory.h"
#include "extools.h"
#include "exwatch.h"
#include <string>
#ifdef __linux__
#include <errno.h>
#include <poll.h>
#include <sys/eventfd.h>
#include <time.h>
#endif

#ifdef WIN32
void ExEvCnt::fini() noexcept {
    if (hev != nullptr) {
        (void)CloseHandle(hev);
        hev = nullptr;
    }
}

bool ExEvCnt::init() noexcept {
    exassert(hev == nullptr);
    // MinGW POSIX may allocate the native mutex on its first lock.
    // Prepare it before this event becomes visible to any producer.
    const std::lock_guard<std::mutex> guard(counterMutex);
    u64 = 0UL;
    hev = CreateEvent(nullptr, TRUE, FALSE, nullptr); // manual reset, non-signaled
    exassert(hev != nullptr);
    return (hev != nullptr);
}

bool ExEvCnt::getEvent(uint64* value) const {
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

bool ExEvCnt::setEvent(uint64 value) const {
    const std::lock_guard<std::mutex> guard(counterMutex);
    exassert(hev != nullptr);
    const BOOL r = SetEvent(hev);
    exassert(r != FALSE);
    if (r != FALSE) {
        u64 += value;
    }
    return (r != FALSE);
}

bool ExEvCnt::isSignaled() const {
    return (WAIT_OBJECT_0 == WaitForSingleObject(hev, 0U));
}
#endif // WIN32

#ifdef __linux__
void ExEvCnt::fini() noexcept {
    if (efd != -1) {
        (void)close(efd);
        efd = -1;
    }
}

bool ExEvCnt::init() noexcept {
    exassert(efd == -1);
    efd = eventfd(0U, EFD_CLOEXEC);
    exassert(efd != -1);
    return (efd != -1);
}

bool ExEvCnt::getEvent(uint64* value) const {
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

bool ExEvCnt::setEvent(uint64 value) const {
    // eventfd already maintains the counter atomically across producers.
    exassert(efd != -1);
    ssize_t result;
    do {
        result = write(efd, &value, sizeof(value));
    } while (result < 0 && errno == EINTR);
    return result == ssizeof(value);
}

bool ExEvCnt::isSignaled() const {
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

namespace {
thread_local ExThread* currentThread = nullptr;
ExWatch* defaultWatch = nullptr;
}

ExThread* ExThread::getTlsSelf() noexcept
{
    return currentThread;
}

void ExThread::setTlsSelf(ExThread* self) noexcept
{
    currentThread = self;
}

// The creator publishes the native id and handle before the callback runs.
uint32 ExThread::runProc(ExThread* thread)
{
    exassert2(thread->startup.lock(), "thread startup lock failed");
    exassert2(thread->startup.unlock(), "thread startup unlock failed");
    setTlsSelf(thread);
    const uint32 result = thread->userproc(thread);
    exassert(result == 0U);
    finish(thread);
    return result;
}

void ExThread::finish(ExThread* thread) noexcept
{
    setTlsSelf(nullptr);
    if (thread && thread->getState() == State::Detached) {
        // Last access to the owner's object. No worker ever closes a handle.
        thread->state.store(State::Idle, std::memory_order_release);
    }
}

#ifdef WIN32
DWORD WINAPI ExThread::start(LPVOID arg)
{
    return runProc(static_cast<ExThread*>(arg));
}

void ExThread::exit(DWORD code)
{
    finish(self());
    ExitThread(code);
}
#else
void* ExThread::start(void* arg)
{
    (void)runProc(static_cast<ExThread*>(arg));
    return nullptr;
}

void ExThread::exit(void* result)
{
    finish(self());
    pthread_exit(result);
}
#endif

bool ExThread::join(uint wait)
{
    if (getState() != State::Joinable || self() == this)
        return false;
#ifdef WIN32
    // A finished thread id may already have been reused.
    const DWORD result = WaitForSingleObject(hThread, GetCurrentThreadId() == idThread ? 0 : wait);
    if (result == WAIT_TIMEOUT)
        return false;
    if (result != WAIT_OBJECT_0 || !CloseHandle(hThread)) {
        exerror("%s: thread wait or close failed (%lu)\n", _func_, GetLastError());
        return false;
    }
    hThread = nullptr;
    idThread = 0U;
#else
    (void)wait;
    if (pthread_equal(tid, pthread_self()))
        return false;
    const int result = pthread_join(tid, nullptr);
    if (result) {
        exerror("%s: pthread_join failed (%d)\n", _func_, result);
        return false;
    }
    tid = {};
#endif
    userproc = {};
    state.store(State::Idle, std::memory_order_release);
    return true;
}

bool ExThread::create(const Proc& proc, size_t stacksize, bool joinable)
{
    if (!proc || (proc.required && proc.required != this) || !startup.lock())
        return false;
    if (getState() != State::Idle) {
        exassert2(startup.unlock(), "thread startup unlock failed");
        return false;
    }
#ifdef WIN32
    DWORD id = 0;
    HANDLE const handle = CreateThread(nullptr, stacksize, &ExThread::start, this, 0U, &id);
    const bool created = handle != nullptr;
    if (created) {
        idThread = id;
        hThread = joinable ? handle : nullptr;
        if (!joinable)
            exassert2(CloseHandle(handle) != 0, "detached thread handle close failed");
    }
#else
    pthread_attr_t attr;
    int error = pthread_attr_init(&attr);
    if (!error) {
        if (stacksize)
            error = pthread_attr_setstacksize(&attr, stacksize);
        if (!error && !joinable)
            error = pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
        pthread_t id{};
        if (!error)
            error = pthread_create(&id, &attr, &ExThread::start, this);
        if (!error)
            tid = id;
        exassert(pthread_attr_destroy(&attr) == 0);
    }
    const bool created = error == 0;
#endif
    if (created) {
        userproc = proc;
        state.store(joinable ? State::Joinable : State::Detached, std::memory_order_release);
    }
    exassert2(startup.unlock(), "thread startup unlock failed");
    return created;
}

uint64 ExThreadGetTime() noexcept
{
#ifdef WIN32
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    const uint64 ticks = (static_cast<uint64>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
    constexpr uint64 epoch = 116444736000000000ULL;
    return ticks >= epoch ? (ticks - epoch) * 100ULL : 0ULL;
#else
    timespec ts{};
    if (clock_gettime(CLOCK_REALTIME, &ts) != 0 || ts.tv_sec < 0)
        return 0;
    return static_cast<uint64>(ts.tv_sec) * 1000000000ULL + ts.tv_nsec;
#endif
}

void ExGetCurrentTime(ExTimeVal* result) noexcept
{
    if (result) {
        const uint64 ns = ExThreadGetTime();
        result->tv_sec = static_cast<int64>(ns / 1000000000ULL);
        result->tv_usec = static_cast<long>(ns % 1000000000ULL / 1000ULL);
    }
}

const char* exModulePath = nullptr;
const char* exModuleName = nullptr;

namespace {
void logModule(const char* function)
{
    dprint1("%s(%s%s%s)\n", function, exModulePath,
            ExPath::joinSeparator(exModulePath), exModuleName);
}
}

bool ExInitProcess(ExWatch* self, const char* pathname)
{
    if (!self) self = exWatchMain;
    if (exModulePath || !self || self->getState() != ExThread::State::Idle || ExThread::self())
        return false;

    std::string module;
#ifdef WIN32
    (void)pathname;
#else
    if (pathname && *pathname) module = pathname;
#endif
    if (module.empty() && !ExPath::executablePath(module)) return false;
    const auto name = ExPath::baseName(module);
    if (name.empty()) return false;
    char* const directory = exstrdup(std::string(ExPath::dirName(module)).c_str());
    char* const filename = exstrdup(name.data());
    if (!directory || !filename) {
        free(directory);
        free(filename);
        return false;
    }
#ifdef WIN32
    const HANDLE process = GetCurrentProcess();
    HANDLE handle = nullptr;
    if (!DuplicateHandle(process, GetCurrentThread(), process, &handle, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
        free(directory);
        free(filename);
        return false;
    }
    self->hThread = handle;
    self->idThread = GetCurrentThreadId();
#else
    self->tid = pthread_self();
#endif
    exModulePath = directory;
    exModuleName = filename;
    defaultWatch = exWatchMain;
    exWatchMain = exWatchLast = self;
#ifdef EX_CORE_ONLY
    exWatchDisp = nullptr;
#else
    // Standalone GUI loops may still run on the caller's watch.
    exWatchDisp = self;
#endif
    self->state.store(ExThread::State::Borrowed, std::memory_order_release);
    ExThread::setTlsSelf(self);
    logModule(_func_);
    return true;
}

void ExFiniProcess()
{
    if (!exModulePath || ExThread::self() != exWatchMain)
        return;
    logModule(_func_);
    ExThread::setTlsSelf(nullptr);
#ifdef WIN32
    exassert2(CloseHandle(exWatchMain->hThread) != 0, "main thread handle close failed");
    exWatchMain->hThread = nullptr;
    exWatchMain->idThread = 0U;
#else
    exWatchMain->tid = {};
#endif
    exWatchMain->state.store(ExThread::State::Idle, std::memory_order_release);
    exWatchMain = exWatchLast = defaultWatch;
    defaultWatch = nullptr;
    exWatchDisp = nullptr;
    free(const_cast<char*>(exModuleName));
    free(const_cast<char*>(exModulePath));
    exModulePath = exModuleName = nullptr;
}
