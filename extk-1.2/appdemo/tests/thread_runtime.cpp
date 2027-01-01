/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include <extk2.h>
#include <explat.h>
#ifdef NDEBUG
#error Thread tests require assertions
#endif
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <type_traits>
#ifdef EX_THREAD_FAULTS
#include <cerrno>
static bool failCreate;
static bool failJoin;
extern "C" int __real_pthread_create(pthread_t*, const pthread_attr_t*, void* (*)(void*), void*);
extern "C" int __wrap_pthread_create(pthread_t* id, const pthread_attr_t* attr,
                                     void* (*proc)(void*), void* data) {
    return failCreate ? EAGAIN : __real_pthread_create(id, attr, proc, data);
}
extern "C" int __real_pthread_join(pthread_t, void**);
extern "C" int __wrap_pthread_join(pthread_t id, void** result) {
    return failJoin ? EINVAL : __real_pthread_join(id, result);
}
#endif

namespace {
using State = ExThread::State;
static_assert(!std::is_copy_constructible_v<ExThread> && !std::is_move_assignable_v<ExThread>);
static_assert(!std::is_copy_constructible_v<ExMutex> && !std::is_copy_assignable_v<ExMutex>);
static_assert(!std::is_move_constructible_v<ExMutex> && !std::is_move_assignable_v<ExMutex>);
static_assert(!std::is_copy_constructible_v<ExAutoLock> && !std::is_move_constructible_v<ExAutoLock>);
static_assert(noexcept(ExMutex{}.trylock()) && noexcept(ExMutex{}.isowner()));
static_assert(std::is_trivially_copyable_v<ExThread::Proc>);
static_assert(noexcept(ExThread::self()) && noexcept(ExThreadGetTime()));

std::string lastLog;

int32 capture(int32, const char* message) {
    lastLog = message;
    return 0;
}

void checkJoin(std::string_view dir, std::string_view name, std::string_view expected) {
    char buffer[128];
    assert(expected.size() < sizeof(buffer));
    assert(ExPath::join(dir, name) == expected);
    assert(ExPath::join(buffer, expected.size() + 1, dir, name));
    assert(buffer == expected);
    assert(!ExPath::join(buffer, expected.size(), dir, name));
    assert(buffer[0] == '\0');
}

void paths(ExWatch& main) {
    static_assert(noexcept(ExPath::join(nullptr, 0, {}, {})));
    static_assert(noexcept(ExPath::dirName({})) && noexcept(ExPath::extension({})));
    assert(ExPath::dirName("file") == "." && ExPath::dirName("/file") == "/");
    assert(ExPath::baseName("dir/").empty() && ExPath::baseName("").empty());
    assert(ExPath::fileStem(".config") == ".config" && ExPath::extension(".config").empty());
    assert(ExPath::fileStem("..") == ".." && ExPath::extension("dir.ext/file").empty());
    assert(ExPath::fileStem("dir/a.b.c") == "a.b" && ExPath::extension("dir/a.b.c") == "c");
    assert(ExPath::baseName("dir/\xED\x95\x9C.txt") == "\xED\x95\x9C.txt");
    assert(!ExPath::isAbsolute("") && !ExPath::isAbsolute("dir/app"));
    checkJoin("", "app", "app");
    char buffer[16] = "old";
    assert(!ExPath::join(buffer, sizeof(buffer), "a", {"b\0c", 3}) && !buffer[0]);
    assert(!ExPath::join(nullptr, 0, "a", "b"));
    std::string cwd;
    assert(ExPath::currentDirectory(cwd) && ExPath::isAbsolute(cwd));
    const auto executable = ExModule::getFullPath();
    assert(ExPath::isAbsolute(executable));
    const auto directory = ExModule::getPath();
    const auto name = ExModule::getName();
    assert(executable.size() < ExModule::max_path);
    assert(directory.data() == ExPath::dirName(executable).data());
    assert(name.data() == ExPath::baseName(executable).data());
    const auto checkModule = [&] {
        assert(ExModule::getFullPath().data() == executable.data());
        assert(ExModule::getPath().data() == directory.data() && directory == ExPath::dirName(executable));
        assert(ExModule::getName().data() == name.data() && name == ExPath::baseName(executable));
    };
    checkModule();
    assert(ExPath::join(directory, name) == executable);
    std::string mixed = "a/b\\c";
    std::wstring wideMixed = L"a/b\\c";
    ExPath::normalizeSeparators(mixed);
    ExPath::normalizeSeparators(wideMixed);
#ifdef WIN32
    assert(ExPath::isAbsolute("C:/app") && !ExPath::isAbsolute("C:app"));
    assert(ExPath::isAbsolute(R"(\\server\share\dir)"));
    assert(ExPath::dirName(R"(\\?\C:\app)") == R"(\\?\C:\)");
    assert(ExPath::dirName(R"(\\server\share)") == R"(\\server\share)");
    assert(ExPath::baseName(R"(\\?\UNC\server\share)").empty());
    assert(ExPath::baseName(R"(C:\ui\demo.xml)") == "demo.xml");
    assert(ExPath::fileStem(R"(C:\ui\demo.xml)") == "demo");
    assert(ExPath::dirName("C:demo") == "C:" && ExPath::baseName("C:demo") == "demo");
    checkJoin("C:/", "app", "C:\\app");
    checkJoin("C:/dir", "sub/file", "C:\\dir\\sub\\file");
    checkJoin("C:/dir", "D:/file", "D:\\file");
    checkJoin("C:", "file", "C:file");
    checkJoin("C:/dir", "D:file", "D:file");
    checkJoin("C:/dir", "/file", "\\file");
    checkJoin("//server/share", "file", R"(\\server\share\file)");
    assert(mixed == "a\\b\\c" && wideMixed == L"a\\b\\c");
#else
    assert(ExPath::baseName("/a/b\\c") == "b\\c");
    checkJoin("/dir", "/file", "/file");
    checkJoin("/", "file", "/file");
    checkJoin("/dir/", "sub/file", "/dir/sub/file");
    checkJoin("/dir\\", "file", "/dir\\/file");
    assert(mixed == "a/b\\c" && wideMixed == L"a/b\\c");
#endif
    const auto previous = ex_dprint_handler;
    ex_dprint_handler = capture;
#ifdef WIN32
    assert(ExModule::init(&main));
    checkModule();
    std::wstring wide(32768, L'\0');
    const DWORD n = GetModuleFileNameW(nullptr, wide.data(), static_cast<DWORD>(wide.size()));
    std::string path;
    assert(n && n < wide.size() && exWideToUtf8({wide.data(), n}, path));
    for (auto& c : path) if (c == '/') c = '\\';
    assert(ExPath::join(directory, name) == path);
    assert(lastLog.find("(" + path + ")") != std::string::npos);
    ExModule::fini();
    assert(lastLog.find("(" + path + ")") != std::string::npos);
#else
    assert(!ExModule::init(&main, "dir/"));
    assert(!ExModule::init(&main, {"a\0b", 3}));
    std::string alias = "demo-suffix";
    assert(ExModule::init(&main, std::string_view(alias).substr(0, 4)));
    assert(lastLog.find("(./demo)") != std::string::npos);
    alias.assign(128, 'x');
    ExModule::fini();
    assert(lastLog.find("(./demo)") != std::string::npos);
    checkModule();
    assert(!ExThread::self() && main.getState() == State::Idle && !main.id());
    for (const char* path : {"/loader", "/opt/a\\b/demo", "./loader", "demo"}) {
        assert(ExModule::init(&main, path));
        const std::string expected = std::string("(") + (std::strchr(path, '/') ? "" : "./") + path + ")";
        assert(lastLog.find(expected) != std::string::npos);
        checkModule();
        ExModule::fini();
        assert(lastLog.find(expected) != std::string::npos);
    }
#endif
    ex_dprint_handler = previous;
    assert(ExModule::init(nullptr) && ExThread::self() == exWatchMain);
    std::thread other([&] {
        assert(!ExThread::self() && !ExModule::init(&main));
        ExModule::fini();
        checkModule();
    });
    other.join();
    assert(ExThread::self() == exWatchMain && exWatchMain->getState() == State::Borrowed);
    ExModule::fini();
    checkModule();
    assert(ExPath::join(directory, name) == executable);
}

void waitUntil(const std::atomic<bool>& ready) {
    const auto limit = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!ready.load()) {
        assert(std::chrono::steady_clock::now() < limit);
        std::this_thread::yield();
    }
}

struct Other { virtual ~Other() = default; int value = 42; };
struct Worker : Other, ExThread {
    std::atomic<bool> ready{false};
    std::atomic<bool> release{false};
    unsigned calls = 0;
#ifdef WIN32
    const int ownerPriority = exWatchMain->getPriority();
#endif
    Worker() : ExThread("test") {}
    uint32 run(Worker* thread) {
        assert(value == 42 && thread == this && self() == thread && !join());
#ifdef WIN32
        assert(id() == GetCurrentThreadId());
        const int other = ownerPriority == THREAD_PRIORITY_NORMAL ? THREAD_PRIORITY_BELOW_NORMAL : THREAD_PRIORITY_NORMAL;
        assert(SetThreadPriority(GetCurrentThread(), other));
        assert(exWatchMain->getPriority() == ownerPriority);
#else
        assert(pthread_equal(id(), pthread_self()));
#endif
        ready = true;
        waitUntil(release);
        ++calls;
        return 0U;
    }
    static uint32 call(Worker* w, const ExThread* thread) {
        assert(w == thread && self() == thread);
        ++w->calls;
        return 0U;
    }
    uint32 early(ExThread*) {
        ++calls;
#ifdef WIN32
        ExThread::exit(0U);
#else
        ExThread::exit(nullptr);
#endif
        return 0U;
    }
};

void mutexes() {
    const ExMutex mutex;
    assert(!mutex.isowner() && !mutex.unlock());
    {
        const ExAutoLock first(mutex);
        assert(mutex.isowner() && mutex.trylock());
        {
            const ExAutoLock second(mutex);
            assert(mutex.isowner());
        }
        assert(mutex.unlock() && mutex.isowner());
        std::thread foreign([&] {
            assert(!ExThread::self());
            assert(!mutex.isowner() && !mutex.trylock() && !mutex.unlock());
        });
        foreign.join();
        assert(mutex.isowner());
    }
    assert(!mutex.isowner());
    int count = 0;
    const auto increment = [&] {
        for (int i = 0; i < 4096; ++i) {
            const ExAutoLock guard(mutex);
            assert(mutex.isowner());
            ++count;
        }
        assert(!mutex.isowner());
    };
    std::thread a(increment), b(increment);
    a.join();
    b.join();
    assert(count == 8192 && mutex.trylock() && mutex.unlock());

    ExMsgFifo fifo;
    const auto send = [&](uint32 sender) {
        for (int i = 0; i < 64; ++i)
            assert(fifo.post(ExMsg(None, WM_APP, sender, i)));
    };
    std::thread one(send, 0U), two(send, 1U);
    one.join();
    two.join();
    ExMsg msg;
    assert(fifo.enter() && fifo.seekMessage(msg, 127));
    int next[2]{};
    while (fifo.getMessage(msg)) {
        assert(msg.wParam < 2 && msg.lParam == next[msg.wParam]);
        ++next[msg.wParam];
    }
    assert(fifo.leave() && next[0] == 64 && next[1] == 64);
}

void threads() {
    Worker w, other;
    const ExThread::Proc run(&w, &Worker::run);
    assert(!w.create({}) && !other.create(run));
    assert(w.getState() == State::Idle && !w.id() && !w.join());
#ifdef __linux__
    assert(!w.create(run, 1) && w.getState() == State::Idle && !w.id());
#endif
#ifdef EX_THREAD_FAULTS
    failCreate = true;
    assert(!w.create(run) && w.getState() == State::Idle && !w.id() && !w.join());
    failCreate = false;
#endif
    assert(w.create(run) && w.getState() == State::Joinable);
    waitUntil(w.ready);
    assert(!w.create(run));
#ifdef WIN32
    assert(!w.join(0) && w.id() && w.getState() == State::Joinable);
#endif
    w.release = true;
#ifdef EX_THREAD_FAULTS
    failJoin = true;
    assert(!w.join() && w.id() && w.getState() == State::Joinable);
    failJoin = false;
#endif
    assert(w.join() && !w.join() && !w.id() && w.calls == 1);
    assert(w.create({&Worker::call, &w}, 0) && w.join() && w.calls == 2);
    for (unsigned i = 0; i < 32; ++i) {
        ExThread::Proc proc = i % 2 ? ExThread::Proc(&w, &Worker::early) : ExThread::Proc(&Worker::call, &w);
        assert(w.create(proc, 1048576, false));
        assert(!w.join());
        const auto limit = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (w.getState() != State::Idle) {
            assert(std::chrono::steady_clock::now() < limit);
            std::this_thread::yield();
        }
        assert(!w.id() && w.calls == 3 + i);
    }
}

struct Watch : ExWatch {
    std::atomic<bool> stopped{false};
    Watch() : ExWatch("worker") {
        hookStartup = ExHookProc(this, &Watch::stop);
    }
    uint32 stop(uint32) {
        assert(!fini());
        stopped = true;
        return 0U;
    }
};
}

int main() {
#ifdef WIN32
    _set_error_mode(_OUT_TO_STDERR);
#endif
    ExWatch mainWatch("main");
    paths(mainWatch);
    dprint_verbose = -1;
    assert(ExModule::init(&mainWatch, "./thread_runtime"));
    assert(!ExModule::init(&mainWatch) && mainWatch.getState() == State::Borrowed);
    assert(!mainWatch.join() && !mainWatch.init(8));
    mutexes();
    threads();
    Watch watch;
    assert(watch.init(8));
    waitUntil(watch.stopped);
    assert(watch.fini() && watch.getState() == State::Idle);
    ExTimeVal tv{};
    ExGetCurrentTime(&tv);
    assert(tv.tv_sec > 0 && tv.tv_usec >= 0 && tv.tv_usec < 1000000);
    const auto sec = static_cast<int64>(ExThreadGetTime() / 1000000000ULL);
    assert(sec >= tv.tv_sec && sec - tv.tv_sec <= 1);
    ExModule::fini();
    assert(!ExThread::self() && !mainWatch.id());
    assert(mainWatch.getState() == State::Idle && exWatchMain != &mainWatch);
    std::puts("ExThread lifecycle, mutex, FIFO, callbacks, clock and paths PASS");
}
