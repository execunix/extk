/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "explat.h"

#ifndef WIN32

#include <cerrno>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>

bool ExPath::currentDirectory(std::string& result)
{
    std::string path(256, '\0');
    while (!getcwd(path.data(), path.size())) {
        if (errno != ERANGE) return false;
        path.resize(path.size() * 2);
    }
    path.resize(std::strlen(path.c_str()));
    result.swap(path);
    return true;
}

std::string ExPath::absolute(const std::string& path)
{
    if (path.find('\0') != path.npos) return path;
    char buf[PATH_MAX];
    if (realpath(path.empty() ? "." : path.c_str(), buf) != nullptr) {
        return buf;
    }
    return path;
}

bool exFileExists(const std::string& path) {
    struct stat st;
    return !path.empty() && path.find('\0') == path.npos && stat(path.c_str(), &st) == 0;
}

std::string exFindProgram(const std::string& name) {
    if (name.empty() || name.find('\0') != name.npos) return {};
    const char* const env = getenv("PATH");
    const std::string_view p = (env != nullptr) ? env : "/usr/local/bin:/usr/bin:/bin";
    size_t b = 0;
    while (b <= p.size()) {
        size_t e = p.find(':', b);
        if (e == std::string::npos) {
            e = p.size();
        }
        const auto dir = p.substr(b, e - b);
        if (!dir.empty()) {
            const std::string f = ExPath::join(dir, name);
            if (access(f.c_str(), X_OK) == 0) {
                return f;
            }
        }
        b = e + 1;
    }
    return std::string();
}

bool exSetEnv(const std::string& name, const std::string& value, bool overwrite) {
    if (name.find('\0') != name.npos || value.find('\0') != value.npos) return false;
    return setenv(name.c_str(), value.c_str(), overwrite ? 1 : 0) == 0;
}

int64 exFileStamp(const std::string& path, int64& size) {
    struct stat st;
    if (path.find('\0') != path.npos || stat(path.c_str(), &st) != 0) {
        size = -1;
        return 0;
    }
    size = static_cast<int64>(st.st_size);
    return static_cast<int64>(st.st_mtim.tv_sec) * 1000000000LL + st.st_mtim.tv_nsec;
}

void exConsoleUtf8() {
}

#endif // !WIN32
