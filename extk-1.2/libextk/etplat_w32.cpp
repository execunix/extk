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

std::string etAbsolutePath(const std::string& path) {
    const std::string file = path.empty() ? "." : path;
    std::wstring w;
    if (!etFileExists(file) || !exUtf8ToWide(file, w)) return path;
    std::string full;
    const bool ok = ExPath::detail::queryWindowsPath(full, [&w](wchar_t* buf, DWORD cap) {
        return GetFullPathNameW(w.c_str(), cap, buf, nullptr);
    });
    return ok ? full : path;
}

std::string etFindProgram(const std::string& name) {
    std::wstring program;
    if (name.find('\0') != name.npos || !exUtf8ToWide(name, program)) return {};
    std::string result;
    ExPath::detail::queryWindowsPath(result, [&program](wchar_t* buf, DWORD cap) {
        return SearchPathW(nullptr, program.c_str(), L".exe", cap, buf, nullptr);
    });
    return result;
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
