/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "projectbuild.h"

#if defined(__linux__) && defined(CONF_X11) && !defined(WIN32)
#define EXTK_PROJECTBUILD_X11 1

#include "builder.h"
#include <explat.h>

#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string_view>
#include <thread>
#include <utility>

#include <fcntl.h>
#include <spawn.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

namespace {

namespace fs = std::filesystem;

std::string nativeMachine() {
#if defined(EX_BUILD_MACH)
    return EX_BUILD_MACH;
#elif defined(__x86_64__)
    return "_x64";
#elif defined(__i386__)
    return "_x86";
#elif defined(__aarch64__)
    return "_a64";
#elif defined(__arm__)
    return "_arm";
#else
    utsname u{};
    return uname(&u) == 0 ? std::string("_") + u.machine : std::string();
#endif
}

std::string processStatus(int status) {
    if (WIFEXITED(status)) return "exit status " + std::to_string(WEXITSTATUS(status));
    if (WIFSIGNALED(status)) return "signal " + std::to_string(WTERMSIG(status));
    return "unknown process status";
}

int processExitCode(int status) {
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);
    return 1;
}

// Keep our descriptors clear of stdin/stdout/stderr even if the editor was
// started with one of those descriptors closed.
int aboveStandardFds(int fd) {
    if (fd < 0 || fd > STDERR_FILENO) return fd;
    const int copy = fcntl(fd, F_DUPFD_CLOEXEC, STDERR_FILENO + 1);
    const int saved = errno;
    close(fd);
    errno = saved;
    return copy;
}

void reapCancelled(pid_t pid, int lockFd) {
    int status;
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
    if (lockFd >= 0) close(lockFd);
}

int spawnMake(const std::vector<std::string>& args, int logFd, pid_t& pid) {
    std::vector<char*> argv;
    argv.reserve(args.size() + 1);
    for (const auto& arg : args) argv.push_back(const_cast<char*>(arg.c_str()));
    argv.push_back(nullptr);
    // Treat Build & Run as a standalone make invocation. Inherited flags can
    // suppress recipes or ignore their failures while leaving an old executable.
    std::vector<char*> env;
    for (auto p = environ; *p != nullptr; ++p) {
        std::string_view entry(*p);
        const auto key = entry.substr(0, entry.find('='));
        if (key != "MAKEFLAGS" && key != "GNUMAKEFLAGS" && key != "MFLAGS" &&
            key != "MAKEOVERRIDES" && key != "MAKEFILES" && key != "MAKELEVEL") env.push_back(*p);
    }
    env.push_back(nullptr);

    posix_spawn_file_actions_t files;
    int err = posix_spawn_file_actions_init(&files);
    if (err != 0) return err;
    posix_spawnattr_t attrs;
    err = posix_spawnattr_init(&attrs);
    if (err != 0) {
        posix_spawn_file_actions_destroy(&files);
        return err;
    }
    err = posix_spawn_file_actions_addopen(&files, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
    if (err == 0) err = posix_spawn_file_actions_adddup2(&files, logFd, STDOUT_FILENO);
    if (err == 0) err = posix_spawn_file_actions_adddup2(&files, logFd, STDERR_FILENO);
    if (err == 0) err = posix_spawnattr_setpgroup(&attrs, 0); // make or app leads its own process group
    sigset_t empty, defaults;
    sigemptyset(&empty);
    sigemptyset(&defaults);
    sigaddset(&defaults, SIGINT);
    sigaddset(&defaults, SIGTERM);
    if (err == 0) err = posix_spawnattr_setsigmask(&attrs, &empty);
    if (err == 0) err = posix_spawnattr_setsigdefault(&attrs, &defaults);
    if (err == 0) err = posix_spawnattr_setflags(&attrs, POSIX_SPAWN_SETPGROUP | POSIX_SPAWN_SETSIGMASK |
                                                       POSIX_SPAWN_SETSIGDEF);
    if (err == 0) {
        pid_t next;
        err = posix_spawnp(&next, argv.front(), &files, &attrs, argv.data(), env.data());
        if (err == 0) pid = next;
    }
    posix_spawnattr_destroy(&attrs);
    posix_spawn_file_actions_destroy(&files);
    return err;
}

int spawnApp(const std::string& executable, const std::string& directory, int logFd, pid_t& pid) {
    // The application needs its output directory as cwd. Use only
    // async-signal-safe calls in the child so we don't need the GNU chdir spawn extension.
    int errorPipe[2];
    if (pipe2(errorPipe, O_CLOEXEC) < 0) return errno;
    const int errorOut = aboveStandardFds(errorPipe[1]);
    if (errorOut < 0) {
        const int err = errno;
        close(errorPipe[0]);
        return err;
    }

    const char* workDir = directory.c_str();
    char* argv[] = {const_cast<char*>(executable.c_str()), nullptr};
    struct sigaction defaults{};
    defaults.sa_handler = SIG_DFL;
    sigemptyset(&defaults.sa_mask);
    const pid_t next = fork();
    if (next == 0) {
        close(errorPipe[0]);
        const int input = open("/dev/null", O_RDONLY);
        if (input >= 0 && dup2(input, STDIN_FILENO) >= 0) {
            if (input != STDIN_FILENO) close(input);
            if (dup2(logFd, STDOUT_FILENO) >= 0 && dup2(logFd, STDERR_FILENO) >= 0 &&
                setpgid(0, 0) == 0 && chdir(workDir) == 0 &&
                sigaction(SIGINT, &defaults, nullptr) == 0 && sigaction(SIGTERM, &defaults, nullptr) == 0 &&
                sigprocmask(SIG_SETMASK, &defaults.sa_mask, nullptr) == 0) {
                execve(argv[0], argv, environ);
            }
        }
        const int err = errno;
        ssize_t written;
        do { written = write(errorOut, &err, sizeof(err)); } while (written < 0 && errno == EINTR);
        _exit(127);
    }
    const int forkErr = errno;
    close(errorOut);
    if (next < 0) {
        close(errorPipe[0]);
        return forkErr;
    }

    // A successful exec closes the pipe. A setup/exec failure reports the
    // exact errno, distinct from a program that legitimately returns 127.
    int childErr = 0;
    ssize_t count;
    do { count = read(errorPipe[0], &childErr, sizeof(childErr)); } while (count < 0 && errno == EINTR);
    close(errorPipe[0]);
    if (count == 0) {
        pid = next;
        return 0;
    }
    reapCancelled(next, -1);
    return count == static_cast<ssize_t>(sizeof(childErr)) ? childErr : EIO;
}

} // namespace
#endif

struct ProjectBuildJob::Impl {
    Stage stage = Stage::Idle;
    int code = 0;
    std::string message;
    std::string logPath;

#ifdef EXTK_PROJECTBUILD_X11
    pid_t child = -1;
    int lockFd = -1;
    int logFd = -1;
    bool buildOnly = false;
    std::string directory;
    std::string executable;

    void appendLog(const std::string& line) const {
        if (logFd < 0) return;
        const std::string text = "\n[extkbldr] " + line + "\n";
        for (size_t offset = 0; offset < text.size();) {
            const ssize_t count = write(logFd, text.data() + offset, text.size() - offset);
            if (count > 0) offset += static_cast<size_t>(count);
            else if (count == 0 || errno != EINTR) break;
        }
    }

    void releaseFiles() {
        if (logFd >= 0) close(std::exchange(logFd, -1));
        if (lockFd >= 0) close(std::exchange(lockFd, -1));
    }

    ~Impl() {
        if (child > 0) {
            const pid_t pid = child;
            // Kill make's compiler children too. Keep the directory locked until the
            // direct child has been collected, without waiting on the UI thread.
            (void)kill(-pid, SIGKILL);
            const int ownedLock = std::exchange(lockFd, -1);
            try {
                std::thread(reapCancelled, pid, ownedLock).detach();
            } catch (const std::system_error&) {
                // Thread creation failure: reap the already killed child here.
                reapCancelled(pid, ownedLock);
            }
        }
        releaseFiles();
    }
#endif

    bool finish(Stage next, int result, std::string msg) {
        stage = next;
        code = result;
        message = std::move(msg);
#ifdef EXTK_PROJECTBUILD_X11
        appendLog(message);
        releaseFiles();
#endif
        return next == Stage::Done;
    }
};

ProjectBuildJob::ProjectBuildJob() : impl(std::make_unique<Impl>()) {}
ProjectBuildJob::~ProjectBuildJob() = default;

bool ProjectBuildJob::supported() noexcept {
#ifdef EXTK_PROJECTBUILD_X11
    return true;
#else
    return false;
#endif
}

bool ProjectBuildJob::start(const std::string& projectFile, const std::string& outDir, bool buildOnly,
                            const std::string& baseName, const std::string& className) {
    auto& job = *impl;
    if (job.stage == Stage::Build || job.stage == Stage::Run) return false;
    job.logPath.clear();
    job.code = 0;
#ifdef EXTK_PROJECTBUILD_X11
    std::error_code ec;
    if (projectFile.empty()) return job.finish(Stage::Failed, 1, "validation: missing project file");
    const fs::path manifest = fs::absolute(fs::u8path(projectFile), ec);
    if (ec) return job.finish(Stage::Failed, 1, "validation: cannot resolve project path: " + ec.message());

    ExProject project;
    std::string err;
    if (!ExProject::load(manifest.u8string(), project, err)) {
        return job.finish(Stage::Failed, 1, "validation: " + err);
    }
    ExCodegenOptions options;
    options.baseName = baseName;
    options.className = className;
    ProjectCodegenNames names;
    if (!resolveProjectCodegenNames(project, options, names, err)) {
        return job.finish(Stage::Failed, 1, "generation: " + err);
    }
    const std::string& base = names.base;
    const fs::path output = outDir.empty() ? manifest.parent_path() / "build" / base
                                           : fs::absolute(fs::u8path(outDir), ec);
    if (ec) return job.finish(Stage::Failed, 1, "generation: cannot resolve output path: " + ec.message());
    job.directory = output.u8string();
    job.executable = (output / base).u8string();
    job.buildOnly = buildOnly;
    fs::create_directories(output, ec);
    if (ec) return job.finish(Stage::Failed, 1, "generation: cannot create " + job.directory + ": " + ec.message());

    const std::string lock = (output / ".extkbldr-build.lock").u8string();
    job.lockFd = aboveStandardFds(open(lock.c_str(), O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0644));
    if (job.lockFd < 0) return job.finish(Stage::Failed, 1, "build: cannot open output lock: " + std::string(strerror(errno)));
    int acquired;
    do { acquired = flock(job.lockFd, LOCK_EX | LOCK_NB); } while (acquired < 0 && errno == EINTR);
    if (acquired < 0) {
        if (errno == EWOULDBLOCK) return job.finish(Stage::Failed, 1, "build: output directory is already in use: " + job.directory);
        return job.finish(Stage::Failed, 1, "build: cannot lock output directory: " + std::string(strerror(errno)));
    }

    std::string log = (output / "build-run.log.XXXXXX").u8string();
    job.logFd = aboveStandardFds(mkostemp(log.data(), O_APPEND | O_CLOEXEC));
    if (job.logFd < 0) return job.finish(Stage::Failed, 1, "build: cannot open build/run log: " + std::string(strerror(errno)));
    job.logPath = log;
    job.appendLog("validation: loaded " + project.path);
    for (const auto& module : project.modules) {
        const std::string report = module.model.report();
        if (!report.empty()) job.appendLog("validation: " + module.id + "\n" + report);
    }
    job.appendLog("generation: " + project.path + " -> " + job.directory);

    options.outDir = job.directory;
    options.mainFile = true;
    ExCodegenResult result;
    if (!generateProject(project, options, result, err)) {
        return job.finish(Stage::Failed, 1, "generation: " + err);
    }

    std::vector<std::string> args = { "make", "-C", job.directory, "-f", (output / (base + ".mk")).u8string(),
                                      "CONF=_x11" };
    const std::string machine = nativeMachine();
    if (!machine.empty()) args.push_back("MACH=" + machine);
#ifdef EX_BUILD_RELEASE
    args.push_back(EX_BUILD_RELEASE ? "RELEASE_BUILD=y" : "RELEASE_BUILD=n");
#endif
    // Resolve explicit relative overrides before make changes to the generated directory.
    for (const char* key : {"EXTK", "OUTDIR"}) {
        const char* value = std::getenv(key);
        if (value && *value && !ExPath::isAbsolute(value)) {
            args.push_back(std::string(key) + "=" + ExPath::absolute(value));
        }
    }
    args.push_back(base);
    job.message = "build: compiling " + base;
    job.appendLog(job.message);
    const int spawnErr = spawnMake(args, job.logFd, job.child);
    if (spawnErr != 0) return job.finish(Stage::Failed, 1, "build: cannot start make: " + std::string(strerror(spawnErr)));
    job.stage = Stage::Build;
    return true;
#else
    (void)projectFile;
    (void)outDir;
    (void)buildOnly;
    (void)baseName;
    (void)className;
    return job.finish(Stage::Failed, 1, "build: Build & Run requires an extkbldr Linux X11 build");
#endif
}

bool ProjectBuildJob::poll() {
#ifdef EXTK_PROJECTBUILD_X11
    auto& job = *impl;
    if (job.child <= 0) return false;
    int status;
    pid_t done;
    do { done = waitpid(job.child, &status, WNOHANG); } while (done < 0 && errno == EINTR);
    if (done == 0) return false;
    job.child = -1;
    const bool building = job.stage == Stage::Build;
    if (done < 0) {
        job.finish(Stage::Failed, 1, std::string(building ? "build: " : "run: ") +
                                      "cannot collect process status: " + strerror(errno));
        return true;
    }
    const int result = processExitCode(status);
    if (!building) {
        const std::string message = result == 0 ? "run: exited successfully" : "run: " + processStatus(status);
        job.finish(result == 0 ? Stage::Done : Stage::Failed, result, message);
        return true;
    }
    if (result != 0) {
        job.finish(Stage::Failed, 1, "build: make failed (" + processStatus(status) + ")");
        return true;
    }
    std::error_code ec;
    if (!fs::is_regular_file(fs::u8path(job.executable), ec) || access(job.executable.c_str(), X_OK) != 0) {
        job.finish(Stage::Failed, 1, "build: expected an executable at " + job.executable);
        return true;
    }
    if (job.buildOnly) {
        job.finish(Stage::Done, 0, "build: ready " + job.executable);
        return true;
    }
    job.message = "run: running " + job.executable;
    job.appendLog(job.message);
    const int err = spawnApp(job.executable, job.directory, job.logFd, job.child);
    if (err != 0) {
        job.finish(Stage::Failed, 1, "run: cannot launch " + job.executable + ": " + strerror(err));
    } else {
        job.stage = Stage::Run;
    }
    return true;
#else
    return false;
#endif
}

ProjectBuildJob::Stage ProjectBuildJob::stage() const noexcept { return impl->stage; }
int ProjectBuildJob::exitCode() const noexcept { return impl->code; }
const std::string& ProjectBuildJob::message() const noexcept { return impl->message; }
const std::string& ProjectBuildJob::logPath() const noexcept { return impl->logPath; }
