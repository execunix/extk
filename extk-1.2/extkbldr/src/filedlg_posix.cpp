//
// Copyright (C) 2026 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//
// FileDialog for Linux: zenity (or kdialog) as a child process.
//

#include "filedlg.h"

#ifndef WIN32

#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

struct FileDialog::Impl {
    pid_t pid = -1;
    int fd = -1;
    std::string out;
    Done done;

    void readable();
    void finish(bool cancel);
};

namespace {

const std::string& dialogExe(bool& zenity) {
    static std::string exe;
    static bool isZenity = true;
    static bool searched = false;
    if (!searched) {
        searched = true;
        exe = exuiFindProgram("zenity");
        if (exe.empty()) {
            exe = exuiFindProgram("kdialog");
            isZenity = false;
        }
    }
    zenity = isZenity;
    return exe;
}

uint32 onDialogIo(void* data, const epoll_event* const ev) {
    static_cast<FileDialog::Impl*>(data)->readable();
    return 0U;
}

} // namespace

void FileDialog::Impl::readable() {
    if (fd < 0) {
        return;
    }
    char buf[1024];
    const ssize_t n = read(fd, buf, sizeof(buf));
    if (n > 0) {
        out.append(buf, static_cast<size_t>(n));
        return;
    }
    if (n < 0 && (errno == EINTR || errno == EAGAIN)) {
        return;
    }
    finish(false); // EOF: the dialog closed
}

void FileDialog::Impl::finish(bool cancel) {
    (void)exWatchMain->ioDel(fd);
    close(fd);
    if (cancel) {
        (void)kill(pid, SIGTERM);
    }
    int st = 0;
    (void)waitpid(pid, &st, 0);
    fd = -1;
    pid = -1;
    std::string path = out;
    while (!path.empty() && (path.back() == '\n' || path.back() == '\r')) {
        path.pop_back();
    }
    Done d = done;
    done = nullptr;
    if (!cancel && d) {
        d(WIFEXITED(st) && WEXITSTATUS(st) == 0 && !path.empty(), path);
    }
}

FileDialog::FileDialog(ExUiHost& h) : host(h), impl(new Impl()) {
}

FileDialog::~FileDialog() {
    cancel();
    delete impl;
}

bool FileDialog::available() const {
    bool zenity = true;
    return host.hasDisplay() && !dialogExe(zenity).empty();
}

bool FileDialog::isOpen() const {
    return impl->pid > 0;
}

void FileDialog::cancel() {
    if (isOpen()) {
        impl->finish(true);
    }
}

bool FileDialog::start(bool save, const std::string& initial, Done done) {
    if (!available() || isOpen()) {
        return false;
    }
    bool zenity = true;
    const std::string exe = dialogExe(zenity);
    std::vector<std::string> args;
    args.push_back(exe);
    if (zenity) {
        args.push_back("--file-selection");
        args.push_back(std::string("--title=") + (save ? "UI 문서 저장" : "UI 문서 열기"));
        args.push_back("--file-filter=UI 문서 (*.xml) | *.xml");
        args.push_back("--file-filter=모든 파일 | *");
        if (save) {
            args.push_back("--save");
            args.push_back("--confirm-overwrite"); // zenity < 4 (4 always confirms)
        }
        args.push_back("--filename=" + initial);
    } else {
        args.push_back("--title");
        args.push_back(save ? "UI 문서 저장" : "UI 문서 열기");
        args.push_back(save ? "--getsavefilename" : "--getopenfilename");
        args.push_back(initial);
        args.push_back("*.xml|UI 문서 (*.xml)");
    }
    int fds[2];
    if (pipe(fds) != 0) {
        return false;
    }
    const std::string display = host.displayName();
    const pid_t pid = fork();
    if (pid < 0) {
        close(fds[0]);
        close(fds[1]);
        return false;
    }
    if (pid == 0) { // child
        (void)dup2(fds[1], STDOUT_FILENO);
        close(fds[0]);
        close(fds[1]);
        const int devnull = open("/dev/null", O_WRONLY);
        if (devnull >= 0) {
            (void)dup2(devnull, STDERR_FILENO);
        }
        if (!display.empty()) {
            (void)setenv("DISPLAY", display.c_str(), 1);
        }
        std::vector<char*> argv;
        for (std::string& a : args) {
            argv.push_back(&a[0]);
        }
        argv.push_back(nullptr);
        execv(exe.c_str(), argv.data());
        _exit(127);
    }
    close(fds[1]);
    (void)fcntl(fds[0], F_SETFD, FD_CLOEXEC);
    impl->pid = pid;
    impl->fd = fds[0];
    impl->out.clear();
    impl->done = done;
    (void)exWatchMain->ioAdd(&onDialogIo, impl, impl->fd);
    return true;
}

#endif // !WIN32
