/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "etplat.h"

#ifndef WIN32

#include <climits>
#include <cstdlib>
#include <sys/stat.h>
#include <unistd.h>

void etAppInit(ExWatch* watch, int argc, char* argv[]) {
    ExApp::init(watch, argc, argv);
}

bool etFileExists(const std::string& path) {
    struct stat st;
    return !path.empty() && stat(path.c_str(), &st) == 0;
}

std::string etAbsolutePath(const std::string& path) {
    char buf[PATH_MAX];
    if (realpath(path.empty() ? "." : path.c_str(), buf) != nullptr) {
        return buf;
    }
    return path;
}

std::string etFindProgram(const std::string& name) {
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
            const std::string f = etJoinPath(dir, name);
            if (access(f.c_str(), X_OK) == 0) {
                return f;
            }
        }
        b = e + 1;
    }
    return std::string();
}

bool etSetEnv(const std::string& name, const std::string& value, bool overwrite) {
    return setenv(name.c_str(), value.c_str(), overwrite ? 1 : 0) == 0;
}

int64 etFileStamp(const std::string& path, int64& size) {
    struct stat st;
    if (stat(path.c_str(), &st) != 0) {
        size = -1;
        return 0;
    }
    size = static_cast<int64>(st.st_size);
    return static_cast<int64>(st.st_mtim.tv_sec) * 1000000000LL + st.st_mtim.tv_nsec;
}

void etConsoleUtf8() {
}

#endif // !WIN32
