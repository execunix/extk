/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "etplat.h"

#ifdef WIN32

#include <cstdlib>
#include <sys/stat.h>
#include <sys/types.h>
#include <windows.h>

namespace {

// All of these Win32 APIs return a count without the terminator on success.
// GetModuleFileNameW reports its capacity on truncation, unlike GetFullPathNameW.
template<typename Query>
std::string queryPath(Query query) {
    std::wstring buf(MAX_PATH, L'\0');
    while (buf.size() <= 32768) {
        const DWORD cap = static_cast<DWORD>(buf.size());
        const DWORD n = query(buf.data(), cap);
        if (n == 0) break;
        if (n < cap) {
            std::string path;
            if (exWideToUtf8({buf.data(), n}, path)) return path;
            break;
        }
        if (cap == 32768 || n > 32768) break;
        buf.resize(n > cap ? n : std::min<DWORD>(cap * 2, 32768));
    }
    return {};
}

} // namespace

size_t etLastSeparator(const std::string& path) {
    return path.find_last_of("/\\");
}

void etAppInit(ExWatch* watch, int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    // ExApp retains the command-line pointer through shutdown.
    static std::string command;
    if (!exWideToUtf8(GetCommandLineW(), command)) command.clear();
    ExApp::init(watch, GetModuleHandleW(nullptr), nullptr, command.data(), SW_SHOWNORMAL);
}

bool etFileExists(const std::string& path) {
    std::wstring file;
    return exWin32Path(path, file) && GetFileAttributesW(file.c_str()) != INVALID_FILE_ATTRIBUTES;
}

bool etIsAbsolutePath(const std::string& path) {
    if (path.size() >= 2U && path[1] == ':') {
        return true; // C:\..., C:/...
    }
    return !path.empty() && (path[0] == '/' || path[0] == '\\');
}

std::string etAbsolutePath(const std::string& path) {
    const std::string file = path.empty() ? "." : path;
    std::wstring w;
    if (!etFileExists(file) || !exUtf8ToWide(file, w)) return path;
    const std::string full = queryPath([&w](wchar_t* buf, DWORD cap) {
        return GetFullPathNameW(w.c_str(), cap, buf, nullptr);
    });
    return full.empty() ? path : full;
}

std::string etDirName(const std::string& path) {
    const size_t sep = etLastSeparator(path);
    if (sep == std::string::npos) {
        return ".";
    }
    if (sep == 0U || (sep == 2U && path[1] == ':')) {
        return path.substr(0, sep + 1); // "/" or "C:\"
    }
    return path.substr(0, sep);
}

std::string etBaseName(const std::string& path) {
    const size_t sep = etLastSeparator(path);
    return (sep == std::string::npos) ? path : path.substr(sep + 1);
}

std::string etJoinPath(const std::string& dir, const std::string& file) {
    if (dir.empty() || etIsAbsolutePath(file)) {
        return file;
    }
    return (dir.back() == '/' || dir.back() == '\\') ? dir + file : dir + "/" + file;
}

std::string etCurrentDir() {
    const std::string path = queryPath([](wchar_t* buf, DWORD cap) {
        return GetCurrentDirectoryW(cap, buf);
    });
    return path.empty() ? "." : path;
}

std::string etExeDir() {
    return etDirName(queryPath([](wchar_t* buf, DWORD cap) {
        return GetModuleFileNameW(nullptr, buf, cap);
    }));
}

std::string etFindProgram(const std::string& name) {
    std::wstring program;
    if (name.find('\0') != name.npos || !exUtf8ToWide(name, program)) return {};
    return queryPath([&program](wchar_t* buf, DWORD cap) {
        return SearchPathW(nullptr, program.c_str(), L".exe", cap, buf, nullptr);
    });
}

bool etSetEnv(const std::string& name, const std::string& value, bool overwrite) {
    std::wstring key, data;
    if (name.empty() || name.find('=') != name.npos || name.find('\0') != name.npos ||
        value.find('\0') != value.npos || !exUtf8ToWide(name, key) || !exUtf8ToWide(value, data)) {
        return false;
    }
    if (!overwrite && _wgetenv(key.c_str()) != nullptr) return true;
    return _wputenv_s(key.c_str(), data.c_str()) == 0;
}

int64 etFileStamp(const std::string& path, int64& size) {
    struct _stat64 st;
    std::wstring file;
    if (!exWin32Path(path, file) || _wstat64(file.c_str(), &st) != 0) {
        size = -1;
        return 0;
    }
    size = static_cast<int64>(st.st_size);
    return static_cast<int64>(st.st_mtime) * 1000000000LL;
}

void etConsoleUtf8() {
    (void)SetConsoleOutputCP(CP_UTF8);
}

#endif // WIN32
