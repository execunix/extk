/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "exmodule.h"
#include "explat.h"
#include "exwatch.h"
#include <algorithm>
#include <atomic>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#ifdef WIN32
#include "exiconv.h"
#else
#include <unistd.h>
#endif

namespace {
// Borrow the caller as Main Watch between process registration and shutdown.
struct Registration {
    ExWatch* previous;
    std::string logPath;
};
std::optional<Registration> registration;

struct Executable {
    std::string_view full;
    std::string_view name;
    std::string_view path;
};

std::string_view queryExecutable(char (&file)[ExModule::max_path])
{
#ifdef WIN32
    wchar_t wide[ExModule::max_path];
    const DWORD n = GetModuleFileNameW(nullptr, wide, static_cast<DWORD>(ExModule::max_path));
    if (!n || n >= ExModule::max_path) return {};
    const int32 bytes = wcs2mbs(file, static_cast<int>(sizeof(file)), wide, static_cast<int>(n), CP_UTF8);
    if (bytes <= 0) return {};
    std::replace(file, file + bytes, '/', ExPath::separator);
    return {file, static_cast<size_t>(bytes)};
#else
    const ssize_t n = readlink("/proc/self/exe", file, sizeof(file));
    if (n <= 0 || static_cast<size_t>(n) >= sizeof(file)) return {};
    file[n] = '\0';
    return {file, static_cast<size_t>(n)};
#endif
}

const Executable& executable()
{
    static Executable cached{};
    static std::atomic<bool> ready{false};
    if (ready.load(std::memory_order_acquire)) return cached;

    // Fill the final storage before publishing the three views together.
    static std::mutex mutex;
    const std::lock_guard<std::mutex> lock(mutex);
    if (!ready.load(std::memory_order_relaxed)) {
        static char buffer[ExModule::max_path];
        const auto full = queryExecutable(buffer);
        if (full.empty()) {
            static const Executable empty{};
            return empty;
        }
        cached = {full, ExPath::baseName(full), ExPath::dirName(full)};
        ready.store(true, std::memory_order_release);
    }
    return cached;
}
} // namespace

std::string_view ExModule::getName()
{
    return executable().name;
}

std::string_view ExModule::getPath()
{
    return executable().path;
}

std::string_view ExModule::getFullPath()
{
    return executable().full;
}

bool ExModule::init(ExWatch* self, std::string_view pathname)
{
    if (!self) self = exWatchMain;
    if (registration || !self || self->getState() != ExThread::State::Idle || ExThread::self())
        return false;

#ifdef WIN32
    pathname = getFullPath();
#else
    if (pathname.find('\0') != pathname.npos) return false;
    if (pathname.empty()) pathname = getFullPath();
#endif
    const size_t nameLength = ExPath::baseName(pathname).size();
    if (nameLength == 0) return false;
    std::string module(pathname);
#ifdef WIN32
    const HANDLE process = GetCurrentProcess();
    HANDLE handle = nullptr;
    if (!DuplicateHandle(process, GetCurrentThread(), process, &handle, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
        return false;
    }
    self->hThread = handle;
    self->idThread = GetCurrentThreadId();
#else
    // Preserve an invocation alias and the leading "./" used in both log entries.
    if (nameLength == module.size()) module.insert(0, "./");
    self->tid = pthread_self();
#endif
    registration.emplace(Registration{exWatchMain, std::move(module)});
    exWatchMain = exWatchLast = self;
#ifdef EX_CORE_ONLY
    exWatchDisp = nullptr;
#else
    // Standalone GUI loops may still run on the caller's watch.
    exWatchDisp = self;
#endif
    self->state.store(ExThread::State::Borrowed, std::memory_order_release);
    ExThread::currentThread = self;
    dprint1("ExModule::init(%s)\n", registration->logPath.c_str());
    return true;
}

void ExModule::fini()
{
    if (!registration || ExThread::self() != exWatchMain)
        return;
    dprint1("ExModule::fini(%s)\n", registration->logPath.c_str());
    ExThread::currentThread = nullptr;
#ifdef WIN32
    exassert2(CloseHandle(exWatchMain->hThread) != 0, "main thread handle close failed");
    exWatchMain->hThread = nullptr;
    exWatchMain->idThread = 0U;
#else
    exWatchMain->tid = {};
#endif
    exWatchMain->state.store(ExThread::State::Idle, std::memory_order_release);
    exWatchMain = exWatchLast = registration->previous;
    exWatchDisp = nullptr;
    registration.reset();
}
