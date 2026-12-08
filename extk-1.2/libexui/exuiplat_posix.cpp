/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "exuiplat.h"

#ifndef WIN32

#include <climits>
#include <cstdlib>
#include <sys/stat.h>
#include <unistd.h>

void exuiAppInit(ExWatch* watch, int argc, char* argv[]) {
    ExApp::init(watch, argc, argv);
}

bool exuiFileExists(const std::string& path) {
    struct stat st;
    return !path.empty() && stat(path.c_str(), &st) == 0;
}

bool exuiIsAbsolutePath(const std::string& path) {
    return !path.empty() && path[0] == '/';
}

std::string exuiAbsolutePath(const std::string& path) {
    char buf[PATH_MAX];
    if (realpath(path.empty() ? "." : path.c_str(), buf) != nullptr) {
        return buf;
    }
    return path;
}

size_t exuiLastSeparator(const std::string& path) {
    return path.find_last_of('/');
}

std::string exuiDirName(const std::string& path) {
    const size_t slash = path.find_last_of('/');
    if (slash == std::string::npos) {
        return ".";
    }
    return (slash == 0U) ? std::string("/") : path.substr(0, slash);
}

std::string exuiBaseName(const std::string& path) {
    const size_t slash = path.find_last_of('/');
    return (slash == std::string::npos) ? path : path.substr(slash + 1);
}

std::string exuiJoinPath(const std::string& dir, const std::string& file) {
    if (dir.empty() || exuiIsAbsolutePath(file)) {
        return file;
    }
    return (dir.back() == '/') ? dir + file : dir + "/" + file;
}

std::string exuiCurrentDir() {
    char buf[PATH_MAX];
    return (getcwd(buf, sizeof(buf)) != nullptr) ? std::string(buf) : std::string(".");
}

std::string exuiExeDir() {
    char buf[PATH_MAX];
    const ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n <= 0) {
        return ".";
    }
    buf[n] = '\0';
    return exuiDirName(buf);
}

std::string exuiFindProgram(const std::string& name) {
    const char* env = getenv("PATH");
    const std::string p = (env != nullptr) ? env : "/usr/local/bin:/usr/bin:/bin";
    size_t b = 0;
    while (b <= p.size()) {
        size_t e = p.find(':', b);
        if (e == std::string::npos) {
            e = p.size();
        }
        const std::string dir = p.substr(b, e - b);
        if (!dir.empty()) {
            const std::string f = dir + "/" + name;
            if (access(f.c_str(), X_OK) == 0) {
                return f;
            }
        }
        b = e + 1;
    }
    return std::string();
}

bool exuiSetEnv(const std::string& name, const std::string& value, bool overwrite) {
    return setenv(name.c_str(), value.c_str(), overwrite ? 1 : 0) == 0;
}

int64 exuiFileStamp(const std::string& path, int64& size) {
    struct stat st;
    if (stat(path.c_str(), &st) != 0) {
        size = -1;
        return 0;
    }
    size = static_cast<int64>(st.st_size);
    return static_cast<int64>(st.st_mtim.tv_sec) * 1000000000LL + st.st_mtim.tv_nsec;
}

void exuiConsoleUtf8() {
}

#endif // !WIN32
