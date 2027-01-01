/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

#include "explat.h"

#ifdef WIN32

#include "exiconv.h"
#include <cstdlib>
#include <sys/stat.h>
#include <sys/types.h>
#include <windows.h>

namespace {

// Win32 path queries exclude the terminator on success and include it in the required size.
template <typename Query>
bool queryPath(std::string& result, Query query)
{
    std::wstring wide(MAX_PATH, L'\0');
    for (;;) {
        const DWORD cap = static_cast<DWORD>(wide.size());
        const DWORD n = query(wide.data(), cap);
        if (!n) return false;
        if (n < cap) return exWideToUtf8({wide.data(), n}, result);
        if (cap >= 32768 || n > 32768) return false;
        wide.resize(n > cap ? n : std::min<DWORD>(cap * 2, 32768));
    }
}
} // namespace

bool ExPath::toWin32(std::string_view src, std::wstring& out)
{
    std::wstring path;
    if (src.empty() || src.find('\0') != src.npos || !exUtf8ToWide(src, path))
        return false;
    normalizeSeparators(path);
    if (path.compare(0, 4, L"\\\\?\\") != 0 && path.compare(0, 4, L"\\\\.\\") != 0) {
        const DWORD size = GetFullPathNameW(path.c_str(), 0, nullptr, nullptr);
        if (!size)
            return false;
        if (size > MAX_PATH) {
            // Extended paths must be absolute and cannot contain "." or ".." components.
            std::wstring full(size, L'\0');
            const DWORD n = GetFullPathNameW(path.c_str(), size, full.data(), nullptr);
            if (n == 0 || n >= size)
                return false;
            full.resize(n);
            path = full.compare(0, 2, L"\\\\") == 0
                 ? L"\\\\?\\UNC\\" + full.substr(2) : L"\\\\?\\" + full;
        }
    }
    out.swap(path);
    return true;
}

bool ExPath::currentDirectory(std::string& result)
{
    return queryPath(result, [](wchar_t* data, DWORD cap) {
        return GetCurrentDirectoryW(cap, data);
    });
}

std::string ExPath::absolute(const std::string& path)
{
    const std::string file = path.empty() ? "." : path;
    std::wstring w;
    if (!exFileExists(file) || !exUtf8ToWide(file, w)) return path;
    std::string full;
    const bool ok = queryPath(full, [&w](wchar_t* buf, DWORD cap) {
        return GetFullPathNameW(w.c_str(), cap, buf, nullptr);
    });
    return ok ? full : path;
}

bool exFileExists(const std::string& path) {
    std::wstring file;
    return ExPath::toWin32(path, file) && GetFileAttributesW(file.c_str()) != INVALID_FILE_ATTRIBUTES;
}

std::string exFindProgram(const std::string& name) {
    std::wstring program;
    if (name.empty() || name.find('\0') != name.npos || !exUtf8ToWide(name, program)) return {};
    std::string result;
    queryPath(result, [&program](wchar_t* buf, DWORD cap) {
        return SearchPathW(nullptr, program.c_str(), L".exe", cap, buf, nullptr);
    });
    return result;
}

bool exSetEnv(const std::string& name, const std::string& value, bool overwrite) {
    std::wstring key, data;
    if (name.empty() || name.find('=') != name.npos || name.find('\0') != name.npos ||
        value.find('\0') != value.npos || !exUtf8ToWide(name, key) || !exUtf8ToWide(value, data)) {
        return false;
    }
    if (!overwrite && _wgetenv(key.c_str()) != nullptr) return true;
    return _wputenv_s(key.c_str(), data.c_str()) == 0;
}

int64 exFileStamp(const std::string& path, int64& size) {
    struct _stat64 st;
    std::wstring file;
    if (!ExPath::toWin32(path, file) || _wstat64(file.c_str(), &st) != 0) {
        size = -1;
        return 0;
    }
    size = static_cast<int64>(st.st_size);
    return static_cast<int64>(st.st_mtime) * 1000000000LL;
}

void exConsoleUtf8() {
    (void)SetConsoleOutputCP(CP_UTF8);
}

#endif // WIN32
