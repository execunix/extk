/*
 * Copyright (C) 2026 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "exuiplat.h"

#ifdef WIN32

#include <cstdlib>
#include <sys/stat.h>
#include <sys/types.h>
#include <windows.h>

namespace {

std::wstring widen(const std::string& s) {
    if (s.empty()) {
        return std::wstring();
    }
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L'\0');
    (void)MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &w[0], n);
    return w;
}

std::string narrow(const std::wstring& w) {
    if (w.empty()) {
        return std::string();
    }
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<size_t>(n), '\0');
    (void)WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), &s[0], n, nullptr, nullptr);
    return s;
}

} // namespace

size_t exuiLastSeparator(const std::string& path) {
    return path.find_last_of("/\\");
}

void exuiAppInit(ExWatch* watch, int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    ExApp::init(watch, GetModuleHandle(nullptr), nullptr, GetCommandLineA(), SW_SHOWNORMAL);
}

bool exuiFileExists(const std::string& path) {
    return !path.empty() && GetFileAttributesW(widen(path).c_str()) != INVALID_FILE_ATTRIBUTES;
}

bool exuiIsAbsolutePath(const std::string& path) {
    if (path.size() >= 2U && path[1] == ':') {
        return true; // C:\..., C:/...
    }
    return !path.empty() && (path[0] == '/' || path[0] == '\\');
}

std::string exuiAbsolutePath(const std::string& path) {
    const std::wstring w = widen(path.empty() ? std::string(".") : path);
    wchar_t buf[MAX_PATH * 4];
    const DWORD n = GetFullPathNameW(w.c_str(), static_cast<DWORD>(sizeof(buf) / sizeof(buf[0])), buf, nullptr);
    if (n == 0 || n >= sizeof(buf) / sizeof(buf[0]) || GetFileAttributesW(buf) == INVALID_FILE_ATTRIBUTES) {
        return path;
    }
    return narrow(buf);
}

std::string exuiDirName(const std::string& path) {
    const size_t sep = exuiLastSeparator(path);
    if (sep == std::string::npos) {
        return ".";
    }
    if (sep == 0U || (sep == 2U && path[1] == ':')) {
        return path.substr(0, sep + 1); // "/" or "C:\"
    }
    return path.substr(0, sep);
}

std::string exuiBaseName(const std::string& path) {
    const size_t sep = exuiLastSeparator(path);
    return (sep == std::string::npos) ? path : path.substr(sep + 1);
}

std::string exuiJoinPath(const std::string& dir, const std::string& file) {
    if (dir.empty() || exuiIsAbsolutePath(file)) {
        return file;
    }
    return (dir.back() == '/' || dir.back() == '\\') ? dir + file : dir + "/" + file;
}

std::string exuiCurrentDir() {
    wchar_t buf[MAX_PATH * 4];
    const DWORD n = GetCurrentDirectoryW(static_cast<DWORD>(sizeof(buf) / sizeof(buf[0])), buf);
    return (n == 0) ? std::string(".") : narrow(buf);
}

std::string exuiExeDir() {
    wchar_t buf[MAX_PATH * 4];
    const DWORD n = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(sizeof(buf) / sizeof(buf[0])));
    return (n == 0) ? std::string(".") : exuiDirName(narrow(buf));
}

std::string exuiFindProgram(const std::string& name) {
    wchar_t buf[MAX_PATH * 4];
    const std::wstring w = widen(name);
    const DWORD n = SearchPathW(nullptr, w.c_str(), L".exe", static_cast<DWORD>(sizeof(buf) / sizeof(buf[0])), buf, nullptr);
    return (n == 0) ? std::string() : narrow(buf);
}

bool exuiSetEnv(const std::string& name, const std::string& value, bool overwrite) {
    if (!overwrite && getenv(name.c_str()) != nullptr) {
        return true;
    }
    return _putenv_s(name.c_str(), value.c_str()) == 0;
}

int64 exuiFileStamp(const std::string& path, int64& size) {
    struct _stat64 st;
    if (_wstat64(widen(path).c_str(), &st) != 0) {
        size = -1;
        return 0;
    }
    size = static_cast<int64>(st.st_size);
    return static_cast<int64>(st.st_mtime) * 1000000000LL;
}

void exuiConsoleUtf8() {
    (void)SetConsoleOutputCP(CP_UTF8);
}

#endif // WIN32
