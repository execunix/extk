/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MIT
 */

#include "coretest.h"
#include <exiconv.h>
#include <exmodule.h>
#include <explat.h>
#include <algorithm>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <thread>
#ifdef WIN32
#include <vector>
#else
#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <pthread.h>
#include <spawn.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {

constexpr size_t maxOutput = 64U * 1024U;

#ifdef WIN32
bool executable(const std::string& path) {
    std::wstring file;
    if (!ExPath::toWin32(path, file)) return false;
    const DWORD attr = GetFileAttributesW(file.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY);
}
#else
bool executable(const std::string& path) {
    struct stat info{};
    return stat(path.c_str(), &info) == 0 && S_ISREG(info.st_mode) && access(path.c_str(), X_OK) == 0;
}
#endif

std::string findAppcore() {
#ifdef WIN32
    const DWORD size = GetEnvironmentVariableW(L"APPDEMO_APPCORE", nullptr, 0);
    if (size > 1) {
        std::wstring overridePath(size, L'\0');
        const DWORD n = GetEnvironmentVariableW(L"APPDEMO_APPCORE", overridePath.data(), size);
        std::string path;
        if (!n || n >= size || !exWideToUtf8({overridePath.data(), n}, path)) return {};
        return path;
    }
#else
    const char* const path = std::getenv("APPDEMO_APPCORE");
    if (path && *path) return path;
#endif
    const auto dir = ExModule::getPath();
    if (dir.empty()) return {};
#ifdef WIN32
    for (const char* name : {"appcore.exe", "appcore_win32_x64_a.exe"}) {
        const auto file = ExPath::join(dir, name);
        if (executable(file)) return file;
    }
    // Visual Studio keeps each project's output under <project>/x64/<configuration>.
    const auto platform = ExPath::dirName(dir);
    const auto project = ExPath::dirName(platform);
    if (ExPath::baseName(project) != "appdemo" || ExPath::baseName(platform) != "x64") return {};
    const auto sibling = ExPath::join(ExPath::dirName(project), "appcore/x64");
    return ExPath::join(ExPath::join(sibling, ExPath::baseName(dir)), "appcore.exe");
#else
#if defined(__aarch64__)
    const char* const arch = "a64";
#elif defined(__arm__)
    const char* const arch = "arm";
#elif defined(__i386__)
    const char* const arch = "x86";
#else
    const char* const arch = "x64";
#endif
    const auto file = ExPath::join(dir, std::string("appcore_linux_") + arch + "_a.bin");
    return executable(file) ? file : ExPath::join(dir, "appcore");
#endif
}

} // namespace

bool CoreTest::fail(const char* reason) {
    finish();
    failure = reason;
    return false;
}

bool CoreTest::start() {
    return launch(false);
}

bool CoreTest::startServer() {
    return launch(true);
}

bool CoreTest::launch(bool asServer) {
    if (running()) return false;
    code = -1;
    parsed = 0;
    text.clear();
    failure.clear();
    failure.reserve(64); // Keep diagnostics allocation-free during polling and configuration.
    const auto path = findAppcore();
    if (!executable(path)) return fail("appcore not found. Set APPDEMO_APPCORE.");
    text.reserve(maxOutput);
#ifdef WIN32
    std::wstring file;
    if (!ExPath::toWin32(path, file)) return fail("Invalid appcore path.");
    std::wstring args = L"\"" + file + L"\"";
    STARTUPINFOEXW startup{};
    SIZE_T size = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
    std::vector<unsigned char> storage(size);
    startup.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
    if (!InitializeProcThreadAttributeList(startup.lpAttributeList, 1, 0, &size))
        return fail("Cannot prepare appcore handles.");
    SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    const HANDLE null = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE,
                                    FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, 0, nullptr);
    HANDLE handles[] = {nullptr, nullptr, null};
    HANDLE& childIn = handles[0];
    HANDLE& childOut = handles[1];
    PROCESS_INFORMATION child{};
    bool launched = false;
    if (null != INVALID_HANDLE_VALUE && CreatePipe(&childIn, &writer, nullptr, 4096) &&
        CreatePipe(&reader, &childOut, nullptr, static_cast<DWORD>(maxOutput)) &&
        SetHandleInformation(childIn, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT) &&
        SetHandleInformation(childOut, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT)) {
        // Only the child's pipe ends and NUL may cross into this process.
        startup.StartupInfo.cb = sizeof(startup);
        startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
        startup.StartupInfo.hStdInput = childIn;
        startup.StartupInfo.hStdOutput = childOut;
        startup.StartupInfo.hStdError = null;
        launched = UpdateProcThreadAttribute(startup.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                             handles, sizeof(handles), nullptr, nullptr) &&
                   CreateProcessW(file.c_str(), args.data(), nullptr, nullptr, TRUE,
                                  CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT,
                                  nullptr, nullptr, &startup.StartupInfo, &child);
    }
    DeleteProcThreadAttributeList(startup.lpAttributeList);
    if (null != INVALID_HANDLE_VALUE) CloseHandle(null);
    if (childIn) CloseHandle(childIn);
    if (childOut) CloseHandle(childOut);
    if (!launched) return fail("Cannot launch appcore.");
    CloseHandle(child.hThread);
    process = child.hProcess;
#else
    int commands[2], replies[2];
    if (pipe2(commands, O_CLOEXEC) != 0) return fail("Cannot create appcore input pipe.");
    writer = commands[1];
    if (pipe2(replies, O_CLOEXEC) != 0) {
        close(commands[0]);
        return fail("Cannot create appcore output pipe.");
    }
    reader = replies[0];
    posix_spawn_file_actions_t actions;
    if (fcntl(writer, F_SETFL, O_NONBLOCK) == -1 || fcntl(reader, F_SETFL, O_NONBLOCK) == -1 ||
        posix_spawn_file_actions_init(&actions) != 0) {
        close(commands[0]);
        close(replies[1]);
        return fail("Cannot prepare appcore pipe.");
    }
    int err = posix_spawn_file_actions_adddup2(&actions, commands[0], STDIN_FILENO);
    if (!err) err = posix_spawn_file_actions_adddup2(&actions, replies[1], STDOUT_FILENO);
    if (!err) err = posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0);
#if defined(__GLIBC__) && defined(__GLIBC_PREREQ)
#if __GLIBC_PREREQ(2, 34)
    if (!err) err = posix_spawn_file_actions_addclosefrom_np(&actions, 3);
#endif
#endif
    char* const args[] = {const_cast<char*>(path.c_str()), nullptr};
    pid_t child = 0;
    if (!err) err = posix_spawn(&child, path.c_str(), &actions, nullptr, args, environ);
    posix_spawn_file_actions_destroy(&actions);
    close(commands[0]);
    close(replies[1]);
    if (err) return fail("Cannot launch appcore.");
    process = child;
#endif
    server = asServer;
    deadline = Clock::now() + std::chrono::seconds(server ? 10 : 60);
    if (!writeCommand(server ? "tcp listen 0\n" : "selftest\n"))
        return fail("Cannot send appcore command.");
    if (!server) closeInput();
    return true;
}

bool CoreTest::writeCommand(std::string_view command) {
    // Only one short request can be outstanding, plus a final halt.
#ifdef WIN32
    DWORD sent = 0;
    return writer && WriteFile(writer, command.data(), static_cast<DWORD>(command.size()), &sent, nullptr)
        && sent == command.size();
#else
    if (writer < 0) return false;
    // A server can exit between poll and write. Consume only our own SIGPIPE
    // without changing signal handling for any other thread in appdemo.
    sigset_t blocked, previous, signals;
    sigemptyset(&blocked);
    sigaddset(&blocked, SIGPIPE);
    if (pthread_sigmask(SIG_BLOCK, &blocked, &previous) != 0) return false;
    const bool wasPending = sigpending(&signals) == 0 && sigismember(&signals, SIGPIPE);
    ssize_t sent;
    do {
        sent = write(writer, command.data(), command.size());
    } while (sent < 0 && errno == EINTR);
    if (sent == -1 && errno == EPIPE && !wasPending) {
        const timespec zero{};
        while (sigtimedwait(&blocked, nullptr, &zero) == -1 && errno == EINTR) {}
    }
    pthread_sigmask(SIG_SETMASK, &previous, nullptr);
    return sent == static_cast<ssize_t>(command.size());
#endif
}

void CoreTest::closeInput() {
#ifdef WIN32
    if (writer) CloseHandle(writer);
    writer = nullptr;
#else
    if (writer >= 0) close(writer);
    writer = -1;
#endif
}

bool CoreTest::configure(unsigned rate, unsigned bytes, unsigned window) {
    if (!running() || !boundPort || stopping) return false;
    if (configuring()) return true;
    if ((!rate && !window) || !bytes) return fail("Invalid appcore TCP settings.");
    if (rate == accepted.rate && bytes == accepted.bytes && window == accepted.window) return true;
    char command[48];
    if (window) std::snprintf(command, sizeof(command), "set %u %u %u\n", rate, bytes, window);
    else std::snprintf(command, sizeof(command), "set %u %u\n", rate, bytes);
    if (!writeCommand(command)) return fail("Cannot send appcore settings.");
    pending = {rate, bytes, window};
    deadline = Clock::now() + std::chrono::seconds(3);
    return true;
}

bool CoreTest::readServer() {
    // Consume each complete reply once. Both READY and SET can straddle reads.
    constexpr std::string_view prefix = "READY tcp ";
    while (parsed < text.size()) {
        const auto end = text.find('\n', parsed);
        if (end == text.npos) break;
        auto line = std::string_view(text).substr(parsed, end - parsed);
        parsed = end + 1;
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (line.substr(0, 5) == "ERROR") return fail("appcore rejected a TCP command.");
        if (line.substr(0, 8) == "FAIL tcp" || line.substr(0, 8) == "STOP tcp")
            return fail("appcore TCP server stopped.");
        if (line.substr(0, 3) == "SET") {
            char expected[48];
            if (pending.window)
                std::snprintf(expected, sizeof(expected), "SET tcp %u %u %u",
                              pending.rate, pending.bytes, pending.window);
            else
                std::snprintf(expected, sizeof(expected), "SET tcp %u %u", pending.rate, pending.bytes);
            if (!configuring() || line != expected) return fail("Invalid appcore TCP settings reply.");
            accepted = pending;
            pending = {};
            continue;
        }
        if (line.substr(0, prefix.size()) != prefix) continue;
        line.remove_prefix(prefix.size());
        unsigned short value = 0;
        const char* const last = line.data() + line.size();
        const auto result = std::from_chars(line.data(), last, value);
        if (boundPort || result.ec != std::errc{} || result.ptr != last || !value)
            return fail("Invalid appcore TCP port.");
        boundPort = value;
    }
    return true;
}

bool CoreTest::drain() {
    // Bound both GUI work per tick and retained text. Keep the final SUMMARY.
    char buffer[4096];
    size_t budget = maxOutput;
    while (budget) {
        const size_t capacity = std::min(budget, sizeof(buffer));
#ifdef WIN32
        DWORD ready = 0, count = 0;
        if (!PeekNamedPipe(reader, nullptr, 0, nullptr, &ready, nullptr))
            return GetLastError() == ERROR_BROKEN_PIPE;
        if (!ready) break;
        if (!ReadFile(reader, buffer, std::min(ready, static_cast<DWORD>(capacity)), &count, nullptr))
            return GetLastError() == ERROR_BROKEN_PIPE;
#else
        const ssize_t count = read(reader, buffer, capacity);
        if (count < 0 && errno == EINTR) continue;
        if (count < 0) return errno == EAGAIN || errno == EWOULDBLOCK;
#endif
        if (!count) break;
        const size_t bytes = static_cast<size_t>(count);
        if (text.size() + bytes > maxOutput) {
            const size_t discard = text.size() + bytes - maxOutput;
            text.erase(0, discard);
            parsed -= std::min(parsed, discard);
        }
        text.append(buffer, bytes);
        budget -= bytes;
    }
    return true;
}

bool CoreTest::refresh() {
#ifdef WIN32
    const DWORD result = WaitForSingleObject(process, 0);
    if (result == WAIT_OBJECT_0) {
        DWORD status = 0;
        if (!GetExitCodeProcess(process, &status)) return false;
        code = static_cast<int>(status);
        CloseHandle(process);
        process = nullptr;
    } else if (result != WAIT_TIMEOUT) return false;
#else
    int status = 0;
    const pid_t result = waitpid(process, &status, WNOHANG);
    if (result == process) {
        process = 0;
        code = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
    } else if (result < 0 && errno != EINTR) {
        process = 0;
        return false;
    }
#endif
    return true;
}

bool CoreTest::poll() {
    if (!running()) return false;
    if (!refresh()) return fail("Cannot read appcore status.");
    if (!drain()) return fail("Cannot read appcore output.");
    if (stopping) {
        if (running() && Clock::now() < deadline) return true;
        finish();
        return false;
    }
    if (server && !readServer()) return false;
    if (!running()) {
        if (server) return fail("appcore TCP server exited.");
        finish();
        return false;
    }
    if (server) {
        if (!boundPort && Clock::now() >= deadline) return fail("appcore TCP server did not become ready.");
        if (configuring() && Clock::now() >= deadline) return fail("appcore settings timed out.");
        return true;
    }
    if (Clock::now() >= deadline) return fail("appcore timed out.");
    return true;
}

void CoreTest::requestStop() {
    if (!running() || stopping) return;
    const bool halt = server && writeCommand("halt\n");
    closeInput();
    stopping = true;
    deadline = Clock::now() + std::chrono::milliseconds(halt ? 80 : 0);
}

void CoreTest::stop() {
    requestStop();
    while (poll()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
}

void CoreTest::finish() {
    closeInput();
    accepted = pending = {};
    boundPort = 0;
    server = stopping = false;
#ifdef WIN32
    if (process) {
        if (TerminateProcess(process, 1)) WaitForSingleObject(process, 20);
        CloseHandle(process);
        process = nullptr;
    }
    if (reader) CloseHandle(reader);
    reader = nullptr;
#else
    if (process > 0) {
        kill(process, SIGKILL);
        while (waitpid(process, nullptr, 0) == -1 && errno == EINTR) {}
        process = 0;
    }
    if (reader >= 0) close(reader);
    reader = -1;
#endif
}
